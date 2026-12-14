#include "server.hpp"

#include "common.hpp"
#include "protocol.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <future>
#include <iostream>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace {
constexpr int kBufferSize = 1024;
} // namespace

extern volatile std::sig_atomic_t interrupted;

using std::string;
using std::vector;

Server::~Server() {
    if (server_fd != -1) {
        close(server_fd);
    }

    {
        std::lock_guard lock(clients_mutex);
        for (auto client_fd : clients) {
            // disables socket I/O, unblocks recv() (no more rec/transmissions)
            shutdown(client_fd, SHUT_RDWR);
        }
    }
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
        server_fd = -1;
        return 1;
    }

    //timeval timeout{};
    //timeout.tv_sec = 2;
    //if (setsockopt(server_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
    //    std::cerr << "setsockopt failed\n";
    //    close(server_fd);
    //    server_fd = -1;
    //    return 1;
    //}

    // bind
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(6379);
    if (bind(server_fd,
             reinterpret_cast<sockaddr *>(&server_addr),
             sizeof(server_addr)) != 0) {
        std::cerr << "Failed to bind to port 6379\n";
        close(server_fd);
        server_fd = -1;
        return 1;
    }

    if (listen(server_fd, 5) != 0) { // accept max 5 client connections
        std::cerr << "listen failed\n";
        close(server_fd);
        server_fd = -1;
        return 1;
    }
    return 0;
}

void Server::listenForClients() {
    sockaddr_in client_addr{};
    socklen_t client_addr_len = sizeof(client_addr);
    while (!interrupted) {
        client_addr_len = sizeof(client_addr);
        int client_fd = accept(server_fd,
                               reinterpret_cast<sockaddr *>(&client_addr),
                               &client_addr_len);
        if (client_fd < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK ||
                errno == ECONNABORTED)
                continue;
            LOGE("accept failed: {}", std::strerror(errno));
            break;
        }
        try {
            std::lock_guard lock(clients_mutex);
            clients.emplace(client_fd);
            client_threads.emplace_back([this, client_fd] { handleClient(client_fd); });
        } catch (const std::exception &error) {
            {
                std::lock_guard lock(clients_mutex);
                clients.erase(client_fd);
            }
            close(client_fd);
            LOGE("Failed to start client worker: {}", error.what());
            break;
        }
        LOG("Client {} added", client_fd);
    }
}

int Server::handleClient(int fd) {
    char buffer[BUFF_SIZE];
    try {
        while (true) {
            int bytes_received = recv(fd, buffer, sizeof(buffer), 0);
            if (bytes_received <= 0)
                break;

            const Command cmd = protocol::parseCommand(buffer, bytes_received);
            RespValue respValue = protocol::processCommand(cmd, dict_);
            std::string dump = protocol::dumpResp(respValue);
            if (dump.empty())
                throw std::logic_error("dumpResp returned empty string!");

            auto ret = send(fd, dump.data(), dump.size(), MSG_NOSIGNAL);
            if (ret == -1) {
                if (errno == EINTR)
                    continue;
                break; // todo: handle other failures
            }
            if (ret == 0) {
                break;
            }
        }
    } catch (const std::exception &error) {
        std::fprintf(stderr, "Client error: %s\n", error.what());
    }
    {
        std::lock_guard lock(clients_mutex);
        clients.erase(fd);
    }
    close(fd);
    return 0;
}
