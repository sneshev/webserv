#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <poll.h>
#include <ctype.h>
#include <fcntl.h>

#define ERROR -1
#define SERVER 0
#define CLIENT 1
#define CONNECTION_CLOSED 0
// #define IPV4 AF_INET
#define IPV4 PF_INET

class Server
{
	public:
		int serverSocket = -1;
		int clientSocket = -1;
		struct pollfd mypoll[2];

		std::string incoming;
		std::string outgoing;

		void cleanup(int exitCode) {
			std::cout << "CLEANING UP";
			if (serverSocket > 0)
				close(serverSocket);
			if (clientSocket > 0)
				close(clientSocket);
			exit(exitCode);
		};
};

void setSockadd(sockaddr_in& sockadd)
{
	sockadd.sin_family = IPV4;
	sockadd.sin_port = htons(8080);
	sockadd.sin_addr.s_addr = INADDR_ANY;
}

void setServerPoll(Server& server)
{
	server.mypoll[SERVER].fd = server.serverSocket;
	server.mypoll[SERVER].events = POLLIN;
	server.mypoll[SERVER].revents = 0;
}

void setClientPoll(Server& server)
{
	server.mypoll[CLIENT].fd = server.clientSocket;
	server.mypoll[CLIENT].events = POLLIN;
	server.mypoll[CLIENT].revents = 0;
}

/* right now we are simply expecting all data to recv in one pollin, 
and we are only monitoring our one client*/
void receiveData(Server& server)
{
	char buf[4096];

	while (1)
	{
		ssize_t byteCount = recv(server.clientSocket, buf, 4096, 0);
		if (byteCount == CONNECTION_CLOSED)
			server.cleanup(0);
		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break;
			server.cleanup(1);
		}
		server.incoming += std::string(buf, byteCount);
	}
	server.mypoll[CLIENT].events = POLLOUT;
}

/* right now we are simply expecting all data to send in one pollout, 
and only to send to our one client*/
void sendData(Server& server)
{
	server.outgoing = server.incoming;
	server.incoming = "";
	for (char& c: server.outgoing)
		c = toupper(c);

	std::string &out = server.outgoing;
	while (!out.empty())
	{
		ssize_t byteCount = send(server.clientSocket, out.c_str(), out.size(), 0);
		if (byteCount == CONNECTION_CLOSED)
			server.cleanup(0);
		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break;
			server.cleanup(1);
		}
		out = out.substr(byteCount);
	}
	server.outgoing = "";
	server.mypoll[CLIENT].events = POLLIN;
}

void acceptClient(Server& server)
{
	std::cout << "Starting poll for listening:\n";

	int ret = poll(&(server.mypoll[SERVER]), 1, -1);
	if (ret == ERROR)
		server.cleanup(1);

	if (server.mypoll[SERVER].revents & POLLIN)
	{
		int socket = accept(server.serverSocket, nullptr, nullptr);
		if (socket == ERROR)
			server.cleanup(1);
		if (fcntl(socket, F_SETFL, O_NONBLOCK) == ERROR)
			server.cleanup(1);
		server.clientSocket = socket;
		setClientPoll(server);

		std::cout << "Accepted a client...\n";
	}

	std::cout << "Finished poll for listening.\n";
}

int main()
{
	Server server;

	server.serverSocket = socket(IPV4, SOCK_STREAM, 0);
	if (server.serverSocket == ERROR)
		server.cleanup(1);
	if (fcntl(server.serverSocket, F_SETFL, O_NONBLOCK) == ERROR)
		server.cleanup(1);

	sockaddr_in sockadd{};
	setSockadd(sockadd);
	if (bind(server.serverSocket, (sockaddr*)&sockadd, sizeof(sockaddr_in)) == ERROR)
		server.cleanup(1);

	if (listen(server.serverSocket, SOMAXCONN) == ERROR)
		server.cleanup(1);

	setServerPoll(server);

	acceptClient(server);

	std::cout << "Starting the loop...\n";
	int i = 1;
	// the loop
	while (1)
	{
		std::cout << "Starting poll number " << i << "\n";

		int ret = poll(&(server.mypoll[CLIENT]), 1, -1);
		if (ret == ERROR)
			server.cleanup(1);

		if (server.mypoll[CLIENT].revents & POLLIN)
		{
			std::cout << "Received a POLLIN\n";
			receiveData(server);
		}
		else if (server.mypoll[CLIENT].revents & POLLOUT)
		{
			std::cout << "Received a POLLOUT\n";
			sendData(server);
		}
		else if (server.mypoll[CLIENT].revents & POLLHUP)
		{
			std::cout << "Received a POLLHUP\n";
			server.cleanup(0);
		}
		else if (server.mypoll[CLIENT].revents & POLLERR)
		{
			std::cout << "Received a POLLERR\n";
			server.cleanup(0);
		}
		else if (server.mypoll[CLIENT].revents & POLLNVAL)
		{
			std::cout << "Receiven a POLLNVAL\n";
			server.cleanup(0);
		}
		i++;
	}
}
