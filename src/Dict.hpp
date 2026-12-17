#ifndef REDIS_STARTER_CPP_DICT_H
#define REDIS_STARTER_CPP_DICT_H

#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

using Data = std::variant<std::string, std::deque<std::string>>;
struct Value {
    Data value;
    std::optional<std::chrono::steady_clock::time_point> expiresAt;

    std::string *asString() { return std::get_if<std::string>(&value); }
};

class Dict {
    std::unordered_map<std::string, Value> dict_;

  public:
    Value set(std::string key, Value value);
    Value get(std::string key);

  private:
    std::mutex dictMutex_;
};

#endif // REDIS_STARTER_CPP_DICT_H
