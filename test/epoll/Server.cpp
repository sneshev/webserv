#include "Server.hpp"

Server::Server()
{
	try
	{
		setup();
	}
	catch(const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << "\n";
		throw(std::runtime_error("Server Setup failed"));
	}
}

Server::~Server()
{
	shutdown(0, 0);
}

void Server::setup()
{
	std::cout << "Attempting to setup server...\n";

	// CREATE AND SETUP SERVER SOCKET
	server = socket(IPV4, SOCK_STREAM, 0);
	if (server == ERROR)
		throw(std::runtime_error(strerror(errno)));
	// SETUP NON-BLOCKING
	if (fcntl(server, F_SETFL, O_NONBLOCK) == ERROR) {
		close(server);
		throw(std::runtime_error(strerror(errno)));
	}
	// SET REUSABLE ADDRESS
	int enabled = 1;
	if (setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) == ERROR) {
		close(server);
		throw(std::runtime_error(strerror(errno)));
	}
	// BIND SOCKET
	sockaddr_in sockadd{};
	sockadd.sin_family = IPV4;
	sockadd.sin_port = htons(8080);
	sockadd.sin_addr.s_addr = INADDR_ANY;
	if (bind(server, (sockaddr*)&sockadd, sizeof(sockaddr_in)) == ERROR) {
		close(server);
		throw(std::runtime_error(strerror(errno)));
	}
	// LISTEN SOCKET
	if (listen(server, SOMAXCONN) == ERROR) {
		close(server);
		throw(std::runtime_error(strerror(errno)));
	}
	// SETUP EPOLL
	epollFd = epoll_create(1);
	if (epollFd == ERROR) {
		close(server);
		throw(std::runtime_error(strerror(errno)));
	}
	// ADD SERVER TO EPOLL
	epoll_event ev = createEvent(EPOLLIN, server);
	if (epoll_ctl(epollFd, EPOLL_CTL_ADD, server, &ev) == ERROR) {
		close(server);
		close(epollFd);
		throw(std::runtime_error(strerror(errno)));
	}

	std::cout << "Server is set up to listen.\n";
}

void Server::clientShutdown(int client)
{
	close(client);
	clients.erase(client);
	
	// ALLOW ACCEPT AGAIN IF MAX CLIENTS WAS REACHED
	if (clients.size() < MAX_CLIENTS)
	{
		epoll_event ev = createEvent(EPOLLIN, server);
		if (epoll_ctl(epollFd, EPOLL_CTL_MOD, server, &ev) == ERROR)
			shutdown(1, errno);
	}
}

void Server::shutdown(int exitCode, int error)
{
	if (server > 0)
		close(server);
	if (epollFd > 0)
		close(epollFd);
	for (auto it = clients.begin(); it != clients.end(); ++it)
		close(it->first);

	std::cout << "Shutting down server with exitcode " << exitCode << "\n";
	if (exitCode)
		std::cerr << "Error: " << strerror(error) << "\n";
	std::exit(exitCode);
}

void Server::acceptClient()
{
	if (clients.size() == MAX_CLIENTS) {
		std::cerr << "==TOO MANY CLIENTS==\n";
		epoll_event ev = createEvent(0, server);
		if (epoll_ctl(epollFd, EPOLL_CTL_MOD, server, &ev) == ERROR)
			shutdown(1, errno);
		return;
	}
	// CREATE CLIENT SOCKET
	int client = accept(server, nullptr, nullptr);
	if (client == ERROR)
		shutdown(1, errno);
	// SETUP SOCKET
	if (fcntl(client, F_SETFL, O_NONBLOCK) == ERROR)
		shutdown(1, errno);
	// ADD CLIENT TO SERVER
	clients[client] = "";
	// ADD CLIENT TO EPOLL
	epoll_event ev = createEvent(EPOLLIN, client);
	if (epoll_ctl(epollFd, EPOLL_CTL_ADD, client, &ev) == ERROR)
		shutdown(1, errno);

	std::cout << "==ACCEPTED NEW CLIENT==\n";
}

void Server::receiveData(int client)
{
	char buf[4096];

	ssize_t byteCount = recv(client, buf, 4096, 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client);
		return;
	}
	clients[client] = std::string(buf, byteCount);
	epoll_event ev = createEvent(EPOLLOUT, client);
	if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client, &ev) == ERROR)
		shutdown(1, errno);
}

std::string toUppercase(std::string& incoming)
{
	std::string outgoing = incoming;
	incoming = "";

	for (char &c: outgoing)
		c = toupper(c);

	return outgoing;
}

void Server::sendData(int client)
{
	std::string out = clients[client];
	out = toUppercase(out);

	ssize_t byteCount = send(client, out.c_str(), out.size(), 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client);
		return;
	}
	struct epoll_event ev = createEvent(EPOLLIN, client);

	if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client, &ev) == ERROR)
		shutdown(1, errno);
}

// IT DOESNT HANDLE MULTIPLE RETURNED EVENTS, IT SHOULD
void Server::handleEpoll(int ready, epoll_event* events)
{
	for (int i = 0; i < ready; i++)
	{
		epoll_event& event = events[i];

		if (event.events & EPOLLIN && event.data.fd == server)
		{
			std::cout << "\n==RECEIVED INCOMING CLIENT==\n";
			acceptClient();
			continue;
		}

		int client = event.data.fd;

		if (event.events & EPOLLIN) {
			std::cout << "\n==RECEIVED EPOLLIN==\n";
				receiveData(client);
		}
		else if (event.events & EPOLLOUT)
		{
			std::cout << "\n==RECEIVED EPOLLOUT==\n";
			sendData(client);
		}
		else if (event.events & EPOLLHUP)
		{
			std::cout << "\n==RECEIVE EPOLLHUP==\n";
			clientShutdown(client);
		}
		else if (event.events & EPOLLERR)
		{
			std::cout << "\n==RECEIVED EPOLL ERROR==\n";
			clientShutdown(client);
		}
	}
}

epoll_event createEvent(uint32_t events, int fd)
{
	epoll_event ev;
	ev.events = events;
	ev.data.fd = fd;

	return ev;
}

volatile std::sig_atomic_t sigint = 0;
void handleSigint(int)
{
	sigint = 1;
}

void Server::run()
{
	struct epoll_event events[MAX_EVENTS];
	while (1)
	{
		int ready = epoll_wait(epollFd, events, MAX_EVENTS, -1);
		if (ready == ERROR) {
			if (sigint)
				shutdown(0, 0);
			shutdown(1, errno);
		}
		handleEpoll(ready, events);
	}
}