#include "Router.hpp"
#include "StringUtils.hpp"
using namespace StringUtils;

namespace Router {

	namespace {
		void tryLocations(const std::vector<LocationConfig>& locations, const LocationConfig*& strongestMatch, std::string_view inPath) {
			for (const LocationConfig& location : locations) {
				if (stringStartsWith(inPath, location.getPath())) {
					std::size_t locationSize = location.getPath().size();
					if (inPath.size() == locationSize || (inPath.size() > locationSize && inPath[locationSize] == '/')) {
						if (strongestMatch == nullptr || location.getPath().size() > strongestMatch->getPath().size())
							strongestMatch = &location;
						}
				}
				tryLocations(location.getLocations(), strongestMatch, inPath);
			}
		}

		void checkForMaliciousStuff(std::string_view path) {
			if (path.empty())
				throw (std::invalid_argument(PATH_EMPTY));
			else if (path[0] != '/')
				throw (std::invalid_argument(PATH_NOT_START_WITH_SLASH));
			else if (stringContains(path, "//"))
				throw (std::invalid_argument(PATH_INVALID));
			else if (stringContains(path, "/./"))
				throw (std::invalid_argument(PATH_TRAVERSING_NOT_ALLOWED));
			else if (stringContains(path, "/../"))
				throw (std::invalid_argument(PATH_TRAVERSING_NOT_ALLOWED));
			else if (stringEndsWith(path, "/."))
				throw (std::invalid_argument(PATH_TRAVERSING_NOT_ALLOWED));
			else if (stringEndsWith(path, "/.."))
				throw (std::invalid_argument(PATH_TRAVERSING_NOT_ALLOWED));
		}
	}

	/* throws */
	const LocationConfig* findMatchingLocation(std::string_view inPath, const ServerConfig& server) {
		checkForMaliciousStuff(inPath);
		const LocationConfig* strongestMatch = nullptr;

		tryLocations(server.getLocations(), strongestMatch, inPath);
		return (strongestMatch);
	}
}
