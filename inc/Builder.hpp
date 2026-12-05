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
		void			addServerDirective(const Directive& dir, CommonConfigData& commonData, ServerConfigData& serverData) const;
		LocationConfig	buildLocation(const ParseNode& child, const CommonConfigData& parentData) const;

		void	setRoot(const Directive& dir, CommonConfigData& commonData) const;
		void	setIndex(const Directive& dir, CommonConfigData& commonData) const;
		void	setAutoIndex(const Directive& dir, CommonConfigData& commonData) const;
		void	setClientMaxBodySize(const Directive& dir, CommonConfigData& commonData) const;


		void	setEndpoint(const Directive& dir, ServerConfigData& serverData) const;
		void	setErrorPage(const Directive& dir, ServerConfigData& serverData) const;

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