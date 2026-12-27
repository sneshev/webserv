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
		std::cout << BRR_Blue << "\n=created error response=\n" << BRR_Reset;
	}
	if(result == PARSE_SUCCESS) {
		createRequest();
		std::cout << BRR_Blue << "\n=succesfully created request=\n" << BRR_Reset;
		createResponse();
		std::cout << BRR_Blue << "\n=created response=\n" << BRR_Reset;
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
	std::cout << BRR_Blue << "\n=Just received data:=\n" << BRR_Reset;
	std::cout << _httpParser.getUnparsedBuffer() << "\n";
}

void	Client::sendData()
{
	std::string& response = _httpResponse.front();

	ssize_t byteCount = send(_fd, response.c_str(), response.size(), 0);
	if (!byteCount || byteCount == ERROR)
		throw ClientDisconnectException();

	std::cout << BRR_Blue << "=Just send data:=\n" << BRR_Reset;
	std::cout << response << "\n";

	response = response.substr(byteCount);
	if (response.empty())
	{
		_httpResponse.pop_front();
		std::cout << BRR_Blue << "\n=FULL RESPONSE SENT=\n" << BRR_Reset;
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

