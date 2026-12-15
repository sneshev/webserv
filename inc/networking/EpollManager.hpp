#pragma once

#include <iostream>
#include <unistd.h>
#include <exception>
#include <sys/epoll.h>
#include <string.h>
#include <errno.h>

#define ERROR -1
#define MAX_EVENTS 1024

struct EpollResult
{
	int			readyEvents;
	epoll_event	events[MAX_EVENTS];
};

class EpollManager
{
	public:
		EpollManager();
		~EpollManager();

		void		add(int fd);
		void		modify(int fd, uint32_t events);
		EpollResult	waitForEvents();

	private:
		int _epollFd = -1;

		epoll_event EpollManager::createEvent(uint32_t events, int fd);

	
};