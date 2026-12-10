#include <cstdio>

#include "trainer.h"

#include "../core/log.h"
#include "../game/game.h"
#include "../hooks/hooks.h"


DWORD WINAPI trainer::run(LPVOID module)
{
	AllocConsole();

	FILE* console = nullptr;
	freopen_s(&console, "CONOUT$", "w", stdout);

	if (assault_game::initialize() && hooks::install()) {
		logger::info("Module base = 0x", std::hex, assault_game::get_module_base());
		logger::info("Game mode = 0x", assault_game::get_game_mode(), std::dec);

		while (!GetAsyncKeyState(VK_END)) { Sleep(250); }

		logger::info("Unhooking...");
		hooks::remove();
	}
	else {
		logger::error("Startup failed, unloading in 5 seconds.");
		Sleep(5000);
	}

	if (console)
		fclose(console);

	FreeConsole();
	FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}
