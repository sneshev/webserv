#pragma once

#include "LocationConfig.hpp"
#include "ServerConfig.hpp"

#include <string_view>
#include <filesystem>

// #define PATH_TRAVERSING_NOT_ALLOWED "Invalid path: traversing not allowed"
// #define PATH_NOT_START_WITH_SLASH "Invalid path: does not start with '/'"
// #define PATH_EMPTY "Invalid path: is empty"
// #define PATH_INVALID "Invalid path"

namespace Router {
	const	LocationConfig*			findMatchingLocation(const std::string_view inPath, const ServerConfig& server);
	const	std::filesystem::path	buildFilesystemPath(const LocationConfig& location, const std::string_view inPath);
	
	
	// bool	isAFile
	// bool	isADirectory
}