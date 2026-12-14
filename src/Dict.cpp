//
// Created by kosma on 14/12/2026.
//

#include "Dict.hpp"

#include <utility>
Value Dict::set(std::string key, Value value) {
    std::lock_guard lock(dictMutex_);
    auto ret = dict_.contains(key) ? dict_.at(key) : Value{};
    dict_[key] = std::move(value);
    return ret;
}
Value Dict::get(std::string key) {
    std::lock_guard lock(dictMutex_);
    if (dict_.find(key) != dict_.end())
        return dict_[key];
    return Value{};
}