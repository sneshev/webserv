#include "ServerConfig.hpp"
#include "Lexer.hpp"
#include "Builder.hpp"
#include "Parser.hpp"
#include "Router.hpp"

int main(int argc, char *argv[]) {
	const char *file;
	argc == 1 ? file = "config/example.conf" : file = argv[1];
	std::vector<ServerConfig> servers = getServerConfigurations(file);
	
	for (std::vector<ServerConfig>::iterator it = servers.begin(); it != servers.end(); ++it) {
		it->print();
	}






	std::string path = "/images/icons";
	const LocationConfig *location = Router::findMatchingLocation(path, servers[0]);
	if (location == nullptr)
		std::cout << "location = " << nullptr << std::endl;
	else {
		std::cout << "location  = " << location->getPath() << std::endl;
		std::cout << "built loc = " << Router::buildFilesystemPath(*location, path)  << std::endl;
	}
}
