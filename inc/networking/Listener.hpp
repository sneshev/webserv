#pragma once

#include "ServerConfig.hpp"

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <unistd.h>

struct Listener
{
	int					fd = -1;
	sockaddr_storage 	address{};
	socklen_t			addr_len = 0;
	const ServerConfig&	config;
	
	Listener(const addrinfo* ai, const ServerConfig& config);
	void	printListener(const std::string& message) const;

};
