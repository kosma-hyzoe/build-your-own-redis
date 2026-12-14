#ifndef REDIS_STARTER_CPP_DICT_H
#define REDIS_STARTER_CPP_DICT_H

#include <mutex>
#include <set>
#include <string>
#include <unordered_map>

class Dict {
    std::unordered_map<std::string, std::string> dict_;
public:
    std::string set(std::string key, std::string value);
    std::string get(std::string key);
private:
    std::mutex dictMutex_;
};

#endif // REDIS_STARTER_CPP_DICT_H
