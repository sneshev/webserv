#pragma once

#include "HttpRequestParser.hpp"
#include "HttpHandler.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"

#include <deque>

class ServerConfig;

class Client
{
	public:
		Client();
		// Client(int client, const ServerConfig& config);
		~Client();

	private:
		HttpRequestParser			_httpParser;
		std::deque<HttpRequest>		_httpRequest;
		std::deque<HttpResponse>	_httpresponse;
};