#include "webserv.hpp"
#include "../inc/ServerConfig.hpp"
#include "../inc/Lexer.hpp"


const char* tokenTypeToString(TokenType type) {
	switch (type) {
		case TokenType::Word:
			return "";
			// return "Word";
		case TokenType::LBrace:
			return "{";
		case TokenType::RBrace:
			return "}";
		case TokenType::Semicolon:
			return ";";
		case TokenType::Eof:
			return "Eof";
	}
	return "Unknown";
}

int main() {
	std::vector<Token> tokens = tokenize("config/example.conf");
	for (std::vector<Token>::iterator it = tokens.begin(); it != tokens.end(); ++it) {
		std::cout 
		<< it->word 
		<< tokenTypeToString(it->type) 
		// << " line=" << it->line 
		<< "\n";
	}
	std::cout << std::endl;
}





/*

ServerConfig getServer();
int main() {
	ServerConfig server = getServer();
	server.print();
}

ServerConfig getServer() {
	ServerConfig server;
	server.setRoot("./www");
	server.setIndex("./www/index.html");
	server.setClientMaxBodySize(1 * KB);
	server.setAutoIndex(false);
	server.setErrorPage(404, "./www/error_pages/404.html");
	server.setErrorPage(405, "./www/error_pages/405.html");

	ListenEndpoint e1;
	e1.host = "127.0.0.1";
	e1.port = 8080;

	ListenEndpoint e2;
	e2.host = "127.0.0.1";
	e2.port = 8081;

	LocationConfig www("/");
	www.setRoot("./www");
	www.addAllowedMethod("GET");
	www.setIndex("./www/index.html");
	www.setClientMaxBodySize(1 * KB);
	www.setAutoIndex(false);

	LocationConfig uploads("/uploads");
	uploads.setRoot("./www/uploads");
	uploads.addAllowedMethod("GET");
	uploads.addAllowedMethod("POST");
	uploads.addAllowedMethod("DELETE");
	uploads.setIndex("");
	uploads.setClientMaxBodySize(1 * KB);
	uploads.setAutoIndex(true);
	uploads.setUploadPath("./www/uploads");

	LocationConfig redirect("/nothing");
	redirect.setRedirectCode(301);
	redirect.setRedirectTarget("./www");
	
	server.addEndpoint(e1);
	server.addEndpoint(e2);
	server.addLocation(www);
	server.addLocation(uploads);
	server.addLocation(redirect);

	return (server);
}

*/