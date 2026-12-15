#include "Server.hpp"

Server::Server(const std::vector<ServerConfig>& serverConfigs)
{
	try
	{
		std::cout << "Attempting to setup server...\n";
		setupListeners(serverConfigs);
	}
	catch(const std::exception& e)
	{
		closeListeners();
		std::cerr << "Error: " << e.what() << '\n';
		throw std::runtime_error("Server setup failed");
	}
	std::cout << "No errors encountered\n";
}

Server::~Server()
{
	closeListeners();
	closeClients();
}

void	printListener(const Listener& listener, const std::string& message)
{
	char host[NI_MAXHOST];
	char service[NI_MAXSERV];

	getnameinfo(
   		reinterpret_cast<const sockaddr*>(&listener.address),
   		listener.addr_len,
   		host, sizeof(host),
   		service, sizeof(service),
   		NI_NUMERICHOST | NI_NUMERICSERV
	);

	std::cout << message << ":\n";
	const char *family = listener.address.ss_family == AF_INET ? "IPv4" : "IPv6";
	std::cout << family << " " << host << " " << service << "\n\n";
}

void	Server::createListener(const addrinfo* ai, const ServerConfig& serverConfig)
{
	Listener listener(ai, serverConfig);
	printListener(listener, "Attempting to set up listener");

	createListeningSocket(listener);
	bindListeningSocket(listener);
	listenListeningSocket(listener);

	_epollManager.add(listener.fd);
	_listeners.emplace(listener.fd, listener);
	printListener(listener, "Succesfully set up listener");
}

void	Server::setupListeners(const std::vector<ServerConfig>& serverConfigs)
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

void	Server::createListeningSocket(Listener& listener)
{
	listener.fd = socket(listener.address.ss_family, SOCK_STREAM | SOCK_NONBLOCK, 0);

	if (listener.fd == ERROR)
		throw std::runtime_error(strerror(errno));

	int enabled = 1;
	if (setsockopt(listener.fd, SOL_SOCKET, SO_REUSEADDR, &enabled, 4) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void	Server::bindListeningSocket(Listener& listener)
{
	if (bind(listener.fd, reinterpret_cast<sockaddr*>(&listener.address), listener.addr_len) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void	Server::listenListeningSocket(Listener& listener)
{
	if (listen(listener.fd, SOMAXCONN) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void	acceptClient()
{

}

bool	Server::isListenerEvent(int fd)
{
	return (_clients.find(fd) != _clients.end());
}

bool	Server::handleEvents(const EpollResult& epollResult)
{
	for (int i = 0; i < epollResult.readyEvents; i++)
	{
		const epoll_event&	event = epollResult.events[i];
		int					eventFd = event.data.fd;

		if (isListenerEvent(eventFd))
		{
			Listener& listener = _listeners.at(event.data.fd);

			std::cout << "\n==RECEIVED INCOMING CLIENT==\n";
			acceptClient();
			continue;
		}

		Client& client = _clients.at(event.data.fd);

		if (event.events & EPOLLIN) {
			std::cout << "\n==RECEIVED EPOLLIN==\n";
			client.receiveData();

		}
		if (event.events & EPOLLOUT) {
			std::cout << "\n==RECEIVED EPOLLOUT==\n";
			client.sendData();
		}
		if (event.events & EPOLLHUP) {
			std::cout << "\n==RECEIVED EPOLLHUP==\n";
			clientShutdown(eventFd);
			continue;
		}
		if (event.events & EPOLLERR) {
			std::cout << "\n==RECEIVED EPOLLERR==\n";
			clientShutdown(eventFd);
			continue;
		}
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

void Server::clientShutdown(int fd)
{
	close(fd);
	_clients.erase(fd);
}

void	Server::closeListeners()
{
	for (const std::pair<int, Listener>& entry: _listeners)
	{
		close(entry.first);
	}
}

void	Server::closeClients()
{
	for (const std::pair<int, Client>& entry: _clients)
	{
		close(entry.first);
	}
}