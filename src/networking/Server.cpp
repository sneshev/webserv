#include "Server.hpp"

Server::Server(const std::vector<ServerConfig>& serverConfigs)
: _listenerManager(serverConfigs)
{
	startListeners();
}

Server::~Server()
{

}

void	Server::startListeners()
{
	if (_clientManager.isClientMax())
		return;

	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<int, Listener>& entry: listeners)
	{
		_epollManager.add(entry.first, EPOLLIN);
	}
}

void	Server::stopListeners()
{
	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<int, Listener>& entry: listeners)
	{
		_epollManager.add(entry.first, 0);
	}
}

void	Server::handleListenerEvent(const epoll_event& event)
{
	const Listener& listener = _listenerManager.getListener(event.data.fd);

	try
	{
		int clientFd = _clientManager.acceptClient(event.data.fd, listener.config);
		_epollManager.add(clientFd, EPOLLIN);
	}
	catch(const ClientManager::TooManyClientsException& e)
	{
		_epollManager.modify(event.data.fd, 0);
		stopListeners();
		std::cerr << e.what() << "\n";
		return;
	}
}

void	Server::handleClientEvent(const epoll_event& event)
{
	if (event.events & EPOLLIN) {
		std::cout << "\n==RECEIVED EPOLLIN==\n";
		_clientManager.handleClientRead(event.data.fd);
	}
	if (event.events & EPOLLOUT) {
		std::cout << "\n==RECEIVED EPOLLOUT==\n";
		_clientManager.handleClientSend(event.data.fd);
	}
	if (event.events & EPOLLHUP || event.events & EPOLLRDHUP) {
		std::cout << "\n==RECEIVED EPOLL-HANGUP==\n";
		_clientManager.handleClientDown(event.data.fd);
		startListeners();
		return;
	}
	if (event.events & EPOLLERR) {
		std::cout << "\n==RECEIVED EPOLLERR==\n";
		_clientManager.handleClientDown(event.data.fd);
		startListeners();
		return;
	}

}

bool	Server::handleEvents(const EpollResult& epollResult)
{
	for (int i = 0; i < epollResult.readyEvents; i++)
	{
		const epoll_event&	event = epollResult.events[i];

		if (_listenerManager.isListener(event.data.fd))
			handleListenerEvent(event);

		else
			handleClientEvent(event);
	}
}

void	Server::run()
{
	EpollResult epollResult;

	while (1)
	{
		epollResult = _epollManager.waitForEvents();
		if (epollResult.readyEvents == ERROR)
			throw std::runtime_error(strerror(errno));

		if (!handleEvents(epollResult))
			break;
	}
	}
}

void	Server::shutdown()
{

}
