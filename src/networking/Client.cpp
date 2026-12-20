#include "Client.hpp"

Client::Client(int fd, const ServerConfig& serverConfig) : _fd(fd), _serverConfig(serverConfig)
{}

Client::~Client()
{}

void	Client::handleRead()
{
	receiveData();
	std::cout << "Buffer after receiving from client " << _fd << ":\n";
	std::cout << "Unparsed: " << _httpParser.getUnparsedBuffer() << "\n";
	std::cout << "Request: " << _httpParser.getRequestBuffer() << "\n";

	eParseResult result = _httpParser.parseRequest();
	if (result == PARSE_INCOMPLETE)
	{
		std::cout << "Parse incomplete.\n";
		return;
	}
	if (result == PARSE_ERROR) {
		createErrorResponse();
		std::cout << "created errorResponse\n";
	}
	if(result == PARSE_SUCCESS) {
		createRequest();
		createResponse();
		std::cout << "Created response\n";
	}
	_hasPendingResponse = true;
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
}

void	Client::sendData()
{
	std::string& response = _httpResponse.front();

	ssize_t byteCount = send(_fd, response.c_str(), response.size(), 0);
	if (!byteCount || byteCount == ERROR)
		throw ClientDisconnectException();

	response = response.substr(byteCount);
	if (response.empty())
		_httpResponse.pop_front();

	if (_httpResponse.empty())
		_hasPendingResponse = false;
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
	std::cout << "Serialized response: " << serializedResponse << "\n";

	_httpResponse.push_back(serializedResponse);
	std::cout << "response just pushed back: " << _httpResponse.back();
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
	std::cout << "Serialized errorresponse: " << serializedErrorResponse << "\n";


	_httpResponse.push_back(serializedErrorResponse);
	std::cout << "errorresponse just pushed back: " << _httpResponse.back();

}

bool	Client::hasPendingResponse() const
{
	return !_httpResponse.empty();
}

const char*	Client::ClientDisconnectException::what() const noexcept
{
	return "Client connection error";
}

