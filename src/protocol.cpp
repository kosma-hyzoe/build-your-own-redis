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
using std::deque;
using std::format;
using std::invalid_argument;
using std::string;
using std::vector;
using std::chrono::milliseconds;
using std::chrono::seconds;
using std::chrono::steady_clock;

namespace {
// helpers
bool isNumber(const string& s) { // i hate cpp
    return !s.empty() && std::ranges::find_if(s, [](const unsigned char c) {
                             return !std::isdigit(c);
                         }) == s.end();
}

int32_t stringToInt(const string& val, const std::exception& e) {
    try {
        return std::stoi(val);
    } catch (const std::exception&) {
        throw e;
    }
}
std::size_t readLength(std::string_view& sv, char prefix) {
    const auto end = sv.find("\r\n");
    if (sv.empty() || sv.front() != prefix || end == std::string_view::npos)
        throw invalid_argument(errors::invalidLength);
    const int length =
        stringToInt(string(sv.substr(1, end - 1)), invalid_argument(errors::invalidLength));
    if (length < 0)
        throw invalid_argument(errors::invalidLength);
    sv.remove_prefix(end + 2);
    return static_cast<std::size_t>(length);
}

// command processing
RespValue processEcho(const Command& command) {
    if (command.args.size() != 1)
        return RespValue{RespValue::Type::Error, errors::echoArgumentCount};
    auto result = RespValue{RespValue::Type::BulkString};
    result.value = command.args[0];
    return result;
}

RespValue processSet(const Command& command, Dict& dict) {
    if (command.args.size() <= 1)
        return RespValue{RespValue::Type::Error, std::format(errors::wrongArgCountFmt, "set")};

    RedisValue val{command.args[1]};
    if (command.args.size() > 2) {
        milliseconds unit;
        for (int i = 2; i < command.args.size(); ++i) {
            if (auto& arg = command.args[i]; arg == "PX")
                unit = milliseconds(1);
            else if (arg == "EX")
                unit = milliseconds(1000);
            else
                throw invalid_argument(errors::syntaxError);

            if (i + 1 >= command.args.size() || !isNumber(command.args[i + 1]))
                throw invalid_argument(errors::invalidDuration);

            auto amount = stringToInt(command.args[++i], invalid_argument(errors::invalidDuration));

            val.expiresAt = steady_clock::now() + (unit * amount);
        }
    }

    auto res = dict.set(command.args[0], val);
    return RespValue{RespValue::Type::SimpleString, "OK"};
}

RespValue processGet(const Command& command, Dict& dict) {
    auto res = dict.get(command.args[0]);
    if (res.asString()->empty() ||
        (res.expiresAt.has_value() && *res.expiresAt < steady_clock::now()))
        return RespValue{RespValue::Type::NullBulkString};
    return RespValue{RespValue::Type::BulkString, *res.asString()};
}

RespValue processRpush(const Command& command, Dict& dict) {
    if (command.args.size() < 2)
        return RespValue{RespValue::Type::Error, std::format(errors::wrongArgCountFmt, "rpush")};

    auto& key = command.args[0];
    const auto ret = dict.rpush(key, span{command.args}.subspan(1));
    if (!ret)
        return RespValue{RespValue::Type::Error, errors::wrongType};

    return RespValue{RespValue::Type::Integer, std::to_string(*ret)};
}

RespValue processLrange(const Command& command, Dict& dict) {
    if (command.args.size() != 3)
        return RespValue{RespValue::Type::Error, std::format(errors::wrongArgCountFmt, "lrange")};
    if (!isNumber(command.args[1]) || !isNumber(command.args[2]))
        return RespValue{RespValue::Type::Error, errors::bitOffsetInvalid};

    auto& key = command.args[0];
    const auto beg = std::stoi(command.args[1]);
    const auto end = std::stoi(command.args[2]);
    const auto res = dict.lrange(key, beg, end);
    if (!res)
        return RespValue{RespValue::Type::Error, errors::wrongType};
    if (res->empty())
        return RespValue{.type = RespValue::Type::Array};

    RespValue ret = RespValue{RespValue::Type::Array};
    for (auto& val : *res)
        ret.values.emplace_back(RespValue{RespValue::Type::BulkString, val});

    return ret;
}
} // namespace

Command parseCommand(const char* buffer, std::size_t bytes_received) {
    Command command;
    string name;
    std::string_view sv(buffer, bytes_received);

    // parse command name
    const auto count = readLength(sv, '*');
    if (count == 0 || count > sv.size() / 6) // At least "$0\r\n\r\n", 6 chars
        throw invalid_argument(errors::invalidArray);

    for (std::size_t i = 0; i < count; ++i) {
        const auto length = readLength(sv, '$');
        if (length > sv.size() || sv.size() - length < 2 || sv.substr(length, 2) != "\r\n")
            throw invalid_argument(errors::invalidBulkString);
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
    else if (name == "RPUSH")
        command.type = CommandType::Rpush;
    else if (name == "LRANGE")
        command.type = CommandType::Lrange;
    else if (name == "PING")
        command.type = CommandType::Ping;
    else if (name == "ECHO")
        command.type = CommandType::Echo;
    return command;
}

RespValue processCommand(const Command& command, Dict& dict) {
    switch (command.type) {
    case CommandType::Lrange:
        return processLrange(command, dict);
    case CommandType::Rpush:
        return processRpush(command, dict);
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

string dumpResp(const RespValue& value) {
    switch (value.type) {
    case RespValue::Type::NullBulkString:
        return "$-1\r\n";
    case RespValue::Type::Error:
        return std::format("-{}\r\n", value.value);
    case RespValue::Type::Integer:
        return std::format(":{}\r\n", value.value);
    case RespValue::Type::SimpleString:
        return std::format("+{}\r\n", value.value);
    case RespValue::Type::BulkString:
        return std::format("${}\r\n{}\r\n", value.value.size(), value.value);
    case RespValue::Type::Array: {
        string head = format("*{}\r\n", value.values.size());
        for (auto& val : value.values)
            head += format("${}\r\n\{}\r\n", val.value.size(), val.value);
        return head;
    }
    default:
        return std::format("-{}\r\n", errors::unknownResponse);
    }
}
} // namespace protocol