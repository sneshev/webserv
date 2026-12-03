#include "webserv.hpp"
#include "../tests/testHttp.hpp"

int main()
{
	//HttpRequest request;
	//testHttpRequest1(request);
	//std::cout<<std::endl;

	//HttpResponse response;
	//testHttpResponse1(response);
	//std::cout<<std::endl;
	//return (0);

	//POST request with body
	testHttpRequestPost();
	//GET without body
	testHttpRequestGet();
	//two request same buffer
	testHttpRequestTwo();
	//incomplete request
	testHttpRequestIncomplete();
	//one complete and one incomplete request
	testHttpRequestCompleteIncomplete();
	return (0);

}