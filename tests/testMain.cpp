#include "testHttp.hpp"
#include <iostream>
#include <string>

bool g_testVerbose = false;

// int main(int argc, char **argv)
int main()
{
	// if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--verbose"
	// 	&& std::string(argv[1]) != "-v"))
	// {
	// 	std::cerr << "Usage: " << argv[0] << " [--verbose|-v]" << std::endl;
	// 	return (2);
	// }
	// g_testVerbose = (argc == 2);
	// if (g_testVerbose)
	// 	std::cout << "Verbose HTTP test run" << std::endl;
	// testHttpRequest();
	// int failures = testHttpRequestParser();
	// testHttpResponse();
	// if (failures != 0)
	// {
	// 	std::cerr << failures << " HTTP test(s) failed." << std::endl;
	// 	return (1);
	// }
	// std::cout << "All HTTP tests passed." << std::endl;

	try
	{
		testGetHandler();
		testPostHandler();
		testDeleteHandler();
		testErrorHandler1();
	}
	catch (const std::exception& error)
	{
		std::cerr << "Test failure: " << error.what() << std::endl;
		return (1);
	}

	return (0);

}