#pragma once

#include "configMacros.hpp"
#include <iostream>

enum LogLevel
{
	HTTP,
	DEBUG,
	INFO,
	CONN,
	LOGERR
};

class Logger
{
	private:
		const static LogLevel _level = DEBUG;

	public:
		template <typename T>
		static void log(LogLevel level, const T& msg, const char* color)
		{
			if (level < _level)
				return;

			switch(level)
			{
				case HTTP: std::cout << "\n" << color << msg << "\n" << BRR_Reset; break;
				case DEBUG: std::cout << "\n" << color << msg << "\n" << BRR_Reset; break;
				case INFO: std::cout << "\n" << color << msg << "\n" << BRR_Reset; break;
				case CONN: std::cout << "\n" << color << msg << "\n" << BRR_Reset; break;
				case LOGERR: std::cerr << "\n" << color << msg << "\n" << BRR_Reset; break;
			}
		};

		template <typename T>
		static void	logFd(LogLevel level, const T& msg, int fd, const char* color)
		{
			if (level < _level)
				return;

			std::string s = "[fd " + std::to_string(fd) + "] " + std::string(msg);
			switch(level)
			{
				case HTTP: std::cout << color << s << "\n" << BRR_Reset; break;
				case DEBUG: std::cout << color << s << "\n" << BRR_Reset; break;
				case INFO: std::cout << color << s << "\n" << BRR_Reset; break;
				case CONN: std::cout << color << s << "\n" << BRR_Reset; break;
				case LOGERR: std::cerr << color << s << "\n" << BRR_Reset; break;
			}
		};

		template <typename Func>
		static void	logFunc(LogLevel level, Func&& func)
		{
			if (level < _level)
				return;

			switch(level)
			{
				case HTTP: func(); break;
				case DEBUG: func(); break;
				case INFO: func(); break;
				case CONN: func(); break;
				case LOGERR: func(); break;
			}
		}
};