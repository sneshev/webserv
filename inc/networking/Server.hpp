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
		bool			_listenersPaused = false;

	public:
		Server(const std::vector<ServerConfig>& serverConfigs);
		~Server();

		void	run();

		// TEMP
		// void	printListeners() const;

	private:
		void	startListeners();
		void	pauseListeners();
		void	resumeListeners();
		bool	handleEpollin(int fd);
		bool	handleEpollout(int fd);
		void	handleListenerEvent(const epoll_event& event);
		void	handleClientEvent(const epoll_event& event);
		bool	handleEvents(const EpollResult& epollResult);
};