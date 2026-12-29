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
		Logger::logFd(INFO, "Parse is incomplete", _fd, BRR_Yellow);
		return;
	}
	if (result == PARSE_ERROR) {
		createErrorResponse();
		Logger::logFd(DEBUG, "Created error response", _fd, BRR_Blue);
	}
	if (result == PARSE_SUCCESS) {
		createRequest();
		Logger::logFd(DEBUG, "Created complete request", _fd, BRR_Blue);
		createResponse();
		Logger::logFd(DEBUG, "Created response", _fd, BRR_Blue);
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
	Logger::logFd(DEBUG, "Just received data:", _fd, BRR_Blue);
	Logger::log(DEBUG, _httpParser.getUnparsedBuffer(), BRR_White);
}

void	Client::sendData()
{
	std::string& response = _httpResponse.front();

	ssize_t byteCount = send(_fd, response.c_str(), response.size(), 0);
	if (!byteCount || byteCount == ERROR)
		throw ClientDisconnectException();

	Logger::logFd(DEBUG, "Just send data:", _fd, BRR_Blue);
	Logger::log(DEBUG, response, BRR_White);

	response = response.substr(byteCount);
	if (response.empty())
	{
		_httpResponse.pop_front();
		Logger::logFd(INFO, "Full response sent", _fd, BRR_Yellow);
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

