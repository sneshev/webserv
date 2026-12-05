#pragma once

#include "configMacros.hpp"

#include <cstdint>
#include <string>
#include <set>

struct CommonConfigData {
		std::string root;
		std::string index;
		std::size_t	clientMaxBodySize = DEFAULT_CLIENT_MAX_BODY_SIZE;
		bool		autoIndex = 0;

		bool		rootFlag = false;
		bool		indexFlag = false;
		bool		autoIndexFlag = false;
		bool		clientMaxBodySizeFlag = false;
};

class CommonConfig {
	protected:
		std::string _root;
		std::string _index;
		std::size_t	_clientMaxBodySize;

		bool	_autoIndex;

	public:
		CommonConfig(const CommonConfigData& inData);
		// CommonConfig();
		// CommonConfig(const CommonConfig& other);
		// CommonConfig& operator=(const CommonConfig& other);
		// ~CommonConfig();


		const std::string&	getRoot() const;
		const std::string&	getIndex() const;
		bool				getAutoIndex() const;
		std::size_t			getClientMaxBodySize() const;

		void	setRoot(const std::string& root);
		void	setIndex(const std::string& index);
		void	setClientMaxBodySize(std::size_t size);
		void	setAutoIndex(bool autoIndex);
};
