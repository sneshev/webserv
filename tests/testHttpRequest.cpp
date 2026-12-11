#include "testHttp.hpp"
#include "http/HttpRequest.hpp"
#include "utils/StringUtils.hpp"
#include <cassert>
#include <iostream>


void testHttpRequest1(HttpRequest& request)
{
	request.setMethod("GET");
	request.setRequestTarget("/index.html");
	request.setHttpVersion("HTTP/1.1");
	request.addHeader(PairString("Host", "www.example.com"));
	request.addHeader(PairString("User-Agent", "Mozilla/5.0"));
	request.addHeader(PairString("Accept", "text/html"));
	request.setBody("This is the body of the request.");

	std::cout << "Testing HttpRequest getters..." << std::endl;
	assert(request.getMethod() == "GET");
	assert(request.getRequestTarget() == "/index.html");
	assert(request.getHttpVersion() == "HTTP/1.1");
	assert(request.getAllHeaders().size() == 3);
	assert(request.getBody() == "This is the body of the request.");

	std::cout << "Testing HttpRequest header manipulation..." << std::endl;
	VectorPairString headers = request.searchHeaders("Host");
	assert(headers.size() == 1);
	assert(headers[0].second == "www.example.com");

	headers = request.searchHeaders("User-Agent");
	assert(headers.size() == 1);
	assert(headers[0].second == "Mozilla/5.0");

	headers = request.searchHeaders("Accept");
	assert(headers.size() == 1);
	assert(headers[0].second == "text/html");

	std::cout << "All HttpRequest tests passed successfully." << std::endl;
}

