#pragma once

#include <iostream>

namespace logger
{
	/* Diagnostic output, compiled out of Release builds */
	template <typename... Args>
	void info([[maybe_unused]] const Args&... args)
	{
#ifdef _DEBUG
		std::cout << "[i] ";
		(std::cout << ... << args) << '\n';
#endif
	}

	/* Failures are always printed */
	template <typename... Args>
	void error(const Args&... args)
	{
		std::cout << "[!] ";
		(std::cout << ... << args) << '\n';
	}
}
