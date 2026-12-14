#include "Builder.hpp"
#include "ServerConfig.hpp"
#include "Server.hpp"

int main()
{
	std::vector<ServerConfig> serverConfigs = getServerConfigurations("test");

	try
	{
		Server webserv(serverConfigs);
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
	std::cout << "no errors";
}