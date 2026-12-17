#include "protocol.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <complex>
#include <cstddef>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace protocol {
using std::invalid_argument;
using std::chrono::milliseconds;
using std::chrono::seconds;
namespace {
#define USING_SECONDS 0
#define USING_MILLISECONDS 1
bool isNumber(const std::string &s) {
    return !s.empty() && std::ranges::find_if(s, [](const unsigned char c) {
                             return !std::isdigit(c);
                         }) == s.end();
}

int32_t stringToInt(const std::string &val, const std::exception &e) {
    try {
        return std::stoi(val);
    } catch (const std::exception &) {
        throw e;
    }
}
std::size_t readLength(std::string_view &sv, char prefix) {
    const auto end = sv.find("\r\n");
    if (sv.empty() || sv.front() != prefix || end == std::string_view::npos)
        throw std::invalid_argument(errors::invalidLength);
    const int length = stringToInt(std::string(sv.substr(1, end - 1)),
                                   std::invalid_argument(errors::invalidLength));
    if (length < 0)
        throw std::invalid_argument(errors::invalidLength);
    sv.remove_prefix(end + 2);
    return static_cast<std::size_t>(length);
}

RespValue processSet(const Command &command, Dict &dict) {
    Value val{command.args[1]};
    if (command.args.size() > 2) {
        milliseconds unit;
        for (int i = 2; i < command.args.size(); ++i) {
            auto &arg = command.args[i];
            if (arg == "PX")
                unit = milliseconds(1);
            else if (arg == "EX")
                unit = milliseconds(1000);
            else
                throw invalid_argument(errors::syntaxError);

            if (i + 1 >= command.args.size() || !isNumber(command.args[i + 1]))
                throw invalid_argument(errors::invalidDuration);

            auto amount =
                stringToInt(command.args[++i], invalid_argument(errors::invalidDuration));

            val.expiresAt = std::chrono::steady_clock::now() + (unit * amount);
        }
    }

    auto res = dict.set(command.args[0], val);
    // if (res.empty())
    //     return RespValue{RespValue::Type::Null};
    return RespValue{.type = RespValue::Type::SimpleString, .value = "OK"};
}

RespValue processGet(const Command &command, Dict &dict) {
    auto res = dict.get(command.args[0]);
    if (res.asString() == nullptr) {
        LOGE("{}: Unexpected nullptr", __func__);
        return RespValue{.type = RespValue::Type::Error, .value = errors::wrongType};
    }

    if (res.asString()->empty() ||
        (res.expiresAt.has_value() && res.expiresAt < std::chrono::steady_clock::now()))
        return RespValue{.type = RespValue::Type::NullBulkString};
    return RespValue{.type = RespValue::Type::BulkString, .value = *res.asString()};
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

    for (std::size_t i = 0; i < count; ++i) {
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

    if (name == "GET")
        command.type = CommandType::Get;
    else if (name == "SET")
        command.type = CommandType::Set;
    else if (name == "PING")
        command.type = CommandType::Ping;
    else if (name == "ECHO")
        command.type = CommandType::Echo;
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
    switch (value.type) {
    case RespValue::Type::NullBulkString:
        return "$-1\r\n";
    case RespValue::Type::Error:
        return std::format("-{}\r\n", value.value);
    case RespValue::Type::BulkString:
        return std::format("${}\r\n{}\r\n", value.value.size(), value.value);
    case RespValue::Type::SimpleString:
        return std::format("+{}\r\n", value.value);
    default:
        return std::format("$-{}\r\n", errors::unknownResponse);
    }
}
} // namespace protocol
