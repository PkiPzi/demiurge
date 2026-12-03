#include "app/HelpUi.hpp"

#include <algorithm>
#include <initializer_list>

#include "app/Icons.hpp"
#include "imgui.h"

namespace dm {

namespace {
struct Row { const char* keys; const char* what; };
struct Group { const char* title; std::initializer_list<Row> rows; };

const Group kGroups[] = {
    {"Time",
     {{"Space", "pause / resume"},
      {"1 2 3 4 5", "speed: 1x, 3x, 10x, 40x, Max"},
      {"F10", "main menu (new world, load, scenarios)"}}},
    {"Camera",
     {{"Mouse wheel", "zoom toward the cursor"},
      {"Right or middle drag", "pan the map"},
      {"Left drag (Inspect / Pan tool)", "pan the map; a click that does not move selects"},
      {"W A S D / arrow keys", "pan (lets go of a followed creature)"},
      {"F", "fit the whole map on screen"},
      {"Click a chronicle line or news toast", "glide the camera to where it happened"}}},
    {"Tools",
     {{"Left click / hold", "use the chosen tool or power (held powers repeat)"},
      {"[  and  ]", "smaller / larger brush"},
      {"Tab / Shift+Tab", "next / previous palette tab"},
      {"Ctrl+K or /", "find any tool or power by name or description (Up/Down, Enter)"},
      {"Esc", "back to the Inspect tool"},
      {"Ctrl+Z", "undo the last change to the land"}}},
    {"Saving",
     {{"Ctrl+S", "save to the current slot (asks first when it is already used)"},
      {"Ctrl+L", "load the current slot"},
      {"F5 / F9", "quick-save / quick-load (own slot, never asks)"},
      {"Autosave", "every few years into a rotating pair of slots (Menu > Options)"}}},
    {"Windows and display",
     {{"F1", "this window"},
      {"L", "world laws"},
      {"H", "hide or show the whole interface"},
      {"M", "mute sound"},
      {"Ctrl+Plus / Ctrl+Minus", "interface size (remembered between runs)"},
      {"F12", "screenshot next to the save files"}}},
};
} // namespace

void drawHelpWindow(bool& open, float scale) {
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.5f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({std::min(620 * scale, disp.x - 20 * scale), std::min(560 * scale, disp.y - 40 * scale)}, ImGuiCond_Appearing);
    ImGui::SetNextWindowBgAlpha(0.97f); // the palette behind must not show through the text
    if (!ImGui::Begin(ICON_COG "  Help and keys", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    ImGui::TextWrapped("You are the god of a small world. Pick a tool from the palette at the bottom, then click or drag on the map. Inspect (the default) selects whatever you click.");
    ImGui::Spacing();
    for (const Group& g : kGroups) {
        ImGui::SeparatorText(g.title);
        if (ImGui::BeginTable(g.title, 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("k", ImGuiTableColumnFlags_WidthFixed, 230 * scale);
            ImGui::TableSetupColumn("w", ImGuiTableColumnFlags_WidthStretch);
            for (const Row& r : g.rows) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(), ImGui::TextColored({1.f, 0.82f, 0.45f, 1.f}, "%s", r.keys);
                ImGui::TableNextColumn(), ImGui::TextWrapped("%s", r.what);
            }
            ImGui::EndTable();
        }
    }
    ImGui::End();
}

} // namespace dm
