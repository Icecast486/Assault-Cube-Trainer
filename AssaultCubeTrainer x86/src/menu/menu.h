#pragma once

#include <windows.h>

namespace menu
{
	void initialize(HWND game_window);
	void shutdown();

	void toggle();
	bool is_open();

	/* Renders the menu for this frame, if it is open */
	void draw();
}
