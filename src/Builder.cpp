#include "Builder.hpp"
#include <string_view>
#include <charconv>
#include <limits>
#include <cctype>
#include <filesystem>


static std::string duplicateDirective(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string unknownDirective(std::string name, std::size_t line, std::size_t column) {
	return ("Unknown directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string duplicateDirectiveArgument(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate argument for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

// static std::string duplicateErrorPage(std::string name, std::size_t line, std::size_t column) {
// 	return ("Duplicate error page \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
// }

static std::string duplicateLocations(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate location paths \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArgCount(std::string name, std::size_t line, std::size_t column) {
	return ("Incorrect amount of arguments for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArgCountLocation(std::string name, std::size_t line, std::size_t column) {
	return ("Incorrect amount of arguments for location \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArg(std::string name, std::size_t line, std::size_t column) {
	return ("Bad argument(s) for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArgLocation(std::string name, std::size_t line, std::size_t column) {
	return ("Bad argument(s) for location \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string argOutOfBounds(std::string name, std::size_t line, std::size_t column) {
	return ("Argument(s) out of bounds for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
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


static bool isValidPath(std::string_view path){
	if (path.empty())
		return (false);
	if (path.size() == 1 && path[0] == '/')
		return (true);

	bool wasSlashOrDot = false;
	for (std::string_view::iterator it = path.begin(); it != path.end(); ++it) {
		if (!std::isalnum(static_cast<unsigned char>(*it)) && *it != '/' && *it != '-' && *it != '_' && *it != '.')
			return (false);
		if (*it == '/') {
			if (wasSlashOrDot)
				return (false);
			wasSlashOrDot = true;
		}
		else if (*it == '.' && wasSlashOrDot)
			wasSlashOrDot = true;
		else
			wasSlashOrDot = false;
	}
	if (wasSlashOrDot)
		return (false);
	return (true);
}

static std::string getAbsolutePath(std::string inPath, const std::filesystem::path defaultPath) {
	std::filesystem::path leadingPath;
	if (inPath[0] == '.') {
		leadingPath = std::filesystem::current_path();
		inPath.erase(0,1);
		if (inPath.empty())
			return (leadingPath);
	} else {
		leadingPath = defaultPath;
	}

	if (!isValidPath(inPath))
		throw (std::exception());

	inPath.erase(0,1);
	return (leadingPath / inPath);
}

void Builder::setRoot(const Directive& dir, CommonConfigData& commonData) const {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (commonData.rootFlag)
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));

	std::filesystem::path path;
	try {
		path = getAbsolutePath(dir.args[0], PROJECT_DIR);
	} catch (const std::exception& e) {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	};

	if (!std::filesystem::is_directory(path)) {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
	commonData.root = path;
	commonData.rootFlag = true;
}

std::string Builder::makePath(const Directive& dir) const{
	std::string arg = dir.args[0];

	if (arg.empty())
		return (arg);
	else if (arg[0] == '/')
		return (arg);
	else if (arg.size() >= 2) {
		if (arg[0] == '.' && arg[1] == '/')
			return (arg);
		else if (arg[0] == '/' && arg[1] == '.')
			throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	} 

	return ("/" + arg);
}

void Builder::setIndex(const Directive& dir, CommonConfigData& commonData) const {
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (commonData.indexFlag)
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));

	
	std::string arg = makePath(dir);
	std::filesystem::path indexPath;
	try {
		indexPath = getAbsolutePath(arg, commonData.root);
	} catch (const std::exception& e) {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	};
	if (!std::filesystem::is_regular_file(indexPath)) {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
	commonData.index = indexPath;
	commonData.indexFlag = true;
}

bool Builder::isDuplicateLocation(const std::string_view inLocation) const{
	for (std::string_view location : _locations) {
		if (location == inLocation)
			return (true);
	}
	return (false);
}

void Builder::setPath(const ParseNode& node, LocationConfigData& locationData) {
	if (node.args.size() != 1) // for now 1
		throw (SemanticError(badArgCountLocation(node.name, node.line, node.column)));

	std::string locationPath = node.args[0];
	if (!isValidPath(locationPath))
		throw (SemanticError(badArgLocation(node.name, node.line, node.column)));
	else if (isDuplicateLocation(locationPath))
		throw (SemanticError(duplicateLocations(locationPath, node.line, node.column)));

	locationData.path = locationPath;
	_locations.emplace_back(locationPath);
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
		throw (SemanticError(argOutOfBounds(dir.name, dir.line, dir.column)));
	commonData.clientMaxBodySizeFlag = true;
	commonData.clientMaxBodySize = value * multiplier;
}

void Builder::setEndpoint(const Directive& dir, ServerConfigData& serverData) const {
	(void)dir;
	(void)serverData;
	// if (dir.args.size() != 1)
	// 	throw(SemanticError(badArgCount(dir.name, dir.line, dir.column)));

	// ListenEndpoint ep;
	// // ...
	// // ...

	// for (const ListenEndpoint& ep : serverData.endpoints) {
	// 	if (/*TO DO*/) {
	// 		throw (SemanticError(duplicateDirectiveArgument(dir.args[0], dir.line, dir.column)));
	// 	}
	// }
	// serverData.endpoints.emplace_back(ep);
	
}

void Builder::setErrorPage(const Directive& dir, ServerConfigData& serverData) const {
	(void)dir;
	(void)serverData;

	// ...
	// ...

	// for (std::map<uint16_t, std::string>::const_iterator it = _serverData.errorPages.begin(); it != _serverData.errorPages.end(); ++it) {
	// 	if (it->first == std::stoul(dir.args[0])) {
	// 		throw(SemanticError(duplicateErrorPage(std::to_string(it->first), dir.line, dir.column)));
	// 	}
	// }
}


void Builder::setAllowedMethods(const Directive& dir, LocationConfigData& locationData) const {
	if (dir.args.size() > 3)
		throw (SemanticError(badArgCount(dir.name, dir.line, dir.column)));
	else if (locationData.allowedMethodsFlag)
		throw (SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));
	
	locationData.allowedMethods.clear();
	for (const std::string& arg : dir.args) {
		bool isValidArg = false;

		for (const std::string_view method : ALLOWED_METHODS) {
			if (arg == method) {
				if (!locationData.allowedMethods.emplace(arg).second)
					throw(SemanticError(duplicateDirectiveArgument(dir.name, dir.line, dir.column)));
				isValidArg = true;
				break;
			}
		}

		if (!isValidArg)
				throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}
	locationData.allowedMethodsFlag = true;
}



void Builder::setUploadPath(const Directive& dir, LocationConfigData& locationData) const {
	(void)dir;
	(void)locationData;
}

void Builder::setRedirect(const Directive& dir, LocationConfigData& locationData) const {
	(void)dir;
	(void)locationData;
}

void Builder::addLocationPrimaryDirectives(ParseNode& node, CommonConfigData& commonData, LocationConfigData& locationData) const {
	for (std::vector<Directive>::iterator it = node.directives.begin(); it != node.directives.end(); ) { 
		switch (getDirectiveType(it->name)) {
			case DirectiveType::Root: {
				setRoot(*it, commonData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::AutoIndex: {
				setAutoIndex(*it, commonData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::ClientMaxBodySize: {
				setClientMaxBodySize(*it, commonData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::AllowedMethods: {
				setAllowedMethods(*it, locationData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::Return: {
				setRedirect(*it, locationData);
				it = node.directives.erase(it);
				break;
			}

			default: {
				++it;
			}
		}
	}
}

void Builder::addLocationSecondaryDirectives(const ParseNode& node, CommonConfigData& commonData, LocationConfigData& locationData) const {
	for (const Directive& dir : node.directives)
		switch (getDirectiveType(dir.name))
		{
			case DirectiveType::Index: {
				setIndex(dir, commonData);
				break;
			}

			case DirectiveType::UploadPath: {
				setUploadPath(dir, locationData);
				break;
			}

			default: {
				throw (SemanticError(unknownDirective(dir.name, dir.line, dir.column)));
			}
		}
}

static void resetLocationDirectiveFlags(CommonConfigData& commonData, LocationConfigData& locationData) {
	commonData.rootFlag = false;
	commonData.indexFlag = false;
	commonData.autoIndexFlag = false;
	commonData.clientMaxBodySizeFlag = false;
	locationData.allowedMethodsFlag = false;
}

LocationConfig	Builder::buildLocation(ParseNode& node, CommonConfigData commonData, LocationConfigData locationData) {
	resetLocationDirectiveFlags(commonData, locationData);
	setPath(node, locationData);

	addLocationPrimaryDirectives(node, commonData, locationData);
	addLocationSecondaryDirectives(node, commonData, locationData);

	std::vector<LocationConfig> children;
	for (ParseNode& child : node.children) {
		children.emplace_back(buildLocation(child, commonData, locationData));
	}

	return (LocationConfig(commonData, locationData, children));
}

void Builder::addServerPrimaryDirectives(ParseNode& node, CommonConfigData& commonData, ServerConfigData& serverData) const {
	for (std::vector<Directive>::iterator it = node.directives.begin(); it != node.directives.end(); ) {
		switch (getDirectiveType(it->name))
		{
			case DirectiveType::Root: {
				setRoot(*it, commonData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::AutoIndex: {
				setAutoIndex(*it, commonData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::ClientMaxBodySize: {
				setClientMaxBodySize(*it, commonData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::Listen: {
				setEndpoint(*it, serverData);
				it = node.directives.erase(it);
				break;
			}

			default: {
				++it;
				break;
			}
		}
	}
}

void Builder::addServerSecondaryDirectives(const ParseNode& node, CommonConfigData& commonData, ServerConfigData& serverData) const {
	for (const Directive& dir : node.directives) {
		switch (getDirectiveType(dir.name))
		{
			case DirectiveType::Index: {
				setIndex(dir, commonData);
				break;
			}

			case DirectiveType::ErrorPage: {
				setErrorPage(dir, serverData);
				break;
			}

			default: {
				throw (SemanticError(unknownDirective(dir.name, dir.line, dir.column)));
			}
		}
	}
}
std::vector<ServerConfig> Builder::run(std::vector<ParseNode>& nodes) {
	std::vector<ServerConfig>	serverConfigs;

	for (ParseNode& node : nodes) {
		CommonConfigData commonData;
		ServerConfigData serverData;

		addServerPrimaryDirectives(node, commonData, serverData);
		addServerSecondaryDirectives(node, commonData, serverData);

		std::vector<LocationConfig> locations;
		for (ParseNode& child : node.children) {
			locations.emplace_back(buildLocation(child, commonData, LocationConfigData()));
		}
		// maybe check if there are locations?

		serverConfigs.emplace_back(ServerConfig(commonData, serverData, locations));
		_locations.clear();
	}

	return (serverConfigs);
}

std::vector<ServerConfig> getServerConfigurations(const char* inFile) {
	const std::vector<Token> tokens = tokenize(inFile);
	std::vector<ParseNode> serverNodes = parse(tokens);
	return (Builder().run(serverNodes));
}

Builder::SemanticError::SemanticError(const std::string& message)
	: std::runtime_error(message)
{ }