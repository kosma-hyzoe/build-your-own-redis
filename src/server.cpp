#include "server.hpp"

#include "common.hpp"
#include "protocol.hpp"

#include <arpa/inet.h>
#include <csignal>
#include <cstring>
#include <future>
#include <iostream>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace {
constexpr int kBufferSize = 1024;
volatile std::sig_atomic_t interrupted = 0;
}  // namespace

using std::string;
using std::vector;

Server::~Server() {
    if (server_fd != -1) {
        close(server_fd);
    }

    {
        std::lock_guard lock(clients_mutex);
        for (auto client_fd : clients) {
            shutdown(client_fd, SHUT_RDWR);
        }
    }

    // Joining waits for workers to finish before clients and clients_mutex
    // are destroyed.
    client_threads.clear();

    std::lock_guard lock(clients_mutex);
    for (auto client_fd : clients) {
        close(client_fd);
    }
    clients.clear();
}

int Server::setup() {
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "Failed to create server socket\n";
        return 1;
    }

    // set reuse and timeout flags
    int reuse = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        std::cerr << "setsockopt failed\n";
        close(server_fd);
        return 1;
    }

    timeval timeout{};
    timeout.tv_sec = 2;
    if (setsockopt(server_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        std::cerr << "setsockopt failed\n";
        close(server_fd);
        return 1;
    }

    // bind
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(6379);
    if (bind(server_fd, reinterpret_cast<sockaddr *>(&server_addr), sizeof(server_addr)) != 0) {
        std::cerr << "Failed to bind to port 6379\n";
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) != 0) {
        std::cerr << "listen failed\n";
        close(server_fd);
        return 1;
    }
    return 0;
}

void Server::listenForClients() {
    sockaddr_in client_addr{};
    socklen_t client_addr_len = sizeof(client_addr);
    while (true) {
        int client_fd =
            accept(server_fd, reinterpret_cast<sockaddr *>(&client_addr), &client_addr_len);
        if (client_fd < 0)
            continue;
        {
            std::lock_guard lock(clients_mutex);
            clients.emplace(client_fd);
        }
        client_threads.emplace_back([this, client_fd] { handleClient(client_fd); });
        LOG("Client {} added", client_fd);
    }
}

int Server::handleClient(int fd) {
    char buffer[BUFF_SIZE];
    while (true) {
        int bytes_received = recv(fd, buffer, sizeof(buffer), 0);
        if (bytes_received <= 0)
            break;

        const Command cmd = parseCommand(buffer, bytes_received);
        RespValue respValue = processCommand(cmd);
        std::string dump = dumpResp(respValue);
        if (!dump.empty())
            send(fd, dump.c_str(), dump.size(), 0);
    }
    {
        std::lock_guard lock(clients_mutex);
        clients.erase(fd);
    }
    close(fd);
    return 0;
}

Command Server::parseCommand(char *buffer, size_t bytes_recieved) {
    Command command;

    std::string_view sv(buffer, bytes_recieved);
    sv.remove_prefix(1);  // removes *
    int sepIdx = sv.find(SEP);

    string szStr = std::string(sv.substr(0, sepIdx));
    int sz = std::stoi(szStr); // decode *<n>
    sv.remove_prefix(sepIdx + 2);  // removes <n>\r\n

    // decode $<m>
    sepIdx = sv.find(SEP);
    int len = std::stoi(string(sv.substr(1, sepIdx)));
    sv.remove_prefix(sepIdx + 2);  // removes $<m>\r\n

    // decode <cmd> of length <m>
    command.name = sv.substr(0, len);
    //sv.remove_prefix(len + 2);  // removes <cmd>\r\n
    std::transform(  // bruh i hate cpp
        command.name.begin(),
        command.name.end(),
        command.name.begin(),
        [](unsigned char c) { return std::toupper(c); });
    sv.remove_prefix(len + 2);  // removes <cmd>\r\n
    if (sv.empty())
        return command;

    command.args.reserve(sz - 1);
    string arg;
    for (int _ = 1; _ <= sz - 1; _++) {
        // decode $<n>
        sepIdx = sv.find(SEP);
        len = std::stoi(string(sv.substr(1, sepIdx)));
        sv.remove_prefix(sepIdx + 2);  // removes $<n>\r\n

        // decode <arg> of length <n>
        arg = sv.substr(0, len);
        command.args.emplace_back(arg);
        sv.remove_prefix(len + 2);  // removes <arg>\r\n
    }
    return command;
}

RespValue Server::processCommand(const Command &command) {
    if (command.name == "ECHO")
        return processEcho(command);
    if (command.name == "PING")
        return RespValue{RespValue::Type::SimpleString, "PONG"};
    return RespValue{RespValue::Type::Null};
}

std::string Server::dumpResp(const RespValue &value) {
    if (value.type == RespValue::Type::BulkString)
        return std::format("${}\r\n{}\r\n", value.value.size(), value.value);
    if (value.type == RespValue::Type::SimpleString)
        return std::format("+{}\r\n", value.value);
    return "$-1\r\n";
}

RespValue Server::processEcho(Command cmd) {
    auto ret = RespValue{RespValue::Type::BulkString};
    ret.value = cmd.args[0];
    return ret;
}
