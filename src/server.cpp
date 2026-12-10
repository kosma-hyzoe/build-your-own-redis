#include "server.hpp"
#include "common.hpp"

#include <arpa/inet.h>
#include <csignal>
#include <cstring>
#include <future>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <thread>

namespace {
constexpr int kBufferSize = 1024;
volatile std::sig_atomic_t interrupted = 0;
} // namespace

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
        client_threads.emplace_back([this, client_fd] {
            handleClient(client_fd);
        });
        LOG("Client {} added",client_fd);
    }
}

int Server::run() {
    return 0;
}
int Server::handleClient(int fd) {
    char buffer[BUFF_SIZE];
    while (true) {
        int bytes_received = recv(fd, buffer, sizeof(buffer), 0);
        if (bytes_received <= 0)
            break;
        std::string_view request(buffer, bytes_received);
        if (request.find("PING") != std::string_view::npos) {
            send(fd, RESPONSE, strlen(RESPONSE), 0);
        }

        //int bytes_recieved = recv(fd, buffer, sizeof(buffer), 0);
        //for (int i = 0; i < (bytes_recieved - 1); i++) {
        //    if (buffer[i] == '\r' && buffer[i + 1] == '\n')
        //        send(fd, RESPONSE, strlen(RESPONSE), 0);
        //}
    }
}