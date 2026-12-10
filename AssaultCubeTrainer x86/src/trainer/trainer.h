#pragma once

#include <windows.h>

namespace trainer
{
	/* Thread entry point: sets everything up, waits for END, then unloads the DLL */
	DWORD WINAPI run(LPVOID module);
}
