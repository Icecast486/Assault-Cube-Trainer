# AssaultCube Trainer — project notes for Claude

## Overview
An x86 DLL injected into `ac_client.exe` (AssaultCube). It hooks `wglSwapBuffers` with MinHook, draws an ImGui menu and OpenGL ESP over the game, and runs cheat features (aimbot, ESP, god mode, infinite ammo) once per frame. Built with Visual Studio; Win32 only.

## Layout (`AssaultCubeTrainer x86/src/`)
- `dllmain.cpp` — DLL entry; starts `trainer::run` on a thread.
- `trainer/` — thread entry: console, startup, wait for END, unload.
- `config/settings.h` — **all user-tweakable options** (`settings::aimbot`, `settings::visuals`, `settings::player`). Menu writes them, features read them.
- `core/log.h` — `logger::info` (Debug builds only) and `logger::error` (always).
- `game/` — read-only access to game memory:
  - `offsets.h` — `offsets::` constexpr addresses relative to the module base.
  - `structures.h` — game structs (`Entity`, `EntityList`, `Hand`, `WeaponData`, `GAMETYPE`).
  - `game.h/.cpp` — `assault_game::` getters, `is_team_game`, `is_teammate`, `for_each_living_player`, `set_relative_mouse_mode`.
- `hooks/` — MinHook installs: `wglSwapBuffers` (per frame), window procedure (input while menu open), `doDamageWrapper` (currently commented out).
- `features/` — `features.h/.cpp` is the single per-frame entry point (`features::update()`, `features::render(hdc)`). Each feature lives in its own folder: `aimbot/`, `player/`, `visuals/` (ESP).
- `menu/` — `menu.h/.cpp` (ImGui window, one function per tab) and `widgets.h/.cpp` (custom ImGui controls).
- `draw/gldraw.*` — GL helpers: ortho setup, box/rect drawing, bitmap font.
- `math/math.hpp` — `Vector3`, `Vector4`, `ViewAngles`, `world_to_screen`, `RAD_TO_DEG`.
- `dep/` — vendored ImGui and MinHook. **Do not edit.**

## Execution flow
1. `DllMain` (`DLL_PROCESS_ATTACH`) creates a thread running `trainer::run`.
2. `trainer::run` opens a console, then calls `assault_game::initialize()` (finds `ac_client.exe` and SDL2's `SDL_SetRelativeMouseMode`) and `hooks::install()`.
3. `hooks::install()` finds the game window, `MH_Initialize`, calls `menu::initialize(hwnd)`, swaps the window procedure to `hk_WndProc`, then hooks `wglSwapBuffers` and enables hooks.
4. Each frame, `hk_wglSwapBuffers`: Insert toggles the menu → `menu::draw()` → `features::update()` → `features::render(hdc)` → original `wglSwapBuffers`.
5. `hk_WndProc` gives input to ImGui while the menu is open and swallows game input then.
6. The thread polls for END; then `hooks::remove()` → `menu::shutdown()` → `MH_Uninitialize` → console closes → `FreeLibraryAndExitThread`.
7. If startup fails, it logs, waits 5 s, and unloads.

## Adding a feature
1. Add its toggles and values to `config/settings.h`.
2. Create `features/<name>/<name>.h/.cpp` with `update()` (game logic) and/or `render(...)` (drawing). Each checks its own `settings::` flag first.
3. Call it from `features/features.cpp` (`update` or `render`).
4. Add a tab function in `menu/menu.cpp` and list it in `build_window()`.
5. Add the new `.cpp`/`.h` to `AssaultCubeTrainer x86.vcxproj` (`ClCompile`/`ClInclude`) **and** `.vcxproj.filters`.

## Build
- Open `AssaultCubeTrainer x86.sln` in Visual Studio, or from the command line:
  `MSBuild "AssaultCubeTrainer x86.vcxproj" /p:Configuration=Debug /p:Platform=Win32`
- MSBuild lives at `C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe`.
- Debug|Win32 uses toolset **v145**. Release|Win32 still says **v143**, which isn't installed on this machine. Retarget it in VS, or override with `/p:PlatformToolset=v145`.
- Last verified: Debug and Release Win32 both build with zero errors and zero compiler warnings.
- Game version and runtime behaviour are **not** verified in-game since the refactor.

## Code style
- Naming: `snake_case` for functions and variables, `PascalCase` for structs/classes from the game (`Entity`, `EntityList`). Namespaces per module (`settings::`, `offsets::`, `assault_game::`, `hooks::`, `menu::`, `features::`).
- Private helpers go in an anonymous `namespace { }` at the top of the `.cpp`. Keep the public header small.
- Constants: `constexpr` in the right namespace, not `#define` (the old `PI` macro was wrong and is gone).
- Headers use `#pragma once`.
- Logging: `logger::info` / `logger::error`, not raw `std::cout`.
- Indentation: the old files mix tabs and spaces. Match the file you're editing; new files use 4 spaces.
- Line endings: the repo stores LF and checks out CRLF (`.gitattributes`: `text=auto`). Write CRLF in the working tree. Avoid doubled `\r\r\n`, which makes `git diff --check` flag every line.
- Don't commit unless asked.

## Change history
- **Refactor (branch `refactoring`, uncommitted)** — split the monolithic code into `config/`, `hooks/`, `features/` and `menu/widgets`:
  - settings decoupled from the menu;
  - `game.cpp` split into read-only getters and hooks;
  - one `features::update/render` entry point;
  - menu tabs as functions;
  - `offsets` as `constexpr`;
  - `pCurretnWeapon` renamed to `pCurrentWeapon`.
- **Behaviour changes:**
  - Aimbot skips teammates, but only in team game modes (`is_team_game()`: Team Deathmatch, Team Survivor, Team One Shot One Kill).
  - Smooth-factor slider clamps at 1 (no divide by zero).
  - Startup failure unloads after 5 s instead of leaving the DLL loaded.
  - Shutdown disables hooks, restores the window procedure, waits 250 ms, then tears down ImGui.
  - `PI` (3.14154) replaced with `std::numbers::pi`.
  - ESP box uses `viewport_width / VIRTUAL_SCREEN_WIDTH` in integer math, as the original did.
- **Repo hygiene:** `profile/clientlog*.txt` and `src/dep/imgui/desktop.ini` are untracked and listed in `.gitignore`.
- **Earlier:** `static` ESP font (was rebuilt every frame); `aimbot` smoothing factor added; first aimbot commit copied in.

## Known issues / TODO
- Not yet tested in-game after the refactor. Test: Insert menu, each feature, END unload, no crash on the main menu.
- `hk_doDamageWrapper` is unused (its hook is commented out) and its offset may be stale.
- `apply_custom_style()` in `menu.cpp` is unused; the default ImGui theme is in use.
- Game and Exploits tabs are empty.
- Release toolset is v143 while Debug is v145.
- `esp.cpp`: the old `ENTITY_ESP_INFO` wrote back into `screen.y` as a side effect. `EspBox` does not, so confirm ESP box positions in-game.
- `structures.h` declares `Hand` with pure virtual functions; it's only used through pointers, so be careful if anything ever instantiates it.
- Work is on branch `refactoring`. Nothing committed yet.
