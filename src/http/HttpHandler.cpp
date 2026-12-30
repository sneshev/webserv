/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpHandler.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: yaepark <yaepark@student.codam.nl>           +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/12/03 17:59:20 by yaepark       #+#    #+#                 */
/*   Updated: 2026/12/30 18:23:51 by yaepark       ########   odam.nl         */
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
	if (!isEqualIgnoreCase(parameters.at(0), "multipart/form-data"))
		return ("");

	std::string prefix = "boundary=";
	int countBoundary = 0;
	for (const auto& p : parameters)
	{
		std::string parameter = trimString(p, " \t");
		if (stringStartsWith(toLowerCaseStr(parameter), prefix))
		{
			size_t pos = prefix.size();
			boundary = parameter.substr(pos);
			boundary = trimString(boundary, " \t");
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
		if (parameter.empty())
			return ("");
	}
	return (boundary);
}

eStatusCode parseFormPart(const std::string& part, FormData& f)
{
	size_t end = part.find("\r\n\r\n");
	if (end == std::string::npos)
		return (STATUS_BAD_REQUEST);

	std::string headers = part.substr(0, end);
	f.content = part.substr(end + 4);

	bool hasDisposition = false;
	bool hasName = false;
	bool hasFilename = false;
	bool hasContentType = false;
	size_t start = 0;
	while (start <= headers.size())
	{
		size_t lineEnd = headers.find("\r\n", start);
		std::string line = headers.substr(start,
			lineEnd == std::string::npos ? std::string::npos : lineEnd - start);
		if (line.empty())
			return (STATUS_BAD_REQUEST);
		size_t colon = line.find(":");
		if (colon == std::string::npos || colon == 0)
			return (STATUS_BAD_REQUEST);
		std::string headerName = trimString(line.substr(0, colon), " \t");
		std::string headerValue = trimString(line.substr(colon + 1), " \t");
		if (headerValue.empty())
			return (STATUS_BAD_REQUEST);

		if (isEqualIgnoreCase(headerName, "content-type"))
		{
			if (hasContentType)
				return (STATUS_BAD_REQUEST);
			hasContentType = true;
			f.contentType = headerValue;
		}
		else if (isEqualIgnoreCase(headerName, "content-disposition"))
		{
			if (hasDisposition)
				return (STATUS_BAD_REQUEST);
			hasDisposition = true;
			std::vector<std::string> parameters = splitBySemicolon(headerValue);
			if (parameters.empty() || !isEqualIgnoreCase(parameters.at(0), "form-data"))
				return (STATUS_BAD_REQUEST);
			for (size_t i = 1; i < parameters.size(); ++i)
			{
				std::string parameter = trimString(parameters.at(i), " \t");
				if (stringStartsWith(toLowerCaseStr(parameter), "name="))
				{
					if (hasName)
						return (STATUS_BAD_REQUEST);
					hasName = true;
					f.name = trimString(parameter.substr(5), " \t");
					if (f.name.size() > 2 && f.name.front() == '"' && f.name.back() == '"')
						f.name = f.name.substr(1, f.name.size() - 2);
					if (f.name.empty() || f.name.find('"') != std::string::npos)
						return (STATUS_BAD_REQUEST);
				}
				else if (stringStartsWith(toLowerCaseStr(parameter), "filename="))
				{
					if (hasFilename)
						return (STATUS_BAD_REQUEST);
					hasFilename = true;
					f.filename = trimString(parameter.substr(9), " \t");
					if (f.filename.size() > 2 && f.filename.front() == '"' && f.filename.back() == '"')
						f.filename = f.filename.substr(1, f.filename.size() - 2);
					if (f.filename.empty() || f.filename.find('"') != std::string::npos)
						return (STATUS_BAD_REQUEST);
					if (f.filename.find('/') != std::string::npos
						|| f.filename.find('\\') != std::string::npos)
						return (STATUS_BAD_REQUEST);
					f.isFile = true;
				}
				else
					return (STATUS_NOT_IMPLEMENTED);
			}
		}
		else
			return (STATUS_NOT_IMPLEMENTED);

		if (lineEnd == std::string::npos)
			break;
		start = lineEnd + 2;
	}
	if (!hasDisposition || !hasName)
		return (STATUS_BAD_REQUEST);
	return (STATUS_DEFAULT);
}

eStatusCode createFiles(const std::vector<FormData>& forms, const HttpRequest& request, const ServerConfig& _config)
{
	if (forms.empty())
		return (STATUS_BAD_REQUEST);

	std::vector<std::string> paths;
	eStatusCode status = STATUS_DEFAULT;

	for (const auto& f : forms)
	{
		if (f.isFile == false)
			continue;
		else
		{
			std::string path = request.getPath();
			if (path.empty() || path.back() != '/')
				path += "/";
			path += f.filename;
			Router::RouterResult result = Router::resolvePostPath(percentDecodeStr(path), _config);
			if (result.status != Router::ResolveStatus::Success)
			{
				status = convertStatusCode(result.status);
				break;
			}
			path = result.path;
			if (std::filesystem::exists(path))

			{
				status = STATUS_CONFLICT;
				break;
			}
			paths.push_back(path);

			if (f.content.size() > _config.getClientMaxBodySize())
			{
				status = STATUS_CONTENT_TOO_LARGE;
				break;
			}
			std::ofstream newFile(path, std::ios::binary);
			if (!newFile.is_open())
			{
				status = STATUS_INTERNAL_SERVER_ERROR;
				break;
			}
			newFile.write(f.content.data(), f.content.size());
			if (!newFile.good())
			{
				newFile.close();
				status = STATUS_INTERNAL_SERVER_ERROR;
				break;
			}
			newFile.close();
			if (newFile.fail())
			{
				status = STATUS_INTERNAL_SERVER_ERROR;
				break;
			}
		}

		if (status != STATUS_DEFAULT)
			break;
	}
	if (status != STATUS_DEFAULT)
	{
		for (const auto& p : paths)
		{
			std::error_code removeError;
			std::filesystem::remove(p, removeError);
		}
		return (status);
	}
	return (STATUS_CREATED);
}

//! unfinished
eStatusCode HttpHandler::handlePostMultiPart(const HttpRequest& request, std::string boundary)
{
	if (boundary.empty())
		return (STATUS_BAD_REQUEST);

	std::vector<FormData> forms;
	eStatusCode status;

	std::string delim = "--" + boundary;
	std::string final = delim + "--";
	std::string body = request.getBody();
	if (!stringStartsWith(body, delim))
		return (STATUS_BAD_REQUEST);
	while (stringStartsWith(body, delim))
	{
		if (stringStartsWith(body, final))
		{
			body = body.substr(final.size());
			if (!body.empty() && body != "\r\n")
				return (STATUS_BAD_REQUEST);
			break;
		}
		body = body.substr(delim.size());
		if (!stringStartsWith(body, "\r\n"))
			return (STATUS_BAD_REQUEST);
		body = body.substr(2);
		size_t end = body.find("\r\n" + delim);
		if (end == std::string::npos)
			return (STATUS_BAD_REQUEST);
		std::string part = body.substr(0, end);
		FormData f;
		status = parseFormPart(part, f);
		if (status != STATUS_DEFAULT)
			return (status);
		body = body.substr(end + 2);
		forms.push_back(f);
	}

	return (createFiles(forms, request, _config));
}

eStatusCode HttpHandler::handleOctetStream(const HttpRequest& request)
{
	Router::RouterResult result = Router::resolvePostPath(percentDecodeStr(request.getPath()), _config);
	if (result.status != Router::ResolveStatus::Success)
		return (convertStatusCode(result.status));

	if (std::filesystem::exists(result.path))
		return (STATUS_CONFLICT);
	if (request.getBody().size() > _config.getClientMaxBodySize())
		return (STATUS_CONTENT_TOO_LARGE);

	std::ofstream newFile(result.path, std::ios::binary);
	if (!newFile.is_open())
		return (STATUS_INTERNAL_SERVER_ERROR);

	newFile.write(request.getBody().data(), request.getBody().size());
	if (!newFile.good())
	{
		newFile.close();
		std::error_code removeError;
		std::filesystem::remove(result.path, removeError);
		return (STATUS_INTERNAL_SERVER_ERROR);
	}
	newFile.close();
	if (newFile.fail())
	{
		std::error_code removeError;
		std::filesystem::remove(result.path, removeError);
		return (STATUS_INTERNAL_SERVER_ERROR);
	}
	_response.addHeader(PairString("Location", request.getPath()));
	return (STATUS_CREATED);
}


eStatusCode HttpHandler::handlePostByContentType(const HttpRequest& request)
{
	VectorPairString contentType = request.searchHeaders("Content-Type");
	std::string type = "application/octet-stream";
	if (!contentType.empty())
		type = contentType.at(0).second;

	if (isEqualIgnoreCase(type, "application/octet-stream"))
		return (handleOctetStream(request));
	else if (stringStartsWith(toLowerCaseStr(type), "multipart/form-data"))
		return (handlePostMultiPart(request, getBoundary(type)));
	else
		return (STATUS_UNSUPPORTED_MEDIA_TYPE);
}

eStatusCode HttpHandler::handleGet(const HttpRequest& request)
{
	Router::RouterResult result = Router::resolveGetPath(percentDecodeStr(request.getPath()), _config);
	if (result.status != Router::ResolveStatus::Success)
		return (convertStatusCode(result.status));

	//if is CGI enabled
		//send info to cgi handler
		//turn cgi response to HttpResponse
	//else

	std::ifstream pageFile(result.path);
	if (!pageFile)
		return (STATUS_INTERNAL_SERVER_ERROR);
	std::stringstream buffer;
	buffer << pageFile.rdbuf();
	_response.setBody(buffer.str());
	setContentTypeHeader(getContentTypeFromFilename(result.path));
	return (STATUS_OK);
}

eStatusCode HttpHandler::handlePost(const HttpRequest& request)
{

	//if is CGI enabled
		//send info to cgi handler
		//turn cgi response to HttpResponse
	//else
	return (handlePostByContentType(request));
}

eStatusCode HttpHandler::handleDelete(const HttpRequest& request)
{
	Router::RouterResult result = Router::resolveDeletePath(percentDecodeStr(request.getPath()), _config);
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