#include "Server.hpp"

// DOESNT REALLY WORK
int main()
{
	try
	{
		Server server;
		server.run();
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
	std::cout << "Exiting program nicely\n";
	return 0;
}