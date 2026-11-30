#pragma once

#include "networking.hpp"
#include "HttpRequestParser.hpp"
#include "HttpHandler.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "ServerConfig.hpp"
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <exception>
#include <deque>
#include <errno.h>

class Client
{
	private:
		int							_clientSocket;
		HttpRequestParser 			_httpParser;
		std::deque<HttpRequest>		_httpRequest;
		std::deque<std::string>		_httpResponse;
		const ServerConfig& 		_config;

	public:
		Client(int clientSocket, const ServerConfig& config);
		~Client();

		void handleRequest();
		void handleResponse();
		
		class ClientRuntimeError: public std::runtime_error
		{
			public:
				ClientRuntimeError(const std::string& message);
		}

	private:
		void closeClient(int error);
		void receiveData();
		void sendData();
		void parseRequest();
		void createResponse();
};
