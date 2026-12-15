#include "Client.hpp"

Client::Client(int fd, const ServerConfig& serverConfig) : _fd(fd), _serverConfig(serverConfig)
{}

Client::~Client()
{}

void	Client::receiveData()
{}

void	Client::sendData()
{}