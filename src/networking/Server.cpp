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

	if (event.events & EPOLLERR)
	{
		std::cerr << "\n==RECEIVED EPOLLERR FROM LISTENER==\n";
		_listenerManager.handleListenerDown(fd);
		if (_listenerManager.getListenerCount() == 0)
			throw ServerHasNoListenersException();
		return;
	}

	const Listener& listener = _listenerManager.getListener(fd);
	if (_clientManager.isClientMax())
	{
		if (!_listenersPaused)
			pauseListeners();
		return;
	}

	int clientFd = _clientManager.acceptClient(fd, listener.config);
	_epollManager.add(clientFd, EPOLLIN);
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
		std::cout << "\n-Received a client disconnect-\n";
		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();
		return false;
	}

	if (_clientManager.hasPendingResponse(fd))
	{
		std::cout << "\n==ENABLING EPOLLOUT==\n";
		_epollManager.modify(fd, EPOLLIN | EPOLLOUT);
	}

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
		std::cout << "\n-Received a client disconnect-\n";
		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();
		return false;
	}

	if (!_clientManager.hasPendingResponse(fd))
	{
		std::cout << "\n==DISABLING EPOLLOUT==\n";
		_epollManager.modify(fd, EPOLLIN);
	}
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
		if (_listenersPaused)
			resumeListeners();
		return;
	}
}

void	Server::handleEvents(const EpollResult& epollResult)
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

static void handleSigint(int)
{
	sigint = 1;
}
void	Server::run()
{
	EpollResult epollResult;
	std::signal(SIGINT, handleSigint);

	while (1)
	{
		epollResult = _epollManager.waitForEvents();
		if (epollResult.readyEvents == ERROR)
		{
			if (errno == EINTR)
				break ;
			throw std::runtime_error(strerror(errno));
		}

		try
		{
			handleEvents(epollResult);
		}
		catch(const ServerHasNoListenersException& e)
		{
			std::cerr << e.what() << '\n';
			break;
		}
	}
}

const char* Server::ServerHasNoListenersException::what() const noexcept
{
	return "Server has no listeners";
}


// void	Server::printListeners() const
// {
// 	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();
// 	for (const std::pair<const int, Listener>& entry: listeners)
// 	{
// 		entry.second.printListener("Listener");
// 	}
// }

