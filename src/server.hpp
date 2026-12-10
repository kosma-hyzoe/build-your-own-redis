#pragma once

#include <string>
#include <thread>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using std::vector;
using std::string;
class Server {
  public:
    ~Server();
    int setup();
    void listenForClients();

  private:
    const int BUFF_SIZE = 1024;
    const std::string SEP = "\r\n";
    const std::string RESPONSE = "+PONG" + SEP;

    int server_fd = -1;
    vector<std::jthread> client_threads;
    std::unordered_set<int> clients;
    std::mutex clients_mutex;

    int handleClient(int fd);

};
