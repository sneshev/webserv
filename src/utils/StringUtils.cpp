/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   StringUtils.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/11/25 14:53:51 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/11 14:08:49 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "utils/StringUtils.hpp"
#include <cctype>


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