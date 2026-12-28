#pragma once

#include "configMacros.hpp"
#include <iostream>

enum LogLevel
{
	DEBUG,
	INFO,
	LOGERR
};

class Logger
{
	public:
		template <typename T>
		static void log(LogLevel level, const T& msg, const char* color)
		{
			switch(level)
			{
				case DEBUG: std::cout << color << msg << "\n" << BRR_Reset; break;
				case INFO: std::cout << color << msg << "\n" << BRR_Reset; break;
				case LOGERR: std::cerr << color << msg << "\n" << BRR_Reset; break;
			}
		};
		template <typename Func>
		static void	logFunc(LogLevel level, Func&& func)
		{
			switch(level)
			{
				case DEBUG: func(); break;
				case INFO: func(); break;
				case LOGERR: func(); break;
			}
		}
};