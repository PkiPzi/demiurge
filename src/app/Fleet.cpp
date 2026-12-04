#include "app/Fleet.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "app/PixelBuildings.hpp"
#include "app/PxDraw.hpp"

namespace dm {

void drawSeaLife(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, ImVec2 disp, float time, const float nt[3]) {
    const PixelBuildings& pb = PixelBuildings::instance();
    const ImU32 night = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255);
    auto onScreen = [&](ImVec2 p, float m) { return p.x > -m && p.y > -m && p.x < disp.x + m && p.y < disp.y + m; };
    for (const Hazard& h : w.hazards) { // whirlpools turn slowly
        if (h.type != H_WHIRL) continue;
        const ImVec2 p = toScreen(h.x, h.y);
        const float R = float(h.r) * zoom;
        if (!onScreen(p, R + 8)) continue;
        const float fade = std::min(1.f, float(h.life) / 120.f);
        const ImU32 col = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), int(255 * fade));
        const float z = (2.f * float(h.r) + 1.f) * zoom * 16.f / 28.f; // the sprite is 28 px wide: scale it to span the whirlpool
        const std::string nm = "b_whirl_" + std::to_string(int(time * 6.f) % 4);
        if (zoom < 3 || !pb.draw(dl, nm, {p.x, p.y + R * 0.5f}, z, col, IM_COL32_WHITE)) {
            px::ring(dl, p, R * 0.8f, IM_COL32(40, 96, 160, int(200 * fade)), 0, 2.f);
            px::disc(dl, p, std::max(2.f, R * 0.12f), IM_COL32(14, 36, 70, int(220 * fade)));
        }
    }
    if (zoom >= 4)
        for (const Grave& g : w.flotsam) { // floating debris, fading over four years
            const float age = float(w.tick - g.tick) / float(4 * YEAR);
            if (age >= 1.f) continue;
            const ImVec2 p = toScreen(g.x + std::sin(time * 0.6f + g.x) * 0.05f, g.y + std::sin(time * 0.8f + g.y) * 0.04f);
            if (!onScreen(p, 2 * zoom)) continue;
            const ImU32 col = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), int(255 * (1.f - age * age)));
            pb.draw(dl, (int(g.x * 7 + g.y * 3) & 1) ? "b_flotsam_1" : "b_flotsam_0", {p.x, p.y + zoom * 0.3f}, zoom * 1.3f, col, IM_COL32_WHITE);
        }
    for (const Caravan& c : w.caravans) { // trade trains on the road
        const ImVec2 p = toScreen(c.x, c.y);
        if (!onScreen(p, 3 * zoom + 8)) continue;
        const Village* v = c.from <= w.villages.size() ? &w.villages[c.from - 1] : nullptr;
        const Kingdom* k = v ? &w.kingdoms[v->kingdom - 1] : nullptr;
        const ImU32 realm = k ? IM_COL32(int(k->r * nt[0]), int(k->g * nt[1]), int(k->b * nt[2]), 255) : IM_COL32_WHITE;
        if (zoom < 4) { dl->AddRectFilled({p.x - 2, p.y - 2}, {p.x + 2, p.y + 2}, IM_COL32(240, 200, 90, 255)); continue; }
        px::ellipse(dl, {p.x, p.y + zoom * 0.3f}, {zoom * 0.7f, zoom * 0.15f}, IM_COL32(0, 0, 0, 55));
        const std::string nm = std::string("b_cart_") + (c.face > 0 ? "r_" : "l_") + std::to_string(int(time * 4.f + float(c.id)) & 1);
        pb.draw(dl, nm, {p.x, p.y + zoom * 0.45f}, zoom * 2.f, night, realm);
        for (int g = 0; g < c.escort; ++g) { // guards walk beside the cart: a helmet and a spear
            const float gx = p.x + (c.face > 0 ? -1.f : 1.f) * zoom * (0.9f + 0.35f * float(g)), gy = p.y + zoom * (0.25f + 0.12f * float(g));
            px::dot(dl, gx, gy - zoom * 0.5f, px::cell, zoom * 0.22f, IM_COL32(200, 200, 214, 255));
            px::dot(dl, gx, gy - zoom * 0.28f, px::cell, zoom * 0.22f, realm);
            px::dot(dl, gx + zoom * 0.2f, gy - zoom * 0.7f, px::cell, zoom * 0.08f, IM_COL32(230, 230, 240, 255));
        }
        if (zoom >= 9 && c.hp < 30.f) {
            const float bw = zoom * 0.5f, by = p.y - zoom * 0.9f;
            dl->AddRectFilled({p.x - bw, by}, {p.x + bw, by + 3}, IM_COL32(0, 0, 0, 160));
            dl->AddRectFilled({p.x - bw, by}, {p.x - bw + 2 * bw * std::max(0.f, c.hp / 40.f), by + 3}, IM_COL32(240, 200, 90, 255));
        }
    }
    for (const Engine& e : w.engines) { // siege engines rolling toward an enemy hall, a realm banner on each
        const ImVec2 p = toScreen(e.x, e.y);
        if (!onScreen(p, 4 * zoom + 8)) continue;
        const Village* v = e.from <= w.villages.size() ? &w.villages[e.from - 1] : nullptr;
        const Kingdom* k = v ? &w.kingdoms[v->kingdom - 1] : nullptr;
        const ImU32 realm = k ? IM_COL32(int(k->r * nt[0]), int(k->g * nt[1]), int(k->b * nt[2]), 255) : IM_COL32_WHITE;
        if (zoom < 4) { dl->AddRectFilled({p.x - 2.5f, p.y - 2.5f}, {p.x + 2.5f, p.y + 2.5f}, realm); continue; }
        static const char* kNm[EN_COUNT] = {"ram", "cat", "tower", "tank", "walker", "colossus", "saucer"};
        const float sz = zoom * (e.type == EN_TOWER ? 3.2f : e.type == EN_COLOSSUS ? 3.1f : e.type == EN_WALKER ? 2.8f : 2.4f);
        px::ellipse(dl, {p.x, p.y + zoom * 0.35f}, {zoom * 0.9f, zoom * 0.2f}, IM_COL32(0, 0, 0, 60));
        const float bob = std::sin(time * 6.f + float(e.id)) * zoom * 0.04f; // the wheels judder
        pb.draw(dl, std::string("b_siege_") + kNm[e.type] + (e.face > 0 ? "_r" : "_l"), {p.x, p.y + zoom * 0.5f + bob - (e.type == EN_SAUCER ? zoom * (1.1f + 0.15f * std::sin(time * 2.f + float(e.id))) : 0.f)}, sz, night, realm); // a saucer hovers
        if (zoom >= 9 && e.hp < kEngineHp[e.type]) {
            const float bw = zoom * 0.6f, by = p.y - zoom * (e.type == EN_TOWER ? 2.2f : 1.0f), full = kEngineHp[e.type];
            dl->AddRectFilled({p.x - bw, by}, {p.x + bw, by + 3}, IM_COL32(0, 0, 0, 160));
            dl->AddRectFilled({p.x - bw, by}, {p.x - bw + 2 * bw * std::max(0.f, e.hp / full), by + 3}, realm);
        }
    }
    for (const Boat& b : w.boats) {
        if (b.hp <= 0) continue;
        const ImVec2 p = toScreen(b.x, b.y);
        if (!onScreen(p, 3 * zoom + 8) || (b.task == BK_FERRY && w.tile[size_t(w.idx(int(b.x), int(b.y)))] > T_WATER)) continue;
        const Village* v = b.village && b.village <= w.villages.size() ? &w.villages[b.village - 1] : nullptr;
        const Kingdom* k = v ? &w.kingdoms[v->kingdom - 1] : nullptr;
        const ImU32 realm = k ? IM_COL32(int(k->r * nt[0]), int(k->g * nt[1]), int(k->b * nt[2]), 255) : IM_COL32_WHITE;
        if (zoom < 4) { // far out: a realm-coloured fleck (warships a little bigger)
            const float s = b.type == BT_WAR ? 2.5f : 1.6f;
            dl->AddRectFilled({p.x - s, p.y - s}, {p.x + s, p.y + s}, realm);
            continue;
        }
        static const char* kinds[BT_COUNT] = {"fish", "trade", "transport", "war", "siege"};
        const bool moving = b.task != BK_MOORED && b.task != BK_WORK;
        const float bob = std::sin(time * 2.2f + float(b.id)) * 0.035f * zoom;
        const std::string nm = std::string("b_boat_") + kinds[b.type % BT_COUNT] + (b.face > 0 ? "_r_" : "_l_") + std::to_string(int(time * (moving ? 5.f : 2.f) + float(b.id)) % 3);
        px::ellipse(dl, {p.x, p.y + zoom * 0.1f}, {zoom * (b.type == BT_WAR ? 1.1f : 0.75f), zoom * 0.18f}, IM_COL32(10, 40, 70, 60)); // shadow on the water
        if (zoom >= 6) // ripples spreading from the hull (wider and faster while sailing)
            for (int r = 0; r < 2; ++r) {
                const float u = std::fmod(time * (moving ? 0.9f : 0.45f) + float(r) * 0.5f + float(b.id) * 0.13f, 1.f);
                px::ellipseRing(dl, {p.x, p.y + zoom * 0.18f}, {zoom * (0.55f + 0.5f * u) * (b.type == BT_WAR ? 1.3f : 1.f), zoom * (0.14f + 0.1f * u)}, IM_COL32(235, 247, 255, int(95.f * (1.f - u))), 0, 0, 1.f);
            }
        pb.draw(dl, nm, {p.x, p.y + zoom * 0.25f + bob}, zoom * 1.4f, night, realm); // a little larger than a tile, like the people on it
        if (zoom >= 9 && b.hp < kBoatHpMax[b.type % BT_COUNT] * 0.99f) {
            const float bw = zoom * 0.5f, by = p.y - zoom * 1.4f;
            dl->AddRectFilled({p.x - bw, by}, {p.x + bw, by + 3}, IM_COL32(0, 0, 0, 160));
            dl->AddRectFilled({p.x - bw, by}, {p.x - bw + 2 * bw * std::max(0.f, b.hp / kBoatHpMax[b.type % BT_COUNT]), by + 3}, IM_COL32(110, 200, 255, 255));
        }
    }
}

bool fleetTable(const World& w, float scale, float& fx, float& fy) {
    int n[BT_COUNT] = {};
    for (const Boat& b : w.boats) ++n[b.type % BT_COUNT];
    ImGui::Text("%d caravans on the roads   %d trips made, %d plundered", int(w.caravans.size()), w.tripsDone, w.caravansLost);
    ImGui::Text("%d boats  (%d fishing, %d trading, %d ferries, %d warships, %d siege ships)   built %ld, lost %ld", int(w.boats.size()), n[BT_FISH], n[BT_TRADE], n[BT_TRANSPORT], n[BT_WAR], n[BT_SIEGE], w.boatsBuilt, w.boatsLost);
    if (w.boats.empty() && w.caravans.empty()) ImGui::TextDisabled("No boats or caravans yet: villages launch boats from their docks, and allies send caravans overland.");
    bool clicked = false;
    static const char* icons[BT_COUNT] = {"i_boat_fish", "i_boat_trade", "i_boat_transport", "i_boat_war", "i_boat_siege"};
    if (ImGui::BeginTable("fleet", 5, ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Boat", 0, 190 * scale);
        ImGui::TableSetupColumn("Port", 0, 150 * scale);
        ImGui::TableSetupColumn("Task", 0, 200 * scale);
        ImGui::TableSetupColumn("Hull", 0, 90 * scale);
        ImGui::TableSetupColumn("Aboard", 0, 90 * scale);
        ImGui::TableHeadersRow();
        for (const Boat& b : w.boats) {
            const Village* v = b.village && b.village <= w.villages.size() ? &w.villages[b.village - 1] : nullptr;
            ImGui::TableNextRow(0, 24 * scale);
            ImGui::TableNextColumn();
            const ImVec2 o = ImGui::GetCursorScreenPos();
            PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), icons[b.type % BT_COUNT], {o.x + 12 * scale, o.y + 11 * scale}, 22 * scale);
            ImGui::Dummy({26 * scale, 22 * scale});
            ImGui::SameLine();
            char id[48];
            std::snprintf(id, sizeof id, "%s##b%u", kBoatNames[b.type % BT_COUNT], unsigned(b.id));
            if (ImGui::Selectable(id, false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap, {0, 22 * scale})) clicked = true, fx = b.x, fy = b.y;
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(v ? v->name.c_str() : "?");
            ImGui::TableNextColumn();
            const Village* d = b.dest && b.dest <= w.villages.size() ? &w.villages[b.dest - 1] : nullptr;
            if (d && b.task == BK_WORK && (b.type == BT_WAR || b.type == BT_SIEGE)) ImGui::Text("%s %s", b.type == BT_SIEGE ? "Bombarding" : "Blockading", d->name.c_str());
            else if (d && b.task != BK_MOORED) ImGui::Text("%s > %s", kBoatTasks[b.task % BK_COUNT], d->name.c_str());
            else ImGui::TextUnformatted(kBoatTasks[b.task % BK_COUNT]);
            ImGui::TableNextColumn();
            ImGui::ProgressBar(std::clamp(b.hp / kBoatHpMax[b.type % BT_COUNT], 0.f, 1.f), {80 * scale, 10 * scale}, "");
            ImGui::TableNextColumn();
            if (b.cargo) ImGui::Text(b.type == BT_WAR ? "%d marines" : b.type == BT_SIEGE ? "%d" : "%d goods", int(b.cargo));
            else ImGui::TextDisabled("-");
        }
        for (const Caravan& c : w.caravans) { // trade trains share the table: click to fly to one
            const Village* a = c.from <= w.villages.size() ? &w.villages[c.from - 1] : nullptr;
            const Village* d = c.to <= w.villages.size() ? &w.villages[c.to - 1] : nullptr;
            ImGui::TableNextRow(0, 24 * scale);
            ImGui::TableNextColumn();
            const ImVec2 o = ImGui::GetCursorScreenPos();
            PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), "b_cart_r_0", {o.x + 12 * scale, o.y + 11 * scale}, 22 * scale);
            ImGui::Dummy({26 * scale, 22 * scale});
            ImGui::SameLine();
            char id[48];
            std::snprintf(id, sizeof id, "Caravan##c%u", unsigned(c.id));
            if (ImGui::Selectable(id, false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap, {0, 22 * scale})) clicked = true, fx = c.x, fy = c.y;
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(a ? a->name.c_str() : "?");
            ImGui::TableNextColumn();
            ImGui::Text("Walking > %s", d ? d->name.c_str() : "?");
            ImGui::TableNextColumn();
            ImGui::ProgressBar(std::clamp(c.hp / 40.f, 0.f, 1.f), {80 * scale, 10 * scale}, "");
            ImGui::TableNextColumn();
            ImGui::Text("%.0f food", c.cargo);
        }
        ImGui::EndTable();
    }
    return clicked;
}

} // namespace dm
