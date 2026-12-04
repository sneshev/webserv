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

class HttpRequest;
class ServerConfig;

class HttpHandler
{
	private:
	//Do not use
	HttpHandler();
	//Do not use
	HttpHandler(const HttpHandler& other);
	//Do not use
	HttpHandler& operator=(const HttpHandler& other);

	const ServerConfig& _config;
	HttpResponse _response;

	const HttpResponse& createErrorResponse(int statusCode, const HttpRequest& request);

	public:
	HttpHandler(const ServerConfig& config);
	~HttpHandler();

	/* Handles request using one of the allowed methods: GET, POST, DELETE
		Adds default headers, set connection-related headers, ensure response headers
		are consistent,  builds the response, and saves response to _response */
	const HttpResponse& handleRequest(const HttpRequest& request);
	const HttpResponse& createErrorResponse(int statusCode);
	const HttpResponse& createErrorResponse(int statusCode, const std::string& unparsedBuffer);
};
#endif
