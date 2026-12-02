#pragma once

#include <string_view>
#include <cstddef>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>


enum class TokenType {
	Word,
	LBrace,
	RBrace,
	Semicolon,
	Eof
};

struct Token {
	TokenType	type;
	std::size_t	line;
	std::size_t	column;
	std::string	word;

	Token(TokenType inType, std::size_t inLine, std::size_t inColumn)
		: type(inType), line(inLine), column(inColumn)
	{};
};


class ConfigFileLexer {
	private:
		std::string_view	_source;
		std::size_t			_pos = 0;

		std::size_t			_line = 1;
		std::size_t			_column = 0;

		bool atEnd() const;
		char peek() const;
		char advance();
		void goToNextToken();
		Token readWord();
	
	public:
		ConfigFileLexer(std::string_view inSource);
		std::vector<Token> run();

};

std::vector<Token> tokenize(const char* configFileName);