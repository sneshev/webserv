#include "Parser.hpp"

static char getTokenChar(TokenType type) {
	switch (type)
	{
		case TokenType::LBrace:		return ('{');
		case TokenType::RBrace:		return ('}');
		case TokenType::Semicolon:	return (';');
		default:	return ('?');
	}
}

static std::string unexpectedEndOfFile(std::size_t line) { 
	return ("Unexpected end of file at line " + std::to_string(line));
}

// static std::string unexpectedToken(std::string& s, std::size_t line) {
// 	return ("Unexpected token \"" + s + "\" at line " + std::to_string(line));
// }

static std::string unexpectedToken(char c, std::size_t line) {
	return ("Unexpected token \'" + std::string(1, c) + "\' at line " + std::to_string(line));
} 

static std::string expectedToken(std::string& s, std::size_t line) {
	return ("Expected \"" + s + "\" at line " + std::to_string(line));
}

static std::string expectedToken(char c, std::size_t line) {
	return ("Expected token \'" + std::string(1, c) + "\' at line " + std::to_string(line));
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
	Token t = peek();
	if (t.type == type) {
		advance();
		return (t);
	}

	throw (ParserError(expectedToken(getTokenChar(type), t.line)));

}

Token ConfigFileParser::expect(std::string s) {
	Token t = peek();
	if (t.type == TokenType::Word && t.word == s) {
		advance();
		return (t);
	}

	throw (ParserError(expectedToken(s, t.line)));
}

ParseNode ConfigFileParser::parseBlock(ParseNode& currentBlock) {
	while (!atEnd() && peek().type != TokenType::RBrace) {
		std::string name = expect(TokenType::Word).word;
		std::vector<std::string> args;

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
				currentBlock.directives.emplace_back(Directive(name, args));
				break;
			}  
			case TokenType::LBrace: { //is a block
				advance();
				ParseNode child(name, args[0]);
				currentBlock.children.emplace_back(parseBlock(child));
				break;
			} 
			case TokenType::Eof: {
				throw(ParserError(unexpectedEndOfFile(t.line)));
			}
			default: {
				throw (ParserError(unexpectedToken(getTokenChar(t.type), t.line)));
			}
		}
	}
	if (peek().type == TokenType::RBrace) {
		advance();
		return (currentBlock);
	}
	throw (ParserError(unexpectedEndOfFile(peek().line)));
}


std::vector<ParseNode> ConfigFileParser::run() {
	std::vector<ParseNode> nodes;

	while (!atEnd()) {
		expect("server");
		expect(TokenType::LBrace);

		ParseNode n("server");
		nodes.emplace_back(parseBlock(n));
	}
	return (nodes);
}

ConfigFileParser::ParserError:: ParserError(const std::string& message)
	: std::runtime_error(message)
{ }

std::vector<ParseNode> parse(const std::vector<Token>& tokens) {
	return ConfigFileParser(tokens).run();
}