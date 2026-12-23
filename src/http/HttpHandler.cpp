/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpHandler.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/12/03 17:59:20 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/23 15:02:03 by yaepark       ########   odam.nl         */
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

std::string getContentType(const std::string& fileName)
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

	//check if CGI is configured

	std::ifstream pageFile(result.path);
	if (!pageFile)
		return (STATUS_INTERNAL_SERVER_ERROR);
	std::stringstream buffer;
	buffer << pageFile.rdbuf();
	_response.setBody(buffer.str());
	setContentTypeHeader(getContentType(result.path));
	return (STATUS_OK);
}

// void addHeadersToEnvVariable(std::vector<std::string>& env, const HttpRequest& request)
// {
// 	const VectorPairString& contentType = request.searchHeaders("Content-Type");
// 	if (contentType.size() > 0)
// 		env.push_back("CONTENT_TYPE=" + contentType.at(0).second);

// 	if (!request.getBody().empty())
// 	{
// 		size_t bodyLen = request.getBody().size();
// 		env.push_back("CONTENT_LENGTH=" + bodyLen);
// 	}

// 	std::vector<std::string> skip =
// 	{
// 		"Content-Type",
// 		"Content-Length",
// 		"Transfer-Ecoding"
// 		"Connection",
// 		"Keep-Alive",
// 		"TE",
// 		"Trailer",
// 		"Upgrade",
// 		"Proxy-Authorization"
// 		"Proxy-Authenticate"
// 	};

// 	const VectorPairString& connection = request.searchHeaders("Connection");
// 	for (const auto& c : connection)
// 	{
// 		if (isEqualIgnoreCase(c.second, "keep-alive"))
// 			continue;
// 		if (isEqualIgnoreCase(c.second, "kill"))
// 			continue;
// 		if (c.second.find(",") == std::string::npos)
// 			skip.push_back(c.second);
// 		else
// 		{

// 		}
// 	}

// 	const VectorPairString& headers = request.getAllHeaders();
// 	for (const auto& h: headers)
// 	{
// 		if (std::find(skip.begin(), skip.end(), h.first) == skip.end())
// 			continue;
// 		std::string var("HTTP_" + toUpperCaseStr(h.first) + "=");
// 		var += toUpperCaseStr(h.second);
// 		std::replace(var.begin(), var.end(), '-', '_');
// 		env.push_back(var);
// 	}

// }

// std::vector<std::string> buildCgiEnv(const HttpRequest& request, Router::RouterResult result)
// {
// 	std::vector<std::string> env;

// 	env.push_back("REQUEST_METHOD=" + request.getMethod());
// 	env.push_back("QUERY_STRING=" + request.getQuery());
// 	env.push_back("SCRIPT_NAME=" + request.getPath()); //uri path
// 	env.push_back("SCRIPT_FILENAME=" + result.path.string()); //resolved script path
// 	env.push_back("SERVER_PROTOCOL=" + request.getHttpVersion());
// 	addHeadersToEnvVariable(env, request);

// 	// env.push_back("GATEWAY_INTERFACE=" + "CGI/1.1");
// 	// env.push_back("SERVER_NAME=" + ); //server hostname
// 	// env.push_back("SERVER_PORT=" + ); //server listening port
// 	// env.push_back("REMOTE_ADDR=" + ); //client ip
// 	return (env);
// }

eStatusCode HttpHandler::handlePost(const HttpRequest& request)
{
	//Is the body format supported? 415
	//Is the Content-Type supported by your server? 415
	//Does the body satisfy any application-specific requirements? 400
	//Are there any restrictions on the uploaded file type or filename? 400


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
	std::ofstream newFile(result.path);
	if (!newFile.is_open())
		return (STATUS_INTERNAL_SERVER_ERROR);

	newFile << request.getBody();
	if (!newFile.good())
		return (STATUS_INTERNAL_SERVER_ERROR);
	_response.addHeader(PairString("Location", request.getPath()));
	return (STATUS_CREATED);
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