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

const std::string& LocationConfig::getRedirectTarget() const {
	return (_redirectTarget);	
}

bool LocationConfig::canUpload() const {
	return (isMethodAllowed("POST") && !_uploadPath.empty());
}

const std::string& LocationConfig::getUploadPath() const {
	return (_uploadPath);
}

void LocationConfig::print() {
	std::cout << "Printing Location \"" << _path << "\"\n";
	if (!_redirectCode) {
		std::cout << "allowed methods: "; for (std::set<std::string>::iterator it = _allowedMethods.begin(); it != _allowedMethods.end(); ++it) {std::cout << *it << " "; }; std::cout << "\n";
		std::cout << "root: " << _root << "\n";
		std::cout << "index: " << (_index.empty() ? "none" : _index) << "\n";
		std::cout << "autoindex: " << (_autoIndex ? "on" : "off") << "\n";
		std::cout << "client max body size: " << _clientMaxBodySize << "\n";
		if (!_uploadPath.empty())
			std::cout << "upload path: " << _uploadPath << "\n";
	}
	else {
		std::cout << "redirect code: " << _redirectCode << "\n";
		std::cout << "redirect target: " << _redirectTarget << "\n";
	}
}