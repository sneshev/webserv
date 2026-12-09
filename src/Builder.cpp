#include "Builder.hpp"
#include <string_view>
#include <charconv>
#include <limits>
#include <cctype>
#include <filesystem>
#include <system_error>

static std::string duplicateDirective(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string unknownDirective(std::string name, std::size_t line, std::size_t column) {
	return ("Unknown directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string duplicateDirectiveArgument(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate argument for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string duplicateErrorPage(std::uint16_t code, std::size_t line, std::size_t column) {
	return ("Duplicate error page \"" + std::to_string(code) + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string duplicateEndpoint(const std::string& host, const std::string& port, std::size_t line, std::size_t column) {
	return ("Duplicate listen endpoint \"" + host + ":" + port + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string duplicateLocations(std::string name, std::size_t line, std::size_t column) {
	return ("Duplicate location paths \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArgCount(std::string name, std::string requiredAmount, std::size_t line, std::size_t column) {
	return ("Incorrect amount of arguments for directive \"" + name + "\" (need to be " + requiredAmount + ") : ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArgCountLocation(std::string name, std::size_t line, std::size_t column) {
	return ("Incorrect amount of arguments for location \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArg(std::string name, std::size_t line, std::size_t column) {
	return ("Bad argument(s) for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArg(std::string argName, std::string dirName, std::size_t line, std::size_t column) {
	return ("Bad argument(s) \"" + argName + "\" for directive \"" + dirName + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string incompatibleDirective(std::string name, std::size_t line, std::size_t column) {
	return ("Directive \"" + name + "\" incompatible with other directives: ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string locationNotAllowedInRedirect(std::size_t line, std::size_t column) {
	return ("Location block is not allowed inside a redirect location: ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string badArgLocation(std::string name, std::size_t line, std::size_t column) {
	return ("Bad argument(s) for location \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static std::string argOutOfBounds(std::string name, std::size_t line, std::size_t column) {
	return ("Argument(s) out of bounds for directive \"" + name + "\": ln " + std::to_string(line) + ", col " + std::to_string(column));
}

static bool isValidUint16t(std::string_view s, std::uint16_t& inUint) {
	unsigned int v = 0;
	std::from_chars_result res = std::from_chars(s.data(), s.data() + s.size(), v);
	if (res.ec != std::errc{} || res.ptr != s.data() + s.size() || v > std::numeric_limits<uint16_t>::max()) {
		return false;
	}
	inUint = static_cast<uint16_t>(v);
	return (true);
}

static bool isValidUint8t(std::string_view s, std::uint8_t& inUint) {
	unsigned int v = 0;
	std::from_chars_result res = std::from_chars(s.data(), s.data() + s.size(), v);
	if (res.ec != std::errc{} || res.ptr != s.data() + s.size() || v > std::numeric_limits<uint8_t>::max()) {
		return false;
	}
	inUint = static_cast<uint8_t>(v);
	return (true);
}

static bool stringEndsWith(std::string_view s1, std::string_view s2) {
	return (s1.size() >= s2.size() && s1.substr(s1.size() - s2.size()) == s2);
}

static bool stringStartsWith(std::string_view s1, std::string_view s2) {
	return (s1.size() >= s2.size() && s1.substr(0, s2.size()) == s2);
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
		throw(SemanticError(badArgCount(dir.name, "1", dir.line, dir.column)));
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

std::string Builder::makePath(const Directive& dir, std::string arg) const{
	// std::string arg = dir.args[0];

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
		throw(SemanticError(badArgCount(dir.name, "1", dir.line, dir.column)));
	else if (commonData.indexFlag)
		throw(SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));

	
	std::string arg = makePath(dir, dir.args[0]);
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

void Builder::setUploadPath(const Directive& dir, LocationConfigData& locationData) const {
	if (dir.args.size() != 1)
		throw (SemanticError(badArgCount(dir.name, "1", dir.line, dir.column)));
	else if (locationData.uploadPathFlag)
		throw (SemanticError(duplicateDirective(dir.name, dir.line, dir.column)));
	std::string arg = dir.args[0];
	std::filesystem::path path;
	try {
		path = getAbsolutePath(arg, PROJECT_DIR);
	} catch(const std::exception& e) {
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	}

	locationData.uploadPath = path;
	locationData.uploadPathFlag = true;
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
		throw (SemanticError(badArgCountLocation(node.args[0], node.line, node.column)));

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
		throw(SemanticError(badArgCount(dir.name, "1", dir.line, dir.column)));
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
		throw(SemanticError(badArgCount(dir.name, "1", dir.line, dir.column)));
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

static bool isValidIPV4(std::string_view s) {
	std::uint8_t u = 0;
	
	for (int i = 3; i > 0; --i) {
		std::size_t pos = s.find('.');
		if (pos == std::string_view::npos)
			return (false);

		if (!isValidUint8t(s.substr(0, pos), u))
			return (false);
		if (s[0] == '0' && u != 0)
			return (false);
		s.remove_prefix(pos + 1);
	}
	if (!isValidUint8t(s, u))
		return (false);
	return (true);
}

static bool isHexadecimal(char c) {
	return (isxdigit(static_cast<unsigned char>(c)));
}

static bool isValidHextet(std::string_view s) {
	if (s.empty() || !isHexadecimal(s[0]))
		return (false);

	s.remove_prefix(1);
	for (int i = 0; i < 3; ++i) {
		if (s.empty() || s[0] == ':')
			return (true);
		if (!isHexadecimal(s[0]))
			return (false);
		s.remove_prefix(1);
	}
	return (s.empty() || s[0] == ':');
}

// returns true if next separator is :: (has compression)
static bool skipToNextHextet(std::string_view& s) {
	bool hasCompression = false;
	std::size_t separator = s.find(':');
	if (separator == std::string_view::npos) {
		s = std::string_view("");
		return (false);
	}
	if (s[separator + 1] == ':') {
		separator += 1;
		hasCompression = true;
	}
	s.remove_prefix(separator + 1);
	return (hasCompression);
}

static bool isValidIPV6(std::string_view s, std::string& inHost) {
	if (s[0] != '[' || s[s.size() - 1] != ']')
		return (false);
	s.remove_prefix(1);
	s.remove_suffix(1);
	inHost = s;

	bool hadCompression = false;
	std::size_t hextetCount = 0;
	std::size_t lastSeparator = s.rfind(':');
	if (isValidIPV4(s.substr(lastSeparator + 1))) {
		s.remove_suffix(s.size() - lastSeparator - 1);
		hextetCount += 2;
		if (stringEndsWith(s, ":") && !stringEndsWith(s, "::"))
			s.remove_suffix(1);
	}

	if (s == "::") {
		return (true);
	}
	else if (stringStartsWith(s, "::")) {
		hadCompression = true;
		s.remove_prefix(2);
		hextetCount += 1;
	}
	else if (stringEndsWith(s, "::")) {
		hadCompression = true;
		s.remove_suffix(2);
		hextetCount += 1;
	}

	if (*(s.rbegin()) == ':')
		return (false);

	while (!s.empty() && hextetCount++ < 8) {
		if (!isValidHextet(s))
			return (false);
		if (skipToNextHextet(s) == true) {
			if (hadCompression)
				return (false);
			hadCompression = true;
			hextetCount += 1;
		}
	}
	if (!s.empty())
		return (false);
	else if ((hadCompression == false && hextetCount != 8))
		return (false);

	return (true);
}

static bool isValidHost(std::string_view s, std::string& host) {
	if (s.empty()) {
		return (true);
	}
	else if (s == "localhost") {
		host = "localhost";
		return (true);
	}
	else if (isValidIPV4(s)) {
		host = s;
		return (true);
	}
	else if (isValidIPV6(s, host)) {
		return (true);
	}

	return (false);
}

static bool isValidPort(std::string_view s, std::uint16_t& port) {
	if (s.empty())
		return (false);

	std::from_chars_result res = std::from_chars(s.data(), s.data() + s.size(), port);

	if (res.ec != std::errc{} || res.ptr != s.data() + s.size())
		return (false);
	else if (port < 1 || port > MAX_PORT_NUMBER)
		return (false);

	return (true);
}

bool Builder::isDuplicateEndpoint(const ListenEndpoint& inEndPoint) const {
	for (const ListenEndpoint& ep : _endpoints) {
		if (inEndPoint.host == ep.host && inEndPoint.port == ep.port)
			return (true); 
	}
	return (false);
}

void Builder::setEndpoint(const Directive& dir, ServerConfigData& serverData) {
	(void)serverData;
	if (dir.args.size() != 1)
		throw(SemanticError(badArgCount(dir.name, "1", dir.line, dir.column)));

	std::string arg = dir.args[0];
	std::string rawHost, rawPort; 

	std::size_t separator = arg.rfind(':');
	if (separator == 0)
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	else if (separator == std::string::npos) {
		rawHost = "";
		rawPort = arg;
	} else {
		rawHost = arg.substr(0, separator);
		rawPort = arg.substr(separator + 1);
	}

	std::string host;
	if (!isValidHost(rawHost, host))
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));

	std::uint16_t port = 0;
	if (!isValidPort(rawPort, port))
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));

	ListenEndpoint ep;
	ep.host = host;
	ep.port = port;
	if (isDuplicateEndpoint(ep)) {
		throw(SemanticError(duplicateEndpoint(rawHost, rawPort, dir.line, dir.column)));
	}

	_endpoints.emplace_back(ep);
	serverData.endpoints.emplace_back(ep);
}

void Builder::setErrorPage(const Directive& dir, const CommonConfigData& commonData, ServerConfigData& serverData) const {
	if (dir.args.size() == 1)
		throw (SemanticError(badArgCount(dir.name, "> 2", dir.line, dir.column)));
	std::vector<std::string> args = dir.args;
	std::filesystem::path path;

	std::vector<std::string>::iterator errorFileIter = args.begin() + args.size() - 1;
	std::string errorFileName = makePath(dir, *errorFileIter);
	try {
		path = getAbsolutePath(errorFileName, commonData.root);
	} catch(const std::exception& e) {
		throw(SemanticError(badArg(errorFileName, dir.name, dir.line, dir.column)));
	}
	if (!std::filesystem::is_regular_file(path))
		throw (SemanticError(badArg(errorFileName, dir.name, dir.line, dir.column)));

	args.erase(errorFileIter);
	for (const std::string& arg : args) {
		std::uint16_t code;
		if (!isValidUint16t(arg, code))
			throw (SemanticError(badArg(arg, dir.name, dir.line, dir.column)));

		for (std::map<uint16_t, std::filesystem::path>::const_iterator it = serverData.errorPages.begin(); it != serverData.errorPages.end(); ++it) {
			if (code == it->first) {
				throw(SemanticError(duplicateErrorPage(code, dir.line, dir.column)));
			}
		}
		serverData.errorPages[code] = path;
	}
}


void Builder::setAllowedMethods(const Directive& dir, LocationConfigData& locationData) const {
	if (dir.args.size() > 3)
		throw (SemanticError(badArgCount(dir.name, "<= 3", dir.line, dir.column)));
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

static bool isValidRedirectTarget(std::string_view sv) {
	if (stringStartsWith(sv, "/"))
		return (true);
	else if ((stringStartsWith(sv, "http://") && sv.size() >= 8)) {
		if (std::isalnum(static_cast<unsigned char>(sv[7])) || sv[7] == '[')
			return (true);
	}
	else if (stringStartsWith(sv, "https://") && sv.size() >= 9) {
		if (std::isalnum(static_cast<unsigned char>(sv[8])) || sv[8] == '[')
			return (true);
	}
	return (false);
}

void Builder::setRedirect(const Directive& dir, const CommonConfigData& commonData, LocationConfigData& locationData) const {
	if (dir.args.size() != 2) 
		throw (SemanticError(badArgCount(dir.name, "2", dir.line, dir.column)));
	else if (commonData.autoIndexFlag || commonData.clientMaxBodySizeFlag
	|| commonData.indexFlag || commonData.rootFlag
	|| locationData.allowedMethodsFlag || !locationData.uploadPath.empty()) {
		throw(SemanticError(incompatibleDirective(dir.name, dir.line, dir.column)));
	}
	std::uint16_t code;
	if (!isValidUint16t(dir.args[0], code))
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));
	else if (!isValidRedirectTarget(dir.args[1]))
		throw(SemanticError(badArg(dir.name, dir.line, dir.column)));

	locationData.redirectCode = code;
	locationData.redirectTarget = dir.args[1];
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

			default: {
				++it;
			}
		}
	}
}

void Builder::addLocationSecondaryDirectives(ParseNode& node, CommonConfigData& commonData, LocationConfigData& locationData) const {
	for (std::vector<Directive>::iterator it = node.directives.begin(); it != node.directives.end(); ) { 
		switch (getDirectiveType(it->name)) {
			case DirectiveType::Index: {
				setIndex(*it, commonData);
				it = node.directives.erase(it);
				break;
			}

			case DirectiveType::UploadPath: {
				setUploadPath(*it, locationData);
				it = node.directives.erase(it);
				break;
			}

			default: {
				++it;
			}
		}
	}
}

void Builder::addLocationTertiaryDirectives(const ParseNode& node, CommonConfigData& commonData, LocationConfigData& locationData) const {
	for (const Directive& dir : node.directives) {
		switch (getDirectiveType(dir.name)) {
			case DirectiveType::Return:{
				setRedirect(dir, commonData, locationData);
				break;
			}

			default: {
				throw (SemanticError(unknownDirective(dir.name, dir.line, dir.column)));
			}
		}
	}

}
static void resetLocationDirectiveFlags(CommonConfigData& commonData, LocationConfigData& locationData) {
	commonData.rootFlag = false;
	commonData.indexFlag = false;
	commonData.autoIndexFlag = false;
	commonData.clientMaxBodySizeFlag = false;
	locationData.allowedMethodsFlag = false;
	locationData.uploadPathFlag = false;
}

LocationConfig	Builder::buildLocation(ParseNode& node, CommonConfigData commonData, LocationConfigData locationData) {
	if (!locationData.redirectTarget.empty())
		throw(SemanticError(locationNotAllowedInRedirect(node.line, node.column)));

	resetLocationDirectiveFlags(commonData, locationData);
	setPath(node, locationData);

	addLocationPrimaryDirectives(node, commonData, locationData);
	addLocationSecondaryDirectives(node, commonData, locationData);
	addLocationTertiaryDirectives(node, commonData, locationData);

	std::vector<LocationConfig> children;
	for (ParseNode& child : node.children) {
		children.emplace_back(buildLocation(child, commonData, locationData));
	}

	return (LocationConfig(commonData, locationData, children));
}

void Builder::addServerPrimaryDirectives(ParseNode& node, CommonConfigData& commonData, ServerConfigData& serverData) {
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
				setErrorPage(dir, commonData, serverData);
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

Builder::SemanticError::SemanticError(const std::string& message)
	: std::runtime_error(message)
{ }

static const std::string openFile(const char* rawFileName) {
	std::string fileName(rawFileName);
	if (fileName == ".conf")
		throw (std::runtime_error("Bad File " + std::string(rawFileName)));
	else if (fileName.size() < 5 || fileName.substr(fileName.size() - 5) != ".conf")
		fileName += ".conf";

	std::ifstream file(fileName);
	if (!file.is_open()) {
		file = std::ifstream("config/" + std::string(fileName));
		if (!file.is_open())
			throw (std::runtime_error("Error opening file: " + std::string(fileName)));
	}

	std::string source((std::istreambuf_iterator<char>(file)),
						std::istreambuf_iterator<char>());
	return (source);
}

std::vector<ServerConfig> getServerConfigurations(const char* inFile) {
	try {
		std::string file = openFile(inFile);
		std::string_view view(file);

		const std::vector<Token> tokens = tokenize(view);
		std::vector<ParseNode> serverNodes = parse(tokens);
		return (Builder().run(serverNodes));
	} catch (const std::exception& e) {
		std::cout << e.what() << std::endl;
		exit(1);
	}
}
