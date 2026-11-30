#include "Client.hpp"

Client::Client(int clientSocket, const ServerConfig& config)
: _clientSocket(clientSocket), _config(config)
{}

Client::~Client()
{
	close(_clientSocket);
}

void Client::closeClient(int error)
{
	close (_clientSocket);
	throw ClientRuntimeError(strerror(error));
}

void Client::receiveData()
{
	char	buf[4096];

	while (1)
	{
		ssize_t byteCount = recv(_clientSocket, buf, 4096, 0);

		if (byteCount == 0)
			return ;

		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return ;
			if (errno == EINTR)
				continue ;

			closeClient(errno);
		}

		_httpParser.appendUnparsedBuffer(std::string(buf, byteCount));
	}
}

void Client::sendData()
{
	std::string& response = _httpResponse.front();

	while (!response.empty())
	{
		ssize_t byteCount = send(_clientSocket, response.c_str(), response.size(), 0);

		if (byteCount == 0)
			return ;

		if (byteCount == ERROR)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return ;
			if (errno == EINTR)
				continue ;

			closeClient(errno);
		}

		response.substr(byteCount);
	}

	_httpResponse.pop_front();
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

Client::ClientRuntimeError::ClientRuntimeError(const std::string& message)
: std::runtime_error(message)
{}