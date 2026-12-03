/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpHandler.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 17:59:20 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/03 18:32:27 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpHandler.hpp"

HttpHandler::HttpHandler(const ServerConfig& config) : _config(config)
{

}
HttpHandler::~HttpHandler()
{

}


const HttpResponse& HttpHandler::handleRequest(const HttpRequest& request)
{
	(void)request;
	//Handles request using one of the allowed methods: GET, POST, DELETE
	//Adds default headers, set connection-related headers
	// ensures response headers are consistent
	// builds the response
	//saves response to _response
	return(_response);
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