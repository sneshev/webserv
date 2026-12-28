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
	if (clientFd == ERROR)
		return -1;

	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == ERROR) {
		close(clientFd);
		throw std::runtime_error(strerror(errno));
	}

	Client client(clientFd, serverConfig);
	_clients.emplace(clientFd, client);

	Logger::log(INFO, std::string("Accepted new client with fd " + clientFd));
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
	Logger::log(INFO, std::string("Closing client with fd " + fd), BRR_Red);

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
	Logger::log(INFO, "Closing all clients...");

	for (std::pair<const int, Client>& entry: _clients)
	{
		close(entry.first);
		Logger::log(DEBUG, std::string("Closed client with fd " + entry.first));
	}
}

