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
#include <csignal>

#define ERROR -1
#define SERVER 3
#define CLIENTS 3
#define MYPOLL 4
#define CONNECTION_CLOSED 0
// #define IPV4 AF_INET
#define IPV4 PF_INET

extern volatile std::sig_atomic_t sigint;
void handleSigint(int);

class Server
{
	public:
		Server();
		~Server();
		void run();

	private:
		int serverSocket = -1;
		int clientSocket[CLIENTS];
		int clientCount = 0;
		struct pollfd mypoll[MYPOLL];

		std::string incoming[CLIENTS];
		std::string outgoing[CLIENTS];

		void initClients();
		void initMypoll();
		void setup();
		void shutdown(int exitCode, int error);
		void clientShutdown(int client, int error);
		void acceptClient();
		void handleClients();
		void exitMessage(int error);
		void setClientPollfd(int client, int fd);
		void receiveData(int client);
		void sendData(int client);
};