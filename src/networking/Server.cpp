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
{}

addrinfo createHints()
{
	addrinfo hints{};
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;

	return hints;
}

void printListener(const Listener& listener, const std::string& message)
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

void Server::setupListeners(const std::vector<ServerConfig>& serverConfigs)
{
	for (const ServerConfig& serverConfig: serverConfigs)
	{
		const std::vector<ListenEndpoint> &endpoints = serverConfig.getEndpoints();
		for (const ListenEndpoint& endpoint: endpoints)
		{
			const char*	host = endpoint.host.c_str();
			std::string sport = std::to_string(endpoint.port);
			const char*	port = sport.c_str();
			addrinfo	hints = createHints();
			addrinfo*	res = nullptr;

			int status = getaddrinfo(host, port, &hints, &res);
			if (status)
				throw std::runtime_error(gai_strerror(status));

			std::unique_ptr<addrinfo, AddrinfoDeleter> uniqueRes(res);
			for (addrinfo* ai = res; ai != nullptr; ai = ai->ai_next)
			{
				Listener listener(ai, serverConfig);
				printListener(listener, "Attempting to set up listener");

				createListeningSocket(listener);
				bindListeningSocket(listener);
				listenListeningSocket(listener);
	
				_listeners.push_back(listener);
				printListener(listener, "Succesfully set up listener");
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
		if (l.fd > 0) {
			close(l.fd);
		}
	}
}