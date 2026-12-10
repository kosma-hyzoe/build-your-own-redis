#pragma once

#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using std::string;
class Server {
  public:
    ~Server();
    int setup();
    void listenForClients();
    int run();

  private:
    std::vector<string> processEcho(std::string_view ss, int sz);
    const string parseRespArray(char *s, int bytes_received);
    std::string parseSimpleString(char *s, int bytes_received);
    string parseRESP(const std::vector<string> &arr);
    int handleClient(int fd);
    int server_fd = -1;

    std::vector<std::jthread> client_threads;
    std::unordered_set<int> clients;
    const int BUFF_SIZE = 1024;
    const std::string SEP = "\r\n";
    const std::string RESPONSE = "+PONG" + SEP;
};
