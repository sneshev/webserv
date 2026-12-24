/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 12:45:49 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/24 15:32:55 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpResponse.hpp"
#include "utils/StringUtils.hpp"
#include <sstream>

HttpResponse::HttpResponse()
{
	clearResponse();
}

HttpResponse::HttpResponse(const HttpResponse& other) : _httpVersion(other._httpVersion),
	_statusCode(other._statusCode), _reasonPhrase(other._reasonPhrase),
	_headers(other._headers), _body(other._body),
	_serializedResponse(other._serializedResponse)
{
}
HttpResponse& HttpResponse::operator=(const HttpResponse& other)
{
	if (this != &other)
	{
		_httpVersion = other._httpVersion;
		_statusCode = other._statusCode;
		_reasonPhrase = other._reasonPhrase;
		_headers = other._headers;
		_body = other._body;
		_serializedResponse = other._serializedResponse;
	}
	return (*this);
}

HttpResponse::~HttpResponse()
{
}

const std::string& HttpResponse::serialize()
{
	_serializedResponse.clear();
	if (isValid())
	{
		std::ostringstream result;
		result << _httpVersion << " " << _statusCode << " "
				<< _reasonPhrase << "\r\n";
		for (const PairString& h : _headers)
		{
			result << h.first << ": " << h.second << "\r\n";
		}
		result << "Content-Length: " << _body.size() << "\r\n";
		result << "\r\n" << _body;
		_serializedResponse = result.str();
	}
	return (_serializedResponse);
}

bool HttpResponse::isValid() const
{
	return (!_httpVersion.empty() && _statusCode != 0 && !_reasonPhrase.empty());
}

bool HttpResponse::isBuilt() const
{
	return (!_serializedResponse.empty());
}

void HttpResponse::addHeader(const PairString& header)
{
	_serializedResponse.clear();
	_headers.push_back(header);
}

void HttpResponse::setHeader(const PairString& header)
{
	_serializedResponse.clear();
	removeHeader(header.first);
	_headers.push_back(header);
}

void HttpResponse::removeHeader(const std::string& headerName)
{
	_serializedResponse.clear();
	for (VectorPairString::iterator it = _headers.begin(); it != _headers.end();)
	{
		if (isEqualIgnoreCase(it->first, headerName))
			it = _headers.erase(it);
		else
			++it;
	}
}
void HttpResponse::clearHeaders()
{
	_serializedResponse.clear();
	_headers.clear();
}
VectorPairString HttpResponse::searchHeaders(const std::string& headerName) const
{
	VectorPairString result;
	for (const PairString& headerPair : _headers)
	{
		if (isEqualIgnoreCase(headerPair.first, headerName))
		{
			result.push_back(headerPair);
		}
	}
	return (result);
}

const std::string& HttpResponse::getHttpVersion() const
{
	return (_httpVersion);
}

eStatusCode HttpResponse::getStatusCode() const
{
	return (_statusCode);
}

const std::string& HttpResponse::getReasonPhrase() const
{
	return (_reasonPhrase);
}

const VectorPairString& HttpResponse::getAllHeaders() const
{
	return (_headers);
}

const std::string& HttpResponse::getBody() const
{
	return (_body);
}

void HttpResponse::setHttpVersion(const std::string& version)
{
	_serializedResponse.clear();
	_httpVersion = toUpperCaseStr(version);
}
void HttpResponse::setStatusCode(eStatusCode code)
{
	_serializedResponse.clear();
	_statusCode = code;
}
void HttpResponse::setReasonPhrase(const std::string& phrase)
{
	_serializedResponse.clear();
	_reasonPhrase = toUpperCaseStr(phrase);
}
void HttpResponse::setBody(const std::string& body)
{
	_serializedResponse.clear();
	_body = body;
}

void HttpResponse::clearResponse()
{
	_httpVersion.clear();
	_statusCode = STATUS_DEFAULT;
	_reasonPhrase.clear();
	_headers.clear();
	_body.clear();
	_serializedResponse.clear();
}