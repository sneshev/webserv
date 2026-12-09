#pragma once

#include "Lexer.hpp"


struct Directive {
	std::string name;
	std::vector<std::string> args;

	std::size_t line;
	std::size_t column;

	Directive(std::string& inName, std::vector<std::string> inArgs, std::size_t inLine, std::size_t inColumn)
		: name(inName), args(inArgs), line(inLine), column(inColumn) {}
};

struct ParseNode {
	std::string name;
	std::vector<std::string> args;

	std::vector<Directive> directives;
	std::vector<ParseNode> children;

	std::size_t line;
	std::size_t column;

	ParseNode(std::string& inName, std::vector<std::string>& inArgs, std::size_t inLine, std::size_t inColumn)
		: name(inName), args(inArgs), line(inLine), column(inColumn) {}

	ParseNode(const char* inName, std::size_t inLine, std::size_t inColumn)
		: name(inName), line(inLine), column(inColumn) {}
};

class ConfigFileParser {
	private:
		const std::vector<Token>&	_tokens;
		std::size_t					_pos = 0;
		
		std::vector<ParseNode>		_nodes;

		const Token& peek() const;
		void getLineAndColumn(std::size_t& line, std::size_t& column) const;
		const Token& advance();
		bool atEnd() const;
		Token expect(TokenType type);
		Token expect(std::string s);

		ParseNode parseBlock(ParseNode& currentBlock);

	public:
		ConfigFileParser(const std::vector<Token>& tokens);
		std::vector<ParseNode> run();

		class ParserError : public std::runtime_error {
			public:
				ParserError(const std::string& message);
		};

};

std::vector<ParseNode> parse(const std::vector<Token>& tokens);
