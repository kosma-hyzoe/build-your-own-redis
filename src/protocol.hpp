//
// Created by kosma on 10/12/2026.
//

#ifndef REDIS_STARTER_CPP_PROTOCOL_H
#define REDIS_STARTER_CPP_PROTOCOL_H
#include <string>

std::string handleCmd(std::string);

std::string handleEcho(std::string);
std::string handlePing(std::string);

#endif  // REDIS_STARTER_CPP_PROTOCOL_H
