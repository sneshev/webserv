/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   StringUtils.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/11/25 14:52:00 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/30 17:59:41 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef STRING_UTILS_HPP
# define STRING_UTILS_HPP

#include "http/HttpTypes.hpp"
#include <string>
#include <string_view>

// Converts a string to lowercase
std::string toLowerCaseStr(const std::string& str);
// Converts a string to uppercase
std::string toUpperCaseStr(const std::string& str);
std::string toTitleCaseStr(const std::string& str);

// Compares if two strings are equal ignoring if uppercase or lowercase
bool isEqualIgnoreCase(const std::string& str1, const std::string& str2);

// Trims chars from trimChars from the beginning and end of the string
std::string trimString(const std::string& str, const std::string& trimChars);

bool stringEndsWith(std::string_view s1, std::string_view s2);
bool stringStartsWith(std::string_view s1, std::string_view s2);
bool stringContains(std::string_view s1, std::string_view s2);

bool isOnlyValidChars(const std::string& str, const std::string& validChars);
bool isOnlyValidChars(const std::string& str, const std::string& validChars, bool alNumAllowed);
bool hasInvalidChar(const std::string& str, const std::string& invalidChars);

int countStrOccurrence(const std::string& str, const std::string& sub);

std::string	removePrefix(const std::string& str, const std::string& prefix);
std::string removeSuffix(const std::string& str, const std::string& suffix);


bool isCharInString(char c, const std::string& str);
bool hexStrToDec(const std::string& hexStr, unsigned long& dec);

std::string percentDecodeStr(const std::string& str);

#endif
