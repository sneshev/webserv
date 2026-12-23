#include "Client.hpp"

Client::Client(int fd, const ServerConfig& serverConfig)
	: _fd(fd), _httpParser(serverConfig), _serverConfig(serverConfig)
{}

Client::~Client()
{}

void	Client::handleRead()
{
	receiveData();

	eParseResult result = _httpParser.parseRequest();
	if (result == PARSE_INCOMPLETE) {
		std::cout << "\n=parse incomplete=\n";
		return;
	}
	if (result == PARSE_ERROR) {
		createErrorResponse();
		std::cout << "\n=created error response=\n";
		std::cout << _httpResponse.back() << "\n";
	}
	if(result == PARSE_SUCCESS) {
		createRequest();
		std::cout << "\n=succesfull request=\n";
		std::cout << _httpRequest.back().getBody() << "\n";
		createResponse();
		std::cout << "\n=created response=\n";
		std::cout << _httpResponse.back() << "\n";
	}
}

void	Client::handleSend()
{
	if (_httpResponse.empty())
		return;

	sendData();
}

void	Client::receiveData()
{
	char 	buf[4096];
	ssize_t byteCount;

	byteCount = recv(_fd, buf, 4096, 0);
	if (!byteCount || byteCount == ERROR)
		throw ClientDisconnectException();

	_httpParser.appendUnparsedBuffer(std::string(buf, byteCount));
	std::cout << "\nData just received:\n" << _httpParser.getUnparsedBuffer() << "\n";
}

void	Client::sendData()
{
	std::string& response = _httpResponse.front();

	ssize_t byteCount = send(_fd, response.c_str(), response.size(), 0);
	if (!byteCount || byteCount == ERROR)
		throw ClientDisconnectException();

	std::cout << "Data just sent:\n" << response << "\n";
	response = response.substr(byteCount);
	if (response.empty())
	{
		_httpResponse.pop_front();
		std::cout << "\nFULL RESPONSE SENT\n";
	}
}

void	Client::createRequest()
{
	HttpRequest	request;

	request = _httpParser.getParsedRequest();
	_httpRequest.push_back(request);
}

void	Client::createResponse()
{
	HttpHandler		handler(_serverConfig);
	HttpResponse	response;
	std::string		serializedResponse;

	response = handler.handleRequest(_httpRequest.front());
	serializedResponse = response.serialize();

	_httpResponse.push_back(serializedResponse);
	_httpRequest.pop_front();

}

void	Client::createErrorResponse()
{
	HttpHandler			handler(_serverConfig);
	HttpResponse		errorResponse;
	std::string			serializedErrorResponse;
	HttpRequestParser&	p = _httpParser;

	errorResponse = handler.createErrorResponse(p.getErrorStatusCode(), p.getUnparsedBuffer());
	serializedErrorResponse = errorResponse.serialize();

	_httpResponse.push_back(serializedErrorResponse);
}

bool	Client::hasPendingResponse() const
{
	return !_httpResponse.empty();
}

const char*	Client::ClientDisconnectException::what() const noexcept
{
	return "Client connection error";
}

