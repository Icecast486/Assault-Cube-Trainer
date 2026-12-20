#include "menu.h"

#include "../config/settings.h"
#include "../dep/imgui/imgui.h"
#include "../dep/imgui/imgui_impl_opengl2.h"
#include "../dep/imgui/imgui_impl_win32.h"
#include "../game/game.h"

namespace
{
    bool menu_initialized = false;
    bool menu_open = false;


    /* Alternative theme. Call from menu::initialize() to enable it. */
    [[maybe_unused]] void apply_custom_style()
    {
        ImGuiStyle& style = ImGui::GetStyle();

        style.WindowBorderSize = 5;
        style.ScrollbarRounding = 0;
        style.ScrollbarSize = 11;
        style.FramePadding = ImVec2(12, 2);
        style.ItemInnerSpacing = ImVec2(13, 4);

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg] = ImVec4(0.13f, 0.05f, 0.11f, 1.00f);
        colors[ImGuiCol_Border] = ImVec4(0.22f, 0.09f, 0.19f, 1.00f);
        colors[ImGuiCol_BorderShadow] = ImVec4(0.29f, 0.03f, 0.21f, 1.00f);
        colors[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.06f, 0.13f, 1.00f);
        colors[ImGuiCol_FrameBgHovered] = ImVec4(0.21f, 0.08f, 0.17f, 1.00f);
        colors[ImGuiCol_FrameBgActive] = ImVec4(0.13f, 0.05f, 0.11f, 0.81f);
        colors[ImGuiCol_TitleBg] = ImVec4(0.13f, 0.05f, 0.11f, 1.00f);
        colors[ImGuiCol_TitleBgActive] = ImVec4(0.13f, 0.05f, 0.11f, 1.00f);
        colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
        colors[ImGuiCol_ScrollbarBg] = ImVec4(0.13f, 0.05f, 0.11f, 1.00f);
        colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_CheckMark] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_SliderGrab] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_SliderGrabActive] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_Button] = ImVec4(0.71f, 0.25f, 0.57f, 0.51f);
        colors[ImGuiCol_ButtonHovered] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_ButtonActive] = ImVec4(0.71f, 0.25f, 0.57f, 1.00f);
        colors[ImGuiCol_Tab] = ImVec4(0.24f, 0.09f, 0.20f, 1.00f);
        colors[ImGuiCol_TabSelected] = ImVec4(0.53f, 0.19f, 0.43f, 1.00f);
        colors[ImGuiCol_Header] = ImVec4(0.13f, 0.05f, 0.11f, 1.00f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(0.13f, 0.05f, 0.11f, 1.00f);
        colors[ImGuiCol_HeaderActive] = ImVec4(0.13f, 0.05f, 0.11f, 1.00f);
    }


    void color_picker(const char* id, float (&color)[4])
    {
        constexpr ImGuiColorEditFlags flags =
            ImGuiColorEditFlags_NoInputs |
            ImGuiColorEditFlags_NoLabel |
            ImGuiColorEditFlags_NoAlpha |       // drop the alpha bar too
            ImGuiColorEditFlags_PickerHueWheel; // wheel + triangle instead of square + bar

        ImGui::SameLine();
        ImGui::ColorEdit4(id, color, flags);
    }


    void aimbot_tab()
    {
        ImGui::Checkbox("Aimbot", &settings::aimbot::enabled);

        

        ImGui::Checkbox("Smoothing", &settings::aimbot::smoothing);

        if (settings::aimbot::smoothing) {
            ImGui::SliderFloat("Smooth Factor", &settings::aimbot::smooth_factor, 1, 80, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        }
    }


    void player_tab()
    {
        ImGui::Checkbox("Infinite Health", &settings::player::god_mode);
        ImGui::Checkbox("Infinite Ammo", &settings::player::infinite_ammo);
    }


    void visuals_tab()
    {
        ImGui::Checkbox("ESP", &settings::visuals::esp);

        if (!settings::visuals::esp)
            return;


        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float width = (ImGui::GetContentRegionAvail().x - spacing) / 2;

        ImGui::BeginChild("##Players", ImVec2(width, 0), ImGuiChildFlags_Borders);
        ImGui::SeparatorText("Players");
        ImGui::Checkbox("Box", &settings::visuals::box);
        color_picker("##Box Enemy Color", settings::visuals::box_color);
        color_picker("##Box Team Color", settings::visuals::team_box_color);

        ImGui::Checkbox("Name", &settings::visuals::name);
        color_picker("##Name Enemy Color", settings::visuals::name_color);
        color_picker("##Name Team Color", settings::visuals::team_name_color);

        ImGui::Checkbox("Visualize Aimbot", &settings::aimbot::visualize);
        color_picker("##Aimbot Color", settings::aimbot::visualize_color);

        ImGui::Checkbox("Health", &settings::visuals::health);
        ImGui::Checkbox("Snaplines", &settings::visuals::snaplines);
        color_picker("##Snaplines Enemy Color", settings::visuals::snapline_color);
        color_picker("##Snaplines Team Color", settings::visuals::team_snapline_color);

        ImGui::Checkbox("Show Teammates", &settings::visuals::teammates);


        ImGui::EndChild();



        ImGui::SameLine();

        ImGui::BeginChild("##Lines", ImVec2(width, 0), ImGuiChildFlags_Borders);
        ImGui::SeparatorText("World Objects");
        ImGui::EndChild();
    }


    void game_tab()
    {
    }


    void exploits_tab()
    {
        ImGui::Text("There are currently none :(");
    }


    void tab(const char* name, const char* heading, void (*contents)())
    {
        if (ImGui::BeginTabItem(name)) {
            ImGui::SeparatorText(heading);
            contents();
            ImGui::EndTabItem();
        }
    }


    void build_window()
    {
        ImGui::SetNextWindowSizeConstraints(ImVec2(500, 300), ImVec2(500, 300));
        ImGui::Begin("AssaultCube Trainer x86 - Icecast486", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse);

        if (ImGui::BeginTabBar("Tabs")) {
            tab("Aimbot", " - Aimbot - ", aimbot_tab);
            tab("Player", " - Player - ", player_tab);
            tab("Visuals", " - Visuals - ", visuals_tab);
            tab("Game", " - Game - ", game_tab);
            tab("Exploits", " - Exploits - ", exploits_tab);

            ImGui::EndTabBar();
        }

        ImGui::End();
    }
}


void menu::initialize(HWND game_window)
{
    if (menu_initialized)
        return;

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    ImGui_ImplWin32_Init(game_window);
    ImGui_ImplOpenGL2_Init();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableSetMousePos;

    menu_initialized = true;
}


void menu::shutdown()
{
    if (!menu_initialized)
        return;

    menu_open = false;
    menu_initialized = false;

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}


void menu::toggle()
{
    menu_open = !menu_open;
    ImGuiIO& io = ImGui::GetIO();

    io.WantCaptureMouse = menu_open;
    io.WantCaptureKeyboard = menu_open;
    io.MouseDrawCursor = menu_open;

    assault_game::set_relative_mouse_mode(!menu_open); /* unlock/lock that mouse */
}


bool menu::is_open()
{
    return menu_open;
}


void menu::draw()
{
    if (!menu_open)
        return;

    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    build_window();

    ImGui::Render();
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
}
