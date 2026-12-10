#pragma once

#include <cstdint>

/* All offsets are relative to the ac_client.exe module base */
namespace offsets
{
	inline constexpr std::uintptr_t local_player = 0x17E0A8;
	inline constexpr std::uintptr_t max_players  = 0x18AC0C;
	inline constexpr std::uintptr_t entity_list  = 0x18AC04;
	inline constexpr std::uintptr_t view_matrix  = 0x17DFD0;
	inline constexpr std::uintptr_t game_mode    = 0x18ABF8;

	/* Functions */
	inline constexpr std::uintptr_t do_damage_wrapper = 0x7D000;
}
