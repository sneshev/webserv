/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpHandler.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 17:59:20 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/28 17:20:59 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpHandler.hpp"
#include "http/HttpRequest.hpp"
#include "Router.hpp"
#include "config/ServerConfig.hpp"
#include "utils/StringUtils.hpp"
#include <fstream>
#include <filesystem>
#include <sstream>
#include <vector>
#include <algorithm>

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
		case STATUS_CREATED:
			return ("Created");
		case STATUS_NO_CONTENT:
			return ("No Content");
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
		case STATUS_UNSUPPORTED_MEDIA_TYPE:
			return ("Unsupported Media Type");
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

std::string getContentTypeFromFilename(const std::string& fileName)
{
	size_t pos = fileName.find_last_of(".");
	if (pos == std::string::npos)
		return ("text/plain");

	std::string extension = fileName.substr(pos + 1);
	if (isEqualIgnoreCase(extension, "html") || isEqualIgnoreCase(extension, "htm"))
		return ("text/html");
	if (isEqualIgnoreCase(extension, "txt"))
		return ("text/plain");
	if (isEqualIgnoreCase(extension, "png"))
		return ("image/png");
	if (isEqualIgnoreCase(extension, "css"))
		return ("text/css");
	if (isEqualIgnoreCase(extension, "js"))
		return ("application/javascript");
	if (isEqualIgnoreCase(extension, "json"))
		return ("application/json");
	return ("application/octet-stream");
}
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

void HttpHandler::setContentTypeHeader(const std::string& type)
{
	_response.addHeader(PairString("Content-Type", type));
}


eStatusCode HttpHandler::handleGet(const HttpRequest& request)
{
	Router::RouterResult result = Router::resolveGetPath(request.getPath(), _config);
	if (result.status != Router::ResolveStatus::Success)
		return (convertStatusCode(result.status));

	//if is CGI enabled
		//send info to cgi handler
		//turn cgi response to HttpResponse
	//else

	//!test
	std::cout << "Request URI: " << request.getRequestTarget() << std::endl;
	std::cout << "Selected location: " << result.location->getPath() << std::endl;
	std::cout << "Location root: " << _config.getRoot() << std::endl;
	std::cout << "Location index: " << _config.getIndex() << std::endl;
	std::cout << "IsAutoindexOn: " << _config.getAutoIndex() << std::endl;
	std::cout << "Resolved filesystem path: " << result.path << std::endl;

	std::ifstream pageFile(result.path);
	if (!pageFile)
		return (STATUS_INTERNAL_SERVER_ERROR);
	std::stringstream buffer;
	buffer << pageFile.rdbuf();
	_response.setBody(buffer.str());
	setContentTypeHeader(getContentTypeFromFilename(result.path));
	return (STATUS_OK);
}

std::vector<std::string> splitBySemicolon(std::string str)
{
	std::vector<std::string> ret;
	size_t start = 0;
	bool inQuotes = false;
	std::string parameter;
	for (size_t i = 0; i < str.size(); ++i)
	{
		if (str[i] == '"')
			inQuotes = !inQuotes;

		if (str[i] == ';' && !inQuotes)
		{
			parameter = str.substr(start, i - start);
			ret.push_back(trimString(parameter, " \t"));
			start = i + 1;
		}
	}
	parameter = str.substr(start);
	ret.push_back(trimString(parameter, " \t"));
	return (ret);
}


std::string getBoundary(const std::string& type)
{
	std::string boundary;
	std::vector<std::string> parameters = splitBySemicolon(type);

	if (parameters.size() < 2)
		return ("");
	if (isEqualIgnoreCase(parameters.at(0), "multipart/form-data"))
		return ("");

	std::string prefix = "boundary=";
	int countBoundary = 0;
	for (const auto& p : parameters)
	{
		if (stringStartsWith(toLowerCaseStr(p), prefix))
		{
			size_t pos = prefix.size();
			boundary = p.substr(pos);
			if (boundary.size() > 2 && boundary.front() == '"' && boundary.back() == '"')
				boundary = boundary.substr(1, boundary.size() - 2);
			if (boundary.find('"') != std::string::npos)
				return ("");
			if (boundary.empty() || boundary.size() > 70)
				return ("");
			countBoundary++;
		}
		if (countBoundary > 1)
			return ("");
		if (p.empty())
			return ("");
	}
	return (boundary);
}

//! unfinished
eStatusCode HttpHandler::handlePostMultiPart(const HttpRequest& request, std::string boundary)
{
	if (boundary.empty())
		return (STATUS_BAD_REQUEST);

	std::vector<FormData> forms;

	std::string delim = "--" + boundary;
	std::string final = delim + "--";
	std::string body = request.getBody();
	std::string headers;

	size_t pos = body.find(delim + "\r\n");
	headers = body.substr(0, pos);
	if (pos != std::string::npos)
		pos += delim.size() + 2;
	else
		return (STATUS_BAD_REQUEST);
	body = body.substr(pos);

	return (STATUS_CREATED);
}


eStatusCode HttpHandler::handlePostByContentType(const HttpRequest& request, const Router::RouterResult& result)
{
	VectorPairString contentType = request.searchHeaders("Content-Type");
	std::string type = "application/octet-stream";
	if (!contentType.empty())
		type = contentType.at(0).second;

	if (isEqualIgnoreCase(type, "application/octet-stream"))
	{
		std::ofstream newFile(result.path);
		if (!newFile.is_open())
			return (STATUS_INTERNAL_SERVER_ERROR);

		newFile << request.getBody();
		if (!newFile.good())
			return (STATUS_INTERNAL_SERVER_ERROR);
		_response.addHeader(PairString("Location", request.getPath()));
		return (STATUS_CREATED);
	}
	if (stringStartsWith(toLowerCaseStr(type), "multipart/form-data"))
	{
		handlePostMultiPart(request, getBoundary(type));
		return (STATUS_CREATED);
	}
	else
		return (STATUS_UNSUPPORTED_MEDIA_TYPE);
}
eStatusCode HttpHandler::handlePost(const HttpRequest& request)
{
	Router::RouterResult result = Router::resolvePostPath(request.getPath(), _config);
	if (result.status != Router::ResolveStatus::Success)
		return (convertStatusCode(result.status));
	if (std::filesystem::exists(result.path))
		return (STATUS_CONFLICT);
	if (request.getBody().size() > _config.getClientMaxBodySize())
		return (STATUS_CONTENT_TOO_LARGE);
	//if is CGI enabled
		//send info to cgi handler
		//turn cgi response to HttpResponse
	//else

	return (handlePostByContentType(request, result));
}

eStatusCode HttpHandler::handleDelete(const HttpRequest& request)
{
	Router::RouterResult result = Router::resolveDeletePath(request.getPath(), _config);
	if (result.status != Router::ResolveStatus::Success)
		return (convertStatusCode(result.status));

	std::error_code fileError;
	bool file_ret =  std::filesystem::remove(result.path, fileError);
	if (fileError == std::errc::permission_denied)
		return (STATUS_FORBIDDEN);
	else if (fileError)
		return (STATUS_INTERNAL_SERVER_ERROR);
	else if (!file_ret)
		return (STATUS_NOT_FOUND);
	return (STATUS_NO_CONTENT);
}

//! need to handle request headers
const HttpResponse& HttpHandler::handleRequest(const HttpRequest& request)
{
	_response.clearResponse();
	eStatusCode statusCode = STATUS_OK;

	if (request.getMethod() == "GET")
		statusCode = handleGet(request);
	else if (request.getMethod() == "POST")
		statusCode = handlePost(request);
	else if (request.getMethod() == "DELETE")
		statusCode = handleDelete(request);
	else
		return (createErrorResponse(STATUS_NOT_IMPLEMENTED, request));

	if (statusCode > STATUS_NO_CONTENT)
		return (createErrorResponse(statusCode, request));

	_response.setHttpVersion(request.getHttpVersion());
	_response.setStatusCode(statusCode);
	_response.setReasonPhrase(getReasonPhraseFromCode(statusCode));
	setConnectionHeaders(request, statusCode);

	return (_response);
}

void HttpHandler::setErrorBody(eStatusCode statusCode)
{
	setContentTypeHeader("text/html");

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