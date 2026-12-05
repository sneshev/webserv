#include "webserv.hpp"
#include "../inc/ServerConfig.hpp"
#include "../inc/Lexer.hpp"
#include "../inc/Builder.hpp"
#include "../inc/Parser.hpp"


// const char* tokenTypeToString(TokenType type) {
// 	switch (type) {
// 		case TokenType::Word:
// 			return "";
// 			// return "Word";
// 		case TokenType::LBrace:
// 			return "{";
// 		case TokenType::RBrace:
// 			return "}";
// 		case TokenType::Semicolon:
// 			return ";";
// 		case TokenType::Eof:
// 			return "Eof";
// 	}
// 	return "Unknown";
// }

// void printTokens(std::vector<Token> tokens) {
// 	for (std::vector<Token>::iterator it = tokens.begin(); it != tokens.end(); ++it) {
// 		std::cout 
// 		<< it->word 
// 		<< tokenTypeToString(it->type) 
// 		<< " line=" << it->line 
// 		<< "\n";
// 	}
// }

// std::string printDepth(size_t depth) {
// 	while (depth-- > 0)
// 		std::cout << "	";
// 	;
// 	return ("");
// }

// void printParseNode(std::vector<ParseNode> nodes, size_t depth) {
// 	for (std::vector<ParseNode>::iterator n = nodes.begin(); n != nodes.end(); ++n) {
// 		std::cout << printDepth(depth) << "name -> " << n->name << "\n";
// 		if (!n->args.empty()) {
// 			std::cout << printDepth(depth) <<"args -> ";
// 			for (std::vector<std::string>::iterator a = n->args.begin(); a != n->args.end(); ++a) {
// 				std::cout << *a << " ";
// 			}
// 			std::cout << std::endl;
// 		}

// 		if (!n->directives.empty()) {
// 			std::cout << printDepth(depth) <<"directives:\n";
// 			for (std::vector<Directive>::iterator dir = n->directives.begin(); dir !=  n->directives.end(); ++dir) {
// 				std::cout
// 				<< printDepth(depth+1) << dir->name << " -> ";
// 				for (std::vector<std::string>::iterator arg = dir->args.begin(); arg != dir->args.end(); ++arg) {
// 					std::cout << *arg << " ";
// 				}
// 				std::cout << std::endl;
// 			}
// 		}

// 		if (!n->children.empty()) {
// 			std::cout << printDepth(depth) << "children:\n";
// 			printParseNode(n->children, depth+1);
// 		}
// 		std::cout << std::endl;
// 	}

// }

// int main(int argc, char* argv[]) {
// 	const char *file;
// 	argc == 1 ? file = "config/example.conf" : file = argv[1];

// 	std::vector<Token> tokens = tokenize(file);

// 	try {
// 		std::vector<ParseNode> nodes = parse(tokens);
// 		printParseNode(nodes, 0);
// 	} catch (const std::exception& e) {
// 		std::cout << e.what();
// 	}
// std::string printDepth(size_t depth) {
// 	while (depth-- > 0)
// 		std::cout << "	";
// 	;
// 	return ("");
// }

// void printParseNode(std::vector<ParseNode> nodes, size_t depth) {
// 	for (std::vector<ParseNode>::iterator n = nodes.begin(); n != nodes.end(); ++n) {
// 		std::cout << printDepth(depth) << "name -> " << n->name << "\n";
// 		if (!n->args.empty()) {
// 			std::cout << printDepth(depth) <<"args -> ";
// 			for (std::vector<std::string>::iterator a = n->args.begin(); a != n->args.end(); ++a) {
// 				std::cout << *a << " ";
// 			}
// 			std::cout << std::endl;
// 		}

// 		if (!n->directives.empty()) {
// 			std::cout << printDepth(depth) <<"directives:\n";
// 			for (std::vector<Directive>::iterator dir = n->directives.begin(); dir !=  n->directives.end(); ++dir) {
// 				std::cout
// 				<< printDepth(depth+1) << dir->name << " -> ";
// 				for (std::vector<std::string>::iterator arg = dir->args.begin(); arg != dir->args.end(); ++arg) {
// 					std::cout << *arg << " ";
// 				}
// 				std::cout << std::endl;
// 			}
// 		}

// 		if (!n->children.empty()) {
// 			std::cout << printDepth(depth) << "children:\n";
// 			printParseNode(n->children, depth+1);
// 		}
// 		std::cout << std::endl;
// 	}

// }

// int main(int argc, char* argv[]) {
// 	const char *file;
// 	argc == 1 ? file = "config/example.conf" : file = argv[1];

// 	std::vector<Token> tokens = tokenize(file);

// 	try {
// 		std::vector<ParseNode> nodes = parse(tokens);
// 		printParseNode(nodes, 0);
// 	} catch (const std::exception& e) {
// 		std::cout << e.what();
// 	}

// 	std::cout << std::endl;
// }


// 	std::cout << std::endl;
// }




int main(int argc, char *argv[]) {
	const char *file;
	argc == 1 ? file = "config/example.conf" : file = argv[1];
	std::vector<ServerConfig> servers;
	try {
		servers = getServerConfigurations(file);
	} catch (const std::exception& e) {
		std::cout << e.what() << std::endl;
	}
	std::cout << servers.size() << std::endl;
	servers[0].print();
	// servers[0].print();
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