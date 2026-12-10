#pragma once

#include <cstdint>

#include "structures.h"

/* Read access to the running game. Nothing here is cached, so values are never stale. */
namespace assault_game
{
	/* Resolves the module base and game functions. Call once before anything else. */
	bool initialize();

	std::uintptr_t get_module_base();

	Entity*       get_local_player(); /* nullptr when not in a game */
	EntityList*   get_entity_list();  /* nullptr when not in a game */
	float*        get_view_matrix();
	int           get_max_players();
	std::uint32_t get_game_mode();

	bool is_team_game();
	bool is_teammate(const Entity& a, const Entity& b); /* always false outside team modes */

	/* true = mouse is locked to the game, false = free cursor */
	void set_relative_mouse_mode(bool enabled);

	/* Calls fn(Entity&) for every living player other than the local one */
	template <typename Fn>
	void for_each_living_player(Fn&& fn)
	{
		EntityList* list = get_entity_list();

		if (!list)
			return;

		constexpr int capacity = static_cast<int>(sizeof(list->Entities) / sizeof(list->Entities[0]));

		/* -1 because the server counts the local player, who isn't in the list */
		int count = get_max_players() - 1;

		if (count > capacity)
			count = capacity;

		for (int i = 0; i < count; i++) {
			Entity* entity = list->Entities[i];

			if (entity && !entity->bIsDead)
				fn(*entity);
		}
	}
}
