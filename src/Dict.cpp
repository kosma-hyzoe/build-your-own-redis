//
// Created by kosma on 14/12/2026.
//

#include "Dict.hpp"

#include "protocol.hpp"

#include <utility>
RedisValue Dict::set(const std::string& key, RedisValue redVal) {
    std::lock_guard lock(dictMutex_);
    auto ret = dict_.contains(key) ? dict_.at(key) : RedisValue{};
    dict_[key] = std::move(redVal);
    return ret;
}

optional<size_t> Dict::rpush(const string& key, span<const string> values) {
    std::lock_guard lock(dictMutex_);
    auto it = dict_.find(key);

    if (it == dict_.end()) // emplace().first returns it of emplaced el
        it = dict_.emplace(key, RedisValue{deque<string>()}).first;
    else if (!it->second.isDeque())
        return std::nullopt;

    auto* dq = it->second.asDeque();
    dq->insert(dq->end(), values.begin(), values.end());
    return dq->size();
}

RedisValue Dict::get(const std::string& key) {
    std::lock_guard lock(dictMutex_);
    if (dict_.contains(key))
        return dict_[key];
    return RedisValue{std::monostate{}};
}

bool Dict::contains(const std::string& key) {
    std::lock_guard lock(dictMutex_);
    return dict_.contains(key);
}
optional<vector<string>> Dict::lrange(const string& key, int beg, int end) {
    std::lock_guard lock(dictMutex_);
    const auto it = dict_.find(key);
    if (it == dict_.end())
        return vector<string>{};
    if (!it->second.isDeque())
        return std::nullopt;

    auto* dq = it->second.asDeque();
    if (beg >= dq->size())
        return vector<string>{};
    if (end >= dq->size())
        end = static_cast<int>(dq->size() - 1);
    return vector<string>{dq->begin() + beg, dq->begin() + end + 1};
}