#pragma once

#include "Dict.hpp"

#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "common.hpp"

using std::string;
using std::vector;
class Server {
  public:
    ~Server();
    int setup();
    void listenForClients();

  private:
    const int BUFF_SIZE = 1024;
    const std::string RESPONSE = "+PONG" + SEP;

    int server_fd = -1;
    vector<std::jthread> client_threads;
    std::unordered_set<int> clients;
    std::mutex clients_mutex;
    Dict dict_ = Dict();

    int handleClient(int fd);
};
