#pragma once

#include <string>
#include <string_view>

namespace StringUtils {
	bool stringEndsWith(std::string_view s1, std::string_view s2);
	bool stringStartsWith(std::string_view s1, std::string_view s2);
	bool stringContains(std::string_view s1, std::string_view s2);
}