#include "Server.hpp"

Server::Server(const std::vector<ServerConfig>& serverConfigs)
{
	try
	{
		setupListeners(serverConfigs);
	}
	catch(const std::exception& e)
	{
		closeListeners();
		std::cerr << "Error: " << e.what() << '\n';
		throw std::runtime_error("Server setup failed");
	}
	
}

Server::~Server()
{}

void Server::setupListeners(const std::vector<ServerConfig>& serverConfigs)
{
	std::cout << "Attempting to setup server...\n";

	for (const ServerConfig& serverConfig: serverConfigs)
	{
		const std::vector<ListenEndpoint>& endpoints = serverConfig.getEndpoints();
		for (const ListenEndpoint& endpoint: endpoints)
		{
			struct addrinfo hints = {};
			hints.ai_family = AF_UNSPEC;
			struct addrinfo *res = nullptr;

			int status = getaddrinfo(endpoint.host.c_str(), std::to_string(endpoint.port).c_str(), &hints, &res);
			if (status)
				throw std::runtime_error(gai_strerror(status));

			std::unique_ptr<addrinfo, AddrInfoDeleter> uniqueRes(res);
			for (struct addrinfo* ai = uniqueRes.get(); ai != nullptr; ai = ai->ai_next)
			{
				Listener listener(ai->ai_addr, serverConfig);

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
	listener.fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);

	if (listener.fd == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::bindListeningSocket(Listener& listener)
{
	if (bind(listener.fd, &listener.sockadd, listener.sockadd.addrlen) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::listenListeningSocket(Listener& listener)
{
	if (listen(listener.fd, SOMAXCONN) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::closeListeners()
{
	for (const Listener l: _listeners)
	{
		if (l.fd > 0)
			close(l.fd);
	}
}