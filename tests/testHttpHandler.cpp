#include "testHttp.hpp"

#include "config/Builder.hpp"
#include "config/ServerConfig.hpp"
#include "http/HttpHandler.hpp"
#include "http/HttpRequestParser.hpp"
#include <cassert>
#include <chrono>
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
	std::cout << "HttpHandler GET test passed.\n\n" << std::endl;
}

void testPostHandler(void)
{
	const ServerConfig& config = testServerConfig();
	HttpHandler handler(config);
	const std::string uploadUri = "/uploads/post_test.txt";
	const std::filesystem::path uploadedFile =
		std::filesystem::path(PROJECT_DIR) / "www" / uploadUri.substr(1);

	const std::string rawRequest =
		"POST " + uploadUri + " HTTP/1.1\r\n"
		"Host: localhost\r\n"
		"User-Agent: test-client\r\n"
		"Content-Length: 11\r\n"
		"\r\n"
		"Hello World";
	HttpRequestParser parser(config, rawRequest);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	HttpResponse response = handler.handleRequest(parser.getParsedRequest());
	const std::string serializedResponse = response.serialize();
	std::cout << "Post response:\n" << serializedResponse << std::endl;
	assert(response.getStatusCode() == STATUS_CREATED);
	assert(response.getHttpVersion() == "HTTP/1.1");
	assert(response.searchHeaders("Location").size() == 1);
	assert(response.searchHeaders("Location")[0].second == uploadUri);
	assert(serializedResponse.find("Content-Length: 0\r\n") != std::string::npos);
	assert(response.getBody().empty());
	assert(!serializedResponse.empty());
	std::ifstream uploadedPage(uploadedFile, std::ios::binary);
	assert(uploadedPage.is_open());
	const std::string uploadedBody((std::istreambuf_iterator<char>(uploadedPage)),
		std::istreambuf_iterator<char>());
	assert(uploadedBody == "Hello World");
	uploadedPage.close();
	assert(std::filesystem::remove(uploadedFile));
	std::cout << uploadedFile << "was removed.\n";
	std::cout << "HttpHandler POST test passed.\n\n" << std::endl;
}

void testDeleteHandler(void)
{
	const ServerConfig& config = testServerConfig();
	HttpHandler handler(config);
	const std::string deleteUri = "/uploads/delete_test.txt";
	const std::filesystem::path deletedFile =
		std::filesystem::path(PROJECT_DIR) / "www" / deleteUri.substr(1);
	{
		std::ofstream testFile(deletedFile);
		assert(testFile.is_open());
		testFile << "delete me";
		assert(testFile.good());
		std::cout << "Created test file: " << deletedFile << std::endl;
	}

	const std::string rawRequest =
		"DELETE " + deleteUri + " HTTP/1.1\r\n"
		"Host: localhost\r\n"
		"User-Agent: test-client\r\n"
		"\r\n";
	HttpRequestParser parser(config, rawRequest);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	HttpResponse response = handler.handleRequest(parser.getParsedRequest());
	const std::string serializedResponse = response.serialize();
	std::cout << "DELETE response:\n" << serializedResponse << std::endl;
	assert(response.getStatusCode() == STATUS_NO_CONTENT);
	assert(response.getHttpVersion() == "HTTP/1.1");
	assert(response.getReasonPhrase() == "NO CONTENT");
	assert(response.getBody().empty());
	assert(response.searchHeaders("Location").empty());
	assert(serializedResponse.find("Content-Length: 0\r\n") != std::string::npos);
	assert(!std::filesystem::exists(deletedFile));
	std::cout << "HttpHandler DELETE test passed.\n\n" << std::endl;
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
	std::cout << "HttpHandler error handling tests passed.\n\n" << std::endl;
}
