/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequestParser.hpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 12:08:09 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/21 14:14:59 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_REQUEST_PARSER_HPP
# define HTTP_REQUEST_PARSER_HPP

# include "HttpRequest.hpp"
# include <string>
# include "configMacros.hpp"

class ServerConfig;

#define MAX_REQUEST_LINE_SIZE 8 * 1024
#define MAX_REQUEST_TARGET_SIZE 8 * 1024
#define MAX_HEADER_LINE_SIZE 8 * 1024
#define MAX_HEADER_SIZE 32 * 1024
#define MAX_HEADER_COUNT 100
#define MAX_TRANSFER_ENCODING_SIZE 8 * 1024
#define MAX_TRAILER_SIZE 8 * 1024

enum eParseResult
{
	PARSE_SUCCESS,
	PARSE_ERROR,
	PARSE_INCOMPLETE,
};

class HttpRequestParser
{
	private:
	const ServerConfig& _config;
	std::string _unparsedBuffer; //all unparsed bytes
	std::string _requestBuffer; //buffer of one complete request
	HttpRequest _parsedRequest;//object containing the parsed _requestBuffer
	eStatusCode _errorStatusCode = STATUS_DEFAULT;//0 for no error, and a non-zero status code if there is a parsing error

	void resetParserState();
	void saveRequestBuffer(size_t parsedBytes);
	void removeParsedBytes(size_t parsedBytes);
	eParseResult parseRequestLineAndHeaders(HttpRequest& tmp, size_t& parsedBytes);
	eParseResult parseRequestBody(HttpRequest& tmp, size_t& parsedBytes);
	eParseResult parseTransferEncoding(HttpRequest &tmp,
		const VectorPairString& transferEncodingHeaders,
		size_t& parsedBytes);
	eParseResult parseContentLength(HttpRequest &tmp,
		const VectorPairString& contentLengthHeaders,
		size_t& parsedBytes);
	bool isValidTransferEncodingToken(const std::string& token);

	HttpRequestParser() = delete;
	HttpRequestParser& operator=(const HttpRequestParser& other) = delete;

	public:
	HttpRequestParser(const ServerConfig& config);
	HttpRequestParser(const ServerConfig& config, const std::string& unparsedBuffer);
	HttpRequestParser(const HttpRequestParser& other);

	~HttpRequestParser();

	/* 	Resets _errorStatusCode to zero.
		Clears _requestBuffer and resets _parsedRequest.
		Attempts to parse one complete HTTP request from _unparsedBuffer.
		PARSE_SUCCESS:
			Saves the raw request in _requestBuffer.
			Saves the parsed request in _parsedRequest.
			Removes the parsed bytes from _unparsedBuffer.
		PARSE_INCOMPLETE:
			No request is saved.
			_unparsedBuffer remains unchanged.
		PARSE_ERROR:
			No request is saved.
			_unparsedBuffer remains unchanged.
			Sets _errorStatusCode to the appropriate HTTP status code.
	*/
	eParseResult parseRequest();
	/*	Appends _unparsedBuffer with the string provided.*/
	void appendUnparsedBuffer(const std::string& nextBuffer);

	const std::string& getUnparsedBuffer() const;
	const std::string& getRequestBuffer() const;
	const HttpRequest& getParsedRequest() const;
	eStatusCode getErrorStatusCode() const;
};

#endif