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
	epoll_event ev = createEvent(EPOLLIN, server, nullptr);
	if (epoll_ctl(epollFd, EPOLL_CTL_ADD, server, &ev) == ERROR) {
		close(server);
		close(epollFd);
		throw(std::runtime_error(strerror(errno)));
	}

	std::cout << "Server is set up to listen.\n";
}

void Server::clientShutdown(Clients& client)
{

}

void Server::shutdown(int exitCode, int error)
{
	if (server > 0)
		close(server);
	if (epollFd > 0)
		close(epollFd);
	for (auto it = clients.begin(); it != clients.end(); ++it)
		close(it->fd);

	std::cout << "Shutting down server with exitcode " << exitCode << "\n";
	if (exitCode)
		std::cerr << "Error: " << strerror(error) << "\n";
	std::exit(exitCode);
}

void Server::acceptClient()
{
	if (clients.size() == MAX_CLIENTS) {
		std::cerr << "==TOO MANY CLIENTS==\n";
		epoll_event ev = createEvent(0, server, nullptr);
		if (epoll_ctl(epollFd, EPOLL_CTL_MOD, server, &ev) == ERROR)
			shutdown(1, errno);
		return;
	}
	// CREATE CLIENT SOCKET
	int socket = accept(server, nullptr, nullptr);
	if (socket == ERROR)
		shutdown(1, errno);
	// SETUP SOCKET
	if (fcntl(socket, F_SETFL, O_NONBLOCK) == ERROR)
		shutdown(1, errno);
	// ADD CLIENT TO SERVER
	Clients client = {socket, ""};
	clients.push_back(client);
	// ADD CLIENT TO EPOLL
	epoll_event ev = createEvent(EPOLLIN, -1, &client);
	if (epoll_ctl(epollFd, EPOLL_CTL_ADD, socket, &ev) == ERROR)
		shutdown(1, errno);

	std::cout << "==ACCEPTED NEW CLIENT==\n";
}

void Server::receiveData(epoll_event& event)
{
	char buf[4096];
	Clients& client = *static_cast<Clients*>(event.data.ptr);

	ssize_t byteCount = recv(client.fd, buf, 4096, 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client);
		return;
	}
	client.message = std::string(buf, byteCount);
	epoll_event ev;
	ev.events = EPOLLOUT;
	ev.data.fd = client.fd;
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

void Server::sendData(epoll_event& event)
{
	std::string out = client.message;
	out = toUppercase(out);

	ssize_t byteCount = send(client.fd, out.c_str(), out.size(), 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client);
		return;
	}
	struct epoll_event ev;
	ev.events = EPOLLIN;
	ev.data.fd = client.fd;
	if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client.fd, &ev) == ERROR)
		shutdown(1, errno);
}


void Server::handleEpoll(int ready, struct epoll_event* events)
{
	for (int i = 0; i < ready; i++)
	{
		epoll_event& event = events[i];

		if (event.events & EPOLLIN && !event.data.ptr) {
			acceptClient();
			continue ;
		}

		if (event.events & EPOLLIN) {
			std::cout << "\n==RECEIVED EPOLLIN==\n";
				receiveData();
		}
		else if (event.events & EPOLLOUT)
		{
			std::cout << "\n==RECEIVED EPOLLOUT==\n";
			sendData();
		}
		else if (event.events & EPOLLHUP)
		{
			std::cout << "\n==RECEIVE EPOLLHUP==\n";
			clientShutdown();
		}
		else if (event.events & EPOLLERR)
		{
			std::cout << "\n==RECEIVED EPOLL ERROR==\n";
			clientShutdown();
		}
	}
}

epoll_event createEvent(uint32_t events, int fd, void* ptr)
{
	epoll_event ev;
	ev.events = events;
	if (ptr)
		ev.data.ptr = ptr;
	else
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
