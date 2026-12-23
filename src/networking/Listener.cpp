#include "Listener.hpp"

Listener::Listener(const addrinfo* ai, const ServerConfig& config) :config(config)
{
	addr_len = static_cast<socklen_t>(ai->ai_addrlen);
	memcpy(&address, ai->ai_addr, ai->ai_addrlen);
}

void	Listener::printListener(const std::string& message) const
{
	char host[NI_MAXHOST];
	char service[NI_MAXSERV];

	getnameinfo(
		reinterpret_cast<const sockaddr*>(&address),
		addr_len,
		host, sizeof(host),
		service, sizeof(service),
		NI_NUMERICHOST | NI_NUMERICSERV
	);

	std::cout << BRR_Green << message << ":\n" << BRR_Reset;
	const char *family = address.ss_family == AF_INET ? "IPv4" : "IPv6";
	std::cout << family << " " << host << " " << service << ", fd " << fd << "\n\n";
}