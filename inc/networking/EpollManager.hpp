#pragma once

#include <exception>
#include <sys/epoll.h>

#define ERROR -1

class EpollManager
{
	public:
		EpollManager();
		~EpollManager();

		void add(int fd);
		void modify(int fd, uint32_t events);

	private:
		int _epollFd = -1;
	
};