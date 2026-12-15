#pragma once

#include "ServerConfig.hpp"
#include "Listener.hpp"
#include "utils.hpp"
#include <vector>
#include <unordered_map>
#include <memory>
#include <unistd.h>

#define ERROR -1

class ListenerManager
{
	private:
		std::unordered_map<int, Listener>	_listeners;

	public:
		ListenerManager(const std::vector<ServerConfig>& serverConfigs);
		~ListenerManager();

	private:
		void	createSocket(Listener& listener);
		void	bindSocket(Listener& listener);
		void	listenSocket(Listener& listener);
		void	createListener(const addrinfo* ai, const ServerConfig& serverConfig);
		void	setupListeners(const std::vector<ServerConfig>& serverConfigs);
		void	closeListeners();
};

