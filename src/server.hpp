#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <thread>

class Server {
public:
    ~Server();
    int setup();
  void listenForClients();
  int run();
private:
    int handleClient(int fd);
    int server_fd = -1;

    std::vector<std::jthread> client_threads;
    std::unordered_set<int> clients;
    const int BUFF_SIZE = 1024;
    const char *RESPONSE = "+PONG\r\n";
};
