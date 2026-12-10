#include "features.h"

#include "aimbot/aimbot.h"
#include "player/player.h"
#include "visuals/esp.h"


void features::update()
{
	aimbot::update();
	player::update();
}


void features::render(HDC hdc)
{
	esp::render(hdc);
}
