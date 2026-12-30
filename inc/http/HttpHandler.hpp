/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpHandler.hpp                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 12:47:06 by yaepark           #+#    #+#             */
/*   Updated: 2026/11/24 14:22:47 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_HANDLER_HPP
# define HTTP_HANDLER_HPP

# include "http/HttpResponse.hpp"
# include "Router.hpp"

class HttpRequest;
class ServerConfig;

struct FormData
{
	std::string name;
	std::string filename;
	std::string contentType;
	std::string content;
	bool isFile = false;
};

class HttpHandler
{
	private:

	HttpHandler() = delete;
	HttpHandler(const HttpHandler& other) = delete;
	HttpHandler& operator=(const HttpHandler& other) = delete;

	const ServerConfig& _config;
	HttpResponse _response;

	eStatusCode handleGet(const HttpRequest& request);
	eStatusCode handlePost(const HttpRequest& request);
	eStatusCode handleDelete(const HttpRequest& request);
	eStatusCode handlePostByContentType(const HttpRequest& request);
	eStatusCode handleOctetStream(const HttpRequest& request);
	eStatusCode handlePostMultiPart(const HttpRequest& request, std::string type);

	const HttpResponse& createErrorResponse(eStatusCode statusCode, const HttpRequest& request);
	void setConnectionHeaders(const HttpRequest& request, eStatusCode statusCode);
	void setErrorBody(eStatusCode statusCode);
	void setContentTypeHeader(const std::string& type);

	public:
	HttpHandler(const ServerConfig& config);
	~HttpHandler();

	/* Handles request using one of the allowed methods: GET, POST, DELETE
		Adds default headers, set connection-related headers, ensure response headers
		are consistent,  builds the response, and saves response to _response */
	const HttpResponse& handleRequest(const HttpRequest& request);

	const HttpResponse& createErrorResponse(eStatusCode statusCode, const std::string& unparsedBuffer);
};
#endif
