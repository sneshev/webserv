#include "Parser.hpp"

static std::string getTokenString(TokenType type) {
	switch (type)
	{
		case TokenType::LBrace:		return ("token \'{\'");
		case TokenType::RBrace:		return ("token \'}\'");
		case TokenType::Semicolon:	return ("token \';\'");
		case TokenType::Word:		return ("word");
		default:					return ("\'?\'");
	}
}

static std::string unexpectedEndOfFile() { 
	return ("Unexpected end of file");
}

static std::string unexpectedToken(std::string s, std::size_t line, std::size_t column) {
	return ("Unexpected " + s + ": ln " + std::to_string(line) + ", col " + std::to_string(column));
} 

static std::string expectedToken(std::string s, std::size_t line, std::size_t column) {
	return ("Expected " + s + ": ln " + std::to_string(line) + ", col " + std::to_string(column));
}


ConfigFileParser::ConfigFileParser(const std::vector<Token>& tokens)
	: _tokens(tokens)
{ }

bool ConfigFileParser::atEnd() const {
	return (_tokens[_pos].type == TokenType::Eof);
}

const Token& ConfigFileParser::peek() const {
	return (_tokens[_pos]);
}

const Token& ConfigFileParser::advance() {
	if (atEnd())
		return (peek());

	return (_tokens[_pos++]);
}


Token ConfigFileParser::expect(TokenType type) {
	if (atEnd())
		throw(ParserError(unexpectedEndOfFile()));

	Token t = peek();
	if (t.type == type) {
		return (advance());
	}

	if (type == TokenType::Word)
		throw(ParserError(unexpectedToken(getTokenString(t.type), t.line, t.column)));
	else 
		throw (ParserError(expectedToken(getTokenString(type), t.line, t.column)));

}

Token ConfigFileParser::expect(std::string s) {
	Token t = expect(TokenType::Word);
	if (t.word == s) {
		return (t);
	}

	throw (ParserError(expectedToken(s, t.line, t.column)));
}

void ConfigFileParser::getLineAndColumn(std::size_t& line, std::size_t& column) const {
	Token t = peek();
	line = t.line;
	column = t.column;
}

ParseNode ConfigFileParser::parseBlock(ParseNode& currentBlock) {
	while (!atEnd() && peek().type != TokenType::RBrace) {
		std::size_t line, column;
		getLineAndColumn(line, column);
		
		std::string name = expect(TokenType::Word).word;
		std::vector<std::string> args;
		args.emplace_back(expect(TokenType::Word).word);

		Token t = peek();
		while(t.type == TokenType::Word) {
			args.emplace_back(t.word);
			advance();
			t = peek();
		}

		switch (t.type)
		{
			case TokenType::Semicolon: { // is a directive
				advance();
				currentBlock.directives.emplace_back(Directive(name, args, line, column));
				break;
			}  
			case TokenType::LBrace: { //is a block
				advance();
				ParseNode child(name, args, line, column);
				currentBlock.children.emplace_back(parseBlock(child));
				break;
			} 
			case TokenType::Eof: {
				throw(ParserError(unexpectedEndOfFile()));
			}
			default: {
				throw (ParserError(unexpectedToken(getTokenString(t.type), t.line, t.column)));
			}
		}
	}
	if (peek().type == TokenType::RBrace) {
		advance();
		return (currentBlock);
	}
	throw (ParserError(unexpectedEndOfFile()));
}

std::vector<ParseNode> ConfigFileParser::run() {
	if (atEnd())
		throw (ParserError(unexpectedEndOfFile()));

	std::vector<ParseNode> nodes;
	while (!atEnd()) {
		std::size_t line, column;
		getLineAndColumn(line, column);
		expect("server");
		expect(TokenType::LBrace);

		ParseNode n("server", line, column);
		nodes.emplace_back(parseBlock(n));
	}
	return (nodes);
}

ConfigFileParser::ParserError::ParserError(const std::string& message)
	: std::runtime_error(message)
{ }

std::vector<ParseNode> parse(const std::vector<Token>& tokens) {
	return ConfigFileParser(tokens).run();
}