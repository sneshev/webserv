#include "ServerConfig.hpp"
#include "Lexer.hpp"
#include "Builder.hpp"
#include "Parser.hpp"
#include "Server.hpp"

int main(int argc, char *argv[]) {
	const char *file;
	argc == 1 ? file = "config/example.conf" : file = argv[1];
	std::vector<ServerConfig> servers = getServerConfigurations(file);
	
	for (std::vector<ServerConfig>::iterator it = servers.begin(); it != servers.end(); ++it) {
		it->print();
	}
	try
	{
		Server webserv(servers);
		webserv.run();
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}

	std::cout << "Exiting nicely with code 0\n";
}
