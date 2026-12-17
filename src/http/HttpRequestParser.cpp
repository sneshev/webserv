/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequestParser.cpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 15:14:12 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/17 16:11:06 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpRequestParser.hpp"
#include <sstream>
#include <iostream>
#include <algorithm>
#include "utils/StringUtils.hpp"
#include <cstdint>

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
	std::stringstream hostnameStream(hostname);
	std::string group;
	while (std::getline(hostnameStream, group, ':')) //groups are separated by colons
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

	std::stringstream hostnameStream(hostname);
	std::string group;
	int countGroups = 0;

	while (std::getline(hostnameStream, group, '.'))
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
	return (value > 0);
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

	std::stringstream hostnameStream(nameWithoutTrailingDot);
	std::string label;
	while (std::getline(hostnameStream, label, '.'))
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
void parseOriginForm(const std::string& str, HttpRequest& tmp)
{
	size_t pos = str.find("?");
	if (pos != std::string::npos)
	{
		tmp.setPath(str.substr(0, pos));
		tmp.setQuery(str.substr(pos + 1)); //skip '?'
	}
	else
	{
		tmp.setPath(str);
		tmp.setQuery("");
	}
}

bool isValidPath(const std::string& path)
{
	if (path.empty())
		return (false);
	if (path.find_first_of("?#") != std::string::npos)
		return (false);
	return (true);
}
bool isValidQuery(const std::string& query)
{
	if (query.empty()) // query can be empty
		return (true);
	return (true);
}

eStatusCode isValidAuthority(const std::string& authority)
{
	if (authority.empty())
		return (STATUS_BAD_REQUEST);
	if (authority.find("@") != std::string::npos)
		return (STATUS_NOT_IMPLEMENTED); // userinfo is not allowed in authority for this parser
	if (!isValidHostValue(authority))
		return (STATUS_BAD_REQUEST);
	return (STATUS_DEFAULT);
}

bool isValidScheme(const std::string& scheme)
{
	if (scheme.empty())
		return (false);
	if (!isEqualIgnoreCase(scheme, "http") && !isEqualIgnoreCase(scheme, "https"))
		return (false);
	return (true);
}

eStatusCode parseAbsoluteForm(const std::string& str, HttpRequest& tmp)
{

	size_t schemeEnd = str.find("://");
	std::string scheme = str.substr(0, schemeEnd);
	if (!isValidScheme(scheme))
		return (STATUS_BAD_REQUEST);
	size_t authorityStart = schemeEnd + 3; // skip "://"
	size_t authorityEnd = str.find_first_of("/?", authorityStart);
	if (authorityEnd == std::string::npos)
		authorityEnd = str.size();
	std::string authority = str.substr(authorityStart, authorityEnd - authorityStart); //
	eStatusCode status = isValidAuthority(authority);
	if (status != STATUS_DEFAULT)
		return (status);
	std::string pathQuery = str.substr(authorityEnd);
	if (!pathQuery.empty())
		parseOriginForm(pathQuery, tmp);
	if (tmp.getPath().empty())
		tmp.setPath("/");
	return (STATUS_DEFAULT);
}
bool isValidRequestTarget(const std::string& requestTarget)
{
	if (requestTarget.empty() || requestTarget.size() > MAX_REQUEST_TARGET_SIZE)
		return (false);
	std::string allowedCharacters = "-._~!$&'()*+,;=:@/?%[]";
	int hexCount = 0;
	for (unsigned char r : requestTarget)
	{
		if (hexCount)
		{
			if (!isxdigit(r))
				return (false);
			hexCount--;
			continue;
		}
		if (isalnum(r))
			continue;
		if (r == '%')
		{
			hexCount = 2;
			continue;
		}
		if (allowedCharacters.find(r) == std::string::npos) // if not alnum or hex and not in allowed characters
			return (false);
	}
	if (hexCount)
		return (false);
	return (true);

}

eStatusCode parseAuthorityForm(const std::string& str, HttpRequest& tmp)
{
	if (str.empty() || tmp.getMethod() != "CONNECT")
		return (STATUS_BAD_REQUEST);
	size_t pos = str.find(":");
	if (pos == std::string::npos)
		return (STATUS_BAD_REQUEST);
	std::string host = str.substr(0, pos);
	std::string port = str.substr(pos + 1);

	if (!isValidHostValue(host))
		return (STATUS_BAD_REQUEST);
	return (STATUS_DEFAULT);
}

eStatusCode parseRequestTarget(const std::string& requestTarget, HttpRequest& tmp)
{
	eStatusCode status = STATUS_DEFAULT;
	if (!isValidRequestTarget(requestTarget))
		return (STATUS_BAD_REQUEST);
	if (requestTarget.find("/") == 0) //origin form
		parseOriginForm(requestTarget, tmp);
	else if (requestTarget.find("://") != std::string::npos) // absolute form
	{
		status = parseAbsoluteForm(requestTarget, tmp);
	}
	else if (requestTarget == "*" && tmp.getMethod() == "OPTIONS") //asterisk form
	{
		tmp.setPath("*");
		tmp.setQuery("");
	}
	else
		status = parseAuthorityForm(requestTarget, tmp);
	return (status);
}

eStatusCode parseRequestLine(std::string requestLine, HttpRequest& tmp)
{

	eStatusCode status;
	if (requestLine.empty())
		return(STATUS_BAD_REQUEST);
	if (requestLine.size() > MAX_REQUEST_LINE_SIZE)
		return (STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE);
	tmp.setMethod(requestLine.substr(0, requestLine.find(" ")));
	requestLine.erase(0, requestLine.find(" ") + 1);
	if (!isValidMethod(tmp.getMethod()) || requestLine.empty())
		return (STATUS_BAD_REQUEST);
	tmp.setRequestTarget(requestLine.substr(0, requestLine.find(" ")));
	status = parseRequestTarget(tmp.getRequestTarget(), tmp);
	if (status != STATUS_DEFAULT)
		return (status);
	requestLine.erase(0, requestLine.find(" ") + 1);
	if (requestLine.empty())
		return (STATUS_BAD_REQUEST);
	tmp.setHttpVersion(requestLine);
	return (checkHttpVersion(tmp.getHttpVersion()));
}

bool isValidHttpToken(const std::string& token)
{
	if (token.empty())
		return (false);

	std::string allowedCharacters = "!#$%&'*+-.^_`|~";

	for (unsigned char h : token)
	{
		if (!std::isalnum(h) &&
				allowedCharacters.find(h) == std::string::npos)
			return (false);
	}
	return (true);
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

bool isValidHeaderValue(const std::string& headerValue)
{
	for (unsigned char h : headerValue)
	{
		if ((h < 32 && h != '\t') || h == 127) // space(32) and tab are allowed. h > 127 also allowed
			return (false);
	}
	return(true);
}

bool areValidHeaders(const HttpRequest& tmp)
{
	if (!isValidHost(tmp))
		return (false);
	VectorPairString allHeaders = tmp.getAllHeaders();
	for (const auto& a : allHeaders)
	{
		if (a.second.empty())
			continue;
		if (!isValidHeaderValue(a.second))
			return (false);
	}
	return (true);
}
eStatusCode parseHeaders(const std::string& headers, HttpRequest& tmp)
{
	if (headers.size() > MAX_HEADER_SIZE)
		return (STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE);
	std::string remainingHeaders = headers;
	int countHeaders = 0;
	while (!remainingHeaders.empty())
	{
		size_t headerLineEnd = remainingHeaders.find("\r\n");
		if (headerLineEnd == std::string::npos)
			return(STATUS_BAD_REQUEST);
		if (headerLineEnd > MAX_HEADER_LINE_SIZE)
			return (STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE);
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
		if (!isValidHttpToken(headerName))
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
		countHeaders++;
		if (countHeaders > MAX_HEADER_COUNT)
			return (STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE);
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
	if (headerEnd == requestLineEnd)
	{
		if (tmp.getHttpVersion() == "HTTP/1.0")
			return(PARSE_SUCCESS);
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR);
	}
	size_t headersSize = headerEnd - requestLineEnd;
	std::string headers = _unparsedBuffer.substr(requestLineEnd + 2, headersSize);
	_errorStatusCode = parseHeaders(headers, tmp);
	if (_errorStatusCode != STATUS_DEFAULT)
		return (PARSE_ERROR);
	return (PARSE_SUCCESS);
}

bool HttpRequestParser::isValidTransferEncodingToken(const std::string& token)
{
	if (token.empty())
		return (false);
	std::vector<std::string> unsupported = {"gzip", "deflate", "compress", "identity"};
	for (const std::string& u : unsupported)
	{
		if (isEqualIgnoreCase(token, u))
		{
			_errorStatusCode = STATUS_NOT_IMPLEMENTED;
			return (false);
		}
	}
	std::string validChars = "!#$%&'*+-.^_`|~";
	for (unsigned char t: token)
	{
		if (!isalnum(t) && validChars.find(t) == std::string::npos)
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (false);
		}
	}
	return true;
}

std::string getChunkExtension(const std::string& chunkSizeLine)
{
	size_t pos = chunkSizeLine.find(';'); // find the position of the first semicolon
	if (pos == std::string::npos)
		return ""; // no chunk extension
	return chunkSizeLine.substr(pos + 1); // return the chunk extension part
}
//returns false in case of invalid hex or overflow
bool hexStrToDec(const std::string& hexStr, size_t& dec)
{
	if (hexStr.empty())
		return (false);

	dec = 0;
	std::string str = toLowerCaseStr(hexStr);
	for (const char s : str)
	{
		size_t value;
		if (s >= '0' && s <= '9')
			value = s - '0';
		else if (s >= 'a' && s <= 'f')
			value = s - 'a' + 10;
		else
			return (false); // invalid hex character
		if (dec > (SIZE_MAX - value) / 16)
			return (false);
		dec = dec * 16 + value;
	}
	return (true);
}
bool isValidQuotedString(const std::string& str)
{
	if (str.size() < 2 || str.front() != '"' ||
		str.back() != '"')
		return (false);

	bool escape = false;
	std::string content = str.substr(1, str.size() - 2); // remove the surrounding quotes
	for (unsigned char c : content)
	{
		if (escape)
		{
			if ((c < 32 && c != '\t') || c == 127) // space(32) and tab are allowed. c > 127 also allowed
				return (false);
			escape = false;
		}
		else if (c == '\\')
			escape = true;
		else if (c == '"')
			return (false);
		else if (c != '\t' && c != ' ' &&
			c != '!' && (c < '#' || c > '[') &&
			(c < ']' || c > '~') && c < 128)
			return (false);
	}
	if (escape)
		return (false);
	return (true);
}

bool isValidExtension(const std::string& extension)
{
	size_t pos = extension.find('=');
	if (pos == std::string::npos)
	{
		if (!isValidHttpToken(trimString(extension, " \t")))
			return (false)	;
	}
	else
	{
		std::string name = trimString(extension.substr(0, pos), " \t");
		std::string value = trimString(extension.substr(pos + 1), " \t");
		if (name.empty() || value.empty())
			return (false);
		if (!isValidHttpToken(name))
			return (false);
		if (value.front() == '"')
			return (isValidQuotedString(value));
		return (isValidHttpToken(value));
	}
	return (true);
}

bool isValidChunkExtension(const std::string& chunkExtension)
{
	if (chunkExtension.empty())
		return (true);
	std::string extension;
	bool inQuotes = false;
	for (char c : chunkExtension)
	{
		if (c == '"')
			inQuotes = !inQuotes;
		if (!inQuotes && c == ';')
		{
			if (!isValidExtension(trimString(extension, " \t")))
				return (false);
			extension.clear(); // start a new extension after semicolon
		}
		extension += c;
	}
	if (!extension.empty())
	{
		if (!isValidExtension(trimString(extension, " \t")))
				return (false);
	}
	return (true);
}
bool isValidTrailerFieldName(const std::string& name)
{
	if (name.empty())
		return (false);


	std::vector<std::string> invalidNames =
		{
			"Content-Length",
			"Transfer-Encoding",
			"Host",
			"Connection",
			"Deflate",
			"Compress",
			"Identity",
			"Trailer",
			"Keep-Alive",
			"TE",
			"Upgrade",
			"Authorization",
			"Proxy-Authorization",
			"Proxy-Authenticate",
			"WWW-Authenticate",
			"Content-Type",
			"Content-Encoding",
			"Content-Range",
			"Expect",
			"Cache-Control",
			"Max-Forwards"
		};

	for (const auto& n : invalidNames)
	{
		if (isEqualIgnoreCase(name, n))
			return (false);
	}
	return (isValidHttpToken(name));
}
// ! Check and reorganize
eParseResult HttpRequestParser::parseTransferEncoding(HttpRequest &tmp,
	const VectorPairString& transferEncodingHeaders,
	size_t& parsedBytes)
{
	if (tmp.getHttpVersion() != "HTTP/1.1")
	{
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR);
	}
	std::stringstream valueStream;
	std::vector<std::string> tokens;
	std::string tokenStr;
	int countChunked = 0;
	for (const auto& t : transferEncodingHeaders)
	{
		valueStream.clear(); // clear error flags from stream
		valueStream.str(t.second);
		if (t.second.empty())
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		if (t.second.at(0) == ',' || t.second.at(t.second.size() - 1) == ',')
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		while (std::getline(valueStream, tokenStr, ','))
		{
			tokenStr = trimString(tokenStr, " \t"); // trim leading and trailing whitespace
			if (tokenStr.empty())
			{
				_errorStatusCode = STATUS_BAD_REQUEST;
				return (PARSE_ERROR);
			}
			if (isEqualIgnoreCase(tokenStr, "chunked"))
				countChunked++;
			tokens.push_back(tokenStr);
		};
	}
	if (tokens.empty() || countChunked > 1)
	{
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR);
	}
	if (countChunked == 1 && !isEqualIgnoreCase(tokens.back(), "chunked"))
	{
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR);
	}
	for (const auto& t :tokens)
	{
		if (!isValidTransferEncodingToken(t))
			return (PARSE_ERROR);
	}
	size_t pos = _unparsedBuffer.find("\r\n\r\n", parsedBytes); // find end of encoded body
	if (pos == std::string::npos)
		return (PARSE_INCOMPLETE);
	pos += 4; // move past the "\r\n\r\n" after headers
	std::string encodedBody = _unparsedBuffer.substr(parsedBytes, pos - parsedBytes);
	parsedBytes = pos;
	std::string body;
	size_t totalDecodedSize = 0;
	while (!encodedBody.empty())
	{
		size_t pos = encodedBody.find("\r\n");
		if (pos == std::string::npos)
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		std::string sizeLine = encodedBody.substr(0, pos);
		pos += 2; // move past the "\r\n" after the size line
		std::string extension = getChunkExtension(sizeLine);
		if (!isValidChunkExtension(extension))
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		sizeLine = sizeLine.substr(0, sizeLine.find(';')); // remove the chunk extension before converting to size
		size_t chunkSize = 0;
		if (!hexStrToDec(sizeLine, chunkSize))
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		if (chunkSize == 0)
		{
			encodedBody = encodedBody.substr(pos); // remove the zero-sized chunk line
			break; //  end of body
		}
		std::string chunkData = encodedBody.substr(pos, chunkSize);
		if (chunkData.size() != chunkSize)
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		encodedBody = encodedBody.substr(pos + chunkSize); // remove the chunk data from the encoded body
		if (encodedBody.substr(0, 2) != "\r\n")
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		encodedBody = encodedBody.substr(2); // remove the trailing "\r\n"
		if (MAX_TRANSFER_ENCODING_SIZE - totalDecodedSize < chunkSize)
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		totalDecodedSize += chunkSize;
		body += chunkData;
	}
	tmp.setBody(body);
	int countTrailers = 0;
	while (!encodedBody.empty()) //parse rest, including trailers
	{
		size_t pos = encodedBody.find("\r\n");
		if (pos == 0)
		{
			encodedBody = encodedBody.substr(2);
			break;
		}
		if (pos == std::string::npos)
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		std::string trailer = encodedBody.substr(0, pos);
		if (trailer[0] == ' ' || trailer[0] == '\t')
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		encodedBody = encodedBody.substr(pos + 2); // remove the trailer line and "\r\n"
		// parse the trailer line as a header
		size_t posColon = trailer.find(':');
		if (posColon == std::string::npos)
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		std::string name = trailer.substr(0, posColon);
		std::string value = trailer.substr(posColon + 1);
		if (!isValidTrailerFieldName(name) || !isValidHeaderValue(value))
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		if (countTrailers >= MAX_TRAILER_SIZE)
		{
			_errorStatusCode = STATUS_BAD_REQUEST;
			return (PARSE_ERROR);
		}
		countTrailers++;
		tmp.addTrailer(PairString(name, value));
	}
	if (encodedBody.empty() == false)
	{
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR);
	}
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
		if (contentLength > MAX_BODY_SIZE)
		{
			_errorStatusCode = STATUS_CONTENT_TOO_LARGE;
			return (PARSE_ERROR);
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

eParseResult HttpRequestParser::parseRequestBody(HttpRequest& tmp, size_t& parsedBytes)
{
	VectorPairString contentLengthHeaders = tmp.searchHeaders("Content-Length");
	VectorPairString transferEncodingHeaders = tmp.searchHeaders("Transfer-Encoding");
	if (!contentLengthHeaders.empty() && !transferEncodingHeaders.empty())
	{
		_errorStatusCode = STATUS_BAD_REQUEST;
		return (PARSE_ERROR);
	}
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
	if (_errorStatusCode != STATUS_DEFAULT)
		return (PARSE_ERROR);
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