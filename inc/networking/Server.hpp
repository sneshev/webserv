#pragma once

#include "ListenerManager.hpp"
#include "ClientManager.hpp"
#include "EpollManager.hpp"


class Server
{
	private:
		ListenerManager	_listenerManager;
		ClientManager	_clientManager;
		EpollManager	_epollManager;

	public:
		Server(const std::vector<ServerConfig>& serverConfigs);
		~Server();

		void	run();

	private:
		void	startListeners();
		void	stopListeners();
		void	handleListenerEvent(const epoll_event& event);
		void	handleClientEvent(const epoll_event& event);
		bool	handleEvents(const EpollResult& epollResult);
		void	shutdown();

}