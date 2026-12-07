#pragma once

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
#include <string.h>

#define ERROR -1
#define SERVER 3
#define CLIENTS 3
#define CONNECTION_CLOSED 0
// #define IPV4 AF_INET
#define IPV4 PF_INET

class Server
{
	public:
		void setup();
		void run();

	private:
		int serverSocket = -1;
		int clientSocket[5] = {-1, -1, -1, -1, -1};
		int clientCount = 0;
		struct pollfd mypoll[6];

		std::string incoming[5];
		std::string outgoing[5];

		void initMypoll();
		void shutdown(int exitCode, int error);
		void clientShutdown(int client, int error);
		void acceptClient();
		void handleClients();
		void exitMessage(int error);
		void setClientPollfd(int client, int fd);
		void receiveData(int client);
		void sendData(int client);
};