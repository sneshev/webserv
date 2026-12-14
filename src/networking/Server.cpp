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
	std::cout << "No errors encountered\n";
}

Server::~Server()
{}

void Server::setupListeners(const std::vector<ServerConfig>& serverConfigs)
{
	std::cerr << "Attempting to setup server...\n";

	for (const ServerConfig& serverConfig: serverConfigs)
	{
		const std::vector<ListenEndpoint> &endpoints = serverConfig.getEndpoints();
		for (const ListenEndpoint& endpoint: endpoints)
		{
			struct addrinfo hints = {};
			hints.ai_family = AF_UNSPEC;
			hints.ai_socktype = SOCK_STREAM;
			hints.ai_protocol = IPPROTO_TCP;
			struct addrinfo *res = nullptr;

			int status = getaddrinfo(endpoint.host.c_str(), std::to_string(endpoint.port).c_str(), &hints, &res);
			if (status)
				throw std::runtime_error(gai_strerror(status));

			std::unique_ptr<addrinfo, AddrinfoDeleter> uniqueRes(res);
			for (struct addrinfo* ai = res; ai != nullptr; ai = ai->ai_next)
			{
				std::cout << "Creating listener: " << endpoint.host << " " << endpoint.port << "\n";

				Listener listener(ai, serverConfig);

				createListeningSocket(listener);
				bindListeningSocket(listener);
				listenListeningSocket(listener);
	
				_listeners.push_back(listener);
				std::cerr << "Succesfully set up listener: " << endpoint.host << " " << endpoint.port << "\n";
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