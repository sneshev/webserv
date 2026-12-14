#include "testHttp.hpp"
#include "http/HttpRequest.hpp"
#include "http/HttpRequestParser.hpp"
#include "utils/StringUtils.hpp"
#include <string>
#include <iostream>

std::string runtest(const std::string& buffer)
{
    HttpRequestParser parser(buffer);

    eParseResult result = parser.parseRequest();
    if (result == PARSE_SUCCESS)
    {
        std::cout << "\nPARSE_SUCCESS" << std::endl;
        std::cout << parser.getRequestBuffer();
    }
    else if (result == PARSE_ERROR)
    {
        std::cout << "\nPARSE_ERROR: " << parser.getErrorStatusCode() << std::endl;
    }
    else if (result == PARSE_INCOMPLETE)
    {
        std::cout << "\nPARSE_INCOMPLETE" << std::endl;
    }
    return(parser.getUnparsedBuffer());
}

void testHttpRequestPost(void)
{
	std::string buffer =
    "POST /upload HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Content-Type: text/plain\r\n"
    "Content-Length: 11\r\n"
    "Connection: keep-alive\r\n"
    "\r\n"
    "Hello World";
    runtest(buffer);
}

void testHttpRequestGet(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Accept: text/html\r\n"
    "Connection: keep-alive\r\n"
    "\r\n";
    runtest(buffer);
}
void testHttpRequestTwo(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "\r\n"
    "POST /submit HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Content-Length: 3\r\n"
    "\r\n"
    "BYE";
    buffer = runtest(buffer);
    runtest(buffer);

}
void testHttpRequestIncomplete(void)
{
    std::string buffer =
    "POST /upload HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Content-Length: 10\r\n"
    "\r\n"
    "Hello";
    runtest(buffer);
}
void testHttpRequestCompleteIncomplete(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "\r\n"
    "POST /submit HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Content-Length: 5\r\n\r\n";
    buffer = runtest(buffer);
    runtest(buffer);
}

void testHttpRequestErrorBadRequest(void)
{
    std::string buffer =
    "POST /submit HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Content-Length: s5\r\n\r\n";
    runtest(buffer);
}


void testHttpRequestErrorHttpVersion1(void)
{
    std::string buffer =
    "GET /index.html HTTP/1,0\r\n"
    "Host: localhost:8080\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestErrorHttpVersion2(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.\r\n"
    "Host: localhost:8080\r\n"
    "\r\n";
    runtest(buffer);
}
void testHttpRequestErrorHttpVersion3(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.2\r\n"
    "Host: localhost:8080\r\n"
    "\r\n";
    runtest(buffer);
}
void testHttpRequestParserHost1(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.1\r\n"
    "Host: [::1\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserHost2(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.1\r\n"
    "Host: ::1]\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserHost3(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.1\r\n"
    "Host: [[::1]]\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserHost4(void)
{
    std::string buffer =
    "GET /index.html HTTP/1.1\r\n"
    "Host: [example.com]\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserTransferEncoding1(void)
{
    std::string buffer =
    "POST /upload HTTP/1.1\r\n"
    "Host: localhost\r\n"
    "Transfer-Encoding: chunked\r\n"
    "\r\n"
    "5\r\n"
    "Hello\r\n"
    "0\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserTransferEncoding2(void)
{
    std::string buffer =
    "POST /submit HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Transfer-Encoding: chunked\r\n"
    "\r\n"
    "5\r\n"
    "hello\r\n"
    "6\r\n"
    "world\r\n"
    "0\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserTransferEncoding3(void)
{
    std::string buffer =
    "POST /submit HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Transfer-Encoding: chunked\r\n"
    "\r\n"
    "0\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserTransferEncoding4(void)
{
    std::string buffer =
    "POST /submit HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "Transfer-Encoding: chunked\r\n"
    "5;name=value\r\n"
    "Hello\r\n"
    "0\r\n"
    "\r\n";
    runtest(buffer);
}

void testHttpRequestParserTransferEncoding5(void)
{
    std::string buffer =
    "POST /upload HTTP/1.1\r\n"
    "Host: localhost\r\n"
    "Transfer-Encoding: chunked\r\n"
    "Trailer: Content-Digest\r\n"
    "\r\n"
    "5\r\n"
    "Hello\r\n"
    "0\r\n"
    "Content-Digest: sha-256=:abc123:\r\n"
    "\r\n";
    runtest(buffer);
}