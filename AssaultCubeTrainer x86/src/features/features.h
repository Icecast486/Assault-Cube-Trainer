#pragma once

#include <windows.h>

/* Single entry point for the per-frame hook. Register new features in features.cpp. */
namespace features
{
	void update();          /* game memory logic */
	void render(HDC hdc);   /* on-screen drawing */
}
