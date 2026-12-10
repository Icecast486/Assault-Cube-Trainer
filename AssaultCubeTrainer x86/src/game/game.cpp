#include <windows.h>

#include "game.h"

#include "offsets.h"
#include "../core/log.h"

namespace
{
	using SDL_SetRelativeMouseMode_t = int(__cdecl*)(int enabled);

	std::uintptr_t             module_base = 0;
	SDL_SetRelativeMouseMode_t sdl_set_relative_mouse_mode = nullptr;

	template <typename T>
	T read(std::uintptr_t offset)
	{
		return *reinterpret_cast<T*>(module_base + offset);
	}
}


bool assault_game::initialize()
{
	module_base = reinterpret_cast<std::uintptr_t>(GetModuleHandle(L"ac_client.exe"));

	if (!module_base) {
		logger::error("Failed to get module base!");
		return false;
	}

	const auto sdl2 = GetModuleHandle(L"SDL2.dll");

	if (!sdl2) {
		logger::error("SDL2.dll not found!");
		return false;
	}

	sdl_set_relative_mouse_mode =
		reinterpret_cast<SDL_SetRelativeMouseMode_t>(GetProcAddress(sdl2, "SDL_SetRelativeMouseMode"));

	if (!sdl_set_relative_mouse_mode) {
		logger::error("SDL_SetRelativeMouseMode not found!");
		return false;
	}

	return true;
}


std::uintptr_t assault_game::get_module_base() { return module_base; }

Entity* assault_game::get_local_player() { return read<Entity*>(offsets::local_player); }

EntityList* assault_game::get_entity_list() { return read<EntityList*>(offsets::entity_list); }

float* assault_game::get_view_matrix() { return reinterpret_cast<float*>(module_base + offsets::view_matrix); }

int assault_game::get_max_players() { return read<int>(offsets::max_players); }

std::uint32_t assault_game::get_game_mode() { return read<std::uint32_t>(offsets::game_mode); }


bool assault_game::is_team_game()
{
	switch (static_cast<GAMETYPE>(get_game_mode()))
	{
	case TEAM_DEATHMATCH:
	case TEAM_SURVIVOR:
	case TEAM_ONE_SHOT_ONE_KILL:
		return true;
	default:
		return false;
	}
}


bool assault_game::is_teammate(const Entity& a, const Entity& b)
{
	return is_team_game() && a.TeamNumber == b.TeamNumber;
}


void assault_game::set_relative_mouse_mode(bool enabled)
{
	sdl_set_relative_mouse_mode(enabled);
}
