#include "Lexer.hpp"

ConfigFileLexer::ConfigFileLexer(std::string_view inSource)
	: _source(inSource)
{}

bool ConfigFileLexer::atEnd() const {
	return (_pos >= _source.size());
}

char ConfigFileLexer::peek() const {
	if (atEnd())
		return ('\0');

	return (_source[_pos]);
}

char ConfigFileLexer::advance() {
	if (atEnd())
		return ('\0');

	++_column;
	char c = _source[_pos++];
	if (c == '\n') {
		++_line;
		_column = 0;
	}

	return (c);
}

void ConfigFileLexer::goToNextToken() {
	while (!atEnd()) {
		char c = peek();
		if (c == '#') {
			while (!atEnd() && peek() != '\n')
				advance();
		}
		else if (std::isspace(static_cast<unsigned char>(c))) {
			advance();
		}
		else {
			break;
		}
	}
}

Token ConfigFileLexer::readWord() {
	Token token(TokenType::Word, _line, _column);
	token.word += advance();

	while (!atEnd()) {
		char c = peek();
		if (c == '{' || c == '}' || c == ';' || c == '#')
			break ;
		else if (std::isspace(static_cast<unsigned char>(c)))
			break ;

		token.word += advance();
	}
	return (token);
}


std::vector<Token> ConfigFileLexer::run() {
	std::vector<Token> tokens;
	
	goToNextToken();
	while (!atEnd()) {
		switch (peek()) {
			case '{': 
				tokens.emplace_back(Token(TokenType::LBrace, _line, _column));
				advance();
				break;

			case '}':
				tokens.emplace_back(Token(TokenType::RBrace, _line, _column));
				advance();
				break;

			case ';':
				tokens.emplace_back(Token(TokenType::Semicolon, _line, _column));
				advance();
				break;

			default:
				tokens.emplace_back(readWord());
				break;
		}
		goToNextToken();
	}
	tokens.emplace_back(Token(TokenType::Eof, _line, _column));
	return (tokens);
}

std::vector<Token> tokenize(const char* configFileName) {
	std::ifstream file(configFileName);
	std::string source((std::istreambuf_iterator<char>(file)),
						std::istreambuf_iterator<char>());

	std::string_view view(source);

	return ConfigFileLexer(view).run();
}