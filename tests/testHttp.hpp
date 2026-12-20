/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   testHttp.hpp                                       :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/12/01 14:00:09 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/18 17:01:03 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef TEST_HTTP_HPP
# define TEST_HTTP_HPP

extern bool g_testVerbose;

void testHttpRequest(void);
int testHttpRequestParser(void);
void testHttpResponse(void);

void testGetHandler(void);
void testErrorHandler1();
#endif