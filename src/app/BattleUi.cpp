#include "app/BattleUi.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "app/Icons.hpp"
#include "app/PxDraw.hpp"

namespace dm {

namespace {
ImU32 realmCol(const World& w, uint16_t k, int a = 255) {
    if (!k || k > w.kingdoms.size()) return IM_COL32(200, 200, 200, a);
    const Kingdom& q = w.kingdoms[k - 1];
    return IM_COL32(q.r, q.g, q.b, a);
}
void swords(ImDrawList* dl, ImVec2 m, float s, ImU32 col) { // two crossed blades with hilts
    px::line(dl, {m.x - s, m.y - s}, {m.x + s, m.y + s}, col, std::max(2.f, s * 0.25f));
    px::line(dl, {m.x + s, m.y - s}, {m.x - s, m.y + s}, col, std::max(2.f, s * 0.25f));
    px::line(dl, {m.x - s * 0.6f, m.y + s * 0.2f}, {m.x - s * 0.2f, m.y + s * 0.6f}, IM_COL32(120, 80, 40, 255), std::max(2.f, s * 0.2f));
    px::line(dl, {m.x + s * 0.6f, m.y + s * 0.2f}, {m.x + s * 0.2f, m.y + s * 0.6f}, IM_COL32(120, 80, 40, 255), std::max(2.f, s * 0.2f));
}
} // namespace

void drawBattleMarkers(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, float time, ImVec2 disp) {
    for (const Battle& b : w.battles) {
        const ImVec2 p = toScreen(b.x, b.y);
        const float R = std::max(2.f, std::sqrt(float(b.na + b.nb)) * 0.9f + 1.5f) * zoom;
        if (p.x < -R - 40 || p.y < -R - 40 || p.x > disp.x + R + 40 || p.y > disp.y + R + 40) continue;
        const float pulse = 0.5f + 0.5f * std::sin(time * 4.f + float(b.id));
        if (zoom >= 3) px::ring(dl, p, R * (0.9f + 0.1f * pulse), IM_COL32(255, 90, 60, int(70 + 90 * pulse)), 0, 2.f);
        if (zoom >= 6) // the two banners flutter at either flank of the fight
            for (int side = 0; side < 2; ++side) {
                const ImVec2 base(p.x + (side ? 1.f : -1.f) * R * 0.85f, p.y);
                const ImU32 col = realmCol(w, side ? b.kb : b.ka);
                px::line(dl, base, {base.x, base.y - zoom * 2.2f}, IM_COL32(60, 44, 30, 255), std::max(2.f, zoom * 0.1f));
                const float fl = std::sin(time * 6.f + float(side) * 2.f) * zoom * 0.12f;
                px::tri(dl, {base.x, base.y - zoom * 2.2f}, {base.x + (side ? 1.f : -1.f) * zoom * 1.1f, base.y - zoom * 1.85f + fl}, {base.x, base.y - zoom * 1.5f}, col);
            }
        // the badge: crossed swords between the two realms' colours and the head counts
        const float s = std::clamp(zoom * 0.7f, 7.f, 14.f);
        const ImVec2 m(p.x, p.y - R - s * 1.4f);
        char txt[32];
        std::snprintf(txt, sizeof txt, "%d  v  %d", b.na, b.nb);
        const ImVec2 ts = ImGui::CalcTextSize(txt);
        dl->AddRectFilled({m.x - ts.x * 0.5f - 8, m.y - s - 4}, {m.x + ts.x * 0.5f + 8, m.y + s + 4 + ts.y}, IM_COL32(16, 18, 26, 200));
        dl->AddRectFilled({m.x - ts.x * 0.5f - 8, m.y - s - 4}, {m.x - 2, m.y - s}, realmCol(w, b.ka));
        dl->AddRectFilled({m.x + 2, m.y - s - 4}, {m.x + ts.x * 0.5f + 8, m.y - s}, realmCol(w, b.kb));
        swords(dl, {m.x, m.y}, s * 0.7f, IM_COL32(240, 240, 250, 255));
        const bool opening = w.tick - b.start < 150, breaking = std::min(b.na, b.nb) * 4 < std::max(b.peakA, b.peakB) && std::max(b.peakA, b.peakB) >= 8; // a war cry as the lines meet, and when one side buckles
        if (opening || breaking) {
            const char* cry = opening ? "CHARGE!" : "THE LINE BREAKS!";
            const float k = 1.f + 0.12f * std::sin(time * 12.f);
            const ImVec2 cs = ImGui::CalcTextSize(cry);
            const float fs = ImGui::GetFontSize() * 1.35f * k;
            const ImVec2 cp(m.x - cs.x * 0.5f * 1.35f * k, m.y - s - 12.f - fs);
            dl->AddText(nullptr, fs, {cp.x + 1.5f, cp.y + 1.5f}, IM_COL32(0, 0, 0, 220), cry);
            dl->AddText(nullptr, fs, cp, opening ? IM_COL32(255, 220, 100, 255) : IM_COL32(255, 100, 80, 255), cry);
        }
        dl->AddText({m.x - ts.x * 0.5f, m.y + s * 0.9f}, IM_COL32(255, 255, 255, 255), txt);
    }
}

bool drawBattleWindow(const World& w, bool& open, float scale, bool& watch, float& fx, float& fy) {
    bool clicked = false;
    ImGui::SetNextWindowSize({620 * scale, 360 * scale}, ImGuiCond_Appearing);
    if (!ImGui::Begin(ICON_BOMB "  Battles", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) { ImGui::End(); return false; }
    ImGui::Checkbox("Watch the war (the camera follows the biggest battle)", &watch);
    ImGui::SetItemTooltip("The camera glides to the biggest fight, zooms in, and moves on to the next when it ends.");
    ImGui::TextDisabled("%d battles under way", int(w.battles.size()));
    ImGui::Separator();
    if (w.battles.empty()) ImGui::TextDisabled("Peace, for now. Declare a war from the Powers tab, or wait for realms to quarrel.");
    for (const Battle& b : w.battles) {
        const Kingdom& ka = w.kingdoms[b.ka - 1];
        const Kingdom& kb = w.kingdoms[b.kb - 1];
        ImGui::PushID(int(b.id));
        const ImVec2 o = ImGui::GetCursorScreenPos();
        const float W = ImGui::GetContentRegionAvail().x, H = 54 * scale;
        if (ImGui::InvisibleButton("##battle", {W, H})) clicked = true, fx = b.x, fy = b.y;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(o, {o.x + W, o.y + H}, ImGui::IsItemHovered() ? IM_COL32(40, 46, 62, 255) : IM_COL32(28, 32, 44, 255));
        swords(dl, {o.x + 20 * scale, o.y + H * 0.5f}, 8 * scale, IM_COL32(240, 240, 250, 255));
        dl->AddText({o.x + 40 * scale, o.y + 4 * scale}, realmCol(w, b.ka), ka.name.c_str());
        const ImVec2 ts = ImGui::CalcTextSize(kb.name.c_str());
        dl->AddText({o.x + W - ts.x - 8 * scale, o.y + 4 * scale}, realmCol(w, b.kb), kb.name.c_str());
        const float bx0 = o.x + 40 * scale, bx1 = o.x + W - 8 * scale, by = o.y + 26 * scale, bh = 10 * scale;
        const float tot = float(std::max(1, b.na + b.nb)), mid = bx0 + (bx1 - bx0) * float(b.na) / tot;
        dl->AddRectFilled({bx0, by}, {mid, by + bh}, realmCol(w, b.ka));
        dl->AddRectFilled({mid, by}, {bx1, by + bh}, realmCol(w, b.kb));
        char t[96];
        std::snprintf(t, sizeof t, "%d soldiers  v  %d      %.1f years of fighting", b.na, b.nb, double(w.tick - b.start) / double(YEAR));
        dl->AddText({bx0, by + bh + 3 * scale}, IM_COL32(190, 194, 208, 255), t);
        ImGui::PopID();
        ImGui::Dummy({0, 4 * scale});
    }
    ImGui::End();
    return clicked;
}

} // namespace dm
