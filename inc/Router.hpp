#pragma once

#include "LocationConfig.hpp"
#include "ServerConfig.hpp"

#include <string_view>
#include <filesystem>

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
	RouterResult	resolvePostPath(const std::string_view uri, const ServerConfig& server);
	RouterResult	resolveDeletePath(const std::string_view uri, const ServerConfig& server);
}
