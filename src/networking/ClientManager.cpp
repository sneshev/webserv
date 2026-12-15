#include "ClientManager.hpp"

ClientManager::ClientManager()
{}

ClientManager::~ClientManager()
{}

int	ClientManager::acceptClient(int fd, const ServerConfig& serverConfig)
{
	if (_clients.size() == MAX_CLIENTS)
		throw TooManyClientsException();

	int clientFd = accept(fd, nullptr, nullptr);
	if (clientFd == ERROR)
		throw std::runtime_error(strerror(errno));

	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == ERROR)
		throw std::runtime_error(strerror(errno));

	Client client(clientFd, serverConfig);
	_clients.emplace(clientFd, client);

	return clientFd;
}

void	ClientManager::handleClientRead(int fd)
{

}

void	ClientManager::handleClientSend(int fd)
{

}

void	ClientManager::handleClientDown(int fd)
{

}

const char* ClientManager::TooManyClientsException::what() const noexcept
{
	return "Too many clients";
}

bool	ClientManager::isClientMax() const
{
	return (_clients.size() == MAX_CLIENTS);
}