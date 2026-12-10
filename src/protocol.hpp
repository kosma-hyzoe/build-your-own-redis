#pragma once

#include <cstddef>
#include <string>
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

namespace protocol {
Command parseCommand(const char *buffer, std::size_t bytes_received);
RespValue processCommand(const Command &command);
std::string dumpResp(const RespValue &value);
}  // namespace protocol
