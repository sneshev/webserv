#include "../inc/CommonConfig.hpp"

CommonConfig::CommonConfig(const CommonConfigData& inData)
	: _root(inData.root), 
		_index(inData.index),
		_autoIndex(inData.autoIndex),
		_clientMaxBodySize(inData.clientMaxBodySize)
{ }

// CommonConfig::CommonConfig()
// 	: _clientMaxBodySize(10 * MB), _autoIndex(false) {

// }

// CommonConfig::CommonConfig(const CommonConfig& other) {
// 	*this = other;
// }

// CommonConfig& CommonConfig::operator=(const CommonConfig& other) {
// 	if (this != &other) {
// 		_root = other._root;
// 		_index = other._index;
// 		_clientMaxBodySize = other._clientMaxBodySize;
// 		_autoIndex = other._autoIndex;
// 	}
// 	return (*this);
// }

// CommonConfig::~CommonConfig() {

// }

const std::string& CommonConfig::getRoot() const {
	return (_root);
}

const std::string& CommonConfig::getIndex() const {
	return (_index);
}

bool CommonConfig::getAutoIndex() const {
	return (_autoIndex);
}

std::size_t CommonConfig::getClientMaxBodySize() const {
	return (_clientMaxBodySize);
}

void CommonConfig::setRoot(const std::string& root) {
	_root = root;
}

void CommonConfig::setIndex(const std::string& index) {
	_index = index;
}

void CommonConfig::setClientMaxBodySize(std::size_t size) {
	_clientMaxBodySize = size;
}

void CommonConfig::setAutoIndex(bool autoIndex) {
	_autoIndex = autoIndex;
}