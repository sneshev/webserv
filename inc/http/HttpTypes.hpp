/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpTypes.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yaepark <yaepark@student.codam.nl>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/23 15:31:54 by yaepark           #+#    #+#             */
/*   Updated: 2026/12/22 17:15:03 by yaepark          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_TYPES_HPP
# define HTTP_TYPES_HPP

# include <string>
# include <vector>
# include <utility>

//!add more status codes https://www.rfc-editor.org/info/rfc9112/#section-3
enum eStatusCode
{
	STATUS_DEFAULT = 0,
	STATUS_OK = 200,
	STATUS_CREATED = 201,
	STATUS_NO_CONTENT = 204,
	STATUS_BAD_REQUEST = 400,
	STATUS_UNAUTHORIZED_ERROR = 401,
	STATUS_FORBIDDEN = 403,
	STATUS_NOT_FOUND = 404,
	STATUS_METHOD_NOT_ALLOWED = 405,
	STATUS_CONFLICT = 409,
	STATUS_LENGTH_REQUIRED = 411,
	STATUS_CONTENT_TOO_LARGE = 413,
	STATUS_URI_TOO_LONG = 414,
	STATUS_UNSUPPORTED_MEDIA_TYPE = 415,
	STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE = 431,
	STATUS_INTERNAL_SERVER_ERROR = 500,
	STATUS_NOT_IMPLEMENTED = 501,
	STATUS_HTTP_VERSION_NOT_SUPPORTED = 505
};

using PairString = std::pair<std::string, std::string>;
using VectorPairString = std::vector<std::pair<std::string, std::string>>;

#endif