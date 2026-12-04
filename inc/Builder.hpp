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
		CommonConfigData _commonData;
		ServerConfigData _serverData;	
	
		ServerConfig	buildServer(const ParseNode& node);
		LocationConfig	buildLocation(const ParseNode& node);



		void			addDirective(const Directive& dir);

		void	setRoot(const Directive& dir);
		void	setIndex(const Directive& dir);
		void	setAutoIndex(const Directive& dir);
		void	setClientMaxBodySize(const Directive& dir);
		void	setEndpoint(const Directive& dir);
		void	setErrorPage(const Directive& dir);

		void	resetServerData();


	public:
		std::vector<ServerConfig> run(const std::vector<ParseNode>& nodes);
		
		class SemanticError : public std::runtime_error {
			public:
				SemanticError(const std::string& message);
		};

};

std::vector<ServerConfig> getServerConfigurations(const std::vector<ParseNode>& serverNodes);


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