#include "testHttp.hpp"

#include "config/Builder.hpp"
#include "config/ServerConfig.hpp"
#include "http/HttpHandler.hpp"
#include "http/HttpRequestParser.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

static const ServerConfig& testServerConfig()
{
	static const std::vector<ServerConfig> servers =
		getServerConfigurations(PROJECT_DIR "/config/example.conf");
	assert(servers.size() == 1);
	return (servers.front());
}

void testGetHandler(void)
{
	const ServerConfig& config = testServerConfig();
	HttpHandler handler(config);

	const std::string rawRequest =
		"GET /index.html HTTP/1.1\r\n"
		"Host: localhost\r\n"
		"User-Agent: test-client\r\n"
		"\r\n";
	HttpRequestParser parser(config, rawRequest);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getPath() == "/index.html");
	assert(parser.getParsedRequest().searchHeaders("User-Agent").size() == 1);
	assert(parser.getParsedRequest().searchHeaders("User-Agent")[0].second == "test-client");

	std::ifstream page(std::filesystem::path(PROJECT_DIR) / "www/index.html", std::ios::binary);
	assert(page.is_open());
	const std::string expectedBody((std::istreambuf_iterator<char>(page)),
		std::istreambuf_iterator<char>());
	assert(!expectedBody.empty());
	HttpResponse response = handler.handleRequest(parser.getParsedRequest());
	const std::string serializedResponse = response.serialize();
	std::cout << "GET response:\n" << serializedResponse << std::endl;
	assert(response.getStatusCode() == STATUS_OK);
	assert(response.getHttpVersion() == "HTTP/1.1");
	assert(response.getBody() == expectedBody);
	assert(!serializedResponse.empty());
	std::cout << "HttpHandler GET test passed." << std::endl;
}

void testErrorHandler1(void)
{
	const ServerConfig& config = testServerConfig();
	HttpHandler handler(config);
	
	const std::string invalidRequest =
		"GE T /index.html HTTP/1.1\r\n"
		"Host: localhost\r\n"
		"\r\n";
	HttpRequestParser invalidParser(config, invalidRequest);
	assert(invalidParser.parseRequest() == PARSE_ERROR);
	assert(invalidParser.getErrorStatusCode() == STATUS_BAD_REQUEST);
	HttpResponse response = handler.createErrorResponse(
		invalidParser.getErrorStatusCode(), invalidParser.getUnparsedBuffer());
	assert(response.getStatusCode() == STATUS_BAD_REQUEST);
	assert(response.getHttpVersion() == "HTTP/1.1");
	assert(response.getReasonPhrase() == "BAD REQUEST");
	assert(response.getBody() == "<!-- error 400 -->\n");
	assert(!response.serialize().empty());
	const std::string serializedResponse = response.serialize();
	std::cout << "Error response:\n" << serializedResponse << std::endl;

	response = handler.createErrorResponse(STATUS_NOT_FOUND, invalidRequest);
	assert(response.getStatusCode() == STATUS_NOT_FOUND);
	assert(response.getBody() == "<!-- error 404 -->");
	assert(!response.serialize().empty());
	std::cout << "HttpHandler error handling tests passed." << std::endl;
}
