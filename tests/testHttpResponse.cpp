/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   testHttpResponse.cpp                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 14:45:59 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/01 15:02:50 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "testHttp.hpp"
#include "http/HttpResponse.hpp"
#include <iostream>
#include <cassert>

void testHttpResponse1(HttpResponse& response)
{
	response.setHttpVersion("HTTP/1.1");
	response.setStatusCode(200);
	response.setReasonPhrase("OK");
	response.addHeader(PairString("Content-Type", "text/html"));
	response.addHeader(PairString("Content-Length", "1234"));
	response.setBody("<html><body>Hello, World!</body></html>");
	std::cout << "Testing HttpResponse serialization..." << std::endl;
	assert(response.isValid() == true);
	assert(response.isBuilt() == false);
	std::string serializedResponse = response.serialize();
	assert(response.isBuilt() == true);
	if (serializedResponse.empty())
	{
		std::cerr << "Failed to serialize HttpResponse." << std::endl;
	}
	else
	{
		std::cout << "Serialized HttpResponse:\n" << serializedResponse << std::endl;
		assert(serializedResponse.find("HTTP/1.1 200 OK") != std::string::npos);
		assert(serializedResponse.find("Content-Type: text/html") != std::string::npos);
		assert(serializedResponse.find("Content-Length: 1234") != std::string::npos);
		assert(serializedResponse.find("<html><body>Hello, World!</body></html>") != std::string::npos);
	}
	std::cout<< "Testing HttpResponse header manipulation..." << std::endl;
	response.setHeader(PairString("Content-Type", "application/json"));
	assert(response.isBuilt() == false);
	serializedResponse = response.serialize();
	assert(response.isBuilt() == true);
	if (serializedResponse.find("Content-Type: application/json") == std::string::npos)
	{
		std::cerr << "Failed to update Content-Type header." << std::endl;
	}
	else
	{
		std::cout << "Updated Serialized HttpResponse:\n" << serializedResponse << std::endl;
	}
	std::cout << "Testing HttpResponse header removal..." << std::endl;
	response.removeHeader("Content-Length");
	assert(response.isBuilt() == false);
	assert(response.isValid() == true);
	VectorPairString headers = response.searchHeaders("Content-Length");
	assert(headers.empty() == true);
	std::cout << "Testing HttpResponse response clearing..." << std::endl;
	response.clearHeaders();
	assert(response.isBuilt() == false);
	assert(response.isValid() == true);
	headers = response.searchHeaders("Content-Type");
	assert(headers.empty() == true);
	response.clearResponse();
	assert(response.isBuilt() == false);
	assert(response.isValid() == false);
	assert(response.getHttpVersion().empty() == true);
	assert(response.getStatusCode() == 0);
	assert(response.getReasonPhrase().empty() == true);
	assert(response.getAllHeaders().empty() == true);
	assert(response.getBody().empty() == true);

	std::cout << "All HttpResponse tests passed successfully." << std::endl;
}