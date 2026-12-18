/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpHandler.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/12/03 17:59:20 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/18 17:55:42 by yaepark       ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpHandler.hpp"
#include "http/HttpRequest.hpp"
#include "Router.hpp"
#include "config/ServerConfig.hpp"
#include <fstream>
#include <filesystem>
#include <sstream>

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
		case STATUS_OK:
			return ("OK");
		case STATUS_BAD_REQUEST:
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
	if (request.getMethod() == "GET")
	{
		Router::RouterResult result = Router::resolveGetPath(request.getPath(), _config);
		if (result.status != Router::ResolveStatus::Success)
		{
			//handle error
		}
		else
		{

			std::ifstream pageFile(result.path);
			if (!pageFile)
			{
				std::cerr << "HttpHandler::setErrorBody std::ifstream fail" ;
				_response.setBody("<!-- error 500 -->");
			}
			else
			{
				std::stringstream buffer;
				buffer << pageFile.rdbuf();
				_response.setBody(buffer.str());
			}
		}
	}
	_response.setHttpVersion(request.getHttpVersion());
	_response.setStatusCode(STATUS_OK);
	_response.setReasonPhrase(getReasonPhraseFromCode(STATUS_OK));
	_response.addHeader(PairString("Content-Type", "text/html"));
	_response.addHeader(PairString("Connection", "close"));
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
//! check how to grab correct error file
void HttpHandler::setErrorBody(int statusCode)
{
	const std::map<std::uint16_t, std::filesystem::path>& pages = _config.getErrorPages();
	const auto page =
		pages.find(static_cast<std::uint16_t>(statusCode));
	std::filesystem::path pagePath;
	if (page == pages.end())
	{
		_response.setBody("<!-- error 500 -->");
		return ;
	}
	else
		pagePath = page->second;
	std::ifstream pageFile(pagePath);
	if (!pageFile)
	{
		std::cerr << "HttpHandler::setErrorBody std::ifstream fail" ;
		_response.setBody("<!-- error 500 -->");
		return ;
	}
	std::stringstream buffer;
	buffer << pageFile.rdbuf();
	_response.setBody(buffer.str());
}

const HttpResponse& HttpHandler::createErrorResponse(int statusCode, const std::string& unparsedBuffer)
{
	_response.clearResponse();
	_response.setHttpVersion(getHttpVersionForResponse(unparsedBuffer));
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	_response.addHeader(PairString("Connection", "close"));
	setErrorBody(statusCode);
	return(_response);
}

const HttpResponse& HttpHandler::createErrorResponse(int statusCode, const HttpRequest& request)
{
	_response.clearResponse();
	_response.setHttpVersion(request.getHttpVersion());
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	_response.addHeader(PairString("Connection", "close"));
	setErrorBody(statusCode);
	return(_response);
}