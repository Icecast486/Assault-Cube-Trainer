#include <windows.h>
#include <cstring>

#include "esp.h"

#include "../../config/settings.h"
#include "../../draw/gldraw.h"
#include "../../game/game.h"
#include "../aimbot/aimbot.h"


namespace
{
	//constexpr int VIRTUAL_SCREEN_WIDTH = 600;
	//constexpr int GAME_UNIT_MAGIC = 320;
	//constexpr int GAME_UNIT_MAGIC = 395;

	constexpr float PLAYER_HEIGHT = 5.25f;
	constexpr float PLAYER_WIDTH = 2.0f;
	constexpr float EYE_HEIGHT = 4.5f;
	constexpr float PLAYER_ASPECT_RATIO = PLAYER_HEIGHT / PLAYER_WIDTH;

	constexpr int ESP_FONT_HEIGHT = 15;
	constexpr int ESP_FONT_WIDTH = 9;

	/* Screen-space box around a player for the current frame */
	struct EspBox
	{
		float center_x, x, y, width, height;
		bool visible;

		EspBox(const Entity& target, int viewport_width, int viewport_height)
		{
			float* matrix = assault_game::get_view_matrix();

			Vector3 top = target.vHeadPos;
			Vector3 bottom = target.vHeadPos;
			Vector3 s_top, s_bottom;

			top.z += PLAYER_HEIGHT - EYE_HEIGHT;

			bottom.z -= EYE_HEIGHT;

			visible = world_to_screen(top, s_top, matrix, viewport_width, viewport_height)
				&& world_to_screen(bottom, s_bottom, matrix, viewport_width, viewport_height);

			height   = s_bottom.y - s_top.y;
			width    = height / PLAYER_ASPECT_RATIO;
			center_x = s_bottom.x;
			x	     = center_x - width / 2;
			y		 = s_top.y;
		}

		void draw(const std::array<unsigned char, 4> &color) const 
		{
			if (!visible)
				return;
			
			GL::DrawBox(x, y, width, height, 1.0f, color.data(), true);
		}
	};

	/* Screen-space line between two world-space points for the current frame */
	struct EspLine
	{
		Vector3 start, end;   
		bool visible;		

		/* World point to world point */
		EspLine(const Vector3& origin, const Vector3& dest, int viewport_width, int viewport_height)
		{
			float* matrix = assault_game::get_view_matrix();

			visible = world_to_screen(origin, start, matrix, viewport_width, viewport_height)
				   && world_to_screen(dest, end, matrix, viewport_width, viewport_height);
		}

		/* Fixed screen point to world point */
		EspLine(float screen_x, float screen_y, const Vector3& dest, int viewport_width, int viewport_height)
		{
			start.x = screen_x;
			start.y = screen_y;
			start.z = 0.0f;

			visible = world_to_screen(dest, end, assault_game::get_view_matrix(), viewport_width, viewport_height);
		}

		void draw(const std::array<unsigned char, 4> &color, float line_width = 1.0f) const
		{
			if (!visible)
				return;

			GL::DrawLine(start.x, start.y, end.x, end.y, line_width, color.data());
		}
	};
	
	/* Screen-space text points for the current frame */
	struct EspLabel 
	{
		EspLabel(int viewport_width, int viewport_height)
		{

		}

		void draw(const std::array<unsigned char, 4>& color)
		{
			return;
		}
	};

	std::array<unsigned char, 4> pick_player_color(const Entity& entity, bool teammate, const float (&team_color)[4], const float (&enemy_color)[4])
	{
		if (settings::aimbot::visualize && &entity == aimbot::current_target)
			return settings::to_bytes(settings::aimbot::visualize_color);

		return settings::to_bytes(teammate ? team_color : enemy_color);
	}



	/* 
		*********************
		* Drawing functions *
		*********************
	*/
	void draw_name(const EspBox& box, const Entity& target, const std::array<unsigned char, 4>& color, GL::Font& font)
	{
		const float text_width = static_cast<float>(std::strlen(target.pEntityName) * ESP_FONT_WIDTH);
		const float text_x = font.centerText(box.x, box.width, text_width);
		const float text_y = box.y - ESP_FONT_HEIGHT / 2;

		font.Print(text_x, text_y, color.data(), "%s", target.pEntityName);
	}

	void draw_health(const EspBox& box, const Entity& target)
	{
		const float bar_x = box.x - 7; /* location of the health bar relative to the box */
		const float fraction = target.Health * 0.01f;

		const GLubyte color[3] = {
			static_cast<GLubyte>(255 * (1 - fraction)),
			static_cast<GLubyte>(255 * fraction),
			0
		};

		/* Health bar outline */
		GL::DrawBox(bar_x, box.y, 2.0f, box.height, 1.0f, rgb::black, false);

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
			const bool teammate = assault_game::is_teammate(*local, entity);

			if (teammate && !settings::visuals::teammates)
				return;

			/* Line from the bottom middle of the screen to the target's feet */
			if (settings::visuals::snaplines)
			{
				Vector3 feet = entity.vHeadPos;
				feet.z -= EYE_HEIGHT;

				const EspLine line(
					viewport[2] / 2.0f,
					static_cast<float>(viewport[3]),
					feet,
					viewport[2],
					viewport[3]
				);

				line.draw(pick_player_color(entity, teammate,
					settings::visuals::team_snapline_color,
					settings::visuals::snapline_color));
			}

			/* Box, name and health all share the same screen-space box */
			const EspBox box(entity, viewport[2], viewport[3]);

			if (!box.visible)
				return;

			if (settings::visuals::box)
			{
				box.draw(pick_player_color(entity, teammate,
					settings::visuals::team_box_color,
					settings::visuals::box_color));
			}

			if (settings::visuals::name && font.bBuilt)
			{
				draw_name(box, entity, pick_player_color(entity, teammate,
					settings::visuals::team_name_color,
					settings::visuals::name_color), font);
			}

			if (settings::visuals::health)
			{
				draw_health(box, entity);
			}

		} );
	}
}

void esp::render(HDC hdc)
{
	if (!settings::visuals::esp)
		return;

	static GL::Font font;

	/* (re)build the font if it was never built, failed, or the DC / GL context changed */
	if (font.NeedsBuild(hdc))
		font.Build(ESP_FONT_HEIGHT);

	GL::SetUpOrtho();
	draw_players(font);
	GL::RestoreGL();
}
