#include "app/WorldUi.hpp"

#include <epoxy/gl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <unordered_map>
#include <unordered_set>

#include "app/BuildingUi.hpp"
#include "app/PixelBuildings.hpp"
#include "app/PxDraw.hpp"

namespace dm {
namespace {

struct Ui {
    bool plague = false, armies = false, history = false, city = false, info = false;
    int metric = 0;
    uint16_t realm = 0;
    WorldTools tools;
} ui;

ImU32 realmCol(const Kingdom& k, int a = 255) { return IM_COL32(k.r, k.g, k.b, a); }
ImVec4 realmVec(const Kingdom& k) { return ImVec4(k.r / 255.f, k.g / 255.f, k.b / 255.f, 1.f); }
float hash01(int a, int b) {
    uint32_t h = uint32_t(a) * 73856093u ^ uint32_t(b) * 19349663u;
    h ^= h >> 13, h *= 0x5bd1e995u, h ^= h >> 15;
    return float(h & 255) / 255.f;
}
void icon(const char* name, float box, float scale) {
    const ImVec2 o = ImGui::GetCursorScreenPos();
    PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), name, {o.x + box * scale * 0.5f, o.y + box * scale * 0.5f}, box * scale);
    ImGui::Dummy({box * scale, box * scale});
}
bool flyReq = false;
float flyX = 0, flyY = 0;

// --- plagues ------------------------------------------------------------------------------------------------------------------------------------
void plagueWindow(World& w, float scale) {
    ImGui::SetNextWindowPos({120 * scale, 110 * scale}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Plagues and weather", &ui.plague, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    ImGui::SetWindowSize({520 * scale, 520 * scale}, ImGuiCond_FirstUseEver);
    ImGui::Text("Weather: %s", kWeatherNames[w.ex.wx]);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", kWeatherHelp[w.ex.wx]);
    ImGui::TextDisabled("Season %s, year %lld", kSeasonNames[int(w.season() * 4) & 3], (long long)(w.tick / YEAR) + 1);
    int now[DISEASES] = {};
    for (const Creature& c : w.cr)
        if (!c.dead && c.sick) ++now[w.diseaseOf(c.id)];
    static const char* icons[DISEASES] = {"i_scarlet_pox", "i_frostcough", "i_bogshake", "i_scarlet_pox", "i_hollow_wasting"};
    ImGui::Separator();
    for (int d = 0; d < DISEASES; ++d) {
        const DiseaseDef& def = kDiseases[d];
        const DiseaseStat& st = w.ex.dis[d];
        ImGui::PushID(d);
        icon(icons[d], 32, scale);
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::TextColored(now[d] ? ImVec4(1.f, 0.6f, 0.5f, 1.f) : ImVec4(0.9f, 0.9f, 0.9f, 1.f), "%s", def.name);
        ImGui::SameLine();
        ImGui::TextDisabled("sick now %d   cases %d   recovered %d   deaths %d", now[d], st.cases, st.recovered, st.deaths);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 440 * scale);
        ImGui::TextDisabled("%s", def.help);
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        ImGui::PopID();
    }
    ImGui::Separator();
    ImGui::TextDisabled("Villages with the sick (Q = in quarantine; an infirmary or temple or well lets a village close its doors)");
    if (ImGui::BeginTable("sick", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_SizingFixedFit, {0, 170 * scale})) {
        ImGui::TableSetupColumn("Village", 0, 190 * scale), ImGui::TableSetupColumn("People", 0, 60 * scale), ImGui::TableSetupColumn("Sick", 0, 60 * scale), ImGui::TableSetupColumn("", 0, 40 * scale);
        ImGui::TableHeadersRow();
        for (const Village& v : w.villages) {
            if (!v.alive || v.planned || v.id >= w.ex.vs.size() || (w.ex.vs[v.id].sick == 0 && !w.ex.vs[v.id].quarantine)) continue;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            char id[64];
            std::snprintf(id, sizeof id, "%s##s%u", v.name.c_str(), unsigned(v.id));
            if (ImGui::Selectable(id, false, ImGuiSelectableFlags_SpanAllColumns)) flyReq = true, flyX = float(v.x), flyY = float(v.y);
            ImGui::TableNextColumn(), ImGui::Text("%d", v.pop);
            ImGui::TableNextColumn(), ImGui::Text("%d", w.ex.vs[v.id].sick);
            ImGui::TableNextColumn(), ImGui::TextUnformatted(w.ex.vs[v.id].quarantine ? "Q" : "");
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

// --- armies -------------------------------------------------------------------------------------------------------------------------------------
void armiesWindow(World& w, float scale) {
    ImGui::SetNextWindowPos({180 * scale, 150 * scale}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Armies", &ui.armies, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    ImGui::SetWindowSize({620 * scale, 480 * scale}, ImGuiCond_FirstUseEver);
    std::vector<int> sold(w.villages.size() + 1, 0);
    std::vector<const Creature*> cap(w.villages.size() + 1, nullptr);
    for (const Creature& c : w.cr) {
        if (c.dead || !isFolk(c.kind) || !c.village || c.village > w.villages.size()) continue;
        if (c.job == J_SOLDIER) ++sold[c.village];
        if (c.id == w.ex.vs[c.village].captain) cap[c.village] = &c;
    }
    ImGui::TextDisabled("Each village's soldiers follow their best fighter. Morale falls with every comrade lost and breaks the host at zero; captains steady it.");
    if (w.ex.vs.size() != w.villages.size() + 1 || w.ex.policy.size() != w.kingdoms.size() + 1) return ImGui::End();
    static const char* pol[] = {"Volunteers", "Levy", "Total war"};
    for (Kingdom& k : w.kingdoms) {
        if (!k.alive) continue;
        int total = 0, vil = 0;
        float morale = 0;
        for (const Village& v : w.villages)
            if (v.alive && !v.planned && v.kingdom == k.id) total += sold[v.id], morale += w.ex.vs[v.id].morale, ++vil;
        ImGui::PushID(int(k.id));
        ImGui::ColorButton("##c", realmVec(k), ImGuiColorEditFlags_NoTooltip, {14 * scale, 14 * scale});
        ImGui::SameLine();
        const bool open = ImGui::TreeNodeEx(k.name.c_str(), ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth, "%s", k.name.c_str());
        ImGui::SameLine(300 * scale);
        ImGui::Text("%d soldiers  %s", total, k.wars.empty() ? "at peace" : "at war");
        ImGui::SameLine(460 * scale);
        ImGui::SetNextItemWidth(110 * scale);
        int p = w.ex.policy[k.id];
        if (ImGui::Combo("##pol", &p, pol, 3)) w.ex.policy[k.id] = uint8_t(p);
        ImGui::SetItemTooltip("Call to arms: how many adults answer. Volunteers: about two in five. A levy calls a fifth more, total war two fifths more. Fewer workers means less food.");
        if (open) {
            if (const int seen = w.soldiersSeen(k.id)) ImGui::TextColored(ImVec4(0.7f, 0.85f, 1.f, 1.f), "  Spy report: %d soldiers counted in its villages", seen);
            for (int pass = 0; pass < 2; ++pass) for (const Village& v : w.villages) { // starred hosts first
                if (!v.alive || v.planned || v.kingdom != k.id || (w.ex.vs[v.id].fav != 0) != (pass == 0)) continue;
                VStat& s = w.ex.vs[v.id];
                char id[96];
                if (ImGui::SmallButton(s.fav ? "*##f" : "-##f")) s.fav = !s.fav;
                ImGui::SetItemTooltip("Star this host: starred hosts are listed first.");
                ImGui::SameLine();
                std::snprintf(id, sizeof id, "%s##v%u", v.name.c_str(), unsigned(v.id));
                if (ImGui::Selectable(id, false, 0, {128 * scale, 0})) flyReq = true, flyX = float(v.x), flyY = float(v.y);
                ImGui::SameLine(170 * scale);
                ImGui::Text("%d", sold[v.id]);
                ImGui::SameLine(210 * scale);
                const bool broke = s.routUntil > w.tick;
                ImGui::ProgressBar(std::clamp(s.morale / 100.f, 0.f, 1.f), {110 * scale, 9 * scale}, "");
                ImGui::SameLine();
                if (broke) ImGui::TextColored({1, 0.5f, 0.4f, 1}, "routed");
                else if (const Village* t = w.village(v.attack); t && sold[v.id]) ImGui::TextColored({1, 0.7f, 0.4f, 1}, "marching on %s", t->name.c_str());
                else ImGui::TextDisabled("at home");
                if (cap[v.id]) {
                    ImGui::SameLine(460 * scale);
                    ImGui::TextDisabled("Capt. %s (%d kills)", w.nameOf(*cap[v.id]).c_str(), int(cap[v.id]->kills));
                }
                ImGui::TextDisabled("      %s: %d felled, %d lost", w.hostName(v.id).c_str(), int(s.felled), int(s.lost));
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }
    ImGui::Separator();
    ImGui::TextDisabled("Hosts broken so far: %d.  City walls raised: %d, breached: %d.", w.ex.armiesBroken, w.ex.wallsBuilt, w.ex.wallsBreached);
    ImGui::End();
}

// --- realm history ------------------------------------------------------------------------------------------------------------------------------
void historyWindow(World& w, float scale) {
    ImGui::SetNextWindowPos({240 * scale, 190 * scale}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Realm history", &ui.history, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    ImGui::SetWindowSize({720 * scale, 520 * scale}, ImGuiCond_FirstUseEver);
    if (ui.realm == 0 || ui.realm > w.kingdoms.size()) {
        for (const Kingdom& k : w.kingdoms) if (k.alive) { ui.realm = k.id; break; }
    }
    ImGui::BeginChild("realms", {190 * scale, 0}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
    for (const Kingdom& k : w.kingdoms) {
        if (!k.alive) continue;
        ImGui::ColorButton("##c", realmVec(k), ImGuiColorEditFlags_NoTooltip, {12 * scale, 12 * scale});
        ImGui::SameLine();
        if (ImGui::Selectable(k.name.c_str(), ui.realm == k.id)) ui.realm = k.id;
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginGroup();
    static const char* metrics[] = {"Population", "Wealth", "Soldiers", "Villages"};
    for (int i = 0; i < 4; ++i) {
        if (i) ImGui::SameLine();
        if (ImGui::RadioButton(metrics[i], ui.metric == i)) ui.metric = i;
    }
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const ImVec2 b(a.x + std::max(200.f, ImGui::GetContentRegionAvail().x), a.y + 240 * scale);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(a, b, IM_COL32(18, 22, 30, 255));
    auto value = [&](const KSample& s) { return ui.metric == 0 ? float(s.pop) : ui.metric == 1 ? s.wealth : ui.metric == 2 ? float(s.soldiers) : float(s.villages); };
    int y0 = 1 << 30, y1 = 0;
    float top = 1.f;
    for (const KSample& s : w.ex.history) y0 = std::min(y0, s.year), y1 = std::max(y1, s.year), top = std::max(top, value(s));
    if (y1 <= y0) dl->AddText({a.x + 12, a.y + 12}, IM_COL32(150, 158, 172, 255), "History fills in a point every year.");
    else {
        const ImVec2 pa(a.x + 40 * scale, a.y + 10 * scale), pb(b.x - 10 * scale, b.y - 22 * scale);
        for (int g = 0; g <= 4; ++g) {
            const float yy = pb.y - (pb.y - pa.y) * float(g) / 4.f;
            px::line(dl, {pa.x, yy}, {pb.x, yy}, IM_COL32(60, 66, 80, 255));
            char t[32];
            std::snprintf(t, sizeof t, "%.0f", double(top) * g / 4.0);
            dl->AddText({a.x + 4, yy - 7}, IM_COL32(150, 158, 172, 255), t);
        }
        char yl[48];
        std::snprintf(yl, sizeof yl, "year %d", y0), dl->AddText({pa.x, pb.y + 4}, IM_COL32(150, 158, 172, 255), yl);
        std::snprintf(yl, sizeof yl, "year %d", y1), dl->AddText({pb.x - 50 * scale, pb.y + 4}, IM_COL32(150, 158, 172, 255), yl);
        std::map<int, std::vector<ImVec2>> lines;
        for (const KSample& s : w.ex.history)
            lines[s.kingdom].push_back({pa.x + (pb.x - pa.x) * float(s.year - y0) / float(y1 - y0), pb.y - (pb.y - pa.y) * value(s) / top});
        for (int pass = 0; pass < 2; ++pass)
            for (auto& [id, pts] : lines) {
                const bool sel = id == ui.realm;
                if (sel != (pass == 1) || pts.size() < 2) continue;
                px::polyline(dl, pts.data(), int(pts.size()), realmCol(w.kingdoms[id - 1], sel ? 255 : 90), sel ? 2.5f : 1.f);
            }
    }
    ImGui::Dummy({b.x - a.x, b.y - a.y});
    ImGui::Separator();
    ImGui::Text("Wars of this realm");
    if (ImGui::BeginTable("wars", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_SizingFixedFit, {0, 150 * scale})) {
        ImGui::TableSetupColumn("War", 0, 240 * scale), ImGui::TableSetupColumn("Cause", 0, 80 * scale), ImGui::TableSetupColumn("Years", 0, 90 * scale), ImGui::TableSetupColumn("Lost", 0, 60 * scale), ImGui::TableSetupColumn("Foe lost", 0, 70 * scale);
        ImGui::TableHeadersRow();
        for (size_t i = w.wars.size(); i-- > 0;) {
            const War& wr = w.wars[i];
            if (wr.a != ui.realm && wr.b != ui.realm) continue;
            ImGui::TableNextRow();
            ImGui::TableNextColumn(), ImGui::TextUnformatted(wr.name.empty() ? "A war" : wr.name.c_str());
            ImGui::TableNextColumn(), ImGui::TextColored(wr.type == WT_SPITE || wr.type == WT_DIVINE ? ImVec4(1.f, 0.5f, 0.45f, 1.f) : wr.type == WT_REBELLION ? ImVec4(1.f, 0.8f, 0.4f, 1.f) : ImVec4(0.8f, 0.82f, 0.9f, 1.f), "%s", kWarTypeNames[wr.type % WT_COUNT]);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(wr.type == WT_SPITE || wr.type == WT_DIVINE ? "Forced by the gods: no peace talks can end it" : "Began on its own");
            ImGui::TableNextColumn(), ImGui::Text("%lld-%s", (long long)(wr.start / YEAR) + 1, wr.end < 0 ? "now" : std::to_string(wr.end / YEAR + 1).c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s, score %+d for %s", wr.end < 0 ? "Still raging" : kWarOutcomeNames[wr.outcome % WO_COUNT], wr.a == ui.realm ? w.warScore(wr) : -w.warScore(wr), w.kingdoms[ui.realm - 1].name.c_str());
            ImGui::TableNextColumn(), ImGui::Text("%d", wr.a == ui.realm ? wr.lossA : wr.lossB);
            ImGui::TableNextColumn(), ImGui::Text("%d", wr.a == ui.realm ? wr.lossB : wr.lossA);
        }
        ImGui::EndTable();
    }
    ImGui::EndGroup();
    ImGui::End();
}

// --- city overview ------------------------------------------------------------------------------------------------------------------------------
void cityWindow(World& w, float scale, uint16_t sel) {
    ImGui::SetNextWindowPos({300 * scale, 230 * scale}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("City overview", &ui.city, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    ImGui::SetWindowSize({430 * scale, 560 * scale}, ImGuiCond_FirstUseEver);
    const Village* v = w.village(sel);
    if (!v) {
        ImGui::TextDisabled("Select a village with the Inspect tool (click empty ground inside it).");
        return ImGui::End();
    }
    const Kingdom& k = w.kingdoms[v->kingdom - 1];
    static const char* tiers[] = {"village", "town", "city", "metropolis", "world city"};
    ImGui::TextColored(realmVec(k), "%s", v->name.c_str());
    ImGui::SameLine(), ImGui::TextDisabled("%s %s of %s", kKinds[v->kind].name, tiers[v->tier], k.name.c_str());
    if (ImGui::Button("Go there")) flyReq = true, flyX = float(v->x), flyY = float(v->y);
    int kids = 0, adults = 0, elders = 0, soldiers = 0, sick = 0, wed = 0;
    float joy = 0;
    const Creature* cap = nullptr;
    std::unordered_set<uint32_t> married;
    for (const Couple& c : w.ex.couples) if (c.village == v->id) married.insert(c.a), married.insert(c.b);
    for (const Creature& c : w.cr) {
        if (c.dead || c.village != v->id) continue;
        const KindDef& kd = w.kinds[c.kind];
        if (c.age < kd.adultAge) ++kids;
        else if (c.age > kd.maxAge * 0.7f) ++elders;
        else ++adults;
        soldiers += c.job == J_SOLDIER, sick += c.sick != 0, joy += float(c.joy), wed += married.count(c.id) != 0;
        if (v->id < w.ex.vs.size() && c.id == w.ex.vs[v->id].captain) cap = &c;
    }
    ImGui::Separator();
    ImGui::Text("People %d: %d children, %d adults, %d elders", v->pop, kids, adults, elders);
    ImGui::Text("%d at arms   %d wed in %zu couples   %d sick", soldiers, wed, married.size() / 2, sick);
    ImGui::Text("Food %.0f   Wood %.0f   Stone %.0f   Arms %.0f", v->food, v->wood, v->stone, v->arms);
    ImGui::Text("Mood");
    ImGui::SameLine();
    ImGui::ProgressBar(std::clamp((v->pop ? joy / float(v->pop) : 0.f) / 100.f, 0.f, 1.f), {120 * scale, 0}, "");
    ImGui::SameLine(), ImGui::Text("Loyalty");
    ImGui::SameLine(), ImGui::ProgressBar(std::clamp(v->loyalty / 100.f, 0.f, 1.f), {120 * scale, 0}, "");
    if (v->id < w.ex.vs.size()) {
        const VStat& s = w.ex.vs[v->id];
        if (s.quarantine) ImGui::TextColored({1.f, 0.6f, 0.4f, 1.f}, "In quarantine: the sick keep to their homes, and nobody comes or goes.");
        if (s.gatesShut) ImGui::TextColored({1.f, 0.6f, 0.4f, 1.f}, "Gates shut: enemies are at the walls.");
        ImGui::Text("Army morale");
        ImGui::SameLine(), ImGui::ProgressBar(std::clamp(s.morale / 100.f, 0.f, 1.f), {120 * scale, 0}, "");
        if (cap) ImGui::SameLine(), ImGui::TextDisabled("Capt. %s", w.nameOf(*cap).c_str());
        ImGui::TextDisabled("Refugees taken in %d, sent away %d", int(s.refIn), int(s.refOut));
    }
    int roads = 0, paved = 0;
    for (int dy = -12; dy <= 12; ++dy)
        for (int dx = -12; dx <= 12; ++dx)
            if (w.in(v->x + dx, v->y + dy)) roads += w.road[size_t(w.idx(v->x + dx, v->y + dy))] != 0, paved += w.road[size_t(w.idx(v->x + dx, v->y + dy))] == kRoadPaved;
    ImGui::TextDisabled("Roads within 12 tiles: %d (%d paved)", roads, paved);
    ImGui::Separator();
    std::map<int, int> counts;
    for (int i : v->blds) ++counts[w.bld[size_t(i)]];
    struct Row { int b; const char* sprite; const char* name; };
    const std::string house = std::string("b_house_") + peopleKey(v->kind);
    const Row rows[] = {{B_HOUSE, house.c_str(), "Houses"}, {B_FARM, "b_mill", "Farms"}, {B_MILL, "b_mill", "Mills"}, {B_TOWER, "b_tower", "Towers"}, {B_DOCK, "b_dock", "Docks"}, {B_MINE, "b_mine", "Mines"},
                        {B_LIBRARY, "b_library", "Libraries"}, {B_TEMPLE, "b_temple", "Temples"}, {B_MARKET, "b_market", "Markets"}, {B_WELL, "b_well", "Wells"}, {B_BARRACKS, "b_barracks", "Barracks"},
                        {B_INFIRM, "b_infirmary", "Infirmaries"}, {B_CWALL, "b_cwall_5", "Wall segments"}, {B_GATE, "b_gate_h_open", "Gates"}, {B_STATUE, "b_statue", "Statues"}};
    int col = 0;
    for (const Row& r : rows) {
        const int n = counts[r.b] + (r.b == B_GATE ? counts[B_GATESHUT] : 0);
        if (!n || r.b == B_FARM) continue;
        if (col++ % 3) ImGui::SameLine(0, 18 * scale);
        icon(r.sprite, 22, scale);
        ImGui::SameLine();
        if (ImGui::Selectable((std::string(r.name) + " " + std::to_string(n)).c_str(), false, 0, {ImGui::CalcTextSize(r.name).x + 34 * scale, 0})) locateRequest() = r.b, locateRequestVillage() = v->id; // click: fly to the nearest and flash them all
        ImGui::SetItemTooltip("Click to find them on the map");
    }
    for (int k = 0; k < SKY_COUNT; ++k) { // the skyline works (Skyline.cpp)
        const int n = counts[B_SKY0 + k];
        if (!n) continue;
        if (col++ % 3) ImGui::SameLine(0, 18 * scale);
        icon((std::string("b_sky_") + kSky[k].sprite).c_str(), 22, scale);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", kSky[k].blurb);
        ImGui::SameLine();
        if (ImGui::Selectable((std::string(kSky[k].name) + " " + std::to_string(n)).c_str(), false, 0, {ImGui::CalcTextSize(kSky[k].name).x + 34 * scale, 0})) locateRequest() = B_SKY0 + k, locateRequestVillage() = v->id;
    }
    ImGui::NewLine();
    ImGui::TextDisabled("Farms %d", counts[B_FARM]);
    ImGui::End();
}

// --- world info ---------------------------------------------------------------------------------------------------------------------------------
void infoWindow(World& w, float scale) {
    ImGui::SetNextWindowPos({360 * scale, 270 * scale}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("World info", &ui.info, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    ImGui::SetWindowSize({470 * scale, 560 * scale}, ImGuiCond_FirstUseEver);
    ImGui::Text("Seed %llu   %d x %d tiles   year %lld, %s", (unsigned long long)w.seed, w.W, w.H, (long long)(w.tick / YEAR) + 1, kSeasonNames[int(w.season() * 4) & 3]);
    int terrain[T_COUNT] = {};
    for (uint8_t t : w.tile) ++terrain[t];
    const float total = float(w.tile.size());
    ImGui::Separator();
    ImGui::TextDisabled("Terrain");
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const float bw = ImGui::GetContentRegionAvail().x, bh = 14 * scale;
    float x = a.x;
    for (int t = 0; t < T_COUNT; ++t) {
        const float wd = bw * float(terrain[t]) / total;
        dl->AddRectFilled({x, a.y}, {x + wd, a.y + bh}, IM_COL32(kTiles[t].r, kTiles[t].g, kTiles[t].b, 255));
        x += wd;
    }
    ImGui::Dummy({bw, bh});
    for (int t = 0; t < T_COUNT; ++t) {
        if (!terrain[t]) continue;
        const ImVec2 o = ImGui::GetCursorScreenPos();
        dl->AddRectFilled(o, {o.x + 10 * scale, o.y + 10 * scale}, IM_COL32(kTiles[t].r, kTiles[t].g, kTiles[t].b, 255));
        ImGui::Dummy({12 * scale, 10 * scale});
        ImGui::SameLine();
        ImGui::Text("%s %.1f%%", kTiles[t].name, double(terrain[t]) * 100.0 / double(total));
        if (t % 3 != 2) ImGui::SameLine(0, 14 * scale);
    }
    ImGui::NewLine();
    ImGui::Separator();
    int animals = 0, people = 0, villages = 0, realms = 0, wars = 0, bld = 0;
    for (int k = 0; k < K_COUNT; ++k) (isFolk(k) ? people : animals) += w.pop[k];
    for (const Village& v : w.villages) villages += v.alive && !v.planned;
    for (const Kingdom& k : w.kingdoms) realms += k.alive, wars += k.alive ? int(k.wars.size()) : 0;
    for (uint8_t b : w.bld) bld += b != B_NONE && b != B_FARM && b != B_RUIN && World::razable(b);
    ImGui::Text("%d people, %d animals, %d villages in %d realms, %d wars, %d buildings", people, animals, villages, realms, wars / 2, bld);
    float mean = 0;
    int n = 0;
    for (size_t i = 0; i < w.tile.size(); i += 7) mean += w.tempAt(int(i)), ++n;
    mean /= float(std::max(1, n));
    ImGui::Text("Mean temperature %.0f C   weather: %s", double(-20.f + mean * 60.f), kWeatherNames[w.ex.wx]);
    int sick = 0, hot = 0, cold = 0, roads = 0, paved = 0, walls = 0, gates = 0;
    for (const Creature& c : w.cr) sick += !c.dead && c.sick;
    for (size_t i = 0; i < w.ex.heat.size(); ++i) hot += w.ex.heat[i] >= 40, cold += w.ex.heat[i] <= -40;
    for (size_t i = 0; i < w.bld.size(); ++i) roads += w.road[i] != 0, paved += w.road[i] == kRoadPaved, walls += w.bld[i] == B_CWALL, gates += w.bld[i] == B_GATE || w.bld[i] == B_GATESHUT;
    ImGui::Text("%d sick   %d tiles scorched, %d frozen by a god   %d road tiles (%d paved)", sick, hot, cold, roads, paved);
    ImGui::Text("%d wall tiles, %d gates   %d couples, %d weddings   %d refugees so far", walls, gates, int(w.ex.couples.size()), w.ex.weddings, w.ex.refugeesTotal);
    ImGui::Text("%d boats   %d graves   %zu log entries", int(w.boats.size()), int(w.graves.size()), w.log.size());
    ImGui::End();
}

} // namespace

WorldTools& worldTools() { return ui.tools; }
void openCity() { ui.city = true; }

void worldUiOpen(const std::string& names) {
    if (names.find("plague") != std::string::npos) ui.plague = true;
    if (names.find("armies") != std::string::npos) ui.armies = true;
    if (names.find("history") != std::string::npos) ui.history = true;
    if (names.find("city") != std::string::npos) ui.city = true;
    if (names.find("info") != std::string::npos) ui.info = true;
}

void worldTabUi(World& w, float scale) {
    ImGui::TextDisabled("World tools");
    ImGui::SameLine();
    ImGui::Checkbox("Fill", &ui.tools.fill);
    ImGui::SetItemTooltip("Terrain brushes flood-fill the connected patch under the cursor instead of painting a disc.");
    ImGui::SameLine();
    ImGui::Checkbox("Mirror left-right", &ui.tools.mirrorX);
    ImGui::SameLine();
    ImGui::Checkbox("Mirror up-down", &ui.tools.mirrorY);
    ImGui::SetItemTooltip("Terrain brushes also paint the mirror image across the middle of the map.");
    ImGui::SameLine();
    if (ImGui::Button("Plagues")) ui.plague = !ui.plague;
    ImGui::SameLine();
    if (ImGui::Button("Armies")) ui.armies = !ui.armies;
    ImGui::SameLine();
    if (ImGui::Button("Realm history")) ui.history = !ui.history;
    ImGui::SameLine();
    if (ImGui::Button("City overview")) ui.city = !ui.city;
    ImGui::SameLine();
    if (ImGui::Button("World info")) ui.info = !ui.info;
    (void)w, (void)scale;
}

bool worldWindows(World& w, float scale, uint16_t selVillage, float& x, float& y) {
    flyReq = false;
    if (ui.plague) plagueWindow(w, scale);
    if (ui.armies) armiesWindow(w, scale);
    if (ui.history) historyWindow(w, scale);
    if (ui.city) cityWindow(w, scale, selVillage);
    if (ui.info) infoWindow(w, scale);
    x = flyX, y = flyY;
    return flyReq;
}

std::string worldBuildingSprite(const World& w, int i) {
    const uint8_t b = w.bld[size_t(i)];
    const int x = i % w.W, y = i / w.W;
    auto wall = [&](int dx, int dy) { return w.in(x + dx, y + dy) && isWallBld(w.bld[size_t(w.idx(x + dx, y + dy))]); };
    if (b == B_CWALL) return "b_cwall_" + std::to_string(int(wall(0, -1)) | int(wall(1, 0)) << 1 | int(wall(0, 1)) << 2 | int(wall(-1, 0)) << 3);
    if (b == B_GATE || b == B_GATESHUT) return std::string("b_gate_") + (wall(-1, 0) || wall(1, 0) ? "h" : "v") + (b == B_GATE ? "_open" : "_shut");
    if (b == B_INFIRM) return "b_infirmary";
    return "";
}

// --- on the map ---------------------------------------------------------------------------------------------------------------------------------
void drawWorldFx(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, ImVec2 disp, float time, const float nt[3], float nightAmt) {
    const Extras& x = w.ex;
    const PixelBuildings& pb = PixelBuildings::instance();
    const ImU32 night = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255);
    auto on = [&](ImVec2 p, float m) { return p.x > -m && p.y > -m && p.x < disp.x + m && p.y < disp.y + m; };
    // weather over the whole screen
    if (w.rules.ages && x.worldAge == AG_TEARS) { // the Age of Tears: a fog, visual only, drifting in slow banks
        dl->AddRectFilled({0, 0}, disp, IM_COL32(205, 214, 224, 26));
        for (int s = 0; s < 16; ++s) {
            const float mx = std::fmod(hash01(s, 1) * disp.x * 1.5f + time * (5.f + 9.f * hash01(s, 2)), disp.x * 1.5f) - disp.x * 0.25f, my = hash01(s, 3) * disp.y;
            for (int k = 0; k < 4; ++k) px::disc(dl, {mx + float(k) * 70.f, my + std::sin(time * 0.3f + float(s + k)) * 12.f}, 80.f + 60.f * hash01(s, 4 + k), IM_COL32(228, 234, 242, 11));
        }
    }
    if (x.wx != WX_CLEAR) {
        const float f = std::clamp(float(std::min(x.wxLeft, x.wxLen - x.wxLeft)) / 40.f, 0.f, 1.f);
        if (x.wx == WX_HEAT) {
            dl->AddRectFilled({0, 0}, disp, IM_COL32(255, 150, 40, int(26 * f)));
            for (int s = 0; s < 9; ++s) { // heat shimmer: faint rising wavy lines
                const float ph = std::fmod(time * 0.12f + hash01(s, 3), 1.f);
                const float yy = disp.y * (1.f - ph), xx = hash01(s, 5) * disp.x;
                for (int k = 0; k < 14; ++k) px::line(dl, {xx + k * 14 + std::sin(time * 3.f + k + s) * 3, yy}, {xx + k * 14 + 10 + std::sin(time * 3.f + k + s + 1) * 3, yy - 2}, IM_COL32(255, 240, 200, int(34 * f)), 1.5f);
            }
        } else if (x.wx == WX_COLD) {
            dl->AddRectFilled({0, 0}, disp, IM_COL32(150, 190, 255, int(30 * f)));
            for (int s = 0; s < 220; ++s) {
                const float fall = hash01(s, 5) + time * (0.12f + 0.1f * hash01(s, 7));
                px::disc(dl, {hash01(s, 1) * disp.x + std::sin(time * 1.4f + s) * 26, (fall - std::floor(fall)) * disp.y}, 1.2f + 2.f * hash01(s, 2), IM_COL32(255, 255, 255, int(200 * f)));
            }
        } else if (x.wx == WX_STORM) {
            dl->AddRectFilled({0, 0}, disp, IM_COL32(20, 26, 50, int(54 * f)));
            for (int s = 0; s < 160; ++s) {
                const float fall = hash01(s, 5) + time * (1.1f + 0.5f * hash01(s, 7)), px = hash01(s, 1) * disp.x, py = (fall - std::floor(fall)) * disp.y;
                px::line(dl, {px, py}, {px - 5, py + 14}, IM_COL32(190, 210, 255, int(120 * f)), 1.f);
            }
            if (hash01(int(time * 2.f), 11) > 0.93f) dl->AddRectFilled({0, 0}, disp, IM_COL32(230, 240, 255, int(60 * f))); // lightning flash
        } else if (x.wx == WX_AURORA) {
            const float vis = f * (0.3f + 0.7f * nightAmt);
            for (int band = 0; band < 3; ++band) {
                const ImU32 top = band == 0 ? IM_COL32(90, 255, 170, 0) : band == 1 ? IM_COL32(110, 200, 255, 0) : IM_COL32(190, 120, 255, 0);
                for (float px = 0; px < disp.x; px += 8.f) {
                    const float wob = std::sin(px * 0.011f + time * 0.5f + band * 1.7f) * 40.f + std::sin(px * 0.027f - time * 0.8f) * 18.f;
                    const float y0 = disp.y * (0.06f + 0.11f * band) + wob, h = disp.y * 0.2f * (0.6f + 0.4f * std::sin(px * 0.02f + time + band));
                    const ImU32 hi = (top & 0x00FFFFFF) | (ImU32(int(110 * vis)) << IM_COL32_A_SHIFT);
                    dl->AddRectFilledMultiColor({px, y0}, {px + 8.f, y0 + h}, top, top, hi, hi);
                    dl->AddRectFilledMultiColor({px, y0 + h}, {px + 8.f, y0 + h * 1.5f}, hi, hi, top, top);
                }
            }
        }
    }
    // cataclysms
    for (const Cataclysm& c : x.cata) {
        const float fade = 1.f - float(c.age) / float(std::max(1, c.life));
        if (c.type == CA_SHOWER) {
            for (int k = std::max(0, (c.age - 18) / 15 - 1); k <= c.age / 15; ++k) {
                const float t = float(c.age - 15 * k) / 18.f;
                if (t < 0.f || t > 1.f) continue;
                const float a = cataRand(c.seed, uint32_t(k), 0) * TAU, d = std::sqrt(cataRand(c.seed, uint32_t(k), 1)) * float(c.r);
                const float ix = c.x + std::cos(a) * d, iy = c.y + std::sin(a) * d;
                const ImVec2 head = toScreen(ix - 26.f * (1.f - t), iy - 38.f * (1.f - t)), tail = toScreen(ix - 26.f * (1.f - t) - 7.f, iy - 38.f * (1.f - t) - 11.f);
                px::line(dl, tail, head, IM_COL32(255, 150, 50, 200), std::max(2.f, zoom * 0.25f));
                px::disc(dl, head, std::max(2.5f, zoom * 0.3f), IM_COL32(255, 240, 170, 255));
            }
        } else if (c.type == CA_WAVE) {
            const float front = float(c.age) * 0.8f, hw = float(c.r) * 2.f + 8.f, px = -c.dy, py = c.dx;
            std::vector<ImVec2> line;
            for (float s = -hw; s <= hw; s += 1.5f) {
                const float tx = c.x + c.dx * front + px * s, ty = c.y + c.dy * front + py * s;
                if (!w.in(int(tx), int(ty)) || w.elev[size_t(w.idx(int(tx), int(ty)))] > 150) continue;
                const ImVec2 p = toScreen(tx, ty), back = toScreen(tx - c.dx * 2.2f, ty - c.dy * 2.2f);
                if (!on(p, 40)) continue;
                const ImVec2 rear = toScreen(tx - c.dx * 1.4f, ty - c.dy * 1.4f); // a darker second rank behind the crest makes a wall of water
                PixelBuildings::instance().drawBox(dl, "b_wave_" + std::to_string((int(time * 5.f) + int(s / 1.5f) + 301) % 3), rear, std::max(14.f, zoom * 2.8f), IM_COL32(150, 190, 235, 235));
                PixelBuildings::instance().drawBox(dl, "b_wave_" + std::to_string((int(time * 5.f) + int(s / 1.5f) + 300) % 3), p, std::max(14.f, zoom * 2.8f), IM_COL32(255, 255, 255, 245));
                (void)back;
            }
        } else if (c.type == CA_ERUPT) {
            const ImVec2 v = toScreen(c.x, c.y);
            const float pulse = 0.5f + 0.5f * std::sin(time * 4.f);
            px::disc(dl, v, zoom * (2.5f + pulse), IM_COL32(255, 120, 30, int(40 * std::min(1.f, fade * 3.f))));
            for (int s = 0; s < 22; ++s) { // the plume climbs and spreads
                const float ph = std::fmod(time * 0.3f + float(s) / 22.f, 1.f);
                const ImVec2 p(v.x + std::sin(ph * 5.f + s) * zoom * (0.6f + 4.f * ph), v.y - ph * zoom * 14.f);
                PixelBuildings::instance().drawBox(dl, "b_puff_" + std::to_string(s & 3), p, zoom * (1.6f + 6.f * ph), IM_COL32(int(110 + 60 * (1.f - ph)), int(96 + 30 * (1.f - ph)), 100, int(210 * (1.f - ph) * std::min(1.f, fade * 4.f))));
            }
            for (int k = std::max(0, c.age / 12 - 1); k <= c.age / 12; ++k) { // lava bombs in flight
                const float t = float(c.age - 12 * k) / 12.f;
                if (t > 1.f) continue;
                const float a = cataRand(c.seed, uint32_t(12 * k), 0) * TAU, d = 3.f + cataRand(c.seed, uint32_t(12 * k), 1) * float(c.r + 8);
                const ImVec2 p = toScreen(c.x + std::cos(a) * d * t, c.y + std::sin(a) * d * t - std::sin(t * PI) * 6.f);
                px::disc(dl, p, std::max(2.f, zoom * 0.3f), IM_COL32(255, 170, 50, 255));
            }
            for (int s = 0; s < 70; ++s) { // ash drifting down across the screen near the vent
                if (!on(v, disp.x)) break;
                const float fall = hash01(s, 5) + time * 0.1f;
                px::disc(dl, {v.x + (hash01(s, 1) - 0.5f) * zoom * 28.f, v.y - zoom * 10.f + (fall - std::floor(fall)) * zoom * 22.f}, 1.5f, IM_COL32(60, 58, 60, int(160 * std::min(1.f, fade * 4.f))));
            }
        } else if (c.type == CA_CRACKS) {
            for (int ray = 0; ray < 8; ++ray) {
                float a = cataRand(c.seed, uint32_t(ray), 7) * TAU, px = c.x, py = c.y;
                const float len = float(c.r) * (0.6f + 0.6f * cataRand(c.seed, uint32_t(ray), 8)) * std::min(1.f, float(c.age) / 20.f);
                ImVec2 last = toScreen(px, py);
                for (int seg = 0; seg < 7; ++seg) {
                    a += (cataRand(c.seed, uint32_t(ray * 10 + seg), 9) - 0.5f) * 1.2f;
                    px += std::cos(a) * len / 7.f, py += std::sin(a) * len / 7.f;
                    const ImVec2 q = toScreen(px, py);
                    px::line(dl, last, q, IM_COL32(20, 14, 12, int(230 * fade)), std::max(1.5f, zoom * 0.14f * (1.f - seg / 9.f)));
                    last = q;
                }
            }
        }
    }
    // lovers, captains, wall damage
    if (zoom >= 5 && (!x.couples.empty() || !x.vs.empty())) {
        std::unordered_set<uint32_t> want;
        for (const Couple& c : x.couples) want.insert(c.a), want.insert(c.b);
        std::unordered_map<uint32_t, const Creature*> at;
        for (size_t v = 1; v < x.vs.size(); ++v) if (x.vs[v].captain) want.insert(x.vs[v].captain);
        for (const Creature& c : w.cr)
            if (!c.dead && want.count(c.id)) at[c.id] = &c;
        if (zoom >= 6)
            for (const Couple& c : x.couples) {
                const auto a = at.find(c.a), b = at.find(c.b);
                if (a == at.end() || b == at.end() || std::hypot(a->second->x - b->second->x, a->second->y - b->second->y) > 2.4f) continue;
                const ImVec2 p = toScreen((a->second->x + b->second->x) * 0.5f, std::min(a->second->y, b->second->y) - 1.1f + std::sin(time * 3.f + float(c.a)) * 0.08f);
                if (on(p, 20)) pb.draw(dl, "b_heart", {p.x, p.y}, zoom * 0.9f, night, IM_COL32_WHITE);
            }
        for (size_t v = 1; v < x.vs.size() && v <= w.villages.size(); ++v) {
            const auto it = at.find(x.vs[v].captain);
            if (it == at.end() || !x.vs[v].captain) continue;
            const Kingdom& k = w.kingdoms[w.villages[v - 1].kingdom - 1];
            const ImVec2 p = toScreen(it->second->x, it->second->y - 0.9f);
            if (!on(p, 40)) continue;
            if (zoom < 8) { pb.draw(dl, "b_pennant", p, zoom * 1.0f, night, IM_COL32(int(k.r * nt[0]), int(k.g * nt[1]), int(k.b * nt[2]), 255)); continue; }
            // the host's standard: a pole above the captain's head and a banner in the realm colour that ripples in the wind
            const ImU32 cloth = IM_COL32(int(k.r * nt[0]), int(k.g * nt[1]), int(k.b * nt[2]), 255), edge = IM_COL32(int(k.r * nt[0] * 0.55f), int(k.g * nt[1] * 0.55f), int(k.b * nt[2] * 0.55f), 255);
            const float h = zoom * 1.5f, bw = zoom * 1.1f, bh = zoom * 0.7f;
            px::line(dl, {p.x, p.y + zoom * 0.2f}, {p.x, p.y - h}, IM_COL32(86, 60, 40, 255), std::max(1.5f, zoom * 0.1f));
            for (int s = 0; s < 5; ++s) {
                const float u0 = float(s) / 5.f, u1 = float(s + 1) / 5.f;
                const float w0 = std::sin(time * 5.f + u0 * 3.2f + float(v)) * zoom * 0.09f * u0, w1 = std::sin(time * 5.f + u1 * 3.2f + float(v)) * zoom * 0.09f * u1;
                const ImVec2 a0{p.x + bw * u0, p.y - h + w0}, a1{p.x + bw * u1, p.y - h + w1}, b1{p.x + bw * u1, p.y - h + bh + w1 + (u1 > 0.7f ? bh * 0.25f * (u1 - 0.7f) : 0.f)}, b0{p.x + bw * u0, p.y - h + bh + w0};
                dl->AddQuadFilled(a0, a1, b1, b0, s & 1 ? cloth : edge);
            }
            dl->AddCircleFilled({p.x, p.y - h - zoom * 0.05f}, std::max(2.f, zoom * 0.1f), IM_COL32(255, 214, 80, 255));
            if (zoom >= 10 && x.vs[v].soldiers > 0) { // the host's name and tally, over its standard (a star marks the ones the god follows)
                char lab[160];
                std::snprintf(lab, sizeof lab, "%s%s  %d felled", x.vs[v].fav ? "* " : "", w.hostName(uint16_t(v)).c_str(), int(x.vs[v].felled));
                const ImVec2 ts = ImGui::CalcTextSize(lab);
                const ImVec2 tp{p.x - ts.x * 0.5f, p.y - h - zoom * 0.35f - ts.y};
                dl->AddRectFilled({tp.x - 3, tp.y - 1}, {tp.x + ts.x + 3, tp.y + ts.y + 1}, IM_COL32(0, 0, 0, 150));
                dl->AddText(tp, IM_COL32(240, 232, 205, 255), lab);
            }
        }
    }
    if (zoom >= 8)
        for (const WallHp& h : x.walls) {
            const ImVec2 p = toScreen(float(h.tile % w.W) + 0.5f, float(h.tile / w.W) - 0.2f);
            if (!on(p, 20)) continue;
            dl->AddRectFilled({p.x - zoom * 0.4f, p.y}, {p.x + zoom * 0.4f, p.y + 3}, IM_COL32(0, 0, 0, 170));
            dl->AddRectFilled({p.x - zoom * 0.4f, p.y}, {p.x - zoom * 0.4f + zoom * 0.8f * std::clamp(h.hp / 100.f, 0.f, 1.f), p.y + 3}, IM_COL32(230, 120, 80, 255));
        }
}

// --- save-slot thumbnails ----------------------------------------------------------------------------------------------------------------------
void writeThumb(const World& w, const std::string& savePath) {
    const int tw = 128, th = std::max(8, 128 * w.H / std::max(1, w.W));
    const std::vector<uint8_t> px = makeThumbnail(w, tw, th);
    std::ofstream f(savePath + ".thumb", std::ios::binary);
    const int hdr[3] = {0x31544D44, tw, th}; // "DMT1"
    f.write(reinterpret_cast<const char*>(hdr), sizeof hdr);
    f.write(reinterpret_cast<const char*>(px.data()), long(px.size()));
}

ImTextureID slotThumb(const std::string& savePath, ImVec2& size) {
    struct Entry { unsigned tex = 0; std::filesystem::file_time_type stamp{}; int w = 0, h = 0; };
    static std::unordered_map<std::string, Entry> cache;
    const std::string path = savePath + ".thumb";
    std::error_code ec;
    const auto stamp = std::filesystem::last_write_time(path, ec);
    if (ec) return 0;
    Entry& e = cache[savePath];
    if (!e.tex || e.stamp != stamp) {
        std::ifstream f(path, std::ios::binary);
        int hdr[3] = {};
        f.read(reinterpret_cast<char*>(hdr), sizeof hdr);
        if (!f || hdr[0] != 0x31544D44 || hdr[1] <= 0 || hdr[2] <= 0 || hdr[1] > 1024 || hdr[2] > 1024) return 0;
        std::vector<uint8_t> px(size_t(hdr[1]) * size_t(hdr[2]) * 3);
        f.read(reinterpret_cast<char*>(px.data()), long(px.size()));
        if (!f) return 0;
        if (!e.tex) glGenTextures(1, &e.tex);
        glBindTexture(GL_TEXTURE_2D, e.tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, hdr[1], hdr[2], 0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
        e.stamp = stamp, e.w = hdr[1], e.h = hdr[2];
    }
    size = {float(e.w), float(e.h)};
    return ImTextureID(e.tex);
}

} // namespace dm
