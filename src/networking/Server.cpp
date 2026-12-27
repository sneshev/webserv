#include "Server.hpp"
#include "configMacros.hpp"

Server::Server(const std::vector<ServerConfig>& serverConfigs)
: _listenerManager(serverConfigs)
{
	startListeners();
}

Server::~Server()
{}

void	Server::startListeners()
{
	std::cout << "starting listeners...\n";
	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.add(entry.first, EPOLLIN);
	}
}

void	Server::pauseListeners()
{
	std::cout << "pausing listeners...\n";
	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.modify(entry.first, 0);
	}

	_listenersPaused = true;
}

void	Server::resumeListeners()
{
	std::cout << "resuming listeners...\n";
	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.modify(entry.first, EPOLLIN);
	}

	_listenersPaused = false;
}

void	Server::handleListenerEvent(const epoll_event& event)
{
	std::cout << BRR_Yellow << "\n=received epollin from listener=\n" << BRR_Reset;
	int fd = event.data.fd;

	if (event.events & EPOLLERR)
	{
		std::cerr << BRR_Yellow << "\n=received epollerror from listener=\n" << BRR_Reset;
		_listenerManager.handleListenerDown(fd);
		if (_listenerManager.getListenerCount() == 0)
			throw ServerHasNoListenersException();
		return;
	}

	const Listener& listener = _listenerManager.getListener(fd);
	if (_clientManager.isClientMax())
	{
		std::cout << "\n==CLIENT MAX REACHED==\n";
		if (!_listenersPaused)
			pauseListeners();
		return;
	}
	
	int clientFd = _clientManager.acceptClient(fd, listener.config);
	if (clientFd != -1)
		_epollManager.add(clientFd, EPOLLIN);
}

bool	Server::handleEpollin(int fd)
{
	std::cout << BRR_Yellow << "\n=received epollin=\n" << BRR_Reset;
	try 
	{
		_clientManager.handleClientRead(fd);
	}
	catch (const Client::ClientDisconnectException& e)
	{
		std::cout << BRR_Red << "\n-Received a client disconnect-\n" << BRR_Reset;
		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();
		return false;
	}

	if (_clientManager.hasPendingResponse(fd))
	{
		std::cout << "\nenabling epollout...\n";
		_epollManager.modify(fd, EPOLLIN | EPOLLOUT);
	}

	return true;
}

bool	Server::handleEpollout(int fd)
{
	std::cout << BRR_Yellow << "\n=received epollout=\n" << BRR_Reset;
	try
	{
		_clientManager.handleClientSend(fd);
	}
	catch (const Client::ClientDisconnectException& e)
	{
		std::cout << BRR_Yellow << "\n-Received a client disconnect-\n" << BRR_Reset;
		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();
		return false;
	}

	if (!_clientManager.hasPendingResponse(fd))
	{
		std::cout << "\ndisabling epollout...\n";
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
		std::cerr << BRR_Yellow << "\n=received a client disconnect/error=\n" << BRR_Reset;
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

static volatile std::sig_atomic_t sigint = 0;
static void handleSigint(int)
{
	sigint = 1;
}
void	Server::run()
{
	EpollResult epollResult;
	std::signal(SIGINT, handleSigint);

	while (!sigint)
	{
		epollResult = _epollManager.waitForEvents();
		if (epollResult.readyEvents == ERROR)
		{
			if (errno == EINTR)
			{
				std::cout << "errno returned eintr\n";
				return;
			}
			throw std::runtime_error(strerror(errno));
		}

		try
		{
			handleEvents(epollResult);
		}
		catch(const ServerHasNoListenersException& e)
		{
			std::cerr << e.what() << '\n';
			return;
		}
	}
}

const char* Server::ServerHasNoListenersException::what() const noexcept
{
	return "Server has no listeners";
}


