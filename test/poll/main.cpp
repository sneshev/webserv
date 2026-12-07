#include "Server.hpp"

int main()
{
	Server server;
	std::signal(SIGINT, handleSigint);
	server.run();
}