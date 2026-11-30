#include "Client.hpp"

Client::Client(int clientSocket, const ServerConfig& config) : _clientSocket(clientSocket), _config(config)
{}

Client::~Client()
{
	closeSocket();
}

void Client::closeSocket()
{
	// i dont think it will ever be invalid because we will not create client without valid socket
	if (_clientSocket > 0)
		close(_clientSocket);

	_clientSocket = -1;
}

void Client::receiveData()
{
	char	buf[4096];

	while (1)
	{
		ssize_t byteCount = recv(_clientSocket, buf, 4096, 0);

		if (byteCount == CONNECTION_CLOSED)
			closeSocket();

		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return ;
			if (errno == EINTR)
				continue ;
			// else we should close the client? I have to look through all the errno cases again
		}

		_httpParser.appendUnparsedBuffer(std::string(buf, byteCount));
	}
}

void Client::sendData()
{
	std::string response = _httpResponse.front();

	while (1)
	{
		ssize_t byteCount = send(_clientSocket, response.c_str(), response.size());

		if (byteCount == CONNECTION_CLOSED)
			closeSocket();

		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break ;
			if (errno == EINTR)
				continue ;
			// else we should close the client? I have to look through all the errno cases again
		}

		response.substr(byteCount);

		if (response.empty())
		{
			_httpResponse.pop_front();
			return ;
		}
	}

	_httpResponse.front() = response;
}

void Client::handleRequest()
{
	receiveData();
	parseRequest();

	if (_httpRequest.empty())
		return;

	createResponse();
}

void Client::handleResponse()
{
	if (_httpResponse.empty())
		return;

	sendData();
}

void Client::parseRequest()
{
	eParseResult result = _httpParser.parseRequest();

	switch(result)
	{
		case PARSE_SUCCESS:
		{
			HttpRequest request = _httpParser.getParsedRequest();
			_httpRequest.push_back(request);
			return ;
		}
		case PARSE_ERROR:
		{
			// make the request return an error page?
			return;
		}
		case PARSE_INCOMPLETE:
			return ;
	}
}

void Client::createResponse()
{
	HttpHandler handler(_config);

	HttpResponse response = handler.handleRequest(_httpRequest.front());
	std::string serializedResponse = response.serialize();

	_httpResponse.push_back(response);
	_httpRequest.pop_front();
}