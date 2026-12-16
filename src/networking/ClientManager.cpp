#include "ClientManager.hpp"

ClientManager::ClientManager()
{}

ClientManager::~ClientManager()
{
	closeClients();
}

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
	std::cout << "Closing client with fd " << fd << "\n";
	close(fd);
	_clients.erase(fd);
}

const char* ClientManager::TooManyClientsException::what() const noexcept
{
	return "Too many clients";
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

void	ClientManager::closeClients()
{
	for (std::pair<const int, Client>& entry: _clients)
	{
		std::cout << "Closing client with fd " << entry.first << "\n";
		close(entry.first);
	}
}

Client&	ClientManager::getClient(int fd)
{
	return _clients.at(fd);
}