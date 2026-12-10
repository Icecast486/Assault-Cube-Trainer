#include "player.h"

#include "../../config/settings.h"
#include "../../game/game.h"

namespace
{
	constexpr int INFINITE_VALUE = 90909;
}


void player::update()
{
	Entity* local = assault_game::get_local_player();

	if (!local)
		return;

	if (settings::player::god_mode)
		local->Health = INFINITE_VALUE;

	if (settings::player::infinite_ammo && local->pCurrentWeapon && local->pCurrentWeapon->pClip)
		*local->pCurrentWeapon->pClip = INFINITE_VALUE;
}
