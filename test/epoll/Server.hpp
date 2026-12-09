#pragma once

#include <csignal>
#include <string>
#include <vector>
#include <iostream>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <exception>
#include <string.h>
#include <errno.h>
#include <utility>

#define ERROR -1
#define MAX_CLIENTS 2
#define MAX_EVENTS 1024
#define CONNECTION_CLOSED 0
#define IPV4 PF_INET

extern volatile std::sig_atomic_t sigint;
void handleSigint(int);

struct Clients
{
	int fd;
	std::string message;
};

class Server
{
	public:
		Server();
		~Server();
		void run();

	private:
		int server = -1;
		std::vector<Clients> clients;
		int epollFd = -1;

		void setup();
		void shutdown(int exitCode, int error);
		void clientShutdown(Clients& client, int error);
		void acceptClient();
		void handleEpoll(int ready, epoll_event* events);
		Clients& findClient(int fd);
		void receiveData(Clients& client);
		void sendData(Clients& client);
};