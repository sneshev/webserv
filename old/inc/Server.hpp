#pragma once

#include "Client.hpp"
#include <vector>
#include <exception>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <string>
#include <errno.h>
#include <cstring>

class Server
{
	private:
		int					_serverSocket;
		std::vector<Client> _clients;
		const ServerConfig&	_config;

	public:
		Server(const ServerConfig& config);
		~Server();

		void run();

		class FailedToInitialize : public std::exception
		{
			public:
				virtual const char* what() const noexcept;
		};

		// class ClientRuntimeError: public std::runtime_error
		// {
		// 	public:
		// 		ClientRuntimeError(const std::string& message);
		// }

		// do we need a failed to accept client? 

	private:
		void handleIncomingData();
		void handleOutgoingData();

		void createServerSocket();
		void bindServerSocket();
		void listenServerSocket();
		void acceptClient();
		void closeClient();
		void closeServer();
};
