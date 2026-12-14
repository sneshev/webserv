#include "testHttp.hpp"
#include <iostream>
#include "http/HttpRequest.hpp"
#include "http/HttpResponse.hpp"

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
	//request with an error (invalid content length)
	testHttpRequestErrorBadRequest();
	//request with unsupported http version
	testHttpRequestErrorHttpVersion1();
	testHttpRequestErrorHttpVersion2();
	testHttpRequestErrorHttpVersion3();

	//testErrorHandler1();

	testHttpRequestParserHost1();
	testHttpRequestParserHost2();
	testHttpRequestParserHost3();
	testHttpRequestParserHost4();

	testHttpRequestParserTransferEncoding1();
	testHttpRequestParserTransferEncoding2();
	testHttpRequestParserTransferEncoding3();
	testHttpRequestParserTransferEncoding4();
	testHttpRequestParserTransferEncoding5();

	return (0);

}