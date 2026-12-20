#pragma once

#include "HttpRequestParser.hpp"
#include "HttpHandler.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"

#include <iostream>
#include <deque>
#include <string>
#include <sys/socket.h>
#include <string>
#include <exception>

#define ERROR -1

class ServerConfig;

class Client
{
	private:
		int							_fd;
		HttpRequestParser			_httpParser;
		std::deque<HttpRequest>		_httpRequest;
		std::deque<std::string>		_httpResponse;
		bool						_hasPendingResponse = false;
		const ServerConfig&			_serverConfig;

	public:
		Client(int fd, const ServerConfig& config);
		~Client();

		void 	handleRead();
		void 	handleSend();
		bool	hasPendingResponse() const;

		class	ClientDisconnectException : std::exception
		{
			public:
				virtual const char* what() const noexcept;

		};

	private:
		void	receiveData();
		void	sendData();
		void 	createRequest();
		void 	createResponse();
		void	createErrorResponse();
		
};