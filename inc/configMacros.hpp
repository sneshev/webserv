#pragma once

#include <cstdint>

constexpr const std::size_t KB = 1024;
constexpr const std::size_t MB = 1024*1024;
constexpr const std::size_t GB = 1024*1024*1024;

#define DEFAULT_CLIENT_MAX_BODY_SIZE 1024*1024