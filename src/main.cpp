#include "webserv.hpp"
#include "../inc/ServerConfig.hpp"
#include "../inc/Lexer.hpp"
#include "../inc/Builder.hpp"
#include "../inc/Parser.hpp"


int main(int argc, char *argv[]) {
	const char *file;
	argc == 1 ? file = "config/example.conf" : file = argv[1];
	std::vector<ServerConfig> servers = getServerConfigurations(file);
	
	for (std::vector<ServerConfig>::iterator it = servers.begin(); it != servers.end(); ++it) {
		it->print();
	}
}
