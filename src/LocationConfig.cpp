#include "../inc/LocationConfig.hpp"

LocationConfig::LocationConfig(const CommonConfigData& inCommonData, const LocationConfigData& inLocationData, const std::vector<LocationConfig>& inLocations)
	: CommonConfig(inCommonData),
		_allowedMethods(inLocationData.allowedMethods),
		_path(inLocationData.path),
		_uploadPath(inLocationData.uploadPath),
		_redirectCode(inLocationData.redirectCode),
		_redirectTarget(inLocationData.redirectTarget),
		_locations(inLocations)
{ }



const std::set<std::string>& LocationConfig::getAllowedMethods() const {
	return (_allowedMethods);
}

bool LocationConfig::isMethodAllowed(const std::string& method) const {
	return (_allowedMethods.find(method) != _allowedMethods.end());
}

const std::string& LocationConfig::getPath() const {
	return (_path);
}

bool LocationConfig::hasRedirectCode() const {
	return (_redirectCode != 0);
}

std::uint16_t LocationConfig::getRedirectCode() const {
	return (_redirectCode);
}

// const std::string& LocationConfig::getRedirectTarget() const {
// 	return (_redirectTarget);	
// }

bool LocationConfig::canUpload() const {
	return (isMethodAllowed("POST") && !_uploadPath.empty());
}

const std::filesystem::path& LocationConfig::getUploadPath() const {
	return (_uploadPath);
}

static std::string printDepth(size_t depth) {
	while (depth-- > 0)
		std::cout << "	";
	;
	return ("");
}

void LocationConfig::print(size_t depth) {
	std::cout << printDepth(depth) << "Location \"" << _path << "\"\n";
	if (!_redirectCode) {
		std::cout << printDepth(depth) << "allowed methods: "; for (std::set<std::string>::iterator it = _allowedMethods.begin(); it != _allowedMethods.end(); ++it) {std::cout << *it << " "; }; std::cout << "\n";
		std::cout << printDepth(depth) <<"root: " << _root << "\n";
		std::cout << printDepth(depth) <<"index: " << (_index.empty() ? "none" : _index) << "\n";
		std::cout << printDepth(depth) <<"autoindex: " << (_autoIndex ? "on" : "off") << "\n";
		std::cout << printDepth(depth) <<"client max body size: " << _clientMaxBodySize << "\n";
		if (!_uploadPath.empty())
			std::cout << printDepth(depth) << "upload path: " << _uploadPath << "\n";
	}
	else {
		std::cout << printDepth(depth) << "redirect code: " << _redirectCode << "\n";
		std::cout << printDepth(depth) << "redirect target: " << _redirectTarget << "\n";
	}
	if (!_locations.empty()) {
		for (std::vector<LocationConfig>::iterator it = _locations.begin(); it != _locations.end(); ++it) {
			it->print(depth + 1);
		}
	}
}