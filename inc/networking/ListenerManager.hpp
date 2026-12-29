#pragma once

#include "ServerConfig.hpp"
#include "Listener.hpp"
#include "utils.hpp"
#include "Logger.hpp"

#include <unordered_map>
#include <memory>
#include <unistd.h>
#include <exception>

#define ERROR -1

class ListenerManager
{
	private:
		std::unordered_map<int, Listener>	_listeners;

	public:
		ListenerManager(const std::vector<ServerConfig>& serverConfigs);
		~ListenerManager();

		bool										isListener(int fd) const;
		const Listener&								getListener(int fd) const;
		const std::unordered_map<int, Listener>&	getListeners() const;
		void										handleListenerDown(int fd);
		int											getListenerCount() const;


	private:
		void	createSocket(Listener& listener);
		void	bindSocket(Listener& listener);
		void	listenSocket(Listener& listener);
		void	createListener(const addrinfo* ai, const ServerConfig& serverConfig);
		void	setupListeners(const std::vector<ServerConfig>& serverConfigs);
		void	closeListeners();
};

