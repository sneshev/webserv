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
	epollFd = epoll_create1(EPOLL_CLOEXEC);
	if (epollFd == ERROR) {
		close(server);
		throw(std::runtime_error(strerror(errno)));
	}
	// ADD SERVER TO EPOLL
	struct epoll_events ev;
	ev.events = EPOLLIN;
	ev.data.fd = server;
	if (epoll_ctl(epollFd, EPOLL_CTL_ADD, server, &ev) == ERROR) {
		close(server);
		close(epollFd);
		throw(std::runtime_error(strerror(errno)));
	}

	std::cout << "Server is set up to listen.\n";
}

void Server::clientShutdown(struct clients& client)
{
	if (epoll_ctl(epollFd, EPOLL_CTL_DEL, client.fd, NULL) == ERROR)
		shutdown(1, errno);
	close(client.fd);
	std::erase(clients, client.fd);
}

void Server::shutdown(int exitCode, int error)
{
	if (server > 0)
		close(server);
	if (epollFd > 0)
		close(epollFd);
	for (int i = 0; i < clients.size(); i++)
		close(clients[i].fd);

	std::cout << "Shutting down server with exitcode " << exitCode << "\n";
	if (exitCode)
		std::cerr << "Error: " << strerror(errno) << "\n";
	std::exit(exitCode);
}

void Server::acceptClient()
{
	if (clients.size() == MAX_CLIENTS) {
		std::cerr << "==TOO MANY CLIENTS==\n";
		// 	CHANGE SERVER EVENT TO 0
		return;
	}
	// CREATE CLIENT SOCKET
	int client = accept(server, nullptr, nullptr);
	if (client == ERROR)
		shutdown(1, errno);
	// SETUP SCLIENT
	if (fcntl(client, F_SETFL, O_NONBLOCK) == ERROR)
		shutdown(1, errno);
	// ASSIGN CLIENT
	clients.push_back({client, ""});
	// ADD CLIENT TO EPOLL
	struct epoll_event ev = {ev.events = EPOLLIN, ev.data.fd = client};
	if (epoll.ctl(epollFd, EPOLL_CTL_ADD, client, &ev) == ERROR)
		shutdown(1, errno);

	std::cout << "==ACCEPTED NEW CLIENT==\n";
}

void Server::receiveData(struct clients& client)
{
	char buf[4096];

	ssize_t byteCount = recv(client.fd, buf, 4096, 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client);
		return;
	}
	client.incoimng = std::string(buf, byteCount);
	struct epoll_event ev = {ev.event = EPOLLOUT, ev.data.fd = client.fd};
	if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client.fd, &ev) == ERROR)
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

void Server::sendData(struct clients& client)
{
	std::string out = client.incoming;
	out = toUppercase(out);

	ssize_t byteCount = send(client.fd, out.c_str(), out.size(), 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client, errno);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client, errno);
		return;
	}
	struct epoll.event ev = {ev.event = EPOLLIN, ev.data.fd = client.fd};
	if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client.fd, &ev) == ERROR)
		shutdown(1, errno);
}

struct clients& Server::findClient(int fd)
{
	for (int i = 0; i < clients.size(); i++)
	{
		if (fd == clients[i].fd)
			return clients[i];
	}
}

void Server::handleEpoll(int ready, struct epoll_events& events)
{
	for (int i = 0; i < ready; i++)
	{
		struct epoll_events& event = events[i];
		struct clients& client = findClient(event.fd);

		if (event.events & EPOLLIN)
		{
			std::cout << "\n==RECEIVED EPOLLIN==\n";
			if (event.fd == server)
				acceptClient();
			else
				receiveData(client);
		}
		else if (event.events & EPOLLOUT)
		{
			std::cout << "\n==RECEIVED EPOLLOUT==\n";
			sendData(client);
		}
		else if (event.events & EPOLLERR || event.events & EPOLLHUP || event.events & EPOLLNVAL)
		{
			std::cout << "\n==RECEIVED EPOLL ERROR==\n";
			std::cout << "-" << strerror(errno) << "-\n";
			clientShutdown(client);
		}
	}
}

volatile std::sig_atomic_t sigint = 0;
void handleSigint(int)
{
	sigint = 1;
}

void Server::run()
{
	struct epoll_events events[MAX_EVENTS];
	while (1)
	{
		int ready = epoll_wait(epollFd, events, MAX_EVENTS, -1);
		if (ready == ERROR) {
			if (sigint)
				shutdown(0, 0);
			shutdown(1, errno);
		}
		handleEpoll(events);
	}
}
