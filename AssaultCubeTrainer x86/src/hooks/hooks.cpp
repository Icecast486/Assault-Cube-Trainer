#include <windows.h>

#include "hooks.h"

#include "../core/log.h"
#include "../dep/imgui/imgui.h"
#include "../dep/imgui/imgui_impl_win32.h"
#include "../dep/minhook/include/minhook.h"
#include "../features/features.h"
#include "../game/game.h"
#include "../game/offsets.h"
#include "../menu/menu.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
	using wglSwapBuffers_t = BOOL(__stdcall*)(HDC hdc);
	using doDamageWrapper_t = void(__stdcall*)(int weapon_dmg, int hit_ent, int shooter_ent, unsigned int param_4, BYTE param_5, char param_6, char param_7);

	wglSwapBuffers_t  o_wglSwapBuffers = nullptr;
	doDamageWrapper_t o_doDamageWrapper = nullptr;

	HWND    game_window = nullptr;
	WNDPROC o_window_process = nullptr;


	/* Runs once per frame on the game's render thread */
	BOOL __stdcall hk_wglSwapBuffers(HDC hdc)
	{
		if (GetAsyncKeyState(VK_INSERT) & 1)
			menu::toggle();

		menu::draw();

		features::update();
		features::render(hdc);

		return o_wglSwapBuffers(hdc);
	}


	/* Not installed at the moment, see install() */
	void __stdcall hk_doDamageWrapper(int weapon_dmg, int hit_ent, int shooter_ent, unsigned int param_4, BYTE param_5, char param_6, char param_7)
	{
		logger::info("An ent was hit");
		o_doDamageWrapper(weapon_dmg, hit_ent, shooter_ent, param_4, param_5, param_6, param_7);
	}


	/* Swallows game input while the menu is open */
	LRESULT __stdcall hk_WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		if (menu::is_open()) {
			if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam)) /* handle the menu input */
				return 0;

			switch (uMsg) {
			case WM_KEYDOWN:
			case WM_KEYUP:
			case WM_CHAR:
			case WM_MOUSEMOVE:
			case WM_LBUTTONDOWN:
			case WM_LBUTTONUP:
			case WM_RBUTTONDOWN:
			case WM_RBUTTONUP:
				return 0;
			}
		}

		return CallWindowProc(o_window_process, hwnd, uMsg, wParam, lParam);
	}


	bool succeeded(MH_STATUS status, const char* what)
	{
		if (status == MH_OK)
			return true;

		logger::error(what, " failed: ", MH_StatusToString(status));
		return false;
	}


	bool install_frame_hook()
	{
		const auto open_gl = GetModuleHandle(L"opengl32.dll");

		if (!open_gl) {
			logger::error("opengl32.dll not found!");
			return false;
		}

		return succeeded(MH_CreateHook(
				reinterpret_cast<LPVOID>(GetProcAddress(open_gl, "wglSwapBuffers")),
				reinterpret_cast<LPVOID>(hk_wglSwapBuffers),
				reinterpret_cast<LPVOID*>(&o_wglSwapBuffers)), "Hooking wglSwapBuffers")

			//&& succeeded(MH_CreateHook(
			//	reinterpret_cast<LPVOID>(assault_game::get_module_base() + offsets::do_damage_wrapper),
			//	reinterpret_cast<LPVOID>(hk_doDamageWrapper),
			//	reinterpret_cast<LPVOID*>(&o_doDamageWrapper)), "Hooking doDamageWrapper")

			&& succeeded(MH_EnableHook(MH_ALL_HOOKS), "Enabling hooks");
	}
}


bool hooks::install()
{
	game_window = FindWindowA(nullptr, "AssaultCube");

	if (!game_window) {
		logger::error("Game window not found!");
		return false;
	}

	if (!succeeded(MH_Initialize(), "MH_Initialize"))
		return false;

	/* the menu has to exist before any hook can call into it */
	menu::initialize(game_window);

	o_window_process = reinterpret_cast<WNDPROC>(
		SetWindowLongPtr(game_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(hk_WndProc)));

	if (!install_frame_hook()) {
		remove();
		return false;
	}

	return true;
}


void hooks::remove()
{
	MH_DisableHook(MH_ALL_HOOKS);
	SetWindowLongPtr(game_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(o_window_process));

	/* let any in-flight frame finish before tearing down what it uses */
	Sleep(250);

	menu::shutdown();
	MH_Uninitialize();
}
