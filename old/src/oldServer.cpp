#include "Server.hpp"

Server::Server(const ServerConfig& config) : _config(config)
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
{
	/*handle poll in here and only call acceptClient, handleIncomingData
	and handleOutgoingData through poll*/
}


void Server::acceptClient()
{
	int clientSocket;

	clientSocket = accept(_serverSocket, nullptr, nullptr);
	if (clientSocket == ERROR)
		throw std::runtime_error(strerror(errno));

	Client client(clientSocket, _config);
	_clients.push_back(client);
}

void Server::handleIncomingData()
{
	try
	{
		_client[x].handleRequest
	}
	catch(/*catch runtime_error*/)
	{
		/*display set errno*/
		/*throw ClientRuntimeError, but it isnt needed actually, just close the connection
		so when do we need this? put it back in client.hpp?*/
	}
}

void Server::handleOutgoingData()
{
}

void Server::closeClient()
{}

void Server::closeServer()
{
	// i should disconnect all clients gracefully, call closeClient
}

const char* Server::FailedToInitialize::what() const
{
	return "Failed to initialize server";
}

Client::ClientRuntimeError::ClientRuntimeError(const std::string& message)
: std::runtime_error(message)
{}
