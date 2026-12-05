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

		void cleanup() {
			std::cout << "CLEANING UP";
			if (serverSocket > 0)
				close(serverSocket);
			if (clientSocket > 0)
				close(clientSocket);
			exit(1);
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

/* right now we are simply expecting all data to recv in one pollin*/
void receiveData(Server& server)
{
	char buf[4096];

	while (1)
	{
		ssize_t byteCount = recv(server.clientSocket, buf, 4096, 0);
		if (byteCount == 0)
			break ;
		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return ;
			if (errno == EINTR)
				continue ;
			server.cleanup();
		}
		server.incoming += std::string(buf, byteCount);
	}
	server.mypoll[CLIENT].events = POLLOUT;
}

/* right now we are simply expecting all data to send in one pollout*/
void sendData(Server& server)
{
	server.outgoing = server.incoming;
	server.incoming = "";
	for (char& c : server.outgoing)
		c = toupper(c);

	std::string& outgoing = server.outgoing;
	while (!server.outgoing.empty())
	{
		ssize_t byteCount = send(server.clientSocket, outgoing.c_str(), outgoing.size(), 0);
		if (byteCount == 0)
			return ;
		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return ;
			if (errno == EINTR)
				continue ;
			server.cleanup();
		}
		server.outgoing = outgoing.substr(byteCount);
	}
	server.outgoing = "";
	server.mypoll[CLIENT].events = POLLIN;
}

void printPollfd(struct pollfd& mypoll)
{
	std::cout << "fd: " << mypoll.fd << "\n";
	std::cout << "events: " << mypoll.events << "\n";
	std::cout << "revents: " << mypoll.revents << "\n";
}

int main()
{
	Server server;

	server.serverSocket = socket(IPV4, SOCK_STREAM, 0);
	if (server.serverSocket == ERROR)
		server.cleanup();
	if (fcntl(server.serverSocket, F_SETFL, O_NONBLOCK) == ERROR)
		server.cleanup();

	sockaddr_in sockadd{};
	setSockadd(sockadd);
	if (bind(server.serverSocket, (sockaddr*)&sockadd, sizeof(sockaddr_in)) == ERROR)
		server.cleanup();

	if (listen(server.serverSocket, SOMAXCONN) == ERROR)
		server.cleanup();

	setServerPoll(server);

	std::cout << "Starting poll for listening:\n";
	int ret = poll(&(server.mypoll[SERVER]), 1, -1);
	if (ret == ERROR)
		server.cleanup();
	if (server.mypoll[SERVER].revents & POLLIN)
	{
		int socket = accept(server.serverSocket, nullptr, nullptr);
		if (socket == ERROR)
			server.cleanup();
		if (fcntl(socket, O_NONBLOCK) == ERROR)
			server.cleanup();
		server.clientSocket = socket;
		setClientPoll(server);
		std::cout << "Accepted a client...\n";
	}
	std::cout << "Finished poll for listening.\n";

	std::cout << "Starting the loop...\n";
	int i = 1;
	// the loop
	while (1)
	{
		std::cout << "Starting poll number " << i << "\n";
		ret = poll(&(server.mypoll[CLIENT]), 1, -1);
		if (ret == ERROR)
			server.cleanup();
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
			server.cleanup();
		}
		else if (server.mypoll[CLIENT].revents & POLLERR)
		{
			std::cout << "Received a POLLERR\n";
			server.cleanup();
		}
		else if (server.mypoll[CLIENT].revents & POLLNVAL)
		{
			std::cout << "Receiven a POLLNVAL\n";
			server.cleanup();
		}
		i++;
	}
}