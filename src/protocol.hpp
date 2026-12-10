#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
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
inline Command parseCommand(const char *buffer, std::size_t bytes_received) {
    Command command;
    std::string_view sv(buffer, bytes_received);
    sv.remove_prefix(1);
    constexpr std::string_view sep = "\r\n";
    std::size_t sep_index = sv.find(sep);

    const int size = std::stoi(std::string(sv.substr(0, sep_index)));
    sv.remove_prefix(sep_index + 2);

    sep_index = sv.find(sep);
    int length = std::stoi(std::string(sv.substr(1, sep_index)));
    sv.remove_prefix(sep_index + 2);

    command.name = sv.substr(0, length);
    std::transform(command.name.begin(), command.name.end(), command.name.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    sv.remove_prefix(length + 2);

    if (sv.empty())
        return command;

    command.args.reserve(size - 1);
    for (int i = 1; i < size; ++i) {
        sep_index = sv.find(sep);
        length = std::stoi(std::string(sv.substr(1, sep_index)));
        sv.remove_prefix(sep_index + 2);
        command.args.emplace_back(sv.substr(0, length));
        sv.remove_prefix(length + 2);
    }
    return command;
}

inline RespValue processCommand(const Command &command) {
    if (command.name == "ECHO") {
        auto result = RespValue{RespValue::Type::BulkString};
        result.value = command.args[0];
        return result;
    }
    if (command.name == "PING")
        return RespValue{RespValue::Type::SimpleString, "PONG"};
    return RespValue{RespValue::Type::Null};
}

inline std::string dumpResp(const RespValue &value) {
    if (value.type == RespValue::Type::BulkString)
        return std::format("${}\r\n{}\r\n", value.value.size(), value.value);
    if (value.type == RespValue::Type::SimpleString)
        return std::format("+{}\r\n", value.value);
    return "$-1\r\n";
}
}  // namespace protocol
