#include "Router.hpp"
#include "StringUtils.hpp"
using namespace StringUtils;

namespace Router {

	namespace {
		bool containsMaliciousStuff(std::string_view path) {
			if (path.empty())
				return (true);
			else if (path[0] != '/')
				return (true);
			else if (stringContains(path, "//"))
				return (true);
			// else if (stringContains(path, "/./"))
			// 	return (true);
			// else if (stringContains(path, "/../"))
			// 	return (true);
			// else if (stringEndsWith(path, "/."))
			// 	return (true);
			// else if (stringEndsWith(path, "/.."))
			// 	return (true);
			
			return (false);
		}
/*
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

		// std::filesystem::path canonicalizePath(const std::filesystem::path& path, bool& success) {
		// 	std::error_code error;

		// 	std::filesystem::path result = std::filesystem::canonical(path, error);
		// 	success = !error;

		// 	return (result);
		// }

		bool validateRoot(const std::filesystem::path& root, std::filesystem::path& canonicalRoot) {
			std::error_code error;
			canonicalRoot = std::filesystem::canonical(root, error);
			if (error)
				return (false);
			bool isADirectory = std::filesystem::is_directory(canonicalRoot, error);
			return (isADirectory && !error);
		}
*/
		bool isAMatch(const LocationConfig& location, const std::string_view inPath) {
			if (stringStartsWith(inPath, location.getPath())) {
				std::size_t locationSize = location.getPath().size();
				if (locationSize == 1)
					return (true);
				else if (inPath.size() == locationSize)
					return (true);
				else if (inPath.size() > locationSize && inPath[locationSize] == '/')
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

		void tryLocations(const std::vector<LocationConfig>& locations, const LocationConfig*& strongestMatch, const std::string_view inPath) {
			for (const LocationConfig& location : locations) {
				if (isAMatch(location, inPath) && isStrongerMatch(location, strongestMatch)) {
					strongestMatch = &location;
				}
				tryLocations(location.getLocations(), strongestMatch, inPath);
			}
		}
	}

	const LocationConfig* findMatchingLocation(const std::string_view inPath, const ServerConfig& server) {
		if (containsMaliciousStuff(inPath))
			return (nullptr);

		const LocationConfig* strongestMatch = nullptr;
		tryLocations(server.getLocations(), strongestMatch, inPath);
		return (strongestMatch);
	}

	const std::filesystem::path buildFilesystemPath(const LocationConfig& location, const std::string_view inPath) {
		std::filesystem::path	locationRoot = location.getRoot();
		std::string_view		relativePath = inPath.substr(location.getPath().size());

		if (relativePath.empty())
			return (locationRoot);

		if (relativePath[0] == '/')
			relativePath.remove_prefix(1);
		return (locationRoot / relativePath);
	}
}
