#include <windows.h>
#include <cstring>

#include "esp.h"

#include "../../config/settings.h"
#include "../../draw/gldraw.h"
#include "../../game/game.h"
#include "../aimbot/aimbot.h"


namespace
{
	constexpr float PLAYER_HEIGHT = 5.25f;
	constexpr float PLAYER_WIDTH = 2.0f;
	constexpr float EYE_HEIGHT = 4.5f;
	constexpr float PLAYER_ASPECT_RATIO = PLAYER_HEIGHT / PLAYER_WIDTH;

	constexpr int ESP_FONT_HEIGHT = 15;
	constexpr int ESP_FONT_WIDTH = 9;

	/*
	 * The camera and viewport for the current frame.
	 * Grab it once per frame with Screen::current() and hand it to the Esp* world-space builders.
	 */
	struct Screen
	{
		float* matrix;
		int width, height;

		static Screen current()
		{
			GLint viewport[4];
			glGetIntegerv(GL_VIEWPORT, viewport);

			return { assault_game::get_view_matrix(), viewport[2], viewport[3] };
		}

		/* World point -> screen point. False if the point is behind the camera */
		bool project(const Vector3& world, Vector3& out) const
		{
			return world_to_screen(world, out, matrix, width, height);
		}

		Vector3 center() const        { return { width / 2.0f, height / 2.0f, 0.0f }; }
		Vector3 bottom_center() const { return { width / 2.0f, static_cast<float>(height), 0.0f }; }
		Vector3 top_center() const    { return { width / 2.0f, 0.0f, 0.0f }; }
	};


	/*
	 * Screen-space rectangle.
	 *   EspBox::screen(x, y, w, h)            - from pixels
	 *   EspBox::around_player(entity, screen) - fitted around a player in the world
	 */
	struct EspBox
	{
		float x, y, width, height;
		bool visible = false;

		static EspBox screen(float x, float y, float width, float height)
		{
			return { x, y, width, height, true };
		}

		static EspBox around_player(const Entity& target, const Screen& screen)
		{
			Vector3 top = target.vHeadPos;
			top.z += PLAYER_HEIGHT - EYE_HEIGHT;

			Vector3 bottom = target.vHeadPos;
			bottom.z -= EYE_HEIGHT;

			Vector3 s_top, s_bottom;
			if (!screen.project(top, s_top) || !screen.project(bottom, s_bottom))
				return { 0.0f, 0.0f, 0.0f, 0.0f, false };

			const float height = s_bottom.y - s_top.y;
			const float width = height / PLAYER_ASPECT_RATIO;

			return { s_bottom.x - width / 2, s_top.y, width, height, true };
		}

		float center_x() const { return x + width / 2; }

		void draw(const std::array<unsigned char, 4>& color, float line_width = 1.0f, bool outline = true) const
		{
			if (!visible)
				return;

			GL::DrawBox(x, y, width, height, line_width, color.data(), outline);
		}
	};


	/*
	 * Screen-space line.
	 *   EspLine::screen(x1, y1, x2, y2)                - pixels to pixels
	 *   EspLine::world(from, to, screen)               - world point to world point
	 *   EspLine::screen_to_world(start, to, screen)    - pixel point to world point (snaplines)
	 */
	struct EspLine
	{
		Vector3 start, end;
		bool visible = false;

		static EspLine screen(float x1, float y1, float x2, float y2)
		{
			return { { x1, y1, 0.0f }, { x2, y2, 0.0f }, true };
		}

		static EspLine world(const Vector3& from, const Vector3& to, const Screen& screen)
		{
			EspLine line;
			line.visible = screen.project(from, line.start) && screen.project(to, line.end);
			return line;
		}

		static EspLine screen_to_world(const Vector3& start, const Vector3& to, const Screen& screen)
		{
			EspLine line;
			line.start = start;
			line.visible = screen.project(to, line.end);
			return line;
		}

		void draw(const std::array<unsigned char, 4>& color, float line_width = 1.0f) const
		{
			if (!visible)
				return;

			GL::DrawLine(start.x, start.y, end.x, end.y, line_width, color.data());
		}
	};


	/*
	 * Screen-space text. The text pointer must stay valid until draw() runs.
	 *   EspLabel::screen(x, y, text)          - at a pixel position (x, y is the text baseline)
	 *   EspLabel::world(pos, text, screen)    - at a world point
	 *   EspLabel::above(box, text)            - centered above a box
	 */
	struct EspLabel
	{
		float x, y;
		const char* text;
		bool visible;

		static float text_width(const char* text)
		{
			return static_cast<float>(std::strlen(text) * ESP_FONT_WIDTH);
		}

		static EspLabel screen(float x, float y, const char* text)
		{
			return { x, y, text, true };
		}

		static EspLabel world(const Vector3& pos, const char* text, const Screen& screen)
		{
			Vector3 s;
			const bool visible = screen.project(pos, s);
			return { s.x - text_width(text) / 2, s.y, text, visible };
		}

		static EspLabel above(const EspBox& box, const char* text)
		{
			return { box.center_x() - text_width(text) / 2, box.y - ESP_FONT_HEIGHT / 2, text, box.visible };
		}

		void draw(const std::array<unsigned char, 4>& color, GL::Font& font) const
		{
			if (!visible || !font.bBuilt || !text)
				return;

			font.Print(x, y, color.data(), "%s", text);
		}
	};


	std::array<unsigned char, 4> pick_player_color(const Entity& entity, bool teammate, const float (&team_color)[4], const float (&enemy_color)[4])
	{
		if (settings::aimbot::visualize && &entity == aimbot::current_target)
			return settings::to_bytes(settings::aimbot::visualize_color);

		return settings::to_bytes(teammate ? team_color : enemy_color);
	}


	/*  *********************
		* Drawing functions *
		********************* */
	void draw_health(const EspBox& box, const Entity& target)
	{
		const float bar_x = box.x - 7; /* location of the health bar relative to the box */
		const float fraction = target.Health * 0.01f;

		const std::array<unsigned char, 4> color = {
			static_cast<unsigned char>(255 * (1 - fraction)),
			static_cast<unsigned char>(255 * fraction),
			0,
			255
		};

		/* Health bar outline */
		EspBox::screen(bar_x, box.y, 2.0f, box.height).draw({ 0, 0, 0, 255 }, 1.0f, false);

		/* Health bar */
		const float bar_height = box.height * target.Health / 100;
		GL::DrawFillRect(bar_x, box.y + box.height - bar_height, 2.0f, bar_height, color.data());
	}

	void draw_players(GL::Font& font)
	{
		const Entity* local = assault_game::get_local_player();

		if (!local)
			return;

		const Screen screen = Screen::current();

		assault_game::for_each_living_player([&](Entity& entity) {
			const bool teammate = assault_game::is_teammate(*local, entity);

			if (teammate && !settings::visuals::teammates)
				return;

			/* Line from the bottom middle of the screen to the target's feet */
			if (settings::visuals::snaplines)
			{
				Vector3 feet = entity.vHeadPos;
				feet.z -= EYE_HEIGHT;

				EspLine::screen_to_world(screen.bottom_center(), feet, screen)
					.draw(pick_player_color(entity, teammate,
						settings::visuals::team_snapline_color,
						settings::visuals::snapline_color));
			}

			/* Box, name and health all share the same screen-space box */
			const EspBox box = EspBox::around_player(entity, screen);

			if (!box.visible)
				return;

			if (settings::visuals::box)
			{
				box.draw(pick_player_color(entity, teammate,
					settings::visuals::team_box_color,
					settings::visuals::box_color));
			}

			if (settings::visuals::name)
			{
				EspLabel::above(box, entity.pEntityName)
					.draw(pick_player_color(entity, teammate,
						settings::visuals::team_name_color,
						settings::visuals::name_color), font);
			}

			if (settings::visuals::health)
			{
				draw_health(box, entity);
			}
		});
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
