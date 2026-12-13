#include "ServerConfig.hpp"
#include "Server.hpp"

int main()
{
	std::vector<ServerConfig> serverConfigs = getServerConfigurations("config/test.conf");

	try
	{
		Server server(serverConfigs);
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
}