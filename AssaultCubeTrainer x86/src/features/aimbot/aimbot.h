#pragma once

#include "../../math/math.hpp"
#include "../../game/structures.h"

namespace aimbot
{
	inline Entity* current_target;
	/* Aims at the closest living enemy, if enabled */
	void update();
}
