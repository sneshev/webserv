#include "Server.hpp"

Server::Server()
{
	try
	{
		createServerSocket();
		bindServerSocket();
		listenServerSocket();
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		throw FailedToInitialize();
	}
}

Server::~Server()
{
	close(_serverSocket);
}

void Server::createServerSocket()
{
	_serverSocket = socket(PF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);

	if (_serverSocket == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::bindServerSocket()
{
	sockaddr_in sockadd{};
	sockadd.sin_family = PF_INET;
	sockadd.sin_port = htons(8080);
	sockadd.sin_addr.s_addr = INADDR_ANY;

	if (bind(_serverSocket, (sockaddr*)&sockadd, sizeof(sockaddr_in)) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::listenServerSocket()
{
	if (listen(_serverSocket, SOMAXCONN) == ERROR)
		throw std::runtime_error(strerror(errno));
}

void Server::run()
{}

// ofcourse this function should only be called after poll
void Server::acceptClient()
{
	int clientSocket;

	clientSocket = accept(_serverSocket, nullptr, nullptr);
	if (clientSocket == ERROR)
		throw ClientRuntimeError(strerror(errno));

	Client client(clientSocket);
	_clients.push_back(client);
}

void Server::closeServer()
{
	// i should disconnect all clients gracefully
}

const char* Server::FailedToInitialize::what() const
{
	return "Failed to initialize server";
}
