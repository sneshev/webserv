#pragma once

#include "Lexer.hpp"


struct Directive {
	std::string name;
	std::vector<std::string> args;

	Directive(std::string& inName, std::vector<std::string> inArgs)
		: name(inName), args(inArgs) {}
};

struct ParseNode {
	std::string name;
	std::string arg; // std::vector<std::string> args;

	std::vector<Directive> directives;
	std::vector<ParseNode> children;

	ParseNode(std::string& inName, std::string& inArg)
		: name(inName), arg(inArg) {}

	ParseNode(const char* inName)
		: name(inName) {}
};

class ConfigFileParser {
	private:
		const std::vector<Token>&	_tokens;
		std::size_t					_pos = 0;
		std::size_t					_depth = 0;
		
		std::vector<ParseNode>		_nodes;

		const Token& peek() const;
		const Token& advance();
		bool atEnd() const;
		Token expect(TokenType type);
		Token expect(std::string s);

		ParseNode parseBlock(const ParseNode& currentBlock);

	public:
		ConfigFileParser(const std::vector<Token>& tokens);
		std::vector<ParseNode> run();

		class ParserError : public std::runtime_error {
			public:
				ParserError(const std::string& message);
		};

};

std::vector<ParseNode> parse(const std::vector<Token>& tokens) {
	return ConfigFileParser(tokens).run();
}