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

void Builder::setRoot(const Directive& dir) {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (!_commonData.root.empty())
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));


	if (/* dir exists */) {
		_commonData.root = dir.args[0];
	} else {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
}

void Builder::setIndex(const Directive& dir) {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (!_commonData.index.empty())
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));


	if ( /* page exists*/ ) {
		_commonData.index = dir.args[0];
	} else {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
}

void Builder::setAutoIndex(const Directive& dir) {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (_commonData.autoIndexFlag == true)
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));

	_commonData.autoIndexFlag = true;

	if (dir.args[0] == "on") {
		_commonData.autoIndex = true;
	} else if (dir.args[0] == "off") {
		_commonData.autoIndex = false;
	} else  {
		throw (SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
}

void Builder::setClientMaxBodySize(const Directive& dir) {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (_commonData.clientMaxBodySizeFlag == true)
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
	_commonData.clientMaxBodySizeFlag = true;
	_commonData.clientMaxBodySize = value * multiplier;
}

void Builder::setEndpoint(const Directive& dir) {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));

	ListenEndpoint ep;
	// ...
	// ...

	for (const ListenEndpoint& ep : _serverData.endpoints) {
		if (/*TO DO*/) {
			throw (SemanticError(duplicateEndpoint(dir.args[0], dir.line, dir.column)));
		}
	}
	_serverData.endpoints.emplace_back(ep);
	
}

void Builder::setErrorPage(const Directive& dir) {


	// ...
	// ...

	// for (std::map<uint16_t, std::string>::const_iterator it = _serverData.errorPages.begin(); it != _serverData.errorPages.end(); ++it) {
	// 	if (it->first == std::stoul(dir.args[0])) {
	// 		throw(SemanticError(duplicateErrorPage(std::to_string(it->first), dir.line, dir.column)));
	// 	}
	// }
}


void Builder::addServerDirective(const Directive& dir) {
	switch (getDirectiveType(dir.name))
	{
		case DirectiveType::Root: {
			setRoot(dir);
			break;
		}
	
		case DirectiveType::Index: {
			setIndex(dir);
			break;
		}

		case DirectiveType::AutoIndex: {
			setAutoIndex(dir);
			break;
		}
		case DirectiveType::ClientMaxBodySize: {
			setClientMaxBodySize(dir);
			break;
		}
		case DirectiveType::ErrorPage: {
			setErrorPage(dir);
			break;
		}

		case DirectiveType::Listen: {
			setEndpoint(dir);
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



void Builder::resetServerData() {
	_serverData.endpoints.clear();
	_serverData.errorPages.clear();
	_serverData.locations.clear();
	_commonData.root.clear();
	_commonData.index.clear();
	_commonData.autoIndex = 0;
	_commonData.autoIndexFlag = 0;
	_commonData.clientMaxBodySizeFlag = 0;
	_commonData.clientMaxBodySizeFlag = DEFAULT_CLIENT_MAX_BODY_SIZE;
}

std::vector<ServerConfig> Builder::run(const std::vector<ParseNode>& nodes) {
	std::vector<ServerConfig> serverConfigs;

	for (const ParseNode& node : nodes) {			
		for (const Directive& dir : node.directives) {
			addServerDirective(dir);
		}

		std::vector<LocationConfig> locations;
		for (const ParseNode& child : node.children) {
			locations.emplace_back(buildLocation(child, _commonData));
		}

		serverConfigs.emplace_back(ServerConfig(_commonData, _serverData, locations));
		resetServerData();
	}

	return (serverConfigs);
}



std::vector<ServerConfig> getServerConfigurations(std::vector<ParseNode>& serverNodes) {
	return (Builder().run(serverNodes));
}

Builder::SemanticError::SemanticError(const std::string& message)
	: std::runtime_error(message)
{ }