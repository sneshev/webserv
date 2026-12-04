/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpHandler.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/12/03 17:59:20 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/04 15:19:37 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpHandler.hpp"
#include "http/HttpRequest.hpp"

HttpHandler::HttpHandler(const ServerConfig& config) : _config(config)
{

}
HttpHandler::~HttpHandler()
{

}


std::string getReasonPhraseFromCode(int statusCode)
{
	switch (statusCode)
	{
		case 400:
			return ("Bad Request");
		default:
			return ("Internal Server Error");
	}
}

bool isMethodValid (const std::string& method)
{
	return (method == "GET" || method == "POST" || method == "DELETE");
}

//Handles request using one of the allowed methods: GET, POST, DELETE
//Adds default headers, set connection-related headers
// ensures response headers are consistent
// builds the response
//saves response to _response
const HttpResponse& HttpHandler::handleRequest(const HttpRequest& request)
{
	_response.clearResponse();
	if (!isMethodValid(request.getMethod()))
		return(createErrorResponse(STATUS_NOT_IMPLEMENTED, request));
	return (_response);
}


std::string getHttpVersionForResponse(const std::string& unparsedBuffer)
{
	size_t methodEnd = unparsedBuffer.find(" ");
	if (methodEnd == std::string::npos)
		return("HTTP/1.1");
	size_t targetEnd = unparsedBuffer.find(" ", methodEnd + 1);
	if (targetEnd == std::string::npos)
		return("HTTP/1.1");
	std::string httpVersion = unparsedBuffer.substr(0, unparsedBuffer.find(" ", targetEnd + 1));
	if (httpVersion == "HTTP/1.1" || httpVersion == "HTTP/1.0")
		return (httpVersion);
	return ("HTTP/1.1");
}

const HttpResponse& HttpHandler::createErrorResponse(int statusCode)
{
	_response.clearResponse();
	_response.setHttpVersion( "HTTP/1.1");
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	_response.addHeader(PairString("Content-Length", "0"));
	_response.addHeader(PairString("Connection", "close"));
	return(_response);
}

const HttpResponse& HttpHandler::createErrorResponse(int statusCode, const std::string& unparsedBuffer)
{
	_response.clearResponse();
	_response.setHttpVersion(getHttpVersionForResponse(unparsedBuffer));
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	_response.addHeader(PairString("Content-Length", "0"));
	_response.addHeader(PairString("Connection", "close"));
	return(_response);
}

const HttpResponse& HttpHandler::createErrorResponse(int statusCode, const HttpRequest& request)
{
	_response.clearResponse();
	_response.setHttpVersion(request.getHttpVersion());
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	_response.addHeader(PairString("Content-Length", "0"));
	_response.addHeader(PairString("Connection", "close"));
	return(_response);
}