/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequestParser.cpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 15:14:12 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/03 17:56:33 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpRequestParser.hpp"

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

void parseRequestLine(std::string requestLine, HttpRequest& tmp)
{
	tmp.setMethod(requestLine.substr(0, requestLine.find(" ")));
	requestLine.erase(0, requestLine.find(" ") + 1);
	tmp.setRequestTarget(requestLine.substr(0, requestLine.find(" ")));
	requestLine.erase(0, requestLine.find(" ") + 1);
	tmp.setHttpVersion(requestLine);
}
void parseHeaders(std::string headers, HttpRequest& tmp)
{
	while (!headers.empty())
	{
		std::string headerLine = headers.substr(0, headers.find("\r\n"));
		headers.erase(0, headers.find("\r\n") + 2);
		std::string headerName = headerLine.substr(0, headerLine.find(":"));
		std::string headerValue = headerLine.substr(headerLine.find(":") + 2);
		tmp.addHeader(PairString(headerName, headerValue));
	}
}

int HttpRequestParser::parseRequestLineAndHeaders(HttpRequest& tmp, size_t& parsedBytes)
{
	size_t headerEnd = _unparsedBuffer.find("\r\n\r\n");

	if (headerEnd == std::string::npos)
		return (EXIT_FAILURE); // Incomplete request, headers not fully received
	parsedBytes = headerEnd + 4; //including the \r\n\r\n
	size_t requestLineEnd = _unparsedBuffer.find("\r\n");
	std::string requestLine = _unparsedBuffer.substr(0, requestLineEnd); //not including \r\n
	parseRequestLine(requestLine, tmp);
	std::string headers = _unparsedBuffer.substr(requestLineEnd + 2, headerEnd - requestLineEnd - 2); // not including \r\n\r\n
	parseHeaders(headers, tmp);
	return (EXIT_SUCCESS);
}

/*
		PARSE_INCOMPLETE:
			No request is saved.
			_unparsedBuffer remains unchanged.
		PARSE_ERROR:
			No request is saved.
			_unparsedBuffer remains unchanged.
			Sets _errorStatusCode to the appropriate HTTP status code.
*/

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
			return (PARSE_ERROR); //invalid value for Content-Length e.g. 10abc
		if (contentLengthHeaders.size() > 1)
		{
			for (const auto& h : contentLengthHeaders) //check for multiple content length headers. If dupes (same values), no error
			{
				if (contentLength != std::stoul(h.second, &pos))
					return (PARSE_ERROR); // conflicting Content-Lengths
				if (pos != h.second.size())
					return (PARSE_ERROR); //invalid value for Content-Lenghth e.g. 10abc
			}
		}
		if (contentLength > _unparsedBuffer.size() - parsedBytes)
			return (PARSE_INCOMPLETE); // Incomplete request, part of body is missing
		tmp.setBody(_unparsedBuffer.substr(parsedBytes, contentLength));
		parsedBytes += contentLength;
	}
	catch(std::exception& e)
	{
		return (PARSE_ERROR); // std::stoul threw a  error
	}
	return (PARSE_SUCCESS);
}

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
	if (parseRequestLineAndHeaders(tmp, parsedBytes) == EXIT_FAILURE)
		return(PARSE_INCOMPLETE);
	result = parseRequestBody(tmp, parsedBytes);
	if (result == PARSE_SUCCESS)
	{
		saveRequestBuffer(parsedBytes);
		_parsedRequest = tmp;
		removeParsedBytes(parsedBytes);
	}
	else if (result == PARSE_ERROR)
	{
		_errorStatusCode = STATUS_BAD_REQUEST;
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