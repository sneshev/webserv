/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpRequestParser.cpp                              :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/12/03 15:14:12 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/11 13:34:07 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpRequestParser.hpp"
#include <sstream>
#include <iostream>
#include <algorithm>

HttpRequestParser::HttpRequestParser()
{
}

HttpRequestParser::HttpRequestParser(const std::string& unparsedBuffer)
	: _unparsedBuffer(unparsedBuffer)
{
}

HttpRequestParser::HttpRequestParser(const HttpRequestParser& other)
	: _unparsedBuffer(other._unparsedBuffer),
	  _requestBuffer(other._requestBuffer),
	  _parsedRequest(other._parsedRequest),
	  _errorStatusCode(other._errorStatusCode)
{
}

HttpRequestParser& HttpRequestParser::operator=(const HttpRequestParser& other)
{
	if (this != &other)
	{
		_unparsedBuffer = other._unparsedBuffer;
		_requestBuffer = other._requestBuffer;
		_parsedRequest = other._parsedRequest;
		_errorStatusCode = other._errorStatusCode;
	}
	return (*this);
}

HttpRequestParser::~HttpRequestParser()
{
}

void HttpRequestParser::resetParserState()
{
	_errorStatusCode = 0;
	_requestBuffer.clear();
	_parsedRequest.resetRequest();
}

void HttpRequestParser::saveRequestBuffer(size_t parsedBytes)
{
	_requestBuffer = _unparsedBuffer.substr(0, parsedBytes);
}

void HttpRequestParser::removeParsedBytes(size_t parsedBytes)
{
	_unparsedBuffer.erase(0, parsedBytes);
}


bool isValidMethod(const std::string method)
{
	if (method.empty())
		return (false);
	std::string invalidChar = "()<>@,;:\\\"/[]?={}";
	for (unsigned char c : method)
	{
		if (c <= 32 || c >= 127) // space(32) is not allowed
			return (false);
		if (invalidChar.find(c) != std::string::npos)
			return (false);
	}
	return (true);
}

eStatusCode checkHttpVersion(const std::string httpVersion)
{
	if (httpVersion.size() != 8)
		return (STATUS_BAD_REQUEST);
	if (httpVersion.compare(0, 5, "HTTP/") != 0)
		return (STATUS_BAD_REQUEST);
	std::string sub = httpVersion.substr(5);
	std::string digits = "0123456789";
	if (digits.find(sub.at(0)) == std::string::npos)
		return (STATUS_BAD_REQUEST);
	if (sub.at(1) != '.')
		return (STATUS_BAD_REQUEST);
	if (digits.find(sub.at(2)) == std::string::npos)
		return (STATUS_BAD_REQUEST);
	if (httpVersion == "HTTP/1.1" || httpVersion == "HTTP/1.0")
		return (STATUS_DEFAULT);
	return (STATUS_HTTP_VERSION_NOT_SUPPORTED);
}

eStatusCode parseRequestLine(std::string requestLine, HttpRequest& tmp)
{
	if (requestLine.empty())
		return(STATUS_BAD_REQUEST);
	tmp.setMethod(requestLine.substr(0, requestLine.find(" ")));
	requestLine.erase(0, requestLine.find(" ") + 1);
	if (!isValidMethod(tmp.getMethod()) || requestLine.empty())
		return (STATUS_BAD_REQUEST);
	tmp.setRequestTarget(requestLine.substr(0, requestLine.find(" ")));
	requestLine.erase(0, requestLine.find(" ") + 1);
	if (requestLine.empty())
		return (STATUS_BAD_REQUEST);
	tmp.setHttpVersion(requestLine);
	return (checkHttpVersion(tmp.getHttpVersion()));
}

bool isValidHeaderName(const std::string& headerName)
{
	if (headerName.empty())
		return (false);

	std::string allowedCharacters = "!#$%&'*+-.^_`|~";

	for (unsigned char h : headerName)
	{
		if (!std::isalnum(h) &&
				allowedCharacters.find(h) == std::string::npos)
			return (false);
	}
	return (true);
}
bool isValidIPv6(const std::string& hostname)
{

	if (hostname.empty())
		return (false);

	std::string validChar = "0123456789abcdefABCDEF:";
	for (char h: hostname)
	{
		if (validChar.find(h) == std::string::npos)
			return (false);
	}

	if (hostname.at(0) == ':' && hostname.substr(0, 2) != "::")
        return (false);

    if (hostname.at(hostname.size() - 1) == ':' &&
        hostname.substr(hostname.size() - 2) != "::")
    {
		return (false);
	}

	int countDoubleColon = 0;
	size_t i = 0;
	while (( i = hostname.find("::", i)) != std::string::npos)
	{
		countDoubleColon++;
		i += 2;
	}

	if (countDoubleColon > 1)
		return (false); // more than one "::" is not allowed

	int countGroups = 0;
	std::stringstream ss(hostname);
	std::string group;
	while (std::getline(ss, group, ':')) //groups are separated by colons
	{
		if (group.empty())
			continue;
		if (group.size() > 4)
			return (false); // each group must have at most 4 hex digits
		countGroups++;

	}
	if (countDoubleColon == 0 && countGroups != 8)
		return (false); // without "::", there must be exactly 8 groups
	if (countDoubleColon == 1 && countGroups >= 8)
		return (false); // with "::", there must be fewer than 8 explicit groups (:: replaces a group of zeros)
	return (true);
}
bool isValidIPv4(const std::string& hostname)
{
	if (hostname.empty())
		return (false);

	std::string validChar = "0123456789.";
	for (char h: hostname)
	{
		if (validChar.find(h) == std::string::npos)
			return (false);
	}

	std::stringstream ss(hostname);
	std::string group;
	int countGroups = 0;

	while (std::getline(ss, group, '.'))
	{
		if (group.empty() || group.size() > 3)
			return (false);
		if (group.size() > 1 && group[0] == '0')
    		return (false);
		int value = 0;
		for (char g : group)
			value = value * 10 + (g - '0');
		if (value > 255)
			return (false);
		countGroups++;
	}
	if (countGroups != 4)
		return (false); // IPv4 must have exactly 4 groups
	return (true);
}
bool isValidPort(const std::string& port)
{
	if (port.empty())
		return (false);

	int value = 0;
	for (unsigned char p : port)
	{
		if (!std::isdigit(p))
			return (false);

		value *= 10;
		value += (p - '0');

		if (value > 65535)
			return (false);
	}
	return (true);
}
bool isValidHostname(const std::string& hostname)
{
	if (hostname.empty() || hostname.size() > 254)
		return (false);

	std::string nameWithoutTrailingDot = hostname;
	if (hostname.at(hostname.size() - 1) == '.')
		nameWithoutTrailingDot = nameWithoutTrailingDot.erase(hostname.size() - 1);
	if (nameWithoutTrailingDot.empty() || nameWithoutTrailingDot.size() > 253)
		return (false);

	std::stringstream ss(nameWithoutTrailingDot);
	std::string label;
	while (std::getline(ss, label, '.'))
	{
		if (label.empty() || label.size() > 63)
			return (false);
		if (!std::isalnum(static_cast<unsigned char>(label[0])))
			return (false);
		if (!std::isalnum(static_cast<unsigned char>(label[label.size() - 1])))
			return (false);
		for (unsigned char l : label)
		{
			if (!std::isalnum(l) && l != '-')
				return (false);
		}
	}
	return (true);
}


bool isValidHostValue(const std::string& value)
{
	std::string hostname;
	std::string port;

	if (value.empty())
		return (false);
	if (value.at(0) == '[')
	{
		size_t posBracketEnd = value.find(']');
		if (posBracketEnd == std::string::npos)
			return (false);	// no close bracket

		hostname = value.substr(1, posBracketEnd - 1); // skip brackets
		if (!isValidIPv6(hostname))
			return (false);

		std::string afterBracket = value.substr(posBracketEnd + 1);
		if (afterBracket.empty())
			return (true);
		if (afterBracket.at(0) != ':')
			return (false);

		port = afterBracket.substr(1); // skip colon(:)
		return (isValidPort(port));
	}
	size_t posColon = value.find(':');
	if (posColon != std::string::npos)
	{
		if (value.find(':', posColon + 1) != std::string::npos) // skip first colon
			return (false); //invalid because IPv6 must be bracketed
		hostname = value.substr(0, posColon);
		port = value.substr(posColon + 1);

		if (!isValidPort(port))
			return (false);
	}
	else
		hostname = value;
	if (isValidIPv4(hostname))
		return (true);
	return (isValidHostname(hostname));
}
bool isValidHost(const HttpRequest& tmp)
{
	VectorPairString host = tmp.searchHeaders("Host");

	if (tmp.getHttpVersion() == "HTTP/1.1")
	{
		if (host.size() != 1 || host[0].second.empty())
			return (false);
	}
	else if (tmp.getHttpVersion() == "HTTP/1.0")
	{
		if (host.size() > 1) // accepts 0 and 1
			return (false);
		if (!host.empty() && host[0].second.empty())
			return (false);
	}
	if (!host.empty())
		if (!isValidHostValue(host[0].second))
			return (false);
	return (true);
}

bool areValidHeaders(const HttpRequest& tmp)
{
	if (!isValidHost(tmp))
		return (false);
	VectorPairString allHeaders = tmp.getAllHeaders();
	for (const auto& a : allHeaders)
	{
		for (unsigned char c : a.second)
		{
 			if ((c < 32 && c != '\t') || c == 127) // space(32) and tab are allowed. c > 127 also allowed
				return (false);
		}
	}
	return (true);
}
eStatusCode parseHeaders(const std::string& headers, HttpRequest& tmp)
{
	std::string remainingHeaders = headers;
	while (!remainingHeaders.empty())
	{
		size_t headerLineEnd = remainingHeaders.find("\r\n");
		if (headerLineEnd == std::string::npos)
			return(STATUS_BAD_REQUEST);
		std::string headerLine = remainingHeaders.substr(0, headerLineEnd);
		if (headerLine.empty())
			break;
		if (headerLine[0] == ' ' || headerLine[0] == '\t')
			return(STATUS_BAD_REQUEST);
		remainingHeaders.erase(0, headerLineEnd + 2); // remove one headerLine from headers

		size_t posColon = headerLine.find(":");
		if (posColon == std::string::npos)
			return (STATUS_BAD_REQUEST);

		std::string headerName = headerLine.substr(0, posColon);
		if (!isValidHeaderName(headerName))
			return(STATUS_BAD_REQUEST);

		std::string headerValue = headerLine.substr(posColon + 1);
		size_t headerValueStart = headerValue.find_first_not_of(" \t");
		if (headerValueStart == std::string::npos)
			headerValue.clear(); // empty header value is technically valid
		else
		{
			size_t headerValueEnd = headerValue.find_last_not_of(" \t");
			headerValue = headerValue.substr(headerValueStart, headerValueEnd - headerValueStart + 1);
		}
 		tmp.addHeader(PairString(headerName, headerValue));
	}
	if (!areValidHeaders(tmp))
		return (STATUS_BAD_REQUEST);
	return (STATUS_DEFAULT);
}

eParseResult HttpRequestParser::parseRequestLineAndHeaders(HttpRequest& tmp, size_t& parsedBytes)
{
	size_t headerEnd = _unparsedBuffer.find("\r\n\r\n");

	if (headerEnd == std::string::npos)
		return (PARSE_INCOMPLETE); // Incomplete request, headers not fully received
	parsedBytes = headerEnd + 4; //including the \r\n\r\n
	size_t requestLineEnd = _unparsedBuffer.find("\r\n");
	std::string requestLine = _unparsedBuffer.substr(0, requestLineEnd); //not including \r\n
	_errorStatusCode = parseRequestLine(requestLine, tmp);
	if (_errorStatusCode)
		return (PARSE_ERROR);
	size_t headersSize = headerEnd - requestLineEnd - 2;
	if (headersSize <= 0)
	{
		if (tmp.getHttpVersion() == "HTTP/1.0")
			return(PARSE_SUCCESS);
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR);
	}
	std::string headers = _unparsedBuffer.substr(requestLineEnd + 2, headersSize); // not including \r\n\r\n
	_errorStatusCode = parseHeaders(headers, tmp);
	if (_errorStatusCode)
		return (PARSE_ERROR);
	return (PARSE_SUCCESS);
}
//!NEED TO FINISH
eParseResult HttpRequestParser::parseContentLengthAndTransferEncoding(HttpRequest& tmp,
	const VectorPairString& contentLengthHeaders,
	const VectorPairString& transferEncodingHeaders,
	size_t& parsedBytes)
{
	(void) tmp;
	(void) contentLengthHeaders;
	(void) transferEncodingHeaders;
	(void) parsedBytes;
	//handle precedence (Transfer Encoding takes precedence over Content Length)
	return (PARSE_SUCCESS);
}
//! NEED TO FINISH
eParseResult HttpRequestParser::parseTransferEncoding(HttpRequest &tmp,
	const VectorPairString& transferEncodingHeaders,
	size_t& parsedBytes)
{
	(void) tmp;
	(void) transferEncodingHeaders;
	(void) parsedBytes;
	//Handle chunked transfer encoding.
	return (PARSE_SUCCESS);
}

eParseResult HttpRequestParser::parseContentLength(HttpRequest &tmp,
	const VectorPairString& contentLengthHeaders,
	size_t& parsedBytes)
{
	std::string contentLengthValue = contentLengthHeaders[0].second;
	try
	{
		size_t pos;
		size_t contentLength = std::stoul(contentLengthValue, &pos);
		if (pos != contentLengthValue.size())
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR); //invalid value for Content-Length e.g. 10abc
		}
		if (contentLengthHeaders.size() > 1)
		{
			for (const auto& h : contentLengthHeaders) //check for multiple content length headers. If dupes (same values), no error
			{
				if (contentLength != std::stoul(h.second, &pos))
				{
					_errorStatusCode = STATUS_BAD_REQUEST;
					return (PARSE_ERROR); // conflicting Content-Lengths
				}
				if (pos != h.second.size())
				{
					_errorStatusCode = STATUS_BAD_REQUEST;
					return (PARSE_ERROR); //invalid value for Content-Length e.g. 10abc
				}
			}
		}
		if (contentLength > _unparsedBuffer.size() - parsedBytes)
			return (PARSE_INCOMPLETE); // Incomplete request, part of body is missing
		tmp.setBody(_unparsedBuffer.substr(parsedBytes, contentLength));
		parsedBytes += contentLength;
	}
	catch(std::exception& e)
	{
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR); // std::stoul threw a  error
	}
	return (PARSE_SUCCESS);
}

//!! Implement proper whitespace handling
eParseResult HttpRequestParser::parseRequestBody(HttpRequest& tmp, size_t& parsedBytes)
{
	VectorPairString contentLengthHeaders = tmp.searchHeaders("Content-Length");
	VectorPairString transferEncodingHeaders = tmp.searchHeaders("Transfer-Encoding");
	if (!contentLengthHeaders.empty() && !transferEncodingHeaders.empty())
		return (parseContentLengthAndTransferEncoding(tmp, contentLengthHeaders, transferEncodingHeaders, parsedBytes));
	if (!transferEncodingHeaders.empty())
		return (parseTransferEncoding(tmp, transferEncodingHeaders, parsedBytes));
	if (!contentLengthHeaders.empty())
		return (parseContentLength(tmp, contentLengthHeaders, parsedBytes));
	return (PARSE_SUCCESS); // if no body, the request is still valid
}

eParseResult HttpRequestParser::parseRequest()
{
	eParseResult result = PARSE_INCOMPLETE;
	resetParserState();
	if (_unparsedBuffer.empty())
		return (result);
	size_t parsedBytes = 0;
	HttpRequest tmp;
	result = parseRequestLineAndHeaders(tmp, parsedBytes);
	if (result != PARSE_SUCCESS)
		return(result);
	result = parseRequestBody(tmp, parsedBytes);
	if (result == PARSE_SUCCESS)
	{
		saveRequestBuffer(parsedBytes);
		_parsedRequest = tmp;
		removeParsedBytes(parsedBytes);
	}
	return (result);
}

void HttpRequestParser::appendUnparsedBuffer(const std::string& nextBuffer)
{
	_unparsedBuffer += nextBuffer;
}

const std::string& HttpRequestParser::getUnparsedBuffer() const
{
	return (_unparsedBuffer);
}

const std::string& HttpRequestParser::getRequestBuffer() const
{
	return (_requestBuffer);
}

const HttpRequest& HttpRequestParser::getParsedRequest() const
{
	return (_parsedRequest);
}

int HttpRequestParser::getErrorStatusCode() const
{
	return (_errorStatusCode);
}