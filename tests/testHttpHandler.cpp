#include "testHttp.hpp"

#include "config/Builder.hpp"
#include "config/ServerConfig.hpp"
#include "http/HttpHandler.hpp"
#include "http/HttpRequestParser.hpp"
#include <cassert>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <system_error>
#include <unistd.h>

static const ServerConfig& testServerConfig()
{
	static const std::vector<ServerConfig> servers =
		getServerConfigurations(PROJECT_DIR "/config/example.conf");
	assert(servers.size() == 1);
	return (servers.front());
}

static std::string readTestFile(const std::filesystem::path& path)
{
	std::ifstream file(path, std::ios::binary);
	assert(file.is_open());
	return (std::string(std::istreambuf_iterator<char>(file),
		std::istreambuf_iterator<char>()));
}

static std::filesystem::path createUploadTestDirectory(const ServerConfig& config)
{
	for (const LocationConfig& location : config.getLocations())
	{
		if (location.getPath() != "/uploads")
			continue;
		const std::string pattern = (location.getRoot() / "handler-test-XXXXXX").string();
		std::vector<char> path(pattern.begin(), pattern.end());
		path.push_back('\0');
		if (mkdtemp(path.data()) == nullptr)
			throw std::system_error(errno, std::generic_category(), "mkdtemp");
		return (std::filesystem::path(path.data()));
	}
	throw std::runtime_error("Missing /uploads test location");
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

	const std::string expectedBody = readTestFile(config.getRoot() / "index.html");
	assert(!expectedBody.empty());
	HttpResponse response = handler.handleRequest(parser.getParsedRequest());
	const std::string serializedResponse = response.serialize();
	// std::cout << "GET response:\n" << serializedResponse << std::endl;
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
	const std::filesystem::path directory = createUploadTestDirectory(config);
	const std::string uploadUri = "/uploads/" + directory.filename().string() + "/post_test.txt";
	const std::filesystem::path uploadedFile = directory / "post_test.txt";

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
	// std::cout << "Post response:\n" << serializedResponse << std::endl;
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
	std::cout << uploadedFile << "was posted.\n";
	assert(std::filesystem::remove(uploadedFile));
	assert(std::filesystem::remove(directory));
	std::cout << uploadedFile << "was removed.\n";
	std::cout << "HttpHandler POST test passed.\n\n" << std::endl;
}

void testDeleteHandler(void)
{
	const ServerConfig& config = testServerConfig();
	HttpHandler handler(config);
	const std::filesystem::path directory = createUploadTestDirectory(config);
	const std::string deleteUri = "/uploads/" + directory.filename().string() + "/delete_test.txt";
	const std::filesystem::path deletedFile = directory / "delete_test.txt";
	{
		std::ofstream testFile(deletedFile);
		assert(testFile.is_open());
		testFile << "delete me";
		assert(testFile.good());
		std::cout << deletedFile << " was created.\n";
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
	// std::cout << "DELETE response:\n" << serializedResponse << std::endl;
	assert(response.getStatusCode() == STATUS_NO_CONTENT);
	assert(response.getHttpVersion() == "HTTP/1.1");
	assert(response.getReasonPhrase() == "NO CONTENT");
	assert(response.getBody().empty());
	assert(response.searchHeaders("Location").empty());
	assert(serializedResponse.find("Content-Length: 0\r\n") != std::string::npos);
	assert(!std::filesystem::exists(deletedFile));
	assert(std::filesystem::remove(directory));
	std::cout << deletedFile << "was removed.\n";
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
	assert(response.getBody() == readTestFile(config.getErrorPages().at(400)));
	assert(!response.serialize().empty());
	const std::string serializedResponse = response.serialize();
	// std::cout << "Error response:\n" << serializedResponse << std::endl;

	response = handler.createErrorResponse(STATUS_NOT_FOUND, invalidRequest);
	assert(response.getStatusCode() == STATUS_NOT_FOUND);
	assert(response.getBody() == readTestFile(config.getErrorPages().at(404)));
	assert(!response.serialize().empty());
	std::cout << "HttpHandler error handling tests passed.\n\n" << std::endl;
}
