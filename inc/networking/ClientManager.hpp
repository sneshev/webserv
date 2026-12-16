#pragma once

#include "Client.hpp"
#include "utils.hpp"

#include <iostream>
#include <unordered_map>
#include <exception>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>

#define MAX_CLIENTS 5
#define ERROR -1

class ClientManager
{
	private:
		std::unordered_map<int, Client>	_clients;

	public:
		ClientManager();
		~ClientManager();

		int				acceptClient(int fd, const ServerConfig& serverConfig);
		void			handleClientRead(int fd);
		void			handleClientSend(int fd);
		void			handleClientDown(int fd);
		bool			isClientMax() const;
		const Client&	getClient(int fd) const;
		void			closeClients();
		bool			hasPendingResponse(int fd) const;


		class TooManyClientsException : std::exception
		{
			public:
				virtual const char* what() const noexcept;
		};

	private:
		Client&	getClient(int fd);
};