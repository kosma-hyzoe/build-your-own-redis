//
// Created by kosma on 14/12/2026.
//

#include "Dict.hpp"

#include <utility>
std::string Dict::set(std::string key, std::string value) {
    std::lock_guard lock(dictMutex_);
    auto ret = dict_.contains(key) ? dict_.at(key) : "";
    dict_[key] = std::move(value);
    return ret;
}
std::string Dict::get(std::string key) {
    std::lock_guard lock(dictMutex_);
    if (dict_.find(key) != dict_.end())
        return dict_[key];
    return "";
}