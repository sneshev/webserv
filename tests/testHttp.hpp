/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   testHttp.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 14:00:09 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/01 15:04:01 by yaepark          ###   ########.fr       */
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

#endif