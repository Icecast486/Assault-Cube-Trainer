#include <cmath>

#include "aimbot.h"

#include "../../config/settings.h"
#include "../../game/game.h"

namespace
{
	/* Gets the viewangles of src to look at dst */
	ViewAngles get_angles(const Vector3& src, const Vector3& dst)
	{
		const Vector3 delta = dst - src; /* makes the world relative to the src */
		const float length = std::sqrt((delta.x * delta.x) + (delta.y * delta.y) + (delta.z * delta.z));

		ViewAngles angles;
		angles.pitch = std::asin(delta.z / length) * RAD_TO_DEG;
		angles.yaw = (-std::atan2(delta.x, delta.y) * RAD_TO_DEG) + 180.f; /* +180 becase yaw in AC is 1-360 */

		return angles;
	}


	/* Gets the best target based on distance */
	Entity* get_best_target(const Entity& local)
	{
		Entity* closest = nullptr;
		float closest_distance = 0.f;

		assault_game::for_each_living_player([&](Entity& entity) {
			if (assault_game::is_teammate(local, entity))
				return;

			const float distance = local.vPosition.get3DDistance(entity.vPosition);

			if (!closest || distance < closest_distance) {
				closest = &entity;
				closest_distance = distance;
			}
		});

		return closest;
	}


	void aim_at(Entity& local, const ViewAngles& target)
	{
		if (!settings::aimbot::smoothing) {
			local.vViewAngles = target;
			return;
		}

		ViewAngles delta = target - local.vViewAngles;

		/* take the short way around */
		while (delta.yaw > 180.f) delta.yaw -= 360.f;
		while (delta.yaw < -180.f) delta.yaw += 360.f;

		local.vViewAngles = local.vViewAngles + delta / settings::aimbot::smooth_factor;
	}
}


void aimbot::update()
{
	if (!settings::aimbot::enabled)
		return;

	Entity* local = assault_game::get_local_player();

	if (!local)
		return;

	if (aimbot::current_target = get_best_target(*local))
		aim_at(*local, get_angles(local->vHeadPos, aimbot::current_target->vHeadPos));
}
