#include "EpollManager.hpp"

EpollManager::EpollManager()
{
	_epollFd = epoll_create(1);
	if (_epollFd == ERROR)
	{
		Logger::log(LOGERR, strerror(errno), BRR_Magenta);
		throw std::runtime_error("Epoll setup failed");
	}
}

EpollManager::~EpollManager()
{
	Logger::log(INFO, "Closing epoll fd", BRR_Red);

	if (_epollFd != -1)
		close(_epollFd);
}

void EpollManager::add(int fd, uint32_t events)
{
	epoll_event ev = createEvent(events, fd);
	if (epoll_ctl(_epollFd, EPOLL_CTL_ADD, fd, &ev) == ERROR)
		throw std::runtime_error(strerror(errno));

	Logger::logFd(DEBUG, "Added to epoll register", fd, BRR_Cyan);

}

void EpollManager::modify(int fd, uint32_t events)
{
	epoll_event ev = createEvent(events, fd);
	if (epoll_ctl(_epollFd, EPOLL_CTL_MOD, fd, &ev) == ERROR)
		throw std::runtime_error(strerror(errno));

	Logger::logFd(DEBUG, "Modified epoll register", fd, BRR_Cyan);
}

EpollResult EpollManager::waitForEvents()
{
	EpollResult epollResult;

	epollResult.readyEvents = epoll_wait(_epollFd, epollResult.events, MAX_EVENTS, -1);

	return epollResult;
}