#include "protocol.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace protocol {
namespace {
std::size_t readLength(std::string_view &sv, char prefix) {
    const auto end = sv.find("\r\n");
    if (sv.empty() || sv.front() != prefix || end == std::string_view::npos)
        throw std::invalid_argument(errors::invalidLength);
    int length = 0;
    try {
        length = std::stoi(std::string(sv.substr(1, end - 1)));
    } catch (const std::exception &) {
        throw std::invalid_argument(errors::invalidLength);
    }
    if (length < 0)
        throw std::invalid_argument(errors::invalidLength);
    sv.remove_prefix(end + 2);
    return static_cast<std::size_t>(length);
}

RespValue processSet(const Command &command, Dict &dict) {
    auto res = dict.set(command.args[0], command.args[1]);
    //if (res.empty())
    //    return RespValue{RespValue::Type::Null};
    return RespValue{RespValue::Type::SimpleString, "OK"};
}

RespValue processGet(const Command &command, Dict &dict) {
    auto res = dict.get(command.args[0]);
    if (res.empty())
        return RespValue{RespValue::Type::NullBulkString};
    return RespValue{RespValue::Type::BulkString, res};
}

RespValue processEcho(const Command &command) {
    if (command.args.size() != 1)
        return RespValue{RespValue::Type::Error, errors::echoArgumentCount};
    auto result = RespValue{RespValue::Type::BulkString};
    result.value = command.args[0];
    return result;
}
} // namespace

Command parseCommand(const char *buffer, std::size_t bytes_received) {
    Command command;
    std::string name;
    std::string_view sv(buffer, bytes_received);

    // parse command name
    const auto count = readLength(sv, '*');
    if (count == 0 || count > sv.size() / 6) // At least "$0\r\n\r\n", 6 chars
        throw std::invalid_argument(errors::invalidArray);

    for (std::size_t i = 0; i < count; ++i) { // todo: study
        const auto length = readLength(sv, '$');
        if (length > sv.size() || sv.size() - length < 2 ||
            sv.substr(length, 2) != "\r\n")
            throw std::invalid_argument(errors::invalidBulkString);
        if (i == 0)
            name = sv.substr(0, length);
        else
            command.args.emplace_back(sv.substr(0, length));
        sv.remove_prefix(length + 2);
    }
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return std::toupper(c);
    });

    if (name == "PING") // todo make it faster
        command.type = CommandType::Ping;
    else if (name == "ECHO")
        command.type = CommandType::Echo;
    else if (name == "SET")
        command.type = CommandType::Set;
    else if (name == "GET")
        command.type = CommandType::Get;
    return command;
}

RespValue processCommand(const Command &command, Dict &dict) {
    switch (command.type) {
    case CommandType::Echo:
        return processEcho(command);
    case CommandType::Ping:
        return RespValue{RespValue::Type::SimpleString, "PONG"};
    case CommandType::Set:
        return processSet(command, dict);
    case CommandType::Get:
        return processGet(command, dict);
    default:
        return RespValue{RespValue::Type::NullBulkString};
    }
}

std::string dumpResp(const RespValue &value) {
    if (value.type == RespValue::Type::NullBulkString)
        return "-1\r\n";
    if (value.type == RespValue::Type::Error)
        return std::format("-{}\r\n", value.value);
    if (value.type == RespValue::Type::BulkString)
        return std::format("${}\r\n{}\r\n", value.value.size(), value.value);
    if (value.type == RespValue::Type::SimpleString)
        return std::format("+{}\r\n", value.value);
    return std::format("$-{}\r\n", errors::unknownResponse);
}
} // namespace protocol
