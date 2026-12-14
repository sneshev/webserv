#include "ServerConfig.hpp"
#include "Server.hpp"

int main()
{
	ServerConfig config;

	try
	{
		Server webserv(config);
		webserv.run();
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return 1;
	}
}