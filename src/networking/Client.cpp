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
		throw std::runtime_error(strerror(error));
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

	eParseResult result = _httpParser.parseRequest();
	if (result == PARSE_INCOMPLETE)
		return ;
	if (result == PARSE_ERROR)
		createErrorResponse();
	if (result == PARSE_SUCCESS)
	{
		createRequest();
		createResponse();
	}
}

void Client::handleResponse()
{
	if (_httpResponse.empty())
		return;

	sendData();
}

void Client::createRequest()
{
	HttpRequest request;
	
	request = _httpParser.getParsedRequest();
	_httpRequest.push_back(request);
}

void Client::createResponse()
{
	HttpHandler		handler(_config);
	HttpResponse	response;
	std::string		serializedResponse;

	response = handler.handleRequest(_httpRequest.front());
	serializedResponse = response.serialize();

	_httpResponse.push_back(serializedResponse);
	_httpRequest.pop_front();
}

void Client::createErrorResponse()
{
	HttpHandler			handler(_config);
	HttpResponse		errorResponse;
	std::string			serializedErrorResponse;
	HttpRequestParser&	p = _httpParser;

	errorResponse = handler.createErrorResponse(p.getErrorStatusCode(), p.getUnparsedBuffer());
	serializedErrorResponse = errorResponse.serialize();

	_httpResponse.push_back(serializedErrorResponse);
}

