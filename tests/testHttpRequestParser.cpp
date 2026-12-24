#include "testHttp.hpp"
#include "config/ServerConfig.hpp"
#include "http/HttpRequest.hpp"
#include "http/HttpRequestParser.hpp"
#include "utils/StringUtils.hpp"
#include <cassert>
#include <iostream>
#include <string>

static const ServerConfig& testServerConfig()
{
	static const CommonConfigData commonConfig;
	static const ServerConfigData serverConfig;
	static const std::vector<LocationConfig> locations;
	static const ServerConfig config(commonConfig, serverConfig, locations);
	return (config);
}

static HttpRequestParser makeParser(const std::string& raw)
{
	return (HttpRequestParser(testServerConfig(), raw));
}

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

static void expectError(const std::string& name, const std::string& raw, eStatusCode status)
{
	beginCase(name);
	HttpRequestParser parser = makeParser(raw);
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
	HttpRequestParser parser = makeParser(raw);
	assert(parser.parseRequest() == PARSE_INCOMPLETE);
	assert(parser.getErrorStatusCode() == STATUS_DEFAULT);
	assert(parser.getUnparsedBuffer() == raw);
	assert(parser.getRequestBuffer().empty());
	passCase(name);
}

static void expectSuccess(const std::string& name, const std::string& raw)
{
	beginCase(name);
	HttpRequestParser parser = makeParser(raw);
	assert(parser.parseRequest() == PARSE_SUCCESS);
	assert(parser.getErrorStatusCode() == STATUS_DEFAULT);
	assert(parser.getRequestBuffer() == raw);
	assert(parser.getUnparsedBuffer().empty());
	passCase(name);
}

static std::string requestWithHeaders(const std::string& headers)
{
	return ("GET /resource HTTP/1.1\r\n" + headers + "\r\n");
}

static int testAdditionalRequestTargets()
{
	struct TargetCase
	{
		const char* name;
		const char* requestLine;
		bool valid;
		const char* path;
		const char* query;
	};
	const TargetCase cases[] = {
		{"repeated slashes", "GET /images//logo.png HTTP/1.1", true, "/images//logo.png", ""},
		{"encoded slash", "GET /images%2Flogo.png HTTP/1.1", true, "/images%2Flogo.png", ""},
		{"unescaped space", "GET /hello world HTTP/1.1", false, NULL, NULL},
		{"HTTP absolute URI", "GET http://example.com/ HTTP/1.1", true, "/", ""},
		{"absolute URI with empty path and query", "GET http://example.com?x=1 HTTP/1.1", true, "/", "x=1"},
		{"absolute URI with IPv6 authority", "GET http://[::1]:8080/ HTTP/1.1", true, "/", ""},
		{"absolute URI with missing authority", "GET http:///path HTTP/1.1", false, NULL, NULL},
		{"absolute URI with invalid scheme", "GET 1http://example.com/ HTTP/1.1", false, NULL, NULL},
		{"OPTIONS asterisk form", "OPTIONS * HTTP/1.1", true, NULL, NULL},
		{"GET asterisk form", "GET * HTTP/1.1", false, NULL, NULL},
		{"CONNECT authority form", "CONNECT example.com:443 HTTP/1.1", true, NULL, NULL},
		{"GET authority form", "GET example.com:443 HTTP/1.1", false, NULL, NULL}
	};
	int failures = 0;
	for (const TargetCase& test : cases)
	{
		beginCase(test.name);
		const std::string raw = std::string(test.requestLine) + "\r\nHost: example.com\r\n\r\n";
		HttpRequestParser parser = makeParser(raw);
		const eParseResult result = parser.parseRequest();
		bool passed;
		if (test.valid)
		{
			passed = result == PARSE_SUCCESS && parser.getErrorStatusCode() == STATUS_DEFAULT
				&& parser.getRequestBuffer() == raw && parser.getUnparsedBuffer().empty();
			if (passed && test.path != NULL)
				passed = parser.getParsedRequest().getPath() == test.path
					&& parser.getParsedRequest().getQuery() == test.query;
		}
		else
			passed = result == PARSE_ERROR && parser.getErrorStatusCode() == STATUS_BAD_REQUEST
				&& parser.getUnparsedBuffer() == raw && parser.getRequestBuffer().empty();
		if (!passed)
		{
			std::cerr << "  [ FAIL ] " << test.name << ": expected "
				<< (test.valid ? "successful parse" : "400 Bad Request")
				<< ", got parse result " << result << " and status "
				<< parser.getErrorStatusCode() << std::endl;
			++failures;
		}
		else
			passCase(test.name);
	}
	return (failures);
}

int testHttpRequestParser(void)
{
	if (g_testVerbose)
		std::cout << "\n[SUITE] HttpRequestParser" << std::endl;
	beginCase("allowed character validation");
	assert(isOnlyValidChars("2001:db8::1", "0123456789abcdefABCDEF:"));
	assert(!isOnlyValidChars("gggg::1", "0123456789abcdefABCDEF:"));
	assert(isOnlyValidChars("example-name1", "-", true));
	assert(!isOnlyValidChars("example_name", "-", true));
	assert(!isOnlyValidChars("a", "-"));
	assert(isOnlyValidChars("", ""));
	passCase("allowed character validation");
	beginCase("valid HTTP/1.1 GET request and parsed fields");
	const std::string get = "GET /index.html HTTP/1.1\r\n"
		"Host: localhost:8080\r\nAccept: text/html\r\n\r\n";
	HttpRequestParser parser = makeParser(get);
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
	HttpRequestParser http10Parser = makeParser(http10);
	assert(http10Parser.parseRequest() == PARSE_SUCCESS);
	assert(http10Parser.getParsedRequest().getHttpVersion() == "HTTP/1.0");
	assert(http10Parser.getParsedRequest().getAllHeaders().empty());
	passCase("valid HTTP/1.0 request without Host");

	beginCase("valid Content-Length POST body");
	const std::string post = "POST /upload HTTP/1.1\r\n"
		"Host: localhost\r\nContent-Length: 11\r\n\r\nHello World";
	HttpRequestParser postParser = makeParser(post);
	assert(postParser.parseRequest() == PARSE_SUCCESS);
	assert(postParser.getParsedRequest().getMethod() == "POST");
	assert(postParser.getParsedRequest().getRequestTarget() == "/upload");
	assert(postParser.getParsedRequest().getBody() == "Hello World");
	assert(postParser.getRequestBuffer() == post);
	passCase("valid Content-Length POST body");

	beginCase("two pipelined requests are consumed separately");
	const std::string first = "GET /one HTTP/1.1\r\nHost: localhost\r\n\r\n";
	const std::string second = "POST /two HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 3\r\n\r\nBYE";
	HttpRequestParser pipelineParser = makeParser(first + second);
	assert(pipelineParser.parseRequest() == PARSE_SUCCESS);
	assert(pipelineParser.getRequestBuffer() == first);
	assert(pipelineParser.getUnparsedBuffer() == second);
	assert(pipelineParser.parseRequest() == PARSE_SUCCESS);
	assert(pipelineParser.getRequestBuffer() == second);
	assert(pipelineParser.getUnparsedBuffer().empty());
	assert(pipelineParser.getParsedRequest().getBody() == "BYE");
	passCase("two pipelined requests are consumed separately");

	beginCase("copy constructor preserves independent parser state");
	HttpRequestParser original(testServerConfig(), first + second);
	assert(original.parseRequest() == PARSE_SUCCESS);
	HttpRequestParser copy(original);
	assert(copy.getRequestBuffer() == first);
	assert(copy.getUnparsedBuffer() == second);
	assert(copy.getParsedRequest().getPath() == "/one");
	assert(copy.parseRequest() == PARSE_SUCCESS);
	assert(copy.getParsedRequest().getBody() == "BYE");
	assert(original.getUnparsedBuffer() == second);
	assert(original.getRequestBuffer() == first);
	passCase("copy constructor preserves independent parser state");

	beginCase("incomplete headers become complete after append");
	const std::string partialHeaders = "GET / HTTP/1.1\r\nHost: localhost\r\n";
	HttpRequestParser partialHeadersParser = makeParser(partialHeaders);
	assert(partialHeadersParser.parseRequest() == PARSE_INCOMPLETE);
	assert(partialHeadersParser.getUnparsedBuffer() == partialHeaders);
	partialHeadersParser.appendUnparsedBuffer("\r\n");
	assert(partialHeadersParser.parseRequest() == PARSE_SUCCESS);
	assert(partialHeadersParser.getParsedRequest().getRequestTarget() == "/");
	passCase("incomplete headers become complete after append");

	const std::string partialBody = "POST / HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 5\r\n\r\nabc";
	expectIncomplete("short Content-Length body remains buffered", partialBody);
	beginCase("short body completes after append");
	HttpRequestParser partialBodyParser = makeParser(partialBody);
	assert(partialBodyParser.parseRequest() == PARSE_INCOMPLETE);
	partialBodyParser.appendUnparsedBuffer("de");
	assert(partialBodyParser.parseRequest() == PARSE_SUCCESS);
	assert(partialBodyParser.getParsedRequest().getBody() == "abcde");
	passCase("short body completes after append");

	beginCase("binary Content-Length body preserves embedded NUL");
	const std::string binaryBody("A\0B", 3);
	const std::string binaryRequest = "POST /binary HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 3\r\n\r\n" + binaryBody;
	HttpRequestParser binaryParser = makeParser(binaryRequest);
	assert(binaryParser.parseRequest() == PARSE_SUCCESS);
	assert(binaryParser.getParsedRequest().getBody() == binaryBody);
	passCase("binary Content-Length body preserves embedded NUL");

	beginCase("identical duplicate Content-Length values are accepted");
	const std::string sameLengths = "POST / HTTP/1.1\r\nHost: localhost\r\n"
		"Content-Length: 3\r\ncontent-length: 03\r\n\r\nabc";
	HttpRequestParser sameLengthsParser = makeParser(sameLengths);
	assert(sameLengthsParser.parseRequest() == PARSE_SUCCESS);
	assert(sameLengthsParser.getParsedRequest().getBody() == "abc");
	passCase("identical duplicate Content-Length values are accepted");

	beginCase("chunked body, extension, and trailer are parsed");
	const std::string chunked = "POST /chunked HTTP/1.1\r\nHost: localhost\r\n"
		"Transfer-Encoding: chunked\r\n\r\n"
		"5;name=value\r\nHello\r\n0\r\nX-Checksum: yes\r\n\r\n";
	HttpRequestParser chunkedParser = makeParser(chunked);
	assert(chunkedParser.parseRequest() == PARSE_SUCCESS);
	assert(chunkedParser.getParsedRequest().getBody() == "Hello");
	assert(chunkedParser.getParsedRequest().searchTrailers("x-checksum").size() == 1);
	assert(chunkedParser.getParsedRequest().searchTrailers("X-Checksum")[0].second == " yes");
	assert(chunkedParser.getUnparsedBuffer().empty());
	passCase("chunked body, extension, and trailer are parsed");

	beginCase("origin-form path and query preserve percent encoding");
	HttpRequestParser originParser = makeParser("GET /search%20page?q=hello%20world&lang=en HTTP/1.1\r\n"
		"Host: localhost\r\n\r\n");
	assert(originParser.parseRequest() == PARSE_SUCCESS);
	assert(originParser.getParsedRequest().getPath() == "/search%20page");
	assert(originParser.getParsedRequest().getQuery() == "q=hello%20world&lang=en");
	passCase("origin-form path and query preserve percent encoding");

	beginCase("absolute-form target extracts path and query");
	HttpRequestParser absoluteParser = makeParser("GET HTTPS://example.com:8443/path?q=1 HTTP/1.1\r\n"
		"Host: example.com:8443\r\n\r\n");
	assert(absoluteParser.parseRequest() == PARSE_SUCCESS);
	assert(absoluteParser.getParsedRequest().getPath() == "/path");
	assert(absoluteParser.getParsedRequest().getQuery() == "q=1");
	passCase("absolute-form target extracts path and query");

	beginCase("absolute-form target without path defaults to slash");
	HttpRequestParser emptyPathParser = makeParser("GET http://example.com HTTP/1.1\r\nHost: example.com\r\n\r\n");
	assert(emptyPathParser.parseRequest() == PARSE_SUCCESS);
	assert(emptyPathParser.getParsedRequest().getPath() == "/");
	assert(emptyPathParser.getParsedRequest().getQuery().empty());
	passCase("absolute-form target without path defaults to slash");

	beginCase("header whitespace is trimmed and empty values are retained");
	HttpRequestParser headersParser = makeParser(requestWithHeaders("Host:\t localhost \t\r\nX-Test: \t value \t\r\nX-Empty: \t\r\n"));
	assert(headersParser.parseRequest() == PARSE_SUCCESS);
	assert(headersParser.getParsedRequest().searchHeaders("host")[0].second == "localhost");
	assert(headersParser.getParsedRequest().searchHeaders("x-test")[0].second == "value");
	assert(headersParser.getParsedRequest().searchHeaders("x-empty").size() == 1);
	assert(headersParser.getParsedRequest().searchHeaders("x-empty")[0].second.empty());
	passCase("header whitespace is trimmed and empty values are retained");

	expectSuccess("IPv4 Host with maximum port", requestWithHeaders("Host: 192.0.2.1:65535\r\n"));
	expectSuccess("bracketed IPv6 Host with port", requestWithHeaders("Host: [2001:db8::1]:8080\r\n"));
	expectSuccess("fully qualified hostname with trailing dot", requestWithHeaders("Host: example.com.\r\n"));
	expectSuccess("HTTP/1.0 with Host", "HEAD / HTTP/1.0\r\nHost: example.com\r\n\r\n");
	expectSuccess("empty query", "GET /path? HTTP/1.1\r\nHost: localhost\r\n\r\n");

	beginCase("multiple chunks and trailers with mixed-case encoding");
	const std::string multiChunk = "POST / HTTP/1.1\r\nHost: localhost\r\n"
		"Transfer-Encoding: ChUnKeD\r\n\r\n"
		"A;name=\"hello world\"\r\n0123456789\r\n3\r\nabc\r\n"
		"0\r\nX-First: one\r\nX-Second: two\r\n\r\n";
	HttpRequestParser multiChunkParser = makeParser(multiChunk);
	assert(multiChunkParser.parseRequest() == PARSE_SUCCESS);
	assert(multiChunkParser.getParsedRequest().getBody() == "0123456789abc");
	assert(multiChunkParser.getParsedRequest().searchTrailers("x-first")[0].second == " one");
	assert(multiChunkParser.getParsedRequest().searchTrailers("x-second")[0].second == " two");
	assert(multiChunkParser.getRequestBuffer() == multiChunk);
	passCase("multiple chunks and trailers with mixed-case encoding");

	beginCase("incomplete chunked body completes after append");
	const std::string partialChunk = "POST / HTTP/1.1\r\nHost: localhost\r\n"
		"Transfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n0\r\n";
	HttpRequestParser partialChunkParser = makeParser(partialChunk);
	assert(partialChunkParser.parseRequest() == PARSE_INCOMPLETE);
	assert(partialChunkParser.getUnparsedBuffer() == partialChunk);
	partialChunkParser.appendUnparsedBuffer("\r\n");
	assert(partialChunkParser.parseRequest() == PARSE_SUCCESS);
	assert(partialChunkParser.getParsedRequest().getBody() == "abc");
	assert(partialChunkParser.getRequestBuffer() == partialChunk + "\r\n");
	passCase("incomplete chunked body completes after append");

	beginCase("incomplete pipelined request clears previous parsed state");
	HttpRequestParser partialPipelineParser = makeParser(first + partialHeaders);
	assert(partialPipelineParser.parseRequest() == PARSE_SUCCESS);
	assert(partialPipelineParser.parseRequest() == PARSE_INCOMPLETE);
	assert(partialPipelineParser.getRequestBuffer().empty());
	assert(partialPipelineParser.getParsedRequest().getMethod().empty());
	assert(partialPipelineParser.getUnparsedBuffer() == partialHeaders);
	partialPipelineParser.appendUnparsedBuffer("\r\n");
	assert(partialPipelineParser.parseRequest() == PARSE_SUCCESS);
	assert(partialPipelineParser.getParsedRequest().getPath() == "/");
	passCase("incomplete pipelined request clears previous parsed state");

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
	expectError("empty Host port", requestWithHeaders("Host: localhost:\r\n"), STATUS_BAD_REQUEST);
	expectError("unbracketed IPv6 Host", requestWithHeaders("Host: 2001:db8::1\r\n"), STATUS_BAD_REQUEST);
	expectError("multiple IPv6 compression markers", requestWithHeaders("Host: [2001::db8::1]\r\n"), STATUS_BAD_REQUEST);
	expectError("invalid IPv6 digit", requestWithHeaders("Host: [gggg::1]\r\n"), STATUS_BAD_REQUEST);
	expectError("hostname label begins with hyphen", requestWithHeaders("Host: -example.com\r\n"), STATUS_BAD_REQUEST);
	expectError("empty hostname label", requestWithHeaders("Host: example..com\r\n"), STATUS_BAD_REQUEST);
	expectError("duplicate HTTP/1.0 Host fields", "GET / HTTP/1.0\r\nHost: a\r\nHost: b\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("invalid percent encoding", "GET /bad%2G HTTP/1.1\r\nHost: localhost\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("incomplete percent encoding", "GET /bad%2 HTTP/1.1\r\nHost: localhost\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("fragment in request target", "GET /path#fragment HTTP/1.1\r\nHost: localhost\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("unsupported absolute-form scheme", "GET ftp://example.com/path HTTP/1.1\r\nHost: example.com\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("invalid header name", requestWithHeaders("Host: localhost\r\nBad Name: value\r\n"), STATUS_BAD_REQUEST);
	expectError("oversized request line", "GET /" + std::string(MAX_REQUEST_LINE_SIZE, 'a')
		+ " HTTP/1.1\r\nHost: localhost\r\n\r\n", STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE);
	expectError("oversized header line", requestWithHeaders("Host: localhost\r\nX-Large: "
		+ std::string(MAX_HEADER_LINE_SIZE, 'a') + "\r\n"), STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE);
	std::string manyHeaders = "Host: localhost\r\n";
	for (int i = 0; i < MAX_HEADER_COUNT; ++i)
		manyHeaders += "X-Test: value\r\n";
	expectError("too many headers", requestWithHeaders(manyHeaders), STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE);

	expectError("nonnumeric Content-Length", "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 2x\r\n\r\n",
		STATUS_BAD_REQUEST);
	expectError("empty Content-Length", "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: \r\n\r\n", STATUS_BAD_REQUEST);
	expectError("oversized Content-Length", "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: "
		+ std::to_string(testServerConfig().getClientMaxBodySize() + 1) + "\r\n\r\n",
		STATUS_CONTENT_TOO_LARGE);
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
	expectError("duplicate chunked coding", "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked, chunked\r\n"
		"\r\n0\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("chunked coding is not last", "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked, gzip\r\n"
		"\r\n0\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("forbidden trailer field", "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n"
		"\r\n0\r\nContent-Length: 1\r\n\r\n", STATUS_BAD_REQUEST);
	expectError("overflowing chunk size", "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n"
		"\r\nFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF\r\n\r\n", STATUS_BAD_REQUEST);

	int failures = testAdditionalRequestTargets();

	if (!g_testVerbose && failures == 0)
		std::cout << "HttpRequestParser valid, incomplete, and invalid cases passed."
			<< std::endl;
	return (failures);
}