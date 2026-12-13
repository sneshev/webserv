#include "../../inc/networking/Server.hpp"

Server::Server(const std::vector<ServerConfig>& serverConfigs)
{
	try
	{
		setupListeners(serverConfigs);
	}
	catch(const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << '\n';
		throw(std::runtime_error("Server setup failed"));
	}
	
}

Server::~Server()
{}

void Server::setupListeners(const std::vector<ServerConfig>& serverConfigs)
{
	std::cout << "Attempting to setup server...\n";

	for (const ServerConfig& serverConfig: serverConfigs)
	{
		const std::vector<ListenEndpoint>& endpoints = serverConfig.getEndpoints();
		for (const ListenEndpoint& endpoint: endpoints)
		{
			// CREATE A CHAR* AND A CHAR* FOR PORT SO I CAN CREATE YET ANOTHER FOR LOOP TO INCLUDE IPV4 AND IPV6 SIMULTANEOUSLY
			Listener listener(endpoint.host, endpoint.port, serverConfig);

			createListeningSocket(listener);
			bindListeningSocket(listener);
			listenListeningSocket(listener);

			_listeners.push_back(listener);
		}
	}
}

void Server::createListeningSocket(Listener& listener)
{



}

void Server::bindListeningSocket(Listener& listener)
{

}

void Server::listenListeningSocket(Listener& listener)
{

}