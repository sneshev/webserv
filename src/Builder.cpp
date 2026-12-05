#include "Builder.hpp"
#include <string_view>
#include <charconv>
#include <limits>
#include <cctype>

static std::string duplicateDirective(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string unknownDirective(std::string name, std::size_t line, std::size_t column) {
	return ("Unknown directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string duplicateEndpoint(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate endpoint \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string duplicateErrorPage(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate error page \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArgCount(std::string name, std::size_t line, std::size_t column) {
	return ("Incorrect amount of arguments for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArg(std::string name, std::size_t line, std::size_t column) {
	return ("Bad argument(s) for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}


static DirectiveType getDirectiveType(const std::string& name) {
	if		(name == "root")				 return DirectiveType::Root;
	else if (name == "index")				 return DirectiveType::Index;
	else if (name == "listen")				 return DirectiveType::Listen;
	else if (name == "autoindex")			 return DirectiveType::AutoIndex;
	else if (name == "client_max_body_size") return DirectiveType::ClientMaxBodySize;
	else if (name == "error_page")			 return DirectiveType::ErrorPage;
	else if (name == "allowed_methods")		 return DirectiveType::AllowedMethods;
	else if (name == "upload_path")			 return DirectiveType::UploadPath;
	else if (name == "return")				 return DirectiveType::Return;
	else 									 return DirectiveType::Unknown;
}

void Builder::setRoot(const Directive& dir, CommonConfigData& commonData) const {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (!commonData.root.empty())
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));


	if (/* dir exists */) {
		commonData.root = dir.args[0];
	} else {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
}

void Builder::setIndex(const Directive& dir, CommonConfigData& commonData) const {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (!commonData.index.empty())
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));


	if ( /* page exists*/ ) {
		commonData.index = dir.args[0];
	} else {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
}

void Builder::setAutoIndex(const Directive& dir, CommonConfigData& commonData) const {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (commonData.autoIndexFlag == true)
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));


	if (dir.args[0] == "on") {
		commonData.autoIndex = true;
	} else if (dir.args[0] == "off") {
		commonData.autoIndex = false;
	} else  {
		throw (SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
	commonData.autoIndexFlag = true;
}

void Builder::setClientMaxBodySize(const Directive& dir, CommonConfigData& commonData) const {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (commonData.clientMaxBodySizeFlag == true)
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));

	std::string_view arg = dir.args[0];
	std::size_t multiplier = 1;
	std::size_t value = 0;

	switch (std::tolower(static_cast<unsigned char>(arg.back())))
	{
		case 'k': {
			multiplier = 1024;
			arg.remove_suffix(1);
			break;
		}

		case 'm': {
			multiplier = 1024 * 1024;
			arg.remove_suffix(1);
			break;
		}

		case 'g': {
			multiplier = 1024 * 1024 * 1024;
			arg.remove_suffix(1);
			break;
		}
	}

	std::from_chars_result result = std::from_chars(arg.data(), arg.data() + arg.size(), value);

	if (result.ec != std::errc{})
		throw (SemanticError(badArg(dir.name, dir.line, dir.column)));
	else if (result.ptr != arg.data() + arg.size())
		throw (SemanticError(badArg(dir.name, dir.line, dir.column)));
	else if (value > std::numeric_limits<std::size_t>::max() / multiplier)
		throw (SemanticError(badArg(dir.name, dir.line, dir.column)));
	commonData.clientMaxBodySizeFlag = true;
	commonData.clientMaxBodySize = value * multiplier;
}

void Builder::setEndpoint(const Directive& dir, ServerConfigData& serverData) {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));

	ListenEndpoint ep;
	// ...
	// ...

	for (const ListenEndpoint& ep : serverData.endpoints) {
		if (/*TO DO*/) {
			throw (SemanticError(duplicateEndpoint(dir.args[0], dir.line, dir.column)));
		}
	}
	serverData.endpoints.emplace_back(ep);
	
}

void Builder::setErrorPage(const Directive& dir, ServerConfigData& serverData) {


	// ...
	// ...

	// for (std::map<uint16_t, std::string>::const_iterator it = _serverData.errorPages.begin(); it != _serverData.errorPages.end(); ++it) {
	// 	if (it->first == std::stoul(dir.args[0])) {
	// 		throw(SemanticError(duplicateErrorPage(std::to_string(it->first), dir.line, dir.column)));
	// 	}
	// }
}


void Builder::addServerDirective(const Directive& dir, CommonConfigData& commonData, ServerConfigData& serverData) const {
	switch (getDirectiveType(dir.name))
	{
		case DirectiveType::Root: {
			setRoot(dir, commonData);
			break;
		}
	
		case DirectiveType::Index: {
			setIndex(dir, commonData);
			break;
		}

		case DirectiveType::AutoIndex: {
			setAutoIndex(dir, commonData);
			break;
		}
		case DirectiveType::ClientMaxBodySize: {
			setClientMaxBodySize(dir, commonData);
			break;
		}
		case DirectiveType::ErrorPage: {
			setErrorPage(dir, serverData);
			break;
		}

		case DirectiveType::Listen: {
			setEndpoint(dir, serverData);
			break;
		}
		default: {
			throw (SemanticError(unknownDirective(dir.name, dir.line, dir.column)));
		}
	}
}

LocationConfig	buildLocation(const ParseNode& node, const CommonConfigData& parentData) {
	CommonConfigData	commonData;
	LocationConfigData	locationData;

	// ...
	// ...

	return (LocationConfig(commonData, locationData));
}

std::vector<ServerConfig> Builder::run(const std::vector<ParseNode>& nodes) {
	std::vector<ServerConfig>	serverConfigs;

	for (const ParseNode& node : nodes) {
		CommonConfigData commonData;
		ServerConfigData serverData;
				
		for (const Directive& dir : node.directives) {
			addServerDirective(dir, commonData, serverData);
		}

		std::vector<LocationConfig> locations;
		for (const ParseNode& child : node.children) {
			locations.emplace_back(buildLocation(child, commonData));
		}

		serverConfigs.emplace_back(ServerConfig(commonData, serverData, locations));
	}

	return (serverConfigs);
}



std::vector<ServerConfig> getServerConfigurations(std::vector<ParseNode>& serverNodes) {
	return (Builder().run(serverNodes));
}

Builder::SemanticError::SemanticError(const std::string& message)
	: std::runtime_error(message)
{ }