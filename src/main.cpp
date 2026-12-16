#include "Builder.hpp"
#include "ServerConfig.hpp"
#include "Server.hpp"

int main(int argc, char* argv[])
{
	const char *file;
	argc == 1 ? file = "config/example.conf" : file = argv[1];
	std::vector<ServerConfig> serverConfigs = getServerConfigurations(file);

	try
	{
		Server webserv(serverConfigs);
		webserv.run();
	}
	catch(const std::exception& e)
	{
		std::cerr << "ERROR: " << e.what() << '\n';
		return 1;
	}
	std::cout << "Returning nicely\n";
}