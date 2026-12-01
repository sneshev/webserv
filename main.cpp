#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <poll.h>

#define ERROR -1
#define SERVER 0
#define CLIENT 1

class Server
{
	public:
		int serverSocket = -1;
		int clientSocket = -1;
		struct pollfd mypoll[2];

		void cleanup() {
			if (serverSocket > 0)
				close(serverSocket);
			if (clientSocket > 0)
				close(clientSocket);
		};
};

void setSockadd(sockaddr_in& sockadd)
{
	sockadd.sin_family = PF_INET;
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
	server.mypoll[CLIENT].events = POLLIN || POLLOUT || POLLHUP;
	server.mypoll[CLIENT].revents = 0;
}

int main()
{
	Server server;

	server.serverSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (server.serverSocket == ERROR)
		server.cleanup();

	sockaddr_in sockadd{};
	setSockadd(sockadd);
	if (bind(server.serverSocket, (sockaddr*)&sockadd, sizeof(sockaddr_in)) == ERROR)
		server.cleanup();

	if (listen(server.serverSocket, SOMAXCONN) == ERROR)
		server.cleanup();

	setServerPoll(server);

	// the loop
	while (1)
	{
		
	}
}