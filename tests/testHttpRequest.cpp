#include "testHttp.hpp"
#include "http/HttpRequest.hpp"
#include <cassert>
#include <iostream>
#include <assert.h>


void testHttpRequest(void)
{
	if (g_testVerbose)
		std::cout << "\n[SUITE] HttpRequest model" << std::endl;
	if (g_testVerbose)
		std::cout << "  [ RUN  ] getters, binary body, and case-insensitive headers"
			<< std::endl;
	HttpRequest request;
	request.setMethod("GET");
	request.setRequestTarget("/index.html");
	request.setHttpVersion("HTTP/1.1");
	request.addHeader(PairString("Host", "www.example.com"));
	request.addHeader(PairString("host", "mirror.example.com"));
	request.addHeader(PairString("User-Agent", "Mozilla/5.0"));
	request.setBody(std::string("A\0B", 3));

	assert(request.getMethod() == "GET");
	assert(request.getRequestTarget() == "/index.html");
	assert(request.getHttpVersion() == "HTTP/1.1");
	assert(request.getAllHeaders().size() == 3);
	assert(request.getBody() == std::string("A\0B", 3));

	VectorPairString headers = request.searchHeaders("hOsT");
	assert(headers.size() == 2);
	assert(headers[0].second == "www.example.com");
	assert(headers[1].second == "mirror.example.com");
	assert(request.countHeader("HOST") == 2);

	headers = request.searchHeaders("user-agent");
	assert(headers.size() == 1);
	assert(headers[0].second == "Mozilla/5.0");
	if (g_testVerbose)
		std::cout << "  [ PASS ] getters, binary body, and case-insensitive headers"
			<< std::endl;

	if (g_testVerbose)
		std::cout << "  [ RUN  ] trailer copy and request reset" << std::endl;
	request.addTrailer(PairString("X-Checksum", "abc"));
	HttpRequest copied(request);
	assert(copied.getAllTrailers().size() == 1);
	assert(copied.searchTrailers("x-checksum")[0].second == "abc");

	request.resetRequest();
	assert(request.getMethod().empty());
	assert(request.getRequestTarget().empty());
	assert(request.getHttpVersion().empty());
	assert(request.getAllHeaders().empty());
	assert(request.getAllTrailers().empty());
	assert(request.getBody().empty());
	if (g_testVerbose)
		std::cout << "  [ PASS ] trailer copy and request reset" << std::endl;

	if (!g_testVerbose)
		std::cout << "HttpRequest model tests passed." << std::endl;
}

