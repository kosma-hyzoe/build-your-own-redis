#pragma once

#include <cstdio>
#include <print>
#include <utility>

const std::string SEP = "\r\n";

// logging
template <typename... Args>
inline void LOG(std::format_string<Args...> fmt, Args&&... args)
{
    std::println(stdout, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
inline void LOGE(std::format_string<Args...> fmt, Args&&... args)
{
    std::println(stderr, fmt, std::forward<Args>(args)...);
}
