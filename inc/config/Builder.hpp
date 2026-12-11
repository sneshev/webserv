#pragma once

#include "Parser.hpp"
#include "LocationConfig.hpp"
#include "ServerConfig.hpp"

#include <map>

enum class DirectiveType {
	Root,
	Index,
	Listen,
	AutoIndex,
	ClientMaxBodySize,
	ErrorPage,
	AllowedMethods,
	UploadPath,
	Return,
	Unknown
};

class Builder {
	private:
		std::vector<std::string>	_locations;
		std::vector<ListenEndpoint>	_endpoints;

		LocationConfig	buildLocation(ParseNode& node, CommonConfigData commonData, LocationConfigData locationData);

		// Add directives
		void	addLocationPrimaryDirectives(ParseNode& node, CommonConfigData& commonData, LocationConfigData& locationData) const;
		void	addLocationSecondaryDirectives(ParseNode& node, CommonConfigData& commonData, LocationConfigData& locationData) const;
		void	addLocationTertiaryDirectives(const ParseNode& node, CommonConfigData& commonData, LocationConfigData& locationData) const;

		void	addServerPrimaryDirectives(ParseNode& node, CommonConfigData& commonData, ServerConfigData& serverData);
		void	addServerSecondaryDirectives(const ParseNode& node, CommonConfigData& commonData, ServerConfigData& serverData) const;

		// Set common directives
		void	setRoot(const Directive& dir, CommonConfigData& commonData) const;
		void	setIndex(const Directive& dir, CommonConfigData& commonData) const;
		void	setAutoIndex(const Directive& dir, CommonConfigData& commonData) const;
		void	setClientMaxBodySize(const Directive& dir, CommonConfigData& commonData) const;

		// Set server directives
		void	setEndpoint(const Directive& dir, ServerConfigData& serverData);
		void	setErrorPage(const Directive& dir, const CommonConfigData& commonData, ServerConfigData& serverData) const;

		// Set location  directives
		void	setAllowedMethods(const Directive& dir, LocationConfigData& locationData) const;
		void	setPath(const ParseNode& node, LocationConfigData& locationData);
		void	setUploadPath(const Directive& dir, LocationConfigData& locationData) const;
		void	setRedirect(const Directive& dir, const CommonConfigData& commonData, LocationConfigData& locationData) const;

		// Other
		std::string makePath(const Directive& dir, std::string arg) const;
		bool	isDuplicateLocation(const std::string_view path) const;
		bool	isDuplicateEndpoint(const ListenEndpoint& inEndPoint) const ;

	public:
		std::vector<ServerConfig> run(std::vector<ParseNode>& nodes);
		
		class SemanticError : public std::runtime_error {
			public:
				SemanticError(const std::string& message);
		};

};

std::vector<ServerConfig> getServerConfigurations(const char* inFile);


/*
	struct CommonConfigData {
			std::string root;
			std::string index;
			std::size_t	clientMaxBodySize;
			bool		autoIndex;

			bool		autoIndexFlag = 0;
			bool		clientMaxBodySizeFlag = 0;
	};


	struct ServerConfigData {
			std::vector<LocationConfig>	locations;
			std::vector<ListenEndpoint> endpoints;

			std::map<std::uint16_t, std::string>	errorPages;
	};


	struct LocationConfigData {
		std::set<std::string>	allowedMethods;
		std::string				path;
		std::string				uploadPath;
		std::uint16_t			redirectCode;
		std::string				redirectTarget;
	};
*/