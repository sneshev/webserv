#include "ServerConfig.hpp"

ServerConfig::ServerConfig(const CommonConfigData& inCommonData, const ServerConfigData& inServerData, const std::vector<LocationConfig> inLocations) 
	: CommonConfig(inCommonData),
		_locations(inLocations),
		_endpoints(inServerData.endpoints),
		_clientMaxBodySize(inServerData.clientMaxBodySize),
		_errorPages(inServerData.errorPages)
{ }

// ServerConfig& ServerConfig::operator=(const ServerConfig& other) {
// 	if (this != &other) {
// 		CommonConfig::operator=(other);
// 		_locations = other._locations;
// 		_endpoints = other._endpoints;
// 		_errorPages = other._errorPages;
// 	}
// 	return (*this);
// }

// ServerConfig::~ServerConfig() {

// }

// ServerConfig::ServerConfig(const ServerConfig& other) 
// {
// 	*this = other;
// }

const std::vector<LocationConfig>& ServerConfig::getLocations() const {
	return (_locations);
}

const std::vector<ListenEndpoint>& ServerConfig::getEndpoints() const {
	return (_endpoints);
}

const std::map<std::uint16_t, std::filesystem::path>& ServerConfig::getErrorPages() const {
	return (_errorPages);
}

std::size_t ServerConfig::getClientMaxBodySize() const {
	return (_clientMaxBodySize);
}


void ServerConfig::print() {
	std::cout << BRR_Cyan << "Printing Server" << BRR_Reset << "\n";
	std::cout << BRR_Green << "endpoints: " << BRR_Reset; for (std::vector<ListenEndpoint>::iterator it = _endpoints.begin(); it != _endpoints.end(); ++it) {std::cout << "[" << it->host << "]" << ":" << BRR_Magenta << it->port << " " << BRR_Reset; }; std::cout << "\n";
	std::cout << BRR_Green << "locations: " << BRR_Reset; for (std::vector<LocationConfig>::iterator it = _locations.begin(); it != _locations.end(); ++it) {std::cout << it->getPath() << " "; }; std::cout << "\n";
	std::cout << BRR_Green << "root: " << BRR_Reset << _root << "\n";
	std::cout << BRR_Green << "index: " << BRR_Reset << (_index.empty() ? "none" : _index) << "\n";
	std::cout << BRR_Green << "client max body size: " << BRR_Reset << _clientMaxBodySize << " bytes\n";
	std::cout << BRR_Green << "autoindex: " << BRR_Reset << (_autoIndex ? "on" : "off") << "\n";
	std::cout << BRR_Green << "error pages: " << BRR_Reset; for (std::map<std::uint16_t, std::filesystem::path>::iterator it = _errorPages.begin(); it != _errorPages.end(); ++it) { std::cout << "\n" << it->first << "=" << it->second; }; std::cout << "\n";
	for (std::vector<LocationConfig>::iterator it = _locations.begin(); it != _locations.end(); ++it) {
		std::cout << "\n";
		it->print(1);
	}
	std::cout << std::endl;
}