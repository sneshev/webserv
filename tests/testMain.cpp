#include "testHttp.hpp"
#include <iostream>
#include <string>

bool g_testVerbose = false;

int main(int argc, char **argv)
{
	if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--verbose"
		&& std::string(argv[1]) != "-v"))
	{
		std::cerr << "Usage: " << argv[0] << " [--verbose|-v]" << std::endl;
		return (2);
	}
	g_testVerbose = (argc == 2);
	if (g_testVerbose)
		std::cout << "Verbose HTTP test run" << std::endl;
	testHttpRequest();
	testHttpRequestParser();
	testHttpResponse();
	std::cout << "All HTTP tests passed." << std::endl;

	return (0);

}