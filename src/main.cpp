#include "ServerConfig.hpp"
#include "Lexer.hpp"
#include "Builder.hpp"
#include "Parser.hpp"
#include "Router.hpp"

std::string printResolveStatus(Router::ResolveStatus status) {
	switch(status) {
		case Router::ResolveStatus::BadUri:
			return ("BadUri");
		case Router::ResolveStatus::FileAlreadyExists:
			return ("FileAlreadyExists");
		case Router::ResolveStatus::FileDoesNotExist:
			return ("FileDoesNotExist");
		case Router::ResolveStatus::Forbidden:
			return ("Forbidden");
		case Router::ResolveStatus::InternalError:
			return ("InternalError");
		case Router::ResolveStatus::LocationError:
			return ("LocationError");
		case Router::ResolveStatus::LocationNotFound:
			return ("LocationNotFound");
		case Router::ResolveStatus::MethodNotAllowed:
			return ("MethodNotAllowed");
		case Router::ResolveStatus::Success:
			return ("Success");
		default:
			return ("Unknown idk..");

	}
}

int main(int argc, char *argv[]) {
	const char *file;
	argc == 1 ? file = "config/example.conf" : file = argv[1];
	std::vector<ServerConfig> servers = getServerConfigurations(file);
	
	for (std::vector<ServerConfig>::iterator it = servers.begin(); it != servers.end(); ++it) {
		it->print();
	}






	std::string request = "/images/icons/outside-link.txt";
	Router::RouterResult result;
	result = Router::resolveGetPath(request, servers[0]);
	std::cout << "Request: " << request << std::endl;
	std::cout << "Resolve status: " << printResolveStatus(result.status) << std::endl;
	if (result.location != nullptr) {
		std::cout << "Found Location: " << result.location->getPath() << std::endl;
	}
	std::cout << "Found Target  : " << result.path << std::endl;
}
