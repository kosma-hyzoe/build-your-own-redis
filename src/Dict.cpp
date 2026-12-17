//
// Created by kosma on 14/12/2026.
//

#include "Dict.hpp"

#include <utility>
RedisValue Dict::set(const std::string &key, RedisValue redVal) {
    std::lock_guard lock(dictMutex_);
    auto ret = dict_.contains(key) ? dict_.at(key) : RedisValue{};
    dict_[key] = std::move(redVal);
    return ret;
}

size_t Dict::rpush(const std::string &key, const string &strVal) {
    std::lock_guard lock(dictMutex_);
    if (dict_.contains(key)) {
        if (dict_.at(key).isDeque()) {
            dict_.at(key).asDeque()->emplace_back();
        } else {
            return -1;
        }
    } else {
        dict_[key] = RedisValue{deque{strVal}};
    }
    return dict_.at(key).asDeque()->size();
}

RedisValue Dict::get(const std::string &key) {
    std::lock_guard lock(dictMutex_);
    if (dict_.contains(key))
        return dict_[key];
    return RedisValue{std::monostate{}};
}

bool Dict::contains(const std::string &key) {
    std::lock_guard lock(dictMutex_);
    return dict_.contains(key);
}