#pragma once

#include "../dep/imgui/imgui.h"

/* Reusable custom ImGui controls */
namespace menu::widgets
{
	bool square_checkbox(const char* label, bool* v);
	bool rect_colors_selector(const char* label, ImVec4* color, ImVec2 rect_size);
	void right_aligned_colorselector(const char* id, ImVec4* color, float width = 30, float height = 15);
}
