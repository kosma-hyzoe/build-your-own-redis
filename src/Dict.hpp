#ifndef REDIS_STARTER_CPP_DICT_H
#define REDIS_STARTER_CPP_DICT_H

#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

using std::string;
using std::deque;
using Data = std::variant<string, deque<string>, std::monostate>;
struct RedisValue {
    Data value;
    std::optional<std::chrono::steady_clock::time_point> expiresAt;
    [[nodiscard]] bool isString() const { return std::holds_alternative<string>(value); }
    [[nodiscard]] bool isDeque() const {
        return std::holds_alternative<deque<string>>(value);
    }
    [[nodiscard]] bool isEmpty() const {
        return std::holds_alternative<std::monostate>(value);
    }
    string *asString() { return get_if<string>(&value); }
    deque<string> *asDeque() { return get_if<deque<string>>(&value);
    }
};

class Dict {
    std::unordered_map<string, RedisValue> dict_;

  public:
    RedisValue set(const string& key, RedisValue redVal);
    size_t rpush(const std::string &key, const string &strVal);
    RedisValue get(const string &key);
    bool contains(const string &key);

  private:
    std::mutex dictMutex_;
};

#endif // REDIS_STARTER_CPP_DICT_H
