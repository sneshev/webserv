#include "Router.hpp"
#include "StringUtils.hpp"

namespace Router {

	namespace {
		bool containsMaliciousStuff(std::string_view path) {
			if (path.empty())
				return (true);
			else if (path[0] != '/')
				return (true);
			else if (stringContains(path, "//"))
				return (true);
			else if (stringContains(path, "/./"))
				return (true);
			else if (stringContains(path, "/../"))
				return (true);
			else if (stringEndsWith(path, "/."))
				return (true);
			else if (stringEndsWith(path, "/.."))
				return (true);
			
			return (false);
		}

		bool isAMatch(const LocationConfig& location, const std::string_view uri) {
			if (stringStartsWith(uri, location.getPath())) {
				std::size_t locationSize = location.getPath().size();
				if (locationSize == 1)
					return (true);
				else if (uri.size() == locationSize)
					return (true);
				else if (uri.size() > locationSize && uri[locationSize] == '/')
					return (true);
			}
			return (false);
		}

		bool isStrongerMatch(const LocationConfig& location, const LocationConfig* strongestMatch) {
			if (strongestMatch == nullptr)
				return (true);
			else if (location.getPath().size() > strongestMatch->getPath().size())
				return (true);

			return (false);
		}

		void tryLocations(const std::vector<LocationConfig>& locations, const LocationConfig*& strongestMatch, const std::string_view uri) {
			for (const LocationConfig& location : locations) {
				if (isAMatch(location, uri) && isStrongerMatch(location, strongestMatch)) {
					strongestMatch = &location;
				}
				tryLocations(location.getLocations(), strongestMatch, uri);
			}
		}

		RouterResult findMatchingLocation(const std::string_view uri, const ServerConfig& server) {
			RouterResult result = {ResolveStatus::Success, nullptr, {}};

			if (containsMaliciousStuff(uri)) {
				result.status = ResolveStatus::BadUri;
				return (result);
			}

			result.location = nullptr;
			tryLocations(server.getLocations(), result.location, uri);
			if (result.location == nullptr)
				result.status = ResolveStatus::LocationNotFound;
			return (result);
		}

		bool isInRoot(const std::filesystem::path& root, const std::filesystem::path& path) {
			std::filesystem::path::const_iterator itRoot = root.begin();
			std::filesystem::path::const_iterator itPath = path.begin();

			while (itRoot != root.end()) {
				if (itPath == path.end())
					return (false);
				else if (*itPath != *itRoot)
					return (false);
				
				++itPath;
				++itRoot;
			}
			return (true);
		}

		bool isValidRoot(const std::filesystem::path& root, std::filesystem::path& canonicalRoot) {
			std::error_code error;
			canonicalRoot = std::filesystem::canonical(root, error);
			if (error)
				return (false);
			bool isADirectory = std::filesystem::is_directory(canonicalRoot, error);
			return (isADirectory && !error);
		}

		const std::filesystem::path buildFilesystemPath(const LocationConfig& location, const std::string_view uri) {
			std::filesystem::path	locationRoot = location.getRoot();
			std::string_view		relativePath = uri.substr(location.getPath().size());

			if (relativePath.empty())
				return (locationRoot);

			if (relativePath[0] == '/')
				relativePath.remove_prefix(1);
			return (locationRoot / relativePath);
		}
	}

	ResolveStatus getResolveStatusFromEC(std::error_code ec) {
		if (ec == std::errc::no_such_file_or_directory || ec == std::errc::not_a_directory)
			return (ResolveStatus::FileDoesNotExist);
		else if (ec == std::errc::permission_denied)
			return (ResolveStatus::Forbidden);
		else if (ec == std::errc::too_many_symbolic_link_levels)
			return (ResolveStatus::Forbidden);
		else
			return (ResolveStatus::InternalError);
	}

	ResolveStatus isCanonicalPath(std::filesystem::path& resolvedPath, const LocationConfig& location, const std::string_view uri) {
		std::filesystem::path target = buildFilesystemPath(location, uri);
		std::error_code ec;
		target = std::filesystem::canonical(target, ec);
		if (ec) {
			return (getResolveStatusFromEC(ec));
		}

		resolvedPath = target;
		return (ResolveStatus::Success);
	}

	ResolveStatus isWeaklyCanonicalPath(std::filesystem::path& resolvedPath, const LocationConfig& location, const std::string_view uri) {
		std::filesystem::path target = buildFilesystemPath(location, uri);
		std::error_code ec;
		target = std::filesystem::weakly_canonical(target, ec);
		if (ec) {
			return (getResolveStatusFromEC(ec));
		}

		if (!std::filesystem::is_directory(target.parent_path(), ec)) {
			if (ec == std::errc::permission_denied)
				return (ResolveStatus::Forbidden);
			else
				return (ResolveStatus::FileDoesNotExist);
		}

		resolvedPath = target;
		return (ResolveStatus::Success);
	}

	ResolveStatus isDeletablePath(std::filesystem::path& resolvedPath, const LocationConfig& location, const std::string_view uri) {
		std::filesystem::path target = buildFilesystemPath(location, uri);

		std::error_code ec;
		std::filesystem::path canonicalParent = std::filesystem::canonical(target.parent_path(), ec);
		if (ec) {
			return (getResolveStatusFromEC(ec));
		}

		target = canonicalParent / target.filename();
		std::filesystem::file_status fileStatus = std::filesystem::symlink_status(target, ec);

		if (ec) {
			return (getResolveStatusFromEC(ec));
		} else if (fileStatus.type() == std::filesystem::file_type::not_found) {
			return (ResolveStatus::FileDoesNotExist);
		}

		resolvedPath = target;
		return (ResolveStatus::Success);
	}


	RouterResult resolveGetPath(const std::string_view uri, const ServerConfig& server) {
		RouterResult result = findMatchingLocation(uri, server);
		if (result.status != ResolveStatus::Success)
			return (result);

		const LocationConfig& location = *(result.location);
		if (!location.isMethodAllowed("GET")) {
			return (result.status = ResolveStatus::MethodNotAllowed, result);
		}

		std::filesystem::path canonicalRoot;
		if (!isValidRoot(location.getRoot(), canonicalRoot)) {
			return (result.status = ResolveStatus::LocationError, result);
		}

		std::filesystem::path canonicalTarget;
		ResolveStatus status = isCanonicalPath(canonicalTarget, location, uri);
		if (status != ResolveStatus::Success) {
			return (result.status = status, result);
		}

		if (canonicalTarget == canonicalRoot) {
			canonicalTarget = location.getIndex();
		} else if (!isInRoot(canonicalRoot, canonicalTarget)) {
			return (result.status = ResolveStatus::Forbidden, result);
		}

		result.path = canonicalTarget;
		return (result);
	}


	RouterResult resolvePostPath(const std::string_view uri, const ServerConfig& server) {
		RouterResult result = findMatchingLocation(uri, server);
		if (result.status != ResolveStatus::Success)
			return (result);

		const LocationConfig& location = *(result.location);
		if (!location.isMethodAllowed("POST")) {
			return (result.status = ResolveStatus::MethodNotAllowed, result);
		}

		std::filesystem::path canonicalRoot;
		if (!isValidRoot(location.getRoot(), canonicalRoot)) {
			return (result.status = ResolveStatus::LocationError, result);
		}

		std::filesystem::path resolvedTarget;
		ResolveStatus status = isWeaklyCanonicalPath(resolvedTarget, location, uri);
		if (status != ResolveStatus::Success) 
			return (result.status = status, result);
		
		if (resolvedTarget == canonicalRoot || !isInRoot(canonicalRoot, resolvedTarget)) {
			return (result.status = ResolveStatus::Forbidden, result);
		}

		result.path = resolvedTarget;
		return (result);
	}


	RouterResult resolveDeletePath(const std::string_view uri, const ServerConfig& server) {
		RouterResult result = findMatchingLocation(uri, server);
		if (result.status != ResolveStatus::Success)
			return (result);

		const LocationConfig& location = *(result.location);
		if (!location.isMethodAllowed("DELETE")) {
			return (result.status = ResolveStatus::MethodNotAllowed, result);
		}

		std::filesystem::path canonicalRoot;
		if (!isValidRoot(location.getRoot(), canonicalRoot)) {
			return (result.status = ResolveStatus::LocationError, result);
		}

		std::filesystem::path resolvedTarget;
		ResolveStatus status = isDeletablePath(resolvedTarget, location, uri);
		if (status != ResolveStatus::Success) {
			return (result.status = status, result);
		}

		if (resolvedTarget == canonicalRoot || !isInRoot(canonicalRoot, resolvedTarget)) {
			return (result.status = ResolveStatus::Forbidden, result);
		}

		result.path = resolvedTarget;
		return (result);
	}
}
