#ifndef CUSTOM_CHECKBOX_H
#define CUSTOM_CHECKBOX_H

#include <imgui.h>
#include <cmath>
#include <map>

// Checkbox styles
enum CheckboxStyle {
    CHECKBOX_STYLE_DEFAULT = 0,
    CHECKBOX_STYLE_SLIDE,
    CHECKBOX_STYLE_GLASS,
    CHECKBOX_STYLE_NEO,
    CHECKBOX_STYLE_GLOW,
    CHECKBOX_STYLE_MINIMAL
};

// Main checkbox class
class CustomCheckbox {
private:
    static std::map<ImGuiID, float> animations;

    // Helper to get text size
    static float GetTextWidth(const char* text) {
        return ImGui::CalcTextSize(text).x;
    }

public:
    // Style 1: Default modern checkbox (text on right, checkbox on left)
    static inline bool Default(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        ImVec2 pos = window->DC.CursorPos;

        // Calculate sizes
        float textWidth = GetTextWidth(label);
        float checkboxSize = 18.0f;
        float spacing = 8.0f;
        float totalWidth = checkboxSize + spacing + textWidth;

        // Invisible button over entire area
        ImGui::InvisibleButton(label, ImVec2(totalWidth, 22));
        if (ImGui::IsItemClicked()) *v = !(*v);

        ImDrawList* draw = window->DrawList;

        // Checkbox position (left side)
        ImVec2 checkPos = ImVec2(pos.x, pos.y + 2);
        ImVec2 checkSize = ImVec2(checkboxSize, checkboxSize);

        // Background
        draw->AddRectFilled(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y),
            *v ? IM_COL32(100, 80, 200, 255) : IM_COL32(45, 45, 60, 255), 4, ImDrawFlags_RoundCornersAll);
        draw->AddRect(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y), IM_COL32(150, 130, 220, 200), 4, ImDrawFlags_RoundCornersAll, 1.0f);

        // Checkmark
        if (*v) {
            draw->AddLine(ImVec2(checkPos.x + 4, checkPos.y + 9), ImVec2(checkPos.x + 8, checkPos.y + 14), IM_COL32(255, 255, 255, 255), 2.0f);
            draw->AddLine(ImVec2(checkPos.x + 8, checkPos.y + 14), ImVec2(checkPos.x + 14, checkPos.y + 4), IM_COL32(255, 255, 255, 255), 2.0f);
        }

        // Text (right side of checkbox)
        ImGui::RenderText(ImVec2(pos.x + checkboxSize + spacing, pos.y + 3), label);

        return ImGui::IsItemClicked();
    }

    // Style 2: Slide toggle (text on right, toggle on left)
    static inline bool Slide(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        ImVec2 pos = window->DC.CursorPos;

        // Calculate sizes
        float textWidth = GetTextWidth(label);
        float toggleWidth = 44.0f;
        float spacing = 8.0f;
        float totalWidth = toggleWidth + spacing + textWidth;

        ImGui::InvisibleButton(label, ImVec2(totalWidth, 26));
        if (ImGui::IsItemClicked()) *v = !(*v);

        ImDrawList* draw = window->DrawList;

        // Toggle position (left side)
        ImVec2 togglePos = ImVec2(pos.x, pos.y + 1);
        ImVec2 toggleSize = ImVec2(toggleWidth, 24);

        // Background
        draw->AddRectFilled(togglePos, ImVec2(togglePos.x + toggleSize.x, togglePos.y + toggleSize.y),
            *v ? IM_COL32(0.95f, 0.55f, 0.80f, 1.0f) : IM_COL32(0.95f, 0.55f, 0.80f, 1.0f), 12, ImDrawFlags_RoundCornersAll);
        draw->AddRect(togglePos, ImVec2(togglePos.x + toggleSize.x, togglePos.y + toggleSize.y), IM_COL32(150, 130, 220, 200), 12, ImDrawFlags_RoundCornersAll, 1.0f);

        // Knob
        ImVec2 knobPos = ImVec2(togglePos.x + (*v ? 22 : 2), togglePos.y + 2);
        draw->AddCircleFilled(ImVec2(knobPos.x + 10, knobPos.y + 10), 9, IM_COL32(255, 255, 255, 245), 32);

        if (*v) {
            draw->AddCircleFilled(ImVec2(knobPos.x + 10, knobPos.y + 10), 11, IM_COL32(255, 255, 255, 255), 32);
        }

        // Text (right side)
        ImGui::RenderText(ImVec2(pos.x + toggleWidth + spacing, pos.y + 4), label);

        return ImGui::IsItemClicked();
    }

    // Style 3: Glass morphism
    static inline bool Glass(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        ImVec2 pos = window->DC.CursorPos;

        float textWidth = GetTextWidth(label);
        float checkboxSize = 20.0f;
        float spacing = 8.0f;
        float totalWidth = checkboxSize + spacing + textWidth;

        ImGui::InvisibleButton(label, ImVec2(totalWidth, 24));
        if (ImGui::IsItemClicked()) *v = !(*v);

        ImDrawList* draw = window->DrawList;
        ImVec2 checkPos = ImVec2(pos.x, pos.y + 1);
        ImVec2 checkSize = ImVec2(checkboxSize, checkboxSize);

        draw->AddRectFilled(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y),
            *v ? IM_COL32(100, 80, 200, 180) : IM_COL32(40, 40, 60, 160), 6, ImDrawFlags_RoundCornersAll);
        draw->AddRectFilled(checkPos, ImVec2(checkPos.x + 20, checkPos.y + 6),
            IM_COL32(255, 255, 255, 30), 6, ImDrawFlags_RoundCornersTop);
        draw->AddRect(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y), IM_COL32(200, 180, 255, 180), 6, ImDrawFlags_RoundCornersAll, 1.5f);

        if (*v) {
            draw->AddLine(ImVec2(checkPos.x + 5, checkPos.y + 10), ImVec2(checkPos.x + 9, checkPos.y + 15), IM_COL32(255, 255, 255, 255), 2.0f);
            draw->AddLine(ImVec2(checkPos.x + 9, checkPos.y + 15), ImVec2(checkPos.x + 15, checkPos.y + 5), IM_COL32(255, 255, 255, 255), 2.0f);
        }

        ImGui::RenderText(ImVec2(pos.x + checkboxSize + spacing, pos.y + 3), label);
        return ImGui::IsItemClicked();
    }

    // Style 4: Neumorphism
    static inline bool Neo(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        ImVec2 pos = window->DC.CursorPos;

        float textWidth = GetTextWidth(label);
        float circleSize = 22.0f;
        float spacing = 8.0f;
        float totalWidth = circleSize + spacing + textWidth;

        ImGui::InvisibleButton(label, ImVec2(totalWidth, 26));
        if (ImGui::IsItemClicked()) *v = !(*v);

        ImDrawList* draw = window->DrawList;
        ImVec2 center = ImVec2(pos.x + 11, pos.y + 13);

        draw->AddCircleFilled(ImVec2(center.x + 2, center.y + 2), 11, IM_COL32(0, 0, 0, 40), 32);
        draw->AddCircleFilled(center, 11, *v ? IM_COL32(100, 80, 200, 255) : IM_COL32(50, 50, 70, 255), 32);
        draw->AddCircleFilled(ImVec2(center.x - 1, center.y - 1), 9, *v ? IM_COL32(120, 100, 220, 200) : IM_COL32(65, 65, 85, 200), 32);

        if (*v) {
            draw->AddCircleFilled(center, 4, IM_COL32(255, 255, 255, 255), 16);
        }

        ImGui::RenderText(ImVec2(pos.x + circleSize + spacing, pos.y + 4), label);
        return ImGui::IsItemClicked();
    }

    // Style 5: Glow effect
    static inline bool Glow(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        ImVec2 pos = window->DC.CursorPos;

        float textWidth = GetTextWidth(label);
        float checkboxSize = 20.0f;
        float spacing = 8.0f;
        float totalWidth = checkboxSize + spacing + textWidth;

        ImGui::InvisibleButton(label, ImVec2(totalWidth, 24));
        if (ImGui::IsItemClicked()) *v = !(*v);

        ImDrawList* draw = window->DrawList;
        ImVec2 checkPos = ImVec2(pos.x, pos.y + 1);
        ImVec2 checkSize = ImVec2(checkboxSize, checkboxSize);

        for (int i = 2; i > 0; i--) {
            float fi = (float)i;
            draw->AddRectFilled(ImVec2(checkPos.x - fi, checkPos.y - fi),
                ImVec2(checkPos.x + checkSize.x + fi, checkPos.y + checkSize.y + fi),
                IM_COL32(150, 100, 255, 15), 6, ImDrawFlags_RoundCornersAll);
        }

        draw->AddRectFilled(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y),
            *v ? IM_COL32(150, 100, 255, 220) : IM_COL32(80, 80, 100, 180), 6, ImDrawFlags_RoundCornersAll);
        draw->AddRect(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y), IM_COL32(200, 180, 255, 255), 6, ImDrawFlags_RoundCornersAll, 1.5f);

        if (*v) {
            float pulse = (sinf((float)ImGui::GetTime() * 8.0f) + 1.0f) * 0.5f;
            draw->AddRectFilled(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y),
                IM_COL32(255, 200, 255, (int)(pulse * 80)), 6, ImDrawFlags_RoundCornersAll);
            draw->AddLine(ImVec2(checkPos.x + 5, checkPos.y + 10), ImVec2(checkPos.x + 9, checkPos.y + 15), IM_COL32(255, 255, 255, 255), 2.0f);
            draw->AddLine(ImVec2(checkPos.x + 9, checkPos.y + 15), ImVec2(checkPos.x + 15, checkPos.y + 5), IM_COL32(255, 255, 255, 255), 2.0f);
        }

        ImGui::RenderText(ImVec2(pos.x + checkboxSize + spacing, pos.y + 3), label);
        return ImGui::IsItemClicked();
    }

    // Style 6: Minimal
    static inline bool Minimal(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        ImVec2 pos = window->DC.CursorPos;

        float textWidth = GetTextWidth(label);
        float checkboxSize = 16.0f;
        float spacing = 8.0f;
        float totalWidth = checkboxSize + spacing + textWidth;

        ImGui::InvisibleButton(label, ImVec2(totalWidth, 22));
        if (ImGui::IsItemClicked()) *v = !(*v);

        ImDrawList* draw = window->DrawList;
        ImVec2 checkPos = ImVec2(pos.x, pos.y + 2);
        ImVec2 checkSize = ImVec2(checkboxSize, checkboxSize);

        draw->AddRectFilled(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y),
            *v ? IM_COL32(100, 80, 200, 255) : IM_COL32(50, 50, 70, 200), 3, ImDrawFlags_RoundCornersAll);

        if (*v) {
            draw->AddLine(ImVec2(checkPos.x + 3, checkPos.y + 8), ImVec2(checkPos.x + 7, checkPos.y + 13), IM_COL32(255, 255, 255, 255), 2.0f);
            draw->AddLine(ImVec2(checkPos.x + 7, checkPos.y + 13), ImVec2(checkPos.x + 13, checkPos.y + 3), IM_COL32(255, 255, 255, 255), 2.0f);
        }

        ImGui::RenderText(ImVec2(pos.x + checkboxSize + spacing, pos.y + 2), label);
        return ImGui::IsItemClicked();
    }

    // Custom colored checkbox
    static inline bool Colored(const char* label, bool* v, ImVec4 activeColor, ImVec4 inactiveColor) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        ImVec2 pos = window->DC.CursorPos;

        float textWidth = GetTextWidth(label);
        float checkboxSize = 18.0f;
        float spacing = 8.0f;
        float totalWidth = checkboxSize + spacing + textWidth;

        ImGui::InvisibleButton(label, ImVec2(totalWidth, 24));
        if (ImGui::IsItemClicked()) *v = !(*v);

        ImDrawList* draw = window->DrawList;
        ImVec2 checkPos = ImVec2(pos.x, pos.y + 2);
        ImVec2 checkSize = ImVec2(checkboxSize, checkboxSize);

        ImU32 color = *v ?
            IM_COL32((int)(activeColor.x * 255), (int)(activeColor.y * 255), (int)(activeColor.z * 255), (int)(activeColor.w * 255)) :
            IM_COL32((int)(inactiveColor.x * 255), (int)(inactiveColor.y * 255), (int)(inactiveColor.z * 255), (int)(inactiveColor.w * 255));

        draw->AddRectFilled(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y), color, 6, ImDrawFlags_RoundCornersAll);
        draw->AddRect(checkPos, ImVec2(checkPos.x + checkSize.x, checkPos.y + checkSize.y), IM_COL32(255, 255, 255, 100), 6, ImDrawFlags_RoundCornersAll, 1.0f);

        if (*v) {
            draw->AddLine(ImVec2(checkPos.x + 4, checkPos.y + 9), ImVec2(checkPos.x + 8, checkPos.y + 14), IM_COL32(255, 255, 255, 255), 2.0f);
            draw->AddLine(ImVec2(checkPos.x + 8, checkPos.y + 14), ImVec2(checkPos.x + 14, checkPos.y + 4), IM_COL32(255, 255, 255, 255), 2.0f);
        }

        ImGui::RenderText(ImVec2(pos.x + checkboxSize + spacing, pos.y + 3), label);
        return ImGui::IsItemClicked();
    }
};

// Declaration only (define in your main.cpp)
std::map<ImGuiID, float> CustomCheckbox::animations;

#endif // CUSTOM_CHECKBOX_H
