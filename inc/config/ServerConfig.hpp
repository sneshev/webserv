#pragma once

#include "LocationConfig.hpp"
#include "CommonConfig.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <map>

struct ListenEndpoint {
	std::string		host; //interface
	std::uint16_t	port;
};

struct ServerConfigData {
		std::vector<LocationConfig>	locations;
		std::vector<ListenEndpoint> endpoints;
		std::size_t	clientMaxBodySize = DEFAULT_CLIENT_MAX_BODY_SIZE;
		bool clientMaxBodySizeFlag = false;

		std::map<std::uint16_t, std::filesystem::path>	errorPages;
};

class ServerConfig : public CommonConfig {
	private:
		std::vector<LocationConfig>	_locations;
		std::vector<ListenEndpoint> _endpoints;
		std::size_t					_clientMaxBodySize;

		std::map<std::uint16_t, std::filesystem::path>	_errorPages; // number and path to file

	public:
		ServerConfig(const CommonConfigData& inCommonData, const ServerConfigData& inServerData, const std::vector<LocationConfig> inLocations);

		const std::vector<LocationConfig>&						getLocations() const;
		const std::vector<ListenEndpoint>&						getEndpoints() const;
		const std::map<std::uint16_t, std::filesystem::path>&	getErrorPages() const;
		std::size_t												getClientMaxBodySize() const;

		// const std::string&							getErrorPage(std::uint16_t code) const;
		// const LocationConfig*						findLocation(const std::string& uri) const;

		void	print();
	};

