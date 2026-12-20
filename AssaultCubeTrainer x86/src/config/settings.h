#pragma once

#include <array>

/*
 * Every user-tweakable option lives here.
 * The menu writes these and the features read them, so neither needs to know about the other.
 */
namespace settings
{
	namespace player {
		inline bool god_mode      = false;
		inline bool infinite_ammo = false;
	}

	namespace aimbot {
		inline bool  enabled   = false;
		inline bool  smoothing = false;
		inline bool  visualize = false;
		
		inline float smooth_factor = 1.0f; /* 1 = snap, higher = slower */
		inline float visualize_color[4] = { 1.0f, 0.0f, 0.0f, 1.0f };
	}

	namespace visuals {
		inline bool esp		  = false;
		inline bool teammates = false; /* draw ESP on teammates (team modes only) */
		inline bool box		  = false;
		inline bool name	  = false;
		inline bool health	  = false;
		inline bool snaplines = false;

		/* RGBA, 0.0 - 1.0 (the format ImGui edits) */
		inline float box_color[4]			{ 1.0f, 1.0f, 0.0f, 1.0f };
		inline float team_box_color[4]		{ 0.0f, 1.0f, 1.0f, 1.0f };

		inline float name_color[4]          { 1.0f, 1.0f, 1.0f, 1.0f };
		inline float team_name_color[4]     { 0.5f, 1.0f, 0.5f, 1.0f };

		inline float snapline_color[4]      { 1.0f, 1.0f, 0.0f, 1.0f };
		inline float team_snapline_color[4] { 0.0f, 1.0f, 1.0f, 1.0f };
	}

	/* Converts a float color to the byte format OpenGL drawing uses */
	inline std::array<unsigned char, 4> to_bytes(const float (&color)[4])
	{
		std::array<unsigned char, 4> out{};

		for (int i = 0; i < 4; i++)
			out[i] = static_cast<unsigned char>(color[i] * 255.0f + 0.5f);

		return out;
	}

	inline std::array<unsigned char, 4> to_bytes(const std::array<float, 4> &color)
	{
		std::array<unsigned char, 4> out{};

		for (int i = 0; i < 4; i++)
			out[i] = static_cast<unsigned char>(color[i] * 255.0f + 0.5f);

		return out;
	}
}
