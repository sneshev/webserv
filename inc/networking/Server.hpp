#pragma once

#include "Client.hpp"
#include "ServerConfig.hpp"

#include <iostream>
#include <unordered_map>
#include <vector>
#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/epoll.h>
#include <exception>
#include <string>
#include <memory>

#define ERROR -1
#define MAX_CLIENTS 2
#define MAX_EVENTS 1024
#define CONNECTION_CLOSED 0
#define IPV4 AF_INET
// #define IPV4 PF_INET


struct Listener
{
	int					fd;
	struct sockadd		ai_addr;
	// std::string			host;
	// int					port;
	const ServerConfig&	config;
	
	// PROBABLY NOT ALLOWED TO HAVE A FUCTION DEFINITION IS HEADER
	Listener(struct sockadd ai_addr, const ServerConfig& config)
	:	fd(-1),
		ai_addr(ai_addr),
		config(config)
	{}
};

class Server
{
	public:
		Server(const std::vector<ServerConfig>& serverConfigs);
		~Server();
		void run();

	private:
		std::vector<Listener>			_listeners;
		std::unordered_map<int, Client>	_clients;
		int								_epollFd = -1;

		void setupListeners(const std::vector<ServerConfig>& serverConfigs);
		void createListeningSocket(Listener& listener);
		void bindListeningSocket(Listener& listener);
		void listenListeningSocket(Listener& listener);
		void acceptClient();
		void receiveData();
		void sendData();
		void closeListeners();
		void clientShutdown(int client);
		void shutdown(int error);
};


// HELPERS
struct AddrinfoDeleter
{
	void operator()(addrinfo* res) const {
		if (res)
			freeaddrinfo(res);
	}
};

epoll_event createEvent(uint32_t events, int fd);