#pragma once

#include <sys/epoll.h>
#include <sys/socket.h>
#include <netdb.h>

struct AddrinfoDeleter
{
	void operator()(addrinfo* res) const;
};

epoll_event	createEvent(uint32_t events, int fd);
addrinfo	createHints();