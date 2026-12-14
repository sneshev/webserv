#include "Server.hpp"

Server::Server(const std::vector<ServerConfig>& serverConfigs)
{
	try
	{
		"Attempting to setup server...\n";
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
{}

void Server::setupListeners(const std::vector<ServerConfig>& serverConfigs)
{
	for (const ServerConfig& serverConfig: serverConfigs)
	{
		const std::vector<ListenEndpoint> &endpoints = serverConfig.getEndpoints();
		for (const ListenEndpoint& endpoint: endpoints)
		{
			char*		host = endpoint.host.c_str();
			char*		port = std::to_string(endpoint.port).c_str();
			addrinfo	hints = createHints();
			addrinfo*	res = nullptr;

			int status = getaddrinfo(host, port, &hints, &res);
			if (status)
				throw std::runtime_error(gai_strerror(status));

			std::unique_ptr<addrinfo, AddrinfoDeleter> uniqueRes(res);
			for (addrinfo* ai = res; ai != nullptr; ai = ai->ai_next)
			{
				Listener listener(ai, serverConfig);

				createListeningSocket(listener);
				bindListeningSocket(listener);
				listenListeningSocket(listener);
	
				_listeners.push_back(listener);
			}
		}
	}
}

void Server::createListeningSocket(Listener& listener)
{
	listener.fd = socket(listener.address.ss_family, SOCK_STREAM | SOCK_NONBLOCK, 0);

	if (listener.fd == ERROR)
		throw std::runtime_error(strerror(errno));

	int enabled = 1;
	if (setsockopt(listener.fd, SOL_SOCKET, SO_REUSEADDR, &enabled, 4) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::bindListeningSocket(Listener& listener)
{
	if (bind(listener.fd, reinterpret_cast<sockaddr*>(&listener.address), listener.addr_len) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::listenListeningSocket(Listener& listener)
{
	if (listen(listener.fd, SOMAXCONN) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::closeListeners()
{
	for (const Listener& l: _listeners)
	{
		if (l.fd > 0)
			close(l.fd);
	}
}