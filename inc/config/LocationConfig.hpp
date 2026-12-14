#pragma once

#include "CommonConfig.hpp"

#include <iostream>
#include <cstdint>
#include <string>
#include <vector>
#include <set>
#include <filesystem>


struct LocationConfigData {
	std::set<std::string>	allowedMethods;
	std::string				path;
	std::filesystem::path	uploadPath;
	std::uint16_t			redirectCode;
	std::string				redirectTarget;

	bool allowedMethodsFlag = false;
	bool uploadPathFlag = false;
};


class LocationConfig : public CommonConfig {
	private:
		std::set<std::string> _allowedMethods;
		std::string	_path;

		std::filesystem::path	_uploadPath;

		std::uint16_t	_redirectCode;
		std::string		_redirectTarget; // LocationConfig&		_redirectTarget;

		std::vector<LocationConfig>	_locations;		
	public:
		LocationConfig(const CommonConfigData& inCommonData, const LocationConfigData& inLocationData, const std::vector<LocationConfig>& inLocations);

		const std::vector<LocationConfig>&	getLocations() const;
		const std::set<std::string>& 		getAllowedMethods() const;
		bool						 		isMethodAllowed(const std::string& method) const;

		const std::string&	getPath() const;
		bool				hasRedirectCode() const;
		std::uint16_t		getRedirectCode() const;
		// const std::string&	getRedirectTarget() const;
		const std::filesystem::path&	getUploadPath() const;
		bool				canUpload() const;

		void print(size_t depth);
};
