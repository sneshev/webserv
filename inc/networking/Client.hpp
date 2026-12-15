#pragma once

#include "HttpRequestParser.hpp"
#include "HttpHandler.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"

#include <deque>
#include <string>

class ServerConfig;

class Client
{
	public:
		Client(int fd, const ServerConfig& config);
		~Client();

		void	receiveData();
		void	sendData();

	private:
		int							_fd;
		HttpRequestParser			_httpParser;
		std::deque<HttpRequest>		_httpRequest;
		std::deque<std::string>		_httpresponse;
		const ServerConfig&			_serverConfig;

};