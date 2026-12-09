#include "webserv.hpp"
#include "ServerConfig.hpp"
#include "Lexer.hpp"
#include "Builder.hpp"
#include "Parser.hpp"

int main(int argc, char *argv[]) {
	const char *file;
	argc == 1 ? file = "config/example.conf" : file = argv[1];
	std::vector<ServerConfig> servers = getServerConfigurations(file);
	
	for (std::vector<ServerConfig>::iterator it = servers.begin(); it != servers.end(); ++it) {
		it->print();
	}
}
