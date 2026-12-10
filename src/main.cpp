#include "server.hpp"
#include "common.hpp"

#include <csignal>

volatile std::sig_atomic_t interrupted = 0;

void sighandler(int) {
    interrupted = 1;
}

int main() {
    struct sigaction action {}; // todo: study
    action.sa_handler = sighandler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    if (sigaction(SIGINT, &action, nullptr) == -1) {
        LOGE("Failed to install SIGINT handler");
        return 1;
    }

    Server server;
    if (server.setup()) {
        LOGE("Server setup failed");
        return 1;
    }
    server.listenForClients();
}
