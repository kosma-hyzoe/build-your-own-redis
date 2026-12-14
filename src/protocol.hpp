#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "Dict.hpp"
#include "common.hpp"

enum class CommandType {
    Unknown,
    Ping,
    Echo,
    Set,
    Get
};

struct Command {
    CommandType type = CommandType::Unknown;
    std::vector<std::string> args;
};

struct RespValue {
    enum class Type {
        SimpleString,
        BulkString,
        Array,
        Integer,
        NullBulkString,
        Error
    };

    Type type;
    std::string value;
    std::vector<RespValue> values;
};

namespace protocol {
namespace errors {
inline constexpr char invalidLength[] = "Invalid RESP length";
inline constexpr char invalidArray[] = "Invalid or incomplete RESP array";
inline constexpr char invalidBulkString[] = "Invalid or incomplete RESP bulk string";
inline constexpr char invalidDuration[] = "ERR value is not an integer or out of range";
inline constexpr char syntaxError[] = "ERR syntax error";
inline constexpr char echoArgumentCount[] =
    "ERR wrong number of arguments for 'echo' command";
inline constexpr char unknownResponse[] = "ERR unknown error";
} // namespace errors

Command parseCommand(const char *buffer, std::size_t bytes_received);
RespValue processCommand(const Command &command, Dict &dict);
std::string dumpResp(const RespValue &value);
} // namespace protocol
