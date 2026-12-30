#include "ListenerManager.hpp"

ListenerManager::ListenerManager(const std::vector<ServerConfig>& serverConfigs)
{
	try
	{
		Logger::log(INFO, "Attempting to setup listeners...", BRR_Yellow);
		setupListeners(serverConfigs);
	}
	catch(const std::exception& e)
	{
		closeListeners();
		Logger::log(LOGERR, e.what(), BRR_Magenta);
		throw std::runtime_error("ListenerManager failed to setup");
	}
}

ListenerManager::~ListenerManager()
{
	closeListeners();
}

void	ListenerManager::createSocket(Listener& listener)
{
	listener.fd = socket(listener.address.ss_family, SOCK_STREAM | SOCK_NONBLOCK, 0);

	if (listener.fd == ERROR)
		throw std::runtime_error(strerror(errno));

	int enabled = 1;
	if (setsockopt(listener.fd, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void	ListenerManager::bindSocket(Listener& listener)
{
	if (bind(listener.fd, reinterpret_cast<sockaddr*>(&listener.address), listener.addr_len) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void	ListenerManager::listenSocket(Listener& listener)
{
	if (listen(listener.fd, SOMAXCONN) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void	ListenerManager::createListener(const addrinfo* ai, const ServerConfig& serverConfig)
{
	Listener listener(ai, serverConfig);

	try
	{
		createSocket(listener);
		bindSocket(listener);
		listenSocket(listener);
	}
	catch(const std::exception& e)
	{
		if (listener.fd != -1)
			close(listener.fd);
		throw;
	}
	
	_listeners.emplace(listener.fd, listener);
	Logger::logFunc(INFO, [&listener](){listener.printListener("Succesfully set up listener");});
}

void	ListenerManager::setupListeners(const std::vector<ServerConfig>& serverConfigs)
{
	for (const ServerConfig& serverConfig: serverConfigs)
	{
		const std::vector<ListenEndpoint> &endpoints = serverConfig.getEndpoints();
		for (const ListenEndpoint& endpoint: endpoints)
		{
			const char*	host = endpoint.host.c_str();
			std::string port = std::to_string(endpoint.port);
			addrinfo	hints = createHints();
			addrinfo*	res = nullptr;

			int status = getaddrinfo(host, port.c_str(), &hints, &res);
			if (status)
				throw std::runtime_error(gai_strerror(status));

			std::unique_ptr<addrinfo, AddrinfoDeleter> uniqueRes(res);
			for (addrinfo* ai = res; ai != nullptr; ai = ai->ai_next)
				createListener(ai, serverConfig);
		}
	}
}

bool	ListenerManager::isListener(int fd) const
{
	return (_listeners.find(fd) != _listeners.end());
}

const Listener&	ListenerManager::getListener(int fd) const
{
	return _listeners.at(fd);
}

const std::unordered_map<int, Listener>&	ListenerManager::getListeners() const
{
	return _listeners;
}

int	ListenerManager::getListenerCount() const
{
	return _listeners.size();
}

void	ListenerManager::handleListenerDown(int fd)
{
	const Listener& listener = getListener(fd);
	Logger::logFunc(INFO, [&listener](){listener.printListener("Closing listener");});

	close(fd);
	_listeners.erase(fd);
}

void	ListenerManager::closeListeners()
{
	Logger::log(INFO, "Closing all listeners...", BRR_Red);

	for (std::pair<const int, Listener>& entry: _listeners)
	{
		Logger::logFunc(DEBUG, [&entry](){entry.second.printListener("Closing listener");});
		close(entry.first);
	}
}
