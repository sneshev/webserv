#pragma once

#include "Client.hpp"
#include <vector>
#include <exception>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <string>
#include <errno.h>

class Server
{
	private:
		int					_serverSocket;
		std::vector<Client> _clients;
		const ServerConfig &_config;

	public:
		Server();
		~Server();

		void run();

		class FailedToInitialize : public std::exception
		{
			public:
				virtual const char* what() const noexcept;
		}

	private:
		void createServerSocket();
		void bindServerSocket();
		void listenServerSocket();
		void acceptClient();
		void closeServer();
};
