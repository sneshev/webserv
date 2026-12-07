#include "Server.hpp"

Server::Server()
{
	setup();
	initClients();
	initMypoll();
}

Server::~Server()
{
	shutdown(0, 0);
}

void Server::exitMessage(int error)
{
	std::cerr << "Failed to setup server: " << strerror(error) << "\n";
	std::exit(1);
}

void Server::setup()
{
	std::cout << "Attempting to setup server...\n";

	// CREATE AND SETUP SOCKET
	serverSocket = socket(IPV4, SOCK_STREAM, 0);
	if (serverSocket == ERROR)
		exitMessage(errno);
	if (fcntl(serverSocket, F_SETFL, O_NONBLOCK) == ERROR) {
		close(serverSocket);
		exitMessage(errno);
	}
	int enabled = 1;
	if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) == ERROR) {
		close(serverSocket);
		exitMessage(errno);
	}
	// BIND SOCKET
	sockaddr_in sockadd{};
	sockadd.sin_family = IPV4;
	sockadd.sin_port = htons(8080);
	sockadd.sin_addr.s_addr = INADDR_ANY;
	if (bind(serverSocket, (sockaddr*)&sockadd, sizeof(sockaddr_in)) == ERROR) {
		close(serverSocket);
		exitMessage(errno);
	}
	// LISTEN SOCKET
	if (listen(serverSocket, SOMAXCONN) == ERROR) {
		close(serverSocket);
		exitMessage(errno);
	}
	// SETUP SERVER POLLFD
	mypoll[SERVER].fd = serverSocket;
	mypoll[SERVER].events = POLLIN;
	mypoll[SERVER].revents = 0;
	std::cout << "Server is set up to listen.\n";
}

void Server::shutdown(int exitCode, int error)
{
	if (serverSocket > 0)
		close(serverSocket);

	for (int i = 0; i < CLIENTS; i++) {
		if (clientSocket[i] > 0)
			close(clientSocket[i]);
	}

	std::cerr << "Shutting down with exitCode " << exitCode << "\n";
	if (exitCode)
		std::cerr << strerror(error) << "\n";
	std::exit(exitCode);
}

void Server::clientShutdown(int client, int error)
{
	std::cerr << "Shutting down client " << client << " because of:\n";
	std::cerr << strerror(error) << "\n\n";

	close(clientSocket[client]);
	clientSocket[client] = -1;
	incoming[client] = "";
	outgoing[client] = "";
	clientCount--;

	mypoll[client].fd = -1;
	mypoll[client].events = 0;
	mypoll[client].revents = 0;

	mypoll[SERVER].events = POLLIN;
}

void Server::initMypoll()
{
	for (int i = 0; i < CLIENTS; i++)
	{
		mypoll[i].fd = -1;
		mypoll[i].events = 0;
		mypoll[i].revents = 0;
	}
}

void Server::initClients()
{
	for (int i = 0; i < CLIENTS; i++)
		clientSocket[i] = -1;
}

volatile std::sig_atomic_t sigint = 0;
void handleSigint(int)
{
	sigint = 1;
}

void Server::run()
{
	while (!sigint)
	{
		int ret = poll(mypoll, MYPOLL, -1);
		if (ret == ERROR) {
			if (sigint)
				break;
			shutdown(1, errno);
		}

		if (mypoll[SERVER].revents & POLLIN)
			acceptClient();

		handleClients();
	}
}

void Server::setClientPollfd(int client, int fd)
{
	mypoll[client].fd = fd;
	mypoll[client].events = POLLIN;
	mypoll[client].revents = 0;
}

void Server::acceptClient()
{
	if (clientCount == CLIENTS) {
		std::cerr << "==TOO MANY CLIENTS==\n";
		mypoll[SERVER].events = 0;
		return;
	}

	// CREATE SOCKET
	int socket = accept(serverSocket, nullptr, nullptr);
	if (socket == ERROR)
		shutdown(1, errno);
	// SETUP SOCKET
	if (fcntl(socket, F_SETFL, O_NONBLOCK) == ERROR)
		shutdown(1, errno);
	// ASSIGN SOCKET
	int client = 0;
	for (int i = 0; i < CLIENTS; i++)
	{
		if (clientSocket[i] == -1) {
			client = i;
			clientSocket[client] = socket;
			break;
		}
		if (i == 4) {
			std::cout << "Something went wrong, couldn't assign the socket\n";
			return;
		}
	}
	// SET CLIENT POLL
	setClientPollfd(client, socket);

	std::cout << "==Accepted new client number " << client << ": fd " << socket << "==\n";
	clientCount++;
}

void Server::handleClients()
{
	for (int i = 0; i < CLIENTS; i++)
	{
		if (clientSocket[i] == -1)
			continue;

		struct pollfd &client = mypoll[i];
		if (client.revents & POLLIN)
		{
			std::cout << "\n==Received a POLLIN==\n";
			receiveData(i);
		}
		else if (client.revents & POLLOUT)
		{
			std::cout << "\n==Received a POLLOUT==\n";
			sendData(i);
		}
		else if (client.revents & POLLERR)
		{
			std::cout << "\n==Received a POLLERR==\n";
			clientShutdown(i, errno);
		}
		else if (client.revents & POLLHUP)
		{
			std::cout << "\n==Received a POLLHUP==\n";
			clientShutdown(i, errno);
		}
		else if (client.revents & POLLNVAL)
		{
			std::cout << "\n==Receiven a POLLNVAL==\n";
			clientShutdown(i, errno);
		}
	}
}

void Server::receiveData(int client)
{
	char buf[4096];

	ssize_t byteCount = recv(clientSocket[client], buf, 4096, 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client, errno);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client, errno);
		return;
	}

	incoming[client] = std::string(buf, byteCount);
	std::cout << "Received message from client " << client << " with fd " << clientSocket[client] << ":\n";
	std::cout << incoming[client] << "\n\n";
	mypoll[client].events = POLLOUT;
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
	std::string &out = outgoing[client];

	out = incoming[client];
	out = toUppercase(out);

	std::cout << "Sending message to client " << client << " with fd " << clientSocket[client] << ":\n";
	std::cout << out << "\n\n";
	ssize_t byteCount = send(clientSocket[client], out.c_str(), out.size(), 0);
	if (byteCount == CONNECTION_CLOSED) {
		clientShutdown(client, errno);
		return;
	}
	if (byteCount == ERROR) {
		clientShutdown(client, errno);
		return;
	}

	out = "";
	mypoll[client].events = POLLIN;
}