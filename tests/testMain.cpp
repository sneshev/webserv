#include "webserv.hpp"
#include "../tests/testHttp.hpp"

int main()
{
	HttpRequest request;
	testHttpRequest1(request);
	std::cout<<std::endl;

	HttpResponse response;
	testHttpResponse1(response);
	std::cout<<std::endl;
	return (0);

}