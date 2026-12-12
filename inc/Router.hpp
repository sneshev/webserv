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
	enum class ResolveStatus {
		Success,
		BadUri,
		LocationNotFound,
		LocationError,
		MethodNotAllowed,
		Forbidden,
		FileAlreadyExists,
		FileDoesNotExist,
		InternalError
	};

	struct RouterResult {
		ResolveStatus			status;
		const LocationConfig*	location;
		std::filesystem::path	path;
	};

	RouterResult	resolveGetPath(const std::string_view uri, const ServerConfig& server);
	// RouterResult	resolvePostPath(const std::string_view uri, const ServerConfig& server);
	// RouterResult	resolveDeletePath(const std::string_view uri, const ServerConfig& server);
}
