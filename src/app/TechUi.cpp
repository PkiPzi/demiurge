#include "app/TechUi.hpp"

#include <algorithm>
#include <string>

#include "app/Icons.hpp"
#include "imgui.h"

namespace dm {

namespace {
void grant(World& w, Kingdom& k, int t) {
    if (k.techs >> t & 1) return;
    if (kTech[t].pre >= 0) grant(w, k, kTech[t].pre);
    w.learnTech(k, t);
}
} // namespace

void drawTechWindow(World& w, bool& open, float scale, uint16_t& pick, uint16_t hint) {
    ImGui::SetNextWindowSize({980 * scale, 640 * scale}, ImGuiCond_Appearing);
    if (!ImGui::Begin(ICON_FLASK "  Technology", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    if (pick == 0 || pick > w.kingdoms.size() || !w.kingdoms[pick - 1].alive) {
        pick = hint && hint <= w.kingdoms.size() && w.kingdoms[hint - 1].alive ? hint : 0;
        for (const Kingdom& k : w.kingdoms)
            if (!pick && k.alive) pick = k.id;
    }
    if (!pick) {
        ImGui::TextDisabled("No realms yet. Found a village and let it grow.");
        return ImGui::End();
    }
    Kingdom& k = w.kingdoms[pick - 1];
    ImGui::SetNextItemWidth(280 * scale);
    if (ImGui::BeginCombo("Realm", k.name.c_str())) {
        for (const Kingdom& o : w.kingdoms)
            if (o.alive && ImGui::Selectable((o.name + "##k" + std::to_string(o.id)).c_str(), o.id == pick)) pick = o.id;
        ImGui::EndCombo();
    }
    int known = 0;
    for (int t = 0; t < TECHS; ++t) known += k.techs >> t & 1;
    ImGui::SameLine();
    ImGui::TextDisabled("%d of %d discoveries", known, TECHS);
    if (k.researching >= 0) {
        ImGui::Text("Researching %s", kTech[k.researching].name);
        ImGui::SameLine();
        ImGui::ProgressBar(std::clamp(k.sci / w.techCost(k, k.researching), 0.f, 1.f), {260 * scale, 14 * scale});
    } else ImGui::TextDisabled("Nothing to research: the realm has learned everything it can.");
    ImGui::TextDisabled("Villages add research every step, libraries and academies most. Click a discovery to research it next; shift-click grants it at once.");
    ImGui::Separator();
    const float cw = 150 * scale, ch = 92 * scale, gx = 10 * scale, gy = 14 * scale;
    const ImVec2 o = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    static const ImU32 bcol[BRANCHES] = {IM_COL32(110, 190, 90, 255), IM_COL32(200, 160, 100, 255), IM_COL32(90, 160, 230, 255), IM_COL32(220, 90, 80, 255), IM_COL32(240, 210, 110, 255), IM_COL32(170, 120, 240, 255)};
    ImGui::Dummy({float(BRANCHES) * (cw + gx), 5 * (ch + gy) + 20 * scale});
    for (int b = 0; b < BRANCHES; ++b) {
        dl->AddText({o.x + float(b) * (cw + gx), o.y}, bcol[b], kBranchNames[b]);
        auto rowOf = [&](int t) { int r = 0; for (int u = 0; u < t; ++u) r += kTech[u].branch == b; return r; };
        for (int t = 0; t < TECHS; ++t) // the links between a discovery and the one it builds on, drawn first so the cards cover them
            if (kTech[t].branch == b && kTech[t].pre >= 0) {
                const float lx = o.x + float(b) * (cw + gx) + 5 * scale + float(t % 3) * 3 * scale;
                dl->AddLine({lx, o.y + 20 * scale + float(rowOf(t)) * (ch + gy)}, {lx, o.y + 20 * scale + float(rowOf(kTech[t].pre)) * (ch + gy) + ch}, k.techs >> kTech[t].pre & 1 ? IM_COL32(120, 220, 120, 255) : IM_COL32(110, 116, 132, 255), 2.f);
            }
        for (int t = 0; t < TECHS; ++t) {
            if (kTech[t].branch != b) continue;
            int row = 0; // a branch reads top to bottom; each card sits under the ones before it
            for (int u = 0; u < t; ++u) row += kTech[u].branch == b;
            const ImVec2 a(o.x + float(b) * (cw + gx), o.y + 20 * scale + float(row) * (ch + gy));
            const ImVec2 e(a.x + cw, a.y + ch);
            const bool got = k.techs >> t & 1, can = w.canResearch(k, t), cur = k.researching == t;
            dl->AddRectFilled(a, e, got ? IM_COL32(40, 64, 40, 255) : cur ? IM_COL32(60, 56, 30, 255) : can ? IM_COL32(32, 38, 52, 255) : IM_COL32(24, 26, 32, 255));
            dl->AddRect(a, e, got ? IM_COL32(120, 220, 120, 255) : cur ? IM_COL32(255, 214, 90, 255) : can ? bcol[b] : IM_COL32(60, 64, 76, 255), 0, 0, cur || got ? 2.f : 1.f);
            const ImU32 tc = got || can ? IM_COL32(236, 238, 245, 255) : IM_COL32(120, 124, 136, 255);
            dl->AddText({a.x + 6 * scale, a.y + 4 * scale}, tc, kTech[t].name);
            char cost[48];
            std::snprintf(cost, sizeof cost, got ? "Known" : cur ? "Researching..." : "%.0f points", w.techCost(k, t));
            dl->AddText({a.x + 6 * scale, a.y + 22 * scale}, got ? IM_COL32(150, 230, 150, 255) : IM_COL32(190, 194, 208, 255), cost);
            dl->PushClipRect(a, e, true);
            dl->AddText(nullptr, 0.f, {a.x + 6 * scale, a.y + 40 * scale}, IM_COL32(150, 156, 176, 255), kTech[t].effect, nullptr, cw - 12 * scale);
            dl->PopClipRect();
            ImGui::SetCursorScreenPos(a);
            ImGui::PushID(t);
            if (ImGui::InvisibleButton("##tech", {cw, ch})) {
                if (ImGui::GetIO().KeyShift) grant(w, k, t);
                else if (can) k.researching = int8_t(t);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(bcol[b]), "%s  (%s)", kTech[t].name, kBranchNames[b]);
                ImGui::TextUnformatted(kTech[t].effect);
                if (kTech[t].pre >= 0) ImGui::TextDisabled("Needs %s", kTech[kTech[t].pre].name);
                ImGui::EndTooltip();
            }
            ImGui::PopID();
        }
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("Methods: learned the moment a school reaches level 4 or 5");
    static const char* const school[3] = {"Technology", "Sorcery", "Alien"};
    for (int m = 0; m < M_COUNT; ++m) {
        const bool on = w.knows(k.id, Method(m));
        ImGui::TextColored(on ? ImVec4(0.6f, 0.92f, 0.6f, 1) : ImVec4(0.6f, 0.62f, 0.7f, 1), "%s %s  (%s %d)", on ? "[x]" : "[ ]", kMethods[m].name, school[kMethods[m].school], int(kMethods[m].level));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", kMethods[m].help);
    }
    ImGui::End();
}

} // namespace dm
