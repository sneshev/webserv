/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   StringUtils.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/11/25 14:52:00 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/11 14:09:26 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef STRING_UTILS_HPP
# define STRING_UTILS_HPP

#include "http/HttpTypes.hpp"
#include <string>

// Converts a string to lowercase
std::string toLowerCaseStr(const std::string& str);
// Converts a string to uppercase
std::string toUpperCaseStr(const std::string& str);
std::string toTitleCaseStr(const std::string& str);

// Compares if two strings are equal ignoring if uppercase or lowercase
bool isEqualIgnoreCase(const std::string& str1, const std::string& str2);

// Trims chars from trimChars from the beginning and end of the string
std::string trimString(const std::string& str, const std::string& trimChars);

#endif
