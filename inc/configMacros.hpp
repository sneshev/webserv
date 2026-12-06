#pragma once

#include <cstdint>
#include <array>
#include <string_view>

#define DEFAULT_CLIENT_MAX_BODY_SIZE 1024*1024
#define DEFAULT_ROOT "www"

inline constexpr std::array<std::string_view, 3> ALLOWED_METHODS = {"GET", "POST", "DELETE"};











