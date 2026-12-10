#include "widgets.h"

#include "../dep/imgui/imgui_internal.h"


bool menu::widgets::square_checkbox(const char* label, bool* v)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext& g = *ImGui::GetCurrentContext();
    const ImGuiStyle& style = g.Style;
    ImGuiID id = window->GetID(label);
    float size = ImGui::GetFrameHeight();
    ImVec2 pos = window->DC.CursorPos;

    // Extend the bounding box to include the label
    ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
    ImRect total_bb(pos, ImVec2(pos.x + size + style.ItemInnerSpacing.x + label_size.x, pos.y + size));

    // Separate rect just for the square (for drawing)
    ImRect check_bb(pos, ImVec2(pos.x + size, pos.y + size));

    ImGui::ItemSize(total_bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(total_bb, id))
        return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held); // use total_bb so label is clickable
    if (pressed)
        *v = !(*v);

    // Draw checkbox background
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImU32 col = ImGui::GetColorU32(
        (held && hovered) ? ImGuiCol_FrameBgActive
        : hovered ? ImGuiCol_FrameBgHovered
        : ImGuiCol_FrameBg);
    draw_list->AddRectFilled(check_bb.Min, check_bb.Max, col, style.FrameRounding);
    draw_list->AddRect(check_bb.Min, check_bb.Max, ImGui::GetColorU32(ImGuiCol_Border));

    // Draw checkmark when checked
    if (*v) {
        float pad = size * 0.25f;
        ImVec2 min = ImVec2(check_bb.Min.x + pad, check_bb.Min.y + pad);
        ImVec2 max = ImVec2(check_bb.Max.x - pad, check_bb.Max.y - pad);
        draw_list->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_CheckMark));
    }

    // Draw label manually (no SameLine needed since we're managing layout ourselves)
    ImVec2 label_pos = ImVec2(check_bb.Max.x + style.ItemInnerSpacing.x, pos.y + style.FramePadding.y);
    draw_list->AddText(label_pos, ImGui::GetColorU32(ImGuiCol_Text), label);

    return pressed;
}

void menu::widgets::right_aligned_colorselector(const char* id, ImVec4* color, float width, float height)
{
    ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - width);
    menu::widgets::rect_colors_selector(id, color, ImVec2(width, height));
}

bool menu::widgets::rect_colors_selector(const char* label, ImVec4* color, ImVec2 rect_size)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext& g = *ImGui::GetCurrentContext();
    const ImGuiStyle& style = g.Style;
    ImGuiID id = window->GetID(label);
    ImVec2 pos = window->DC.CursorPos;

    ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
    ImRect bb(pos, ImVec2(pos.x + rect_size.x + style.ItemInnerSpacing.x + label_size.x, pos.y + rect_size.y));

    ImGui::ItemSize(bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(bb, id))
        return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

    // Open color picker popup when clicked
    if (pressed)
        ImGui::OpenPopup(label);

    // Draw the color rectangle
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImRect color_bb(pos, ImVec2(pos.x + rect_size.x, pos.y + rect_size.y));

    // Checkerboard background (for alpha visibility)
    ImU32 checker_col1 = IM_COL32(100, 100, 100, 255);
    ImU32 checker_col2 = IM_COL32(160, 160, 160, 255);
    int checker_size = 5;
    for (int y = (int)color_bb.Min.y; y < (int)color_bb.Max.y; y += checker_size) {
        for (int x = (int)color_bb.Min.x; x < (int)color_bb.Max.x; x += checker_size) {
            bool odd = ((x / checker_size) + (y / checker_size)) % 2;
            ImVec2 cmin = ImVec2((float)x, (float)y);
            ImVec2 cmax = ImVec2(ImMin((float)(x + checker_size), color_bb.Max.x),
                ImMin((float)(y + checker_size), color_bb.Max.y));
            draw_list->AddRectFilled(cmin, cmax, odd ? checker_col2 : checker_col1);
        }
    }

    // Draw the color on top
    draw_list->AddRectFilled(color_bb.Min, color_bb.Max, ImGui::ColorConvertFloat4ToU32(*color), style.FrameRounding);

    // Border — highlight on hover
    ImU32 border_col = ImGui::GetColorU32(hovered ? ImGuiCol_BorderShadow : ImGuiCol_Border);
    draw_list->AddRect(color_bb.Min, color_bb.Max, border_col, style.FrameRounding, 0, hovered ? 2.0f : 1.0f);

    // Draw label
    ImVec2 label_pos = ImVec2(color_bb.Max.x + style.ItemInnerSpacing.x, pos.y + style.FramePadding.y);
    draw_list->AddText(label_pos, ImGui::GetColorU32(ImGuiCol_Text), label);

    // Color picker popup
    bool changed = false;
    ImGui::SetNextWindowPos(ImVec2(color_bb.Min.x, color_bb.Max.y + style.ItemSpacing.y), ImGuiCond_Appearing);
    if (ImGui::BeginPopup(label)) {
        changed = ImGui::ColorPicker4(label, (float*)color,
            ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview);
        ImGui::EndPopup();
    }

    return changed;
}

