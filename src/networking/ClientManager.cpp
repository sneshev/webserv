#include "ClientManager.hpp"

ClientManager::ClientManager()
{}

ClientManager::~ClientManager()
{
	closeClients();
}

int	ClientManager::acceptClient(int fd, const ServerConfig& serverConfig)
{
	int clientFd = accept(fd, nullptr, nullptr);
	if (clientFd == ERROR) {
		Logger::log(DEBUG, "Failed to accept client", BRR_Red);
		return -1;
	}

	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == ERROR) {
		close(clientFd);
		throw std::runtime_error(strerror(errno));
	}

	Client client(clientFd, serverConfig);
	_clients.emplace(clientFd, client);

	Logger::logFd(INFO, "Accepted new client", clientFd, BRR_Green);
	return clientFd;
}

void	ClientManager::handleClientRead(int fd)
{
	Client& client = getClient(fd);
	client.handleRead();
}

void	ClientManager::handleClientSend(int fd)
{
	Client& client = getClient(fd);
	client.handleSend();
}

void	ClientManager::handleClientDown(int fd)
{
	Logger::logFd(INFO, "Closing client", fd, BRR_Yellow);

	close(fd);
	_clients.erase(fd);
}

bool	ClientManager::isClientMax() const
{
	return (_clients.size() == MAX_CLIENTS);
}

const Client&	ClientManager::getClient(int fd) const
{
	return _clients.at(fd);
}

bool	ClientManager::hasPendingResponse(int fd) const
{
	return getClient(fd).hasPendingResponse();
}

Client&	ClientManager::getClient(int fd)
{
	return _clients.at(fd);
}

void	ClientManager::closeClients()
{
	Logger::log(INFO, "Closing all clients...", BRR_Yellow);

	for (std::pair<const int, Client>& entry: _clients)
	{
		close(entry.first);
		Logger::logFd(DEBUG, "Closed client", entry.first, BRR_White);
	}
}

