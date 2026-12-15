#include "EpollManager.hpp"

EpollManager::EpollManager()
{
	_epollFd = epoll_create(1);
	if (_epollFd == ERROR)
	{
		std::cerr << strerror(errno) << "\n";
		throw std::runtime_error("Epoll setup failed");
	}
}

EpollManager::~EpollManager()
{
	if (_epollFd != -1)
		close(_epollFd);
}

epoll_event EpollManager::createEvent(uint32_t events, int fd)
{
	epoll_event ev;
	ev.events = events;
	ev.data.fd = fd;

	return ev;
}

void EpollManager::add(int fd)
{
	epoll_event ev = createEvent(EPOLLIN, fd);
	if (epoll_ctl(_epollFd, EPOLL_CTL_ADD, fd, &ev) == ERROR)
		throw std::runtime_error(strerror(errno));

	std::cout << "Succesfully added fd " << fd << "to epoll\n";
}

void EpollManager::modify(int fd, uint32_t events)
{
	epoll_event ev = createEvent(events, fd);
	if (epoll_ctl(_epollFd, EPOLL_CTL_MOD, fd, &ev) == ERROR)
		throw std::runtime_error(strerror(errno));

	std::cout << "Succecfully modified fd " << fd << " in epoll\n";
}

EpollResult EpollManager::waitForEvents()
{
	EpollResult epollResult;

	epollResult.readyEvents = epoll_wait(_epollFd, epollResult.events, MAX_EVENTS, -1);
	if (epollResult.readyEvents == ERROR)
		throw std::runtime_error(strerror(errno));

	return epollResult;
}