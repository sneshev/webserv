/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpHandler.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 17:59:20 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/21 14:21:32 by yaepark          ###   ########.fr       */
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

std::string getReasonPhraseFromCode(eStatusCode statusCode)
{
	switch (statusCode)
	{
		case STATUS_OK:
			return ("OK");
		case STATUS_BAD_REQUEST:
			return ("Bad Request");
		case STATUS_UNAUTHORIZED_ERROR:
			return ("Unauthorized Error");
		case STATUS_FORBIDDEN:
			return ("Forbidden");
		case STATUS_NOT_FOUND:
			return ("Not Found");
		case STATUS_METHOD_NOT_ALLOWED:
			return ("Method Not Allowed");
		case STATUS_CONFLICT:
			return ("Conflict");
		case STATUS_LENGTH_REQUIRED:
			return ("Length Required");
		case STATUS_CONTENT_TOO_LARGE:
			return ("Content Too Large");
		case STATUS_URI_TOO_LONG:
			return ("URI Too Long");
		case STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE:
			return ("Request Header Fields Too Large");
		case STATUS_INTERNAL_SERVER_ERROR:
			return ("Internal Server Error");
		case STATUS_NOT_IMPLEMENTED:
			return ("Not Implemented");
		case STATUS_HTTP_VERSION_NOT_SUPPORTED:
			return ("HTTP Version Not Supported");
		default:
			return ("Internal Server Error");
	}
}

eStatusCode convertStatusCode(Router::ResolveStatus status)
{
	switch (status)
	{
		case Router::ResolveStatus::Success:
			return (STATUS_OK);
		case Router::ResolveStatus::BadUri:
			return (STATUS_NOT_FOUND);
		case Router::ResolveStatus::LocationNotFound:
			return (STATUS_NOT_FOUND);
		case Router::ResolveStatus::LocationError:
			return (STATUS_NOT_FOUND);
		case Router::ResolveStatus::MethodNotAllowed:
			return (STATUS_METHOD_NOT_ALLOWED);
		case Router::ResolveStatus::Forbidden:
			return (STATUS_FORBIDDEN);
		case Router::ResolveStatus::FileAlreadyExists:
			return (STATUS_CONFLICT);
		case Router::ResolveStatus::FileDoesNotExist:
			return (STATUS_NOT_FOUND);
		case Router::ResolveStatus::InternalError:
			return (STATUS_INTERNAL_SERVER_ERROR);

		default:
			return (STATUS_INTERNAL_SERVER_ERROR);
	}
}

bool isMethodValid (const std::string& method)
{
	return (method == "GET" || method == "POST" || method == "DELETE");
}

bool shouldCloseConnection(const HttpRequest& request, eStatusCode statusCode)
{
   std::vector<eStatusCode> errorClose = {
		STATUS_BAD_REQUEST,
		STATUS_CONTENT_TOO_LARGE,
		STATUS_NOT_IMPLEMENTED,
		STATUS_HTTP_VERSION_NOT_SUPPORTED,
		STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE,
		STATUS_URI_TOO_LONG
   };

   for (const auto& e : errorClose)
   {
	if (e == statusCode)
		return (true);
   }

	const VectorPairString& connectionHeaders = request.searchHeaders("Connection");
	if (connectionHeaders.size() > 1)
		return (true);

	if (!connectionHeaders.empty() && connectionHeaders.at(0).second == "close")
		return (true);

	if (request.getHttpVersion() == "HTTP/1.0")
	{
		if (connectionHeaders.empty() || connectionHeaders.at(0).second != "keep-alive")
			return (true);
	}
	return (false);
}


eStatusCode HttpHandler::handleGet(const HttpRequest& request)
{
	Router::RouterResult result = Router::resolveGetPath(request.getPath(), _config);
	if (result.status != Router::ResolveStatus::Success)
	{
		eStatusCode code = convertStatusCode(result.status);
		createErrorResponse(code, request);
		return (code);
	}
	else
	{

		std::ifstream pageFile(result.path);
		if (!pageFile)
		{
			std::cerr << "HttpHandler::handleGet std::ifstream fail" ;
			_response.setBody("<!-- error 500 -->");
		}
		else
		{
			std::stringstream buffer;
			buffer << pageFile.rdbuf();
			_response.setBody(buffer.str());
		}
	}
	return (STATUS_OK);
}

//handles request headers
//Handles request using one of the allowed methods: GET, POST, DELETE
//Adds default headers, set connection-related headers
// ensures response headers are consistent
// build and save to _response

void HttpHandler::setConnectionHeaders(const HttpRequest& request, eStatusCode statusCode)
{
	if (shouldCloseConnection(request, statusCode))
		_response.addHeader(PairString("Connection", "close"));
	else
	{
		if (request.getHttpVersion() == "HTTP/1.0")
			_response.addHeader(PairString("Connection", "keep-alive"));
	}
}

const HttpResponse& HttpHandler::handleRequest(const HttpRequest& request)
{
	_response.clearResponse();
	eStatusCode statusCode = STATUS_OK;
	if (!isMethodValid(request.getMethod()))
		return(createErrorResponse(STATUS_NOT_IMPLEMENTED, request));
	if (request.getMethod() == "GET")
	{
		statusCode = handleGet(request);
	}
	_response.setHttpVersion(request.getHttpVersion());
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	_response.addHeader(PairString("Content-Type", "text/html"));
	setConnectionHeaders(request, statusCode);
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

void HttpHandler::setErrorBody(eStatusCode statusCode)
{
	const std::map<std::uint16_t, std::filesystem::path>& pages = _config.getErrorPages();
	const auto page =
		pages.find(static_cast<std::uint16_t>(statusCode));
	std::filesystem::path pagePath;
	if (page == pages.end())
	{
		std::string errorCodeStr = std::to_string(static_cast<std::uint16_t>(statusCode));
		_response.setBody("<!-- error " + errorCodeStr + " -->");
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

const HttpResponse& HttpHandler::createErrorResponse(eStatusCode statusCode, const std::string& unparsedBuffer)
{
	std::string httpVersion = getHttpVersionForResponse(unparsedBuffer);
	HttpRequest request;
	request.setHttpVersion(httpVersion);

	return(createErrorResponse(statusCode, request));
}

const HttpResponse& HttpHandler::createErrorResponse(eStatusCode statusCode, const HttpRequest& request)
{
	std::string httpVersion = request.getHttpVersion();
	_response.clearResponse();
	_response.setHttpVersion(httpVersion);
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	setConnectionHeaders(request, statusCode);
	setErrorBody(statusCode);
	return(_response);
}