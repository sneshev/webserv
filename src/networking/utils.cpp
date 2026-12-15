#include "utils.hpp"

void AddrinfoDeleter::operator()(addrinfo* res) const
{
	if (res)
		freeaddrinfo(res);
}

epoll_event createEvent(uint32_t events, int fd)
{
	epoll_event ev;
	ev.events = events;
	ev.data.fd = fd;

	return ev;
}

addrinfo createHints()
{
	addrinfo hints{};
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;

	return hints;
}