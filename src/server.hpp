#pragma once

#include <string>
#include <thread>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Command {
    std::string name;
    std::vector<std::string> args;
};
struct RespValue {
    enum class Type {
        SimpleString,
        BulkString,
        Array,
        Integer,
        Null,
        Error
    };

    Type type;
    std::string value;
    std::vector<RespValue> values;
};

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

    Command parseCommand(char *buffer, size_t bytes_recieved);
    RespValue processCommand(const Command& command);
    std::string dumpResp(const RespValue& value);

    RespValue processEcho(Command cmd);

};
