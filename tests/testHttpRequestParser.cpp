#include "testHttp.hpp"
#include "http/HttpRequest.hpp"
#include "http/HttpRequestParser.hpp"
#include <cassert>
#include <iostream>
#include <string>

static void beginCase(const std::string& name)
{
	if (g_testVerbose)
		std::cout << "  [ RUN  ] " << name << std::endl;
}

static void passCase(const std::string& name)
{
	if (g_testVerbose)
		std::cout << "  [ PASS ] " << name << std::endl;
}

static void expectError(const std::string& name, const std::string& raw, int status)
{
	beginCase(name);
	HttpRequestParser parser(raw);
	assert(parser.parseRequest() == PARSE_ERROR);
	assert(parser.getErrorStatusCode() == status);
	assert(parser.getUnparsedBuffer() == raw);
	assert(parser.getRequestBuffer().empty());
	assert(parser.getParsedRequest().getMethod().empty());
	passCase(name);
}

static void expectIncomplete(const std::string& name, const std::string& raw)
{
	beginCase(name);
	HttpRequestParser parser(raw);
	assert(parser.parseRequest() == PARSE_INCOMPLETE);
	assert(parser.getErrorStatusCode() == STATUS_DEFAULT);
	assert(parser.getUnparsedBuffer() == raw);
	assert(parser.getRequestBuffer().empty());
	passCase(name);
}

static std::string requestWithHeaders(const std::string& headers)
{
	return ("GET /resource HTTP/1.1\r\n" + headers + "\r\n");
}

void testHttpRequestParser(void)
{
	if (g_testVerbose)
		std::cout << "\n[SUITE] HttpRequestParser" << std::endl;
	beginCase("valid HTTP/1.1 GET request and parsed fields");
	const std::string get = "GET /index.html HTTP/1.1\r\n"
		"Host: localhost:8080\r\nAccept: text/html\r\n\r\n";
	HttpRequestParser parser(get);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getErrorStatusCode() == STATUS_DEFAULT);
	assert(parser.getRequestBuffer() == get);
	assert(parser.getUnparsedBuffer().empty());
	const HttpRequest& request = parser.getParsedRequest();
	assert(request.getMethod() == "GET");
	assert(request.getRequestTarget() == "/index.html");
	assert(request.getHttpVersion() == "HTTP/1.1");
	assert(request.searchHeaders("host").size() == 1);
	assert(request.searchHeaders("HOST")[0].second == "localhost:8080");
	assert(request.searchHeaders("Accept")[0].second == "text/html");
	assert(request.getBody().empty());
	passCase("valid HTTP/1.1 GET request and parsed fields");

	beginCase("valid HTTP/1.0 request without Host");
	const std::string http10 = "GET /legacy HTTP/1.0\r\n\r\n";
	parser = HttpRequestParser(http10);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getHttpVersion() == "HTTP/1.0");
	assert(parser.getParsedRequest().getAllHeaders().empty());
	passCase("valid HTTP/1.0 request without Host");

	beginCase("valid Content-Length POST body");
	const std::string post = "POST /upload HTTP/1.1\r\n"
		"Host: localhost\r\nContent-Length: 11\r\n\r\nHello World";
	parser = HttpRequestParser(post);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getMethod() == "POST");
	assert(parser.getParsedRequest().getRequestTarget() == "/upload");
	assert(parser.getParsedRequest().getBody() == "Hello World");
	assert(parser.getRequestBuffer() == post);
	passCase("valid Content-Length POST body");

	beginCase("two pipelined requests are consumed separately");
	const std::string first = "GET /one HTTP/1.1\r\nHost: localhost\r\n\r\n";
	const std::string second = "POST /two HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 3\r\n\r\nBYE";
	parser = HttpRequestParser(first + second);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getRequestBuffer() == first);
	assert(parser.getUnparsedBuffer() == second);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getRequestBuffer() == second);
	assert(parser.getUnparsedBuffer().empty());
	assert(parser.getParsedRequest().getBody() == "BYE");
	passCase("two pipelined requests are consumed separately");

	beginCase("incomplete headers become complete after append");
	const std::string partialHeaders = "GET / HTTP/1.1\r\nHost: localhost\r\n";
	parser = HttpRequestParser(partialHeaders);
	assert(parser.parseRequest() == PARSE_INCOMPLETE);
	assert(parser.getUnparsedBuffer() == partialHeaders);
	parser.appendUnparsedBuffer("\r\n");
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getRequestTarget() == "/");
	passCase("incomplete headers become complete after append");

	const std::string partialBody = "POST / HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 5\r\n\r\nabc";
	expectIncomplete("short Content-Length body remains buffered", partialBody);
	beginCase("short body completes after append");
	parser = HttpRequestParser(partialBody);
	assert(parser.parseRequest() == PARSE_INCOMPLETE);
	parser.appendUnparsedBuffer("de");
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getBody() == "abcde");
	passCase("short body completes after append");

	beginCase("binary Content-Length body preserves embedded NUL");
	const std::string binaryBody("A\0B", 3);
	const std::string binaryRequest = "POST /binary HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 3\r\n\r\n" + binaryBody;
	parser = HttpRequestParser(binaryRequest);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getBody() == binaryBody);
	passCase("binary Content-Length body preserves embedded NUL");

	beginCase("identical duplicate Content-Length values are accepted");
	const std::string sameLengths = "POST / HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 3\r\ncontent-length: 03\r\n\r\nabc";
	parser = HttpRequestParser(sameLengths);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getBody() == "abc");
	passCase("identical duplicate Content-Length values are accepted");

	beginCase("chunked body, extension, and trailer are parsed");
	const std::string chunked = "POST /chunked HTTP/1.1\r\nHost: localhost\r\n"
		"Transfer-Encoding: chunked\r\n\r\n"
		"5;name=value\r\nHello\r\n0\r\nX-Checksum: yes\r\n\r\n";
	parser = HttpRequestParser(chunked);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getParsedRequest().getBody() == "Hello");
	assert(parser.getParsedRequest().searchTrailers("x-checksum").size() == 1);
	assert(parser.getParsedRequest().searchTrailers("X-Checksum")[0].second == " yes");
	assert(parser.getUnparsedBuffer().empty());
	passCase("chunked body, extension, and trailer are parsed");

	const std::string noHost = "GET / HTTP/1.1\r\n\r\n";
	const std::string duplicateHost = requestWithHeaders(
		"Host: first.example\r\nHost: second.example\r\n");
	const std::string emptyHost = requestWithHeaders("Host: \r\n");
	expectError("HTTP/1.1 missing Host", noHost, STATUS_BAD_REQUEST);
	expectError("duplicate Host fields", duplicateHost, STATUS_BAD_REQUEST);
	expectError("empty Host value", emptyHost, STATUS_BAD_REQUEST);
	expectError("malformed HTTP version", "GET / HTTP/1,1\r\nHost: localhost\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("unsupported HTTP version", "GET / HTTP/1.2\r\nHost: localhost\r\n\r\n",
		STATUS_HTTP_VERSION_NOT_SUPPORTED);
	expectError("invalid method token", "BAD@METHOD / HTTP/1.1\r\nHost: localhost\r\n\r\n",
		STATUS_BAD_REQUEST);
	expectError("header line without colon", "GET / HTTP/1.1\r\nInvalid-Header\r\nHost: localhost\r\n\r\n",
		STATUS_BAD_REQUEST);
	expectError("obsolete folded header", "GET / HTTP/1.1\r\n Host: localhost\r\n\r\n", STATUS_BAD_REQUEST);
	std::string controlHeader = "GET / HTTP/1.1\r\nHost: localhost\r\nX-Test: a";
	controlHeader.push_back('\x01');
	controlHeader += "b\r\n\r\n";
	expectError("control byte in header value", controlHeader, STATUS_BAD_REQUEST);
	expectError("malformed bracketed IPv6 Host", "GET / HTTP/1.1\r\nHost: [::1\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("Host port out of range", "GET / HTTP/1.1\r\nHost: localhost:65536\r\n\r\n",
		STATUS_BAD_REQUEST);

	expectError("nonnumeric Content-Length", "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 2x\r\n\r\n",
		STATUS_BAD_REQUEST);
	expectError("conflicting Content-Length values", "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 2\r\n"
		"Content-Length: 3\r\n\r\nabc", STATUS_BAD_REQUEST);
	expectError("Content-Length with Transfer-Encoding", "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 1\r\n"
		"Transfer-Encoding: chunked\r\n\r\n0\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("unsupported gzip transfer coding", "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: gzip\r\n"
		"\r\n0\r\n\r\n", STATUS_NOT_IMPLEMENTED);
	expectError("non-hex chunk size", "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n"
		"\r\nZ\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("missing chunk data terminator", "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n"
		"\r\n1\r\naX\r\n0\r\n\r\n", STATUS_BAD_REQUEST);

	if (!g_testVerbose)
		std::cout << "HttpRequestParser valid, incomplete, and invalid cases passed."
			<< std::endl;
}