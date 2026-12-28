#pragma once

#include <cstdint>
#include <array>
#include <string_view>

inline constexpr std::array<std::string_view, 3> ALLOWED_METHODS = {"GET", "POST", "DELETE"};

#define DEFAULT_CLIENT_MAX_BODY_SIZE 1024*1024
#define DEFAULT_ROOT "www"

#define MAX_PORT_NUMBER 65535

#ifndef BRR_COLORS
	#define BRR_COLORS
	constexpr const char* BRR_Reset   = "\033[0m";
	constexpr const char* BRR_Blue    = "\033[34m";
	constexpr const char* BRR_Cyan    = "\033[36m";
	constexpr const char* BRR_Green   = "\033[32m";
	constexpr const char* BRR_Red     = "\033[31m";
	constexpr const char* BRR_Yellow  = "\033[33m";
	constexpr const char* BRR_Magenta = "\033[35m";
	constexpr const char* BRR_White	  = "\033[37m";
#endif 
