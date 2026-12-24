/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   testHttpResponse.cpp                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 14:45:59 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/24 15:36:02 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "testHttp.hpp"
#include "http/HttpResponse.hpp"
#include <iostream>
#include <cassert>

void testHttpResponse(void)
{
	if (g_testVerbose)
		std::cout << "\n[SUITE] HttpResponse" << std::endl
			<< "  [ RUN  ] invalid response is not serializable" << std::endl;
	HttpResponse response;
	assert(!response.isValid());
	assert(!response.isBuilt());
	assert(response.serialize().empty());
	assert(!response.isBuilt());
	if (g_testVerbose)
		std::cout << "  [ PASS ] invalid response is not serializable" << std::endl
			<< "  [ RUN  ] valid response serializes exact status, headers, and body"
			<< std::endl;

	response.setHttpVersion("http/1.1");
	response.setStatusCode(STATUS_CREATED);
	response.setReasonPhrase("created");
	response.addHeader(PairString("Content-Type", "text/plain"));
	response.setBody("Hi");
	assert(response.isValid());
	assert(!response.isBuilt());
	const std::string expected = "HTTP/1.1 201 CREATED\r\n"
		"Content-Type: text/plain\r\nContent-Length: 2\r\n\r\nHi";
	assert(response.serialize() == expected);
	assert(response.isBuilt());
	assert(response.serialize() == expected);
	if (g_testVerbose)
		std::cout << "  [ PASS ] valid response serializes exact status, headers, and body"
			<< std::endl
			<< "  [ RUN  ] header mutations invalidate and update serialization"
			<< std::endl;

	response.addHeader(PairString("X-Trace", "first"));
	response.addHeader(PairString("x-trace", "second"));
	assert(!response.isBuilt());
	assert(response.searchHeaders("X-TRACE").size() == 2);
	response.setHeader(PairString("X-Trace", "replacement"));
	VectorPairString headers = response.searchHeaders("x-trace");
	assert(headers.size() == 1);
	assert(headers[0].second == "replacement");
	response.setHeader(PairString("CONTENT-TYPE", "application/json"));
	headers = response.searchHeaders("content-type");
	assert(headers.size() == 1);
	assert(headers[0].second == "application/json");
	response.removeHeader("x-trace");
	assert(response.searchHeaders("X-Trace").empty());
	assert(!response.isBuilt());
	const std::string updatedExpected = "HTTP/1.1 201 CREATED\r\n"
		"CONTENT-TYPE: application/json\r\nContent-Length: 2\r\n\r\nHi";
	assert(response.serialize() == updatedExpected);
	if (g_testVerbose)
		std::cout << "  [ PASS ] header mutations invalidate and update serialization"
			<< std::endl
			<< "  [ RUN  ] clearing headers and response resets state" << std::endl;

	response.clearHeaders();
	assert(response.searchHeaders("Content-Type").empty());
	assert(!response.isBuilt());
	assert(response.serialize() == "HTTP/1.1 201 CREATED\r\nContent-Length: 2\r\n\r\nHi");

	response.clearResponse();
	assert(!response.isValid());
	assert(!response.isBuilt());
	assert(response.serialize().empty());
	assert(response.getHttpVersion().empty());
	assert(response.getStatusCode() == STATUS_DEFAULT);
	assert(response.getReasonPhrase().empty());
	assert(response.getAllHeaders().empty());
	assert(response.getBody().empty());
	if (g_testVerbose)
		std::cout << "  [ PASS ] clearing headers and response resets state" << std::endl
			<< "  [ RUN  ] required response fields determine validity" << std::endl;

	HttpResponse invalid;
	invalid.setStatusCode(STATUS_OK);
	invalid.setReasonPhrase("OK");
	assert(!invalid.isValid());
	assert(invalid.serialize().empty());
	invalid.setHttpVersion("HTTP/1.1");
	assert(invalid.isValid());
	invalid.setStatusCode(STATUS_DEFAULT);
	assert(!invalid.isValid());
	assert(invalid.serialize().empty());
	if (g_testVerbose)
		std::cout << "  [ PASS ] required response fields determine validity" << std::endl;

	if (!g_testVerbose)
		std::cout << "HttpResponse validity, mutation, and serialization tests passed."
			<< std::endl;
}