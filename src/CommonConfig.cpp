#include "../inc/CommonConfig.hpp"

CommonConfig::CommonConfig(const CommonConfigData& inData)
	: _root(inData.root), 
		_index(inData.index),
		_clientMaxBodySize(inData.clientMaxBodySize),
		_autoIndex(inData.autoIndex)
{ }

const std::filesystem::path& CommonConfig::getRoot() const {
	return (_root);
}

const std::filesystem::path& CommonConfig::getIndex() const {
	return (_index);
}

bool CommonConfig::getAutoIndex() const {
	return (_autoIndex);
}

std::size_t CommonConfig::getClientMaxBodySize() const {
	return (_clientMaxBodySize);
}
