#include "server.hpp"
#include "common.hpp"

#include <csignal>
#include <future>
#include <iostream>

using std::cout;
using std::cerr;

volatile sig_atomic_t interrupted = 0;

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
    std::vector<RespValue> elements;
};

int server_fd;
void sighandler(int snum) {
    interrupted = 1;
}

int main(int argc, char **argv) {
    signal(SIGINT, sighandler);

    Server server;
    if (server.setup())
        LOGE("Server setup failed");

    server.run();
    //std::async(std::launch::async, [&]() {
        server.listenForClients();
    //});

    //while (!interrupted) {
    //}
}
