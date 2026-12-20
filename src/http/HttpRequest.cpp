/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/23 15:58:00 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/15 14:49:08 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpRequest.hpp"
#include "utils/StringUtils.hpp"

HttpRequest::HttpRequest()
{

}
HttpRequest::HttpRequest(const HttpRequest& other): _method(other._method),
	_requestTarget(other._requestTarget), _query(other._query), _path(other._path),
	_httpVersion(other._httpVersion), _headers(other._headers),
	_trailers(other._trailers), _body(other._body)
{
}
HttpRequest& HttpRequest::operator=(const HttpRequest& other)
{
	if (this != &other)
	{
		_method = other._method;
		_requestTarget = other._requestTarget;
		_httpVersion = other._httpVersion;
		_headers = other._headers;
		_trailers = other._trailers;
		_body = other._body;
		_query = other._query;
		_path = other._path;
	}
	return (*this);
}

HttpRequest::~HttpRequest()
{

}

void HttpRequest::setMethod(const std::string& method)
{
	_method = method;
}
void HttpRequest::setRequestTarget(const std::string& requestTarget)
{
	_requestTarget = requestTarget;
}
void HttpRequest::setHttpVersion(const std::string& httpVersion)
{
	_httpVersion = httpVersion;
}
void HttpRequest::setHeaders(const VectorPairString& headers)
{
	_headers = headers;
}
void HttpRequest::setBody(const std::string& body)
{
	_body = body;
}
void HttpRequest::setQuery(const std::string& query)
{
	_query = query;
}
void HttpRequest::setPath(const std::string& path)
{
	_path = path;
}

const std::string& HttpRequest::getMethod() const
{
	return (_method);
}

const std::string& HttpRequest::getRequestTarget() const
{
	return(_requestTarget);
}
const std::string& HttpRequest::getHttpVersion() const
{
	return(_httpVersion);
}
const VectorPairString& HttpRequest::getAllHeaders() const
{
	return(_headers);
}
const std::string& HttpRequest::getBody() const
{
	return(_body);
}
const std::string& HttpRequest::getQuery() const
{
	return (_query);
}
const std::string& HttpRequest::getPath() const
{
	return (_path);
}

void HttpRequest::addHeader(const PairString& singleHeader)
{
	_headers.push_back(singleHeader);
}

VectorPairString HttpRequest::searchHeaders(const std::string& headerName) const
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

void HttpRequest::resetRequest()
{
	_method.clear();
	_requestTarget.clear();
	_httpVersion.clear();
	_headers.clear();
	_trailers.clear();
	_body.clear();
	_query.clear();
	_path.clear();
}

int HttpRequest::countHeader(const std::string& headerName) const
{
	int count = 0;
	for (const auto& h : _headers)
	{
		if (isEqualIgnoreCase(h.first, headerName))
			count++;
	}
	return (count);
}

void HttpRequest::setTrailers(const VectorPairString& trailers)
{
	_trailers = trailers;
}

const VectorPairString& HttpRequest::getAllTrailers() const
{
	return (_trailers);
}

void HttpRequest::addTrailer(const PairString& singleTrailer)
{
	_trailers.push_back(singleTrailer);
}

VectorPairString HttpRequest::searchTrailers(const std::string& trailerName) const
{
	VectorPairString result;

	for (const PairString& trailerPair : _trailers)
	{
		if (isEqualIgnoreCase(trailerPair.first, trailerName))
		{
			result.push_back(trailerPair);
		}
	}
	return (result);
}


int HttpRequest::countTrailer(const std::string& trailerName) const
{
	int count = 0;
	for (const auto& t : _trailers)
	{
		if (isEqualIgnoreCase(t.first, trailerName))
			count++;
	}
	return (count);
}
