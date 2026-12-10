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
    close(server_fd);
    for (auto client_fd : clients) {
        close(client_fd);
    }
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
        clients.emplace(client_fd);
        client_threads.emplace_back([this, client_fd] { handleClient(client_fd); });
        LOG("Client {} added", client_fd);
    }
}

int Server::run() {
    return 0;
}
std::vector<string> Server::processEcho(std::string_view ss, int sz) {
    vector<string> ret;
    string el;
    string lenStr;
    size_t sepIdx;
    int len = 0;

    sepIdx = ss.find("ECHO" + SEP);
    ss.remove_prefix(sepIdx + 6); // removes $4/r/nECHO/r/n
    for (int _ = 1; _ <= sz - 1; _++) {
        // decode $<n>
        sepIdx = ss.find(SEP);
        len = std::stoi(string(ss.substr(1, sepIdx)));
        ss.remove_prefix(sepIdx + 2);  // removes $<n>\r\n

        // decode <word> of length <n>
        el = ss.substr(0, len);
        ret.emplace_back(el);
        ss.remove_prefix(len + 2);  // removes <word>\r\n
    }
    return ret;
}

const string Server::parseRespArray(char *s, int bytes_received) {
    std::string_view str(s, bytes_received);
    str.remove_prefix(1);  // removes *
    int sepIdx = str.find(SEP);

    string szStr = std::string(str.substr(0, sepIdx));
    int sz = std::stoi(szStr);
    str.remove_prefix(sepIdx + 2);  // removes <n>\r\n

    std::string_view ss(s);
    string cmd;
    // decode $<n>
    sepIdx = ss.find(SEP);
    int len = std::stoi(string(ss.substr(1, sepIdx)));
    ss.remove_prefix(sepIdx + 2);  // removes $<n>\r\n

    // decode <cmd> of length <n>
    cmd = ss.substr(0, len);
    ss.remove_prefix(len + 2);  // removes <cmd>\r\n

    std::transform(  // bruh i hate cpp
        cmd.begin(),
        cmd.end(),
        cmd.begin(),
        [](unsigned char c) { return std::toupper(c); });
    if (cmd.contains("PING"))
        return "$4\r\nPONG\r\n";

    vector<string> elements;
    if (ss.contains("ECHO"))
        elements = processEcho(ss, sz);
    if (elements.empty())
        return "$-1\r\n";

    string ret;
    if (elements.size() > 1)
        ret = std::format("*${}\r\n", elements.size());  // todo: .reserve()

    for (auto &str : elements) {
        ret.append(std::format("${}\r\n{}\r\n", str.size(), str));
    }
    return ret;
}

std::string Server::parseSimpleString(char *s, int bytes_received) {
    string str(s, bytes_received);
    if (str.contains("PING"))
        return RESPONSE;
    return {};
}

string Server::parseRESP(const std::vector<string> &arr) {
    if (arr.empty())
        return "$-1\r\n";
    if (arr.size() == 1)
        return format("+${}\r\n\{}\r\n", arr[0].size(), arr[0]);

    string ret = std::format("*${}\r\n", arr.size());  // todo: .reserve()
    for (auto &str : arr) {
        ret.append(std::format("${}\r\n{}\r\n", str.size(), str));
    }
    return ret;
}
int Server::handleClient(int fd) {
    char buffer[BUFF_SIZE];
    while (true) {
        int bytes_received = recv(fd, buffer, sizeof(buffer), 0);
        if (bytes_received <= 0)
            break;

        auto res = parseRespArray(buffer, bytes_received);
        LOG("{}", res);
        if (!res.empty())
            send(fd, res.c_str(), res.size(), 0);
    }
    close(fd);
    return 0;
}
