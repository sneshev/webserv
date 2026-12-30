/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   testHttp.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 14:00:09 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/22 17:21:30 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef TEST_HTTP_HPP
# define TEST_HTTP_HPP

# include <cassert>
# include <stdexcept>
# include <string>

extern bool g_testVerbose;

inline void testAssert(bool condition, const char *expression,
	const char *file, int line)
{
	if (!condition)
		throw (std::runtime_error(std::string(file) + ":"
			+ std::to_string(line) + ": assertion failed: " + expression));
}

# undef assert
# define assert(...) testAssert(static_cast<bool>((__VA_ARGS__)), \
	#__VA_ARGS__, __FILE__, __LINE__)

void testHttpRequest(void);
int testHttpRequestParser(void);
void testHttpResponse(void);

void testGetHandler(void);
void testErrorHandler1();
void testPostHandler(void);
void testPostHandlerAdditional(void);
void testDeleteHandler(void);
#endif