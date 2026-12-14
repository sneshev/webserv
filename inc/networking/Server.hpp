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
#include <string.h>
#include <errno.h>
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
	sockaddr_in			ipv4{};
	sockaddr_in6		ipv6{};
	sockaddr*			sockadd = nullptr;
	const ServerConfig&	config;
	
	// PROBABLY NOT ALLOWED TO HAVE A FUCTION DEFINITION IS HEADER
	Listener(const addrinfo* ai, const ServerConfig& config)
	:	fd(-1),
		config(config)
	{
		if (ai->ai_family == AF_INET) {
			ipv4 = *reinterpret_cast<sockaddr_in *>(ai->ai_addr);
			sockadd = reinterpret_cast<sockaddr *>(&ipv4);
		}
		else if (ai->ai_family == AF_INET6) {
			ipv6 = *reinterpret_cast<sockaddr_in6 *>(ai->ai_addr);
			sockadd = reinterpret_cast<sockaddr *>(&ipv6);
		}
	}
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