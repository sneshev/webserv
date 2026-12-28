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
	Logger::log(INFO, "Starting listeners...", BRR_Yellow);

	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.add(entry.first, EPOLLIN);
	}
}

void	Server::pauseListeners()
{
	Logger::log(INFO, "Pausing listeners...", BRR_Yellow);

	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.modify(entry.first, 0);
	}

	_listenersPaused = true;
}

void	Server::resumeListeners()
{
	Logger::log(INFO, "Resuming listeners...", BRR_Yellow);

	const std::unordered_map<int, Listener>& listeners = _listenerManager.getListeners();

	for (const std::pair<const int, Listener>& entry: listeners)
	{
		_epollManager.modify(entry.first, EPOLLIN);
	}

	_listenersPaused = false;
}

void	Server::handleListenerEvent(const epoll_event& event)
{
	int fd = event.data.fd;
	Logger::logFd(DEBUG, "Received epollin from listener", fd, BRR_Yellow);

	if (event.events & EPOLLERR)
	{
		Logger::logFd(DEBUG, "Received epollerror from listener", fd, BRR_Red);

		_listenerManager.handleListenerDown(fd);
		if (_listenerManager.getListenerCount() == 0)
			throw ServerHasNoListenersException();

		return;
	}

	const Listener& listener = _listenerManager.getListener(fd);
	if (_clientManager.isClientMax())
	{
		Logger::log(INFO, "Client max reached", BRR_Yellow);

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
	Logger::logFd(DEBUG, "Received epollin from client", fd, BRR_Yellow);

	try 
	{
		_clientManager.handleClientRead(fd);
	}
	catch (const Client::ClientDisconnectException& e)
	{
		Logger::logFd(DEBUG, "Received a client disconnect", fd, BRR_Red);

		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();

		return false;
	}

	if (_clientManager.hasPendingResponse(fd))
	{
		Logger::logFd(DEBUG, "Enabling epollout...", fd, BRR_White);
		_epollManager.modify(fd, EPOLLIN | EPOLLOUT);
	}

	return true;
}

bool	Server::handleEpollout(int fd)
{
	Logger::logFd(DEBUG, "Received epollout from client", fd, BRR_Yellow);

	try
	{
		_clientManager.handleClientSend(fd);
	}
	catch (const Client::ClientDisconnectException& e)
	{
		Logger::logFd(DEBUG, "Received a client disconnect", fd, BRR_Red);

		_clientManager.handleClientDown(fd);
		if (_listenersPaused)
			resumeListeners();

		return false;
	}

	if (!_clientManager.hasPendingResponse(fd))
	{
		Logger::logFd(DEBUG, "Disabling epollout...", fd, BRR_White);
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
		Logger::logFd(DEBUG, "Received a client disconnect/error", fd, BRR_Red);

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
			if (errno == EINTR) {
				Logger::log(DEBUG, "Received an EINTR", BRR_Red);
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
			Logger::log(LOGERR, e.what(), BRR_Magenta);
			return;
		}
	}
}

const char* Server::ServerHasNoListenersException::what() const noexcept
{
	return "Server has no listeners";
}


