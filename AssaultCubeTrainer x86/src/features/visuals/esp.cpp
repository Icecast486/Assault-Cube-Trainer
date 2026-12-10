#include <windows.h>
#include <cstring>

#include "esp.h"

#include "../../config/settings.h"
#include "../../draw/gldraw.h"
#include "../../game/game.h"


/* Dis old code :) */

namespace
{
	constexpr int VIRTUAL_SCREEN_WIDTH = 600;
	//constexpr int GAME_UNIT_MAGIC = 320;
	constexpr int GAME_UNIT_MAGIC = 395;

	constexpr float PLAYER_HEIGHT = 5.25f;
	constexpr float PLAYER_WIDTH = 2.0f;
	constexpr float EYE_HEIGHT = 4.5f;
	constexpr float PLAYER_ASPECT_RATIO = PLAYER_HEIGHT / PLAYER_WIDTH;

	constexpr int ESP_FONT_HEIGHT = 15;
	constexpr int ESP_FONT_WIDTH = 9;


	/* Screen-space box around a player for the current frame */
	struct EspBox
	{
		float center_x;
		float scale;
		float x, y;
		float width, height;

		EspBox(const Entity& local, const Entity& target, const Vector3& screen, int viewport_width)
		{
			const float distance = local.vPosition.get3DDistance(target.vPosition);

			center_x = screen.x;
			scale = (GAME_UNIT_MAGIC / distance) * (viewport_width / VIRTUAL_SCREEN_WIDTH);
			x = screen.x - scale;
			y = screen.y - scale * PLAYER_ASPECT_RATIO;
			width = scale * 2;
			height = scale * PLAYER_ASPECT_RATIO * 2;
		}
	};


	void draw_box(const EspBox& box, bool teammate)
	{
		const auto color = settings::to_bytes(teammate
			? settings::visuals::team_box_color
			: settings::visuals::box_color);

		GL::DrawBox(box.x, box.y, box.width, box.height, 1.0f, color.data(), true);
	}


	void draw_name(const EspBox& box, const Entity& target, GL::Font& font)
	{
		const float text_width = static_cast<float>(std::strlen(target.pEntityName) * ESP_FONT_WIDTH);
		const float text_x = font.centerText(box.x, box.width, text_width);
		const float text_y = box.y - ESP_FONT_HEIGHT / 2;

		const auto color = settings::to_bytes(settings::visuals::name_color);

		font.Print(text_x, text_y, color.data(), "%s", target.pEntityName);
	}


	void draw_health(const EspBox& box, const Entity& target)
	{
		const float bar_x = (box.center_x - 7) - box.scale; /* location of the health bar relative to the box */
		const float fraction = target.Health * 0.01f;

		const GLubyte color[3] = {
			static_cast<GLubyte>(255 * (1 - fraction)),
			static_cast<GLubyte>(255 * fraction),
			0
		};

		/* Health bar outline */
		GL::DrawBox(bar_x, box.y, 2.0f, box.height, 0.3f / box.scale, rgb::black, false);

		/* Health bar */
		const float bar_height = box.height * target.Health / 100;
		GL::DrawFillRect(bar_x, box.y + box.height - bar_height, 2.0f, bar_height, color);
	}


	void draw_players(GL::Font& font)
	{
		const Entity* local = assault_game::get_local_player();

		if (!local)
			return;

		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);

		assault_game::for_each_living_player([&](Entity& entity) {
			Vector3 center = entity.vHeadPos;
			center.z = center.z - EYE_HEIGHT + PLAYER_HEIGHT / 2;

			Vector3 screen;

			if (!world_to_screen(center, screen, assault_game::get_view_matrix(), viewport[2], viewport[3]))
				return;

			const EspBox box(*local, entity, screen, viewport[2]);

			if (settings::visuals::box)
				draw_box(box, assault_game::is_teammate(*local, entity));

			if (settings::visuals::name)
				draw_name(box, entity, font);

			if (settings::visuals::health)
				draw_health(box, entity);
		});
	}
}


void esp::render(HDC hdc)
{
	if (!settings::visuals::esp)
		return;

	static GL::Font font;

	/* if the font isn't built, build it */
	if (!font.bBuilt || hdc != font.hdc)
		font.Build(ESP_FONT_HEIGHT);

	GL::SetUpOrtho();
	draw_players(font);
	GL::RestoreGL();
}
