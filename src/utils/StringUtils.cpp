/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   StringUtils.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/11/25 14:53:51 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/30 18:01:28 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "utils/StringUtils.hpp"
#include <cctype>
#include <cstdint>



std::string toLowerCaseStr(const std::string& str)
{
	std::string result = str;

	for(char &c : result)
	{
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}

	return (result);
}

std::string toUpperCaseStr(const std::string& str)
{
	std::string result = str;

	for (char &c : result)
	{
		c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	}

	return (result);
}

bool isEqualIgnoreCase(const std::string& str1, const std::string& str2)
{
	return (toLowerCaseStr(str1) == toLowerCaseStr(str2));
}

std::string toTitleCaseStr(const std::string& str)
{
	std::string result = str;

	for (size_t i = 0; i < result.size(); i++)
	{
		if (i == 0 || result[i - 1] == '-' || std::isspace(static_cast<unsigned char>(result[i - 1])))
		{
			result[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[i])));
		}
		else
		{
			result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
		}
	}

	return (result);
}

std::string trimString(const std::string& str, const std::string& trimChars)
{
	size_t start = str.find_first_not_of(trimChars);
	if (start == std::string::npos)
		return ("");
	size_t end = str.find_last_not_of(trimChars);
	return (str.substr(start, end - start + 1));
}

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

bool isOnlyValidChars(const std::string& str, const std::string& validChars)
{
	return (isOnlyValidChars(str, validChars, false));
}

bool isCharInString(char c, const std::string& str)
{
	return (str.find(c) != std::string::npos);
}

bool isOnlyValidChars(const std::string& str, const std::string& validChars, bool alNumAllowed)
{
	if (str.empty())
		return (true);
	for (unsigned char c : str)
	{
		if (!isCharInString(c, validChars) && !(alNumAllowed && std::isalnum(c)))
			return (false);
	}
	return (true);
}

bool hasInvalidChar(const std::string& str, const std::string& invalidChars)
{
	for (unsigned char c : str)
	{
		if (isCharInString(c, invalidChars))
			return (true);
	}
	return (false);
}

int countStrOccurrence(const std::string& haystack, const std::string& needle)
{
	if (needle.empty() || haystack.empty())
		return (0);

	int count = 0;
	size_t i = haystack.find(needle, 0);
	while (i!= std::string::npos)
	{
			count++;
			i += needle.size();
			i = haystack.find(needle, i);
	}
	return (count);
}

std::string removePrefix(const std::string& str, const std::string& prefix)
{
	if (stringStartsWith(str, prefix))
		return (str.substr(prefix.size()));
	return (str);
}

std::string removeSuffix(const std::string& str, const std::string& suffix)
{
	if (stringEndsWith(str, suffix))
		return (str.substr(0, str.size() - suffix.size()));
	return (str);
}

//returns false in case of invalid hex or overflow
bool hexStrToDec(const std::string& hexStr, unsigned long& dec)
{
	if (hexStr.empty())
		return (false);

	dec = 0;
	std::string str = toLowerCaseStr(hexStr);
	for (const char s : str)
	{
		size_t value;
		if (s >= '0' && s <= '9')
			value = s - '0';
		else if (s >= 'a' && s <= 'f')
			value = s - 'a' + 10;
		else
			return (false); // invalid hex character
		if (dec > (SIZE_MAX - value) / 16)
			return (false);
		dec = dec * 16 + value;
	}
	return (true);
}

std::string percentDecodeStr(const std::string& str)
{
	std::string decoded;
	for (size_t i = 0; i < str.size(); i++)
	{
		if (str[i] == '%' && i + 2 < str.size())
		{
			unsigned long val;
			if (hexStrToDec(str.substr(i + 1, 2), val))
			{
				decoded += static_cast<char>(val);
				i += 2;
				continue ;
			}
		}
		decoded += str[i];
	}
	return (decoded);
}