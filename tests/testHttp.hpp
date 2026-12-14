/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   testHttp.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 14:00:09 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/14 20:37:45 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef TEST_HTTP_HPP
# define TEST_HTTP_HPP

class HttpRequest;
class HttpResponse;

//fills out a request validly and verify the fields are set correctly
void testHttpRequest1(HttpRequest& request);
//fills out a response validly and verify the fields are set correctly
void testHttpResponse1(HttpResponse& response);
//POST request with body
void testHttpRequestPost(void);
//GET without body
void testHttpRequestGet(void);
//two request same buffer
void testHttpRequestTwo(void);
//incomplete request
void testHttpRequestIncomplete(void);
//one complete and one incomplete request
void testHttpRequestCompleteIncomplete(void);
//request with an error (invalid content length)
void testHttpRequestErrorBadRequest(void);
//request with unsupported http version
void testHttpRequestErrorHttpVersion1(void);
void testHttpRequestErrorHttpVersion2(void);
void testHttpRequestErrorHttpVersion3(void);

void testErrorHandler1(void);

void testHttpRequestParserHost1(void);
void testHttpRequestParserHost2(void);
void testHttpRequestParserHost3(void);
void testHttpRequestParserHost4(void);

void testHttpRequestParserTransferEncoding1(void);
void testHttpRequestParserTransferEncoding2(void);
void testHttpRequestParserTransferEncoding3(void);
void testHttpRequestParserTransferEncoding4(void);
void testHttpRequestParserTransferEncoding5(void);
#endif