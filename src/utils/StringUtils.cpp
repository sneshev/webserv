#include "StringUtils.hpp"

namespace StringUtils {
	bool stringEndsWith(std::string_view s1, std::string_view s2) {
		return (s1.size() >= s2.size() && s1.substr(s1.size() - s2.size()) == s2);
	}

	bool stringStartsWith(std::string_view s1, std::string_view s2) {
		return (s1.size() >= s2.size() && s1.substr(0, s2.size()) == s2);
	}

	bool stringContains(std::string_view s1, std::string_view s2) {
		if (s2.empty())
			return (true);
		for (std::size_t i = 0; i < s1.size(); ++i) {
			if (s1[i] == s2[0] && s1.size() - i >= s2.size()) {
				bool match = true;
				for (std::size_t j = 0; j < s2.size(); ++j) {
					if (s1[i+j] != s2[j]) {
						match = false;
						break ;
					}
				}
				if (match)
					return (true);
			}
		}
		return (false);
	}
}
