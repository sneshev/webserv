#include "EpollManager.hpp"

EpollManager::EpollManager()
{
	_fd = epoll_create(1);
	if (_fd == ERROR)
	{
		std::cerr << strerror(errno) << "\n";
		throw std::runtime_error("Epoll setup failed");
	}
}

EpollManager::~EpollManager()
{
	if (_fd != -1)
		close(_fd);
}

void EpollManager::add(int fd)
{
	epoll_event ev = createEvent(EPOLLIN, fd);
	if (epoll_ctl(_epollFd, EPOLL_CTL_ADD, fd, &ev) == ERROR)
		throw std::runtime_error(strerror(errno));

	std::cout << "Succesfully added fd " << fdToAdd << "to epoll\n";
}

void EpollManager::modMyEpoll(int fd, uint32_t events)
{
	epoll_event ev = createEvent(events, fd);
	if (epoll_ctl(_epollFd, EPOLL_CTL_MOD, fd, &ev) == ERROR)
		throw std::runtime_error(strerror(errno));

	std::cout << "Succecfully modified fd " << fd << " in epoll\n";
}