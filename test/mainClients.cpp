#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <poll.h>
#include <ctype.h>
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>

#define ERROR -1
#define SERVER 5
#define CONNECTION_CLOSED 0
// #define IPV4 AF_INET
#define IPV4 PF_INET

class Server
{
	public:
		int serverSocket = -1;
		int clientSocket[5] = {-1, -1, -1, -1, -1};
		int clientCount = 0;
		struct pollfd mypoll[6];

		std::string incoming[5];
		std::string outgoing[5];

		void shutdown(int exitCode, int error) {
			if (serverSocket > 0)
				close(serverSocket);
			for (int i = 0; i < 5; i++) {
				if (clientSocket[i] > 0)
					close(clientSocket[i]);
			}
			std::cerr << "Shutdown with exitCode " << exitCode << "\n";
			if (exitCode)
				std::cerr << strerror(error) << "\n";
			exit(exitCode);
		}
};

void setClientPollfd(struct pollfd& mypoll, int fd)
{
	mypoll.fd = fd;
	mypoll.events = POLLIN;
	mypoll.revents = 0;
}

void setupServer(Server& server)
{
	// CREATE AND SETUP SOCKET
	server.serverSocket = socket(IPV4, SOCK_STREAM, 0);
	if (server.serverSocket == ERROR)
		server.shutdown(1, errno);
	if (fcntl(server.serverSocket, F_SETFL, O_NONBLOCK) == ERROR)
		server.shutdown(1, errno);

	// BIND SOCKET
	sockaddr_in sockadd{};
	sockadd.sin_family = IPV4;
	sockadd.sin_port = htons(8080);
	sockadd.sin_addr.s_addr = INADDR_ANY;
	if (bind(server.serverSocket, (sockaddr*)&sockadd, sizeof(sockaddr_in)) == ERROR)
		server.shutdown(1, errno);

	// LISTEN SOCKET
	if (listen(server.serverSocket, SOMAXCONN) == ERROR)
		server.shutdown(1, errno);

	// SETUP SERVER POLLFD
	server.mypoll[SERVER].fd = server.serverSocket;
	server.mypoll[SERVER].events = POLLIN;
	server.mypoll[SERVER].revents = 0;

	std::cout << "Server is setup to listen...\n";
}

void acceptClient(Server& server)
{
	if (server.clientCount == 5) {
		std::cerr << "==TOO MANY CLIENTS==\n";
		server.mypoll[SERVER].events = 0;
		return;
	}

	// CREATE SOCKET
	int socket = accept(server.serverSocket, nullptr, nullptr);
	if (socket == ERROR)
		server.shutdown(1, errno);
	// SETUP SOCKET
	if (fcntl(socket, F_SETFL, O_NONBLOCK) == ERROR)
		server.shutdown(1, errno);
	// ASSIGN SOCKET
	server.clientSocket[server.clientCount] = socket;
	// SET CLIENT POLL
	setClientPollfd(server.mypoll[server.clientCount], socket);

	std::cout << "==Accepted new client number " << server.clientCount << "\n";
	server.clientCount++;
}

void receiveData(Server& server, int client)
{
	char buf[4096];

	ssize_t byteCount = recv(server.clientSocket[client], buf, 4096, 0);
	if (byteCount == CONNECTION_CLOSED)
		server.shutdown(0, 0);
	if (byteCount == ERROR)
		server.shutdown(1, errno);

	std::cout << "Received message from client " << client << " with fd " << server.clientSocket[client] << ":\n";
	server.incoming[client] = std::string(buf, byteCount);
	std::cout << server.incoming[client] << "\n\n";
	server.mypoll[client].events = POLLOUT;
}

std::string toUppercase(std::string& incoming)
{
	std::string outgoing = incoming;
	incoming = "";

	for (char &c: outgoing)
		c = toupper(c);

	return outgoing;
}

void sendData(Server& server, int client)
{
	std::string &out = server.outgoing[client];

	out = server.incoming[client];
	out = toUppercase(out);

	std::cout << "Sending message to client " << client << " with fd " << server.clientSocket[client] << ":\n";
	std::cout << out << "\n\n";
	ssize_t byteCount = send(server.clientSocket[client], out.c_str(), out.size(), 0);
	if (byteCount == CONNECTION_CLOSED)
		server.shutdown(0, 0);
	if (byteCount == ERROR)
		server.shutdown(1, errno);

	out = "";
	server.mypoll[client].events = POLLIN;
}

void handleClients(Server& server)
{
	for (int i = 0; i < server.clientCount; i++)
	{
		struct pollfd& client = server.mypoll[i];
		if (client.revents & POLLIN)
		{
			std::cout << "==Received a POLLIN==\n";
			receiveData(server, i);
		}
		else if (client.revents & POLLOUT)
		{
			std::cout << "==Received a POLLOUT==\n";
			sendData(server, i);
		}
		else if (client.revents & POLLERR)
		{
			std::cout << "==Received a POLLERR==\n";
			server.shutdown(1, errno);
		}
		else if (client.revents & POLLHUP)
		{
			std::cout << "==Received a POLLHUP==\n";
			server.shutdown(0, 0);
		}
		else if (client.revents & POLLNVAL)
		{
			std::cout << "==Receiven a POLLNVAL==\n";
			server.shutdown(1, errno);
		}
	}
}

int main()
{
	Server server;
	setupServer(server);

	while (1)
	{
		int ret = poll(server.mypoll, 6, -1);
		if (ret == ERROR)
			server.shutdown(1, errno);

		if (server.mypoll[SERVER].revents & POLLIN)
			acceptClient(server);

		handleClients(server);
	}
}