#ifndef REDIS_STARTER_CPP_DICT_H
#define REDIS_STARTER_CPP_DICT_H

#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

struct Value {
    std::string value;
    std::optional<std::chrono::steady_clock::time_point> expiresAt;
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
