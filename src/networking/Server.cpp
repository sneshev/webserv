#include "Server.hpp"

Server::Server(const std::vector<ServerConfig>& serverConfigs)
: _listenerManager(serverConfigs)
{
	startListeners();
}

Server::~Server()
{}

void	Server::startListeners()
{
	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.add(entry.first, EPOLLIN);
	}
}

void	Server::pauseListeners()
{
	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.modify(entry.first, 0);
	}

	_listenersPaused = true;
}

void	Server::resumeListeners()
{
	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.modify(entry.first, EPOLLIN);
	}

	_listenersPaused = false;
}

void	Server::handleListenerEvent(const epoll_event& event)
{
	std::cout << "\n==RECEIVED EPOLLIN LISTENER==\n";
	int fd = event.data.fd;

	if (event.events & EPOLLERR) {
		std::cerr << "\n==RECEIVED EPOLLERR==\n";
		_listenerManager.handleListenerDown(fd);
		return;
	}

	const Listener& listener = _listenerManager.getListener(fd);
	try
	{
		int clientFd = _clientManager.acceptClient(fd, listener.config);
		_epollManager.add(clientFd, EPOLLIN);
	}
	catch(const ClientManager::TooManyClientsException& e)
	{
		pauseListeners();
		std::cerr << "Error: " << e.what() << "\n";
		return;
	}
}

bool	Server::handleEpollin(int fd)
{
	std::cout << "\n==RECEIVED EPOLLIN==\n";

	try 
	{
		_clientManager.handleClientRead(fd);
	}
	catch (const Client::ClientDisconnectException& e)
	{
		std::cout << "\n-Client disconnect-\n";
		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();
		return false;
	}

	if (_clientManager.hasPendingResponse(fd))
		_epollManager.modify(fd, EPOLLIN | EPOLLOUT);

	return true;
}

bool	Server::handleEpollout(int fd)
{
	std::cout << "\n==RECEIVED EPOLLOUT==\n";

	try
	{
		_clientManager.handleClientSend(fd);
	}
	catch (const Client::ClientDisconnectException& e)
	{
		std::cout << "\n-Client disconnect-\n";
		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();
		return false;
	}

	if (!_clientManager.hasPendingResponse(fd))
		_epollManager.modify(fd, EPOLLIN);

	return true;
}

void	Server::handleClientEvent(const epoll_event& event)
{
	int fd = event.data.fd;

	if (event.events & EPOLLIN) {
		if (!handleEpollin(fd))
			return;
	}
	if (event.events & EPOLLOUT) {
		if (!handleEpollout(fd))
			return;
	}
	if (event.events & EPOLLHUP || event.events & EPOLLERR)
	{
		std::cerr << "\n==RECEIVED A CLIENT DISCONNECT/ERROR==\n";
		_clientManager.handleClientDown(fd);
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
	return true;
}

void	Server::run()
{
	EpollResult epollResult;

	while (1)
	{
		epollResult = _epollManager.waitForEvents();
		if (epollResult.readyEvents == ERROR)
			throw std::runtime_error(strerror(errno));

		handleEvents(epollResult);
		// if (!handleEvents(epollResult))
		// 	break;
	}
}

// void	Server::printListeners() const
// {
// 	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();
// 	for (const std::pair<const int, Listener>& entry: listeners)
// 	{
// 		entry.second.printListener("Listener");
// 	}
// }

