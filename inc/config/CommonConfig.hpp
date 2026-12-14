#pragma once

#include "configMacros.hpp"

#include <cstdint>
#include <string>
#include <set>
#include <filesystem>

struct CommonConfigData {
		std::filesystem::path root;
		std::filesystem::path index;
		std::size_t	clientMaxBodySize = DEFAULT_CLIENT_MAX_BODY_SIZE;
		bool		autoIndex = false;

		bool		rootFlag = false;
		bool		indexFlag = false;
		bool		autoIndexFlag = false;
		bool		clientMaxBodySizeFlag = false;

		CommonConfigData() : root(std::filesystem::path(PROJECT_DIR) / DEFAULT_ROOT) { }
};

class CommonConfig {
	protected:
		std::filesystem::path _root;
		std::filesystem::path _index;
		std::size_t	_clientMaxBodySize;

		bool	_autoIndex;

	public:
		CommonConfig(const CommonConfigData& inData);

		const std::filesystem::path&	getRoot() const;
		const std::filesystem::path&	getIndex() const;
		bool							getAutoIndex() const;
		std::size_t						getClientMaxBodySize() const;
};

