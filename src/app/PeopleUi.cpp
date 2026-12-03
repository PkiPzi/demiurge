#include "app/PeopleUi.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "app/Icons.hpp"
#include "app/PxDraw.hpp"
#include "app/Sprites.hpp"

namespace dm {
namespace {
struct Person {
    const Creature* c;
    std::string role;       // "King of Duncaral", "Hero", "Sorcerer"...
    ImU32 roleCol;
    float score;            // what the current tab sorts by
};

const char* const kCallings[CL_COUNT] = {"", "Lightbringer", "Emberwright", "Wildspeaker", "Seer", "Stormcaller", "Warden"};

ImU32 rarityCol(int r) {
    static const ImU32 c[] = {IM_COL32(190, 194, 204, 255), IM_COL32(110, 200, 120, 255), IM_COL32(110, 160, 255, 255), IM_COL32(196, 120, 255, 255), IM_COL32(255, 160, 60, 255)};
    return c[std::clamp(r, 0, 4)];
}

std::string roleOf(const World& w, const Creature& c, ImU32& col) {
    col = IM_COL32(220, 224, 236, 255);
    World& mw = const_cast<World&>(w);
    const uint16_t kid = mw.kingdomOf(const_cast<Creature&>(c));
    if (kid && kid <= w.kingdoms.size()) {
        const Kingdom& k = w.kingdoms[kid - 1];
        if (k.king == c.id) return col = IM_COL32(255, 214, 90, 255), "Ruler of " + k.name;
        if (k.heir == c.id) return col = IM_COL32(255, 230, 160, 255), "Heir of " + k.name;
    }
    if (c.village && c.village <= w.villages.size() && c.village < w.ex.vs.size() && w.ex.vs[c.village].captain == c.id) return col = IM_COL32(255, 150, 120, 255), "Captain of the guard";
    if (c.relic) return col = IM_COL32(255, 170, 70, 255), "Hero with a named blade";
    if (c.calling) return col = IM_COL32(190, 140, 255, 255), std::string("Sorcerer: ") + kCallings[c.calling];
    if (c.kills >= 15) return col = IM_COL32(255, 130, 110, 255), "Champion";
    if (c.st[ST_OUTLAW]) return col = IM_COL32(255, 110, 90, 255), "Outlaw";
    if (c.intel >= 75) return col = IM_COL32(120, 200, 255, 255), "Scholar";
    if (c.age >= w.kinds[c.kind].maxAge * 0.7f) return col = IM_COL32(210, 200, 170, 255), "Elder";
    return "Villager";
}

void bar(ImDrawList* dl, ImVec2 p, float wd, float h, float f, ImU32 col) {
    dl->AddRectFilled(p, {p.x + wd, p.y + h}, IM_COL32(24, 26, 34, 255));
    dl->AddRectFilled(p, {p.x + wd * std::clamp(f, 0.f, 1.f), p.y + h}, col);
}
} // namespace

bool drawPeopleWindow(World& w, bool& open, float scale, uint32_t selected, uint32_t& pick, float& fx, float& fy) {
    bool clicked = false;
    ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.45f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({1020 * scale, 600 * scale}, ImGuiCond_Appearing);
    if (!ImGui::Begin(ICON_USERS "  People", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End(), false;
    static char search[40] = "";
    static int tab = 0;
    // a quick census
    int total = 0, kids = 0, elders = 0, sorcerers = 0, heroes = 0, rulers = 0, outlaws = 0;
    float oldest = 0;
    const Creature* eldest = nullptr;
    for (const Creature& c : w.cr) {
        if (c.dead || !isFolk(c.kind)) continue;
        ++total, kids += c.age < w.kinds[c.kind].adultAge, sorcerers += c.calling != 0, heroes += c.relic != 0, outlaws += c.st[ST_OUTLAW] != 0;
        elders += c.age >= w.kinds[c.kind].maxAge * 0.7f;
        if (c.age > oldest) oldest = c.age, eldest = &c;
    }
    for (const Kingdom& k : w.kingdoms) rulers += k.alive && k.king != 0;
    ImGui::TextDisabled("%d people   %d children   %d elders   %d rulers   %d heroes   %d sorcerers   %d outlaws", total, kids, elders, rulers, heroes, sorcerers, outlaws);
    if (eldest) ImGui::SameLine(), ImGui::TextDisabled("   eldest: %s, %.0f years", w.nameOf(*eldest).c_str(), double(eldest->age));
    ImGui::SetNextItemWidth(220 * scale);
    ImGui::InputTextWithHint("##psearch", "search by name...", search, sizeof search);
    static const char* tabs[] = {"Spotlight", "Rulers", "Heroes", "Sorcerers", "Champions", "Scholars", "Elders", "Troubled"};
    ImGui::SameLine();
    for (int i = 0; i < 8; ++i) {
        if (i) ImGui::SameLine();
        const bool on = tab == i;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(120, 92, 40, 255));
        if (ImGui::Button(tabs[i])) tab = i;
        if (on) ImGui::PopStyleColor();
    }
    ImGui::Separator();
    // gather and rank
    std::vector<Person> list;
    auto lower = [](std::string s) { for (auto& ch : s) ch = char(std::tolower(static_cast<unsigned char>(ch))); return s; };
    const std::string q = lower(search);
    for (const Creature& c : w.cr) {
        if (c.dead || !isFolk(c.kind) || c.age < w.kinds[c.kind].adultAge * 0.5f) continue;
        Person p{&c, "", 0, 0.f};
        p.role = roleOf(w, c, p.roleCol);
        const bool ruler = p.role.rfind("Ruler", 0) == 0 || p.role.rfind("Heir", 0) == 0;
        switch (tab) {
            case 0: p.score = (ruler ? 1000.f : 0.f) + (c.relic ? 400.f : 0.f) + (c.calling ? 200.f : 0.f) + float(c.kills) * 6.f + float(c.intel) + float(c.warfare) + c.age * 0.5f; break;
            case 1: if (!ruler) continue; p.score = p.role[0] == 'R' ? 100.f : 50.f; break;
            case 2: if (!c.relic && c.kills < 15) continue; p.score = float(c.kills) + (c.relic ? 500.f : 0.f); break;
            case 3: if (!c.calling) continue; p.score = float(c.intel) + float(c.warfare) * 0.2f; break;
            case 4: if (c.kills < 3) continue; p.score = float(c.kills) * 3.f + float(c.warfare); break;
            case 5: if (c.intel < 55) continue; p.score = float(c.intel); break;
            case 6: p.score = c.age; break;
            case 7: if (!c.st[ST_OUTLAW] && !c.sick && !c.mad && !c.st[ST_CURSE]) continue; p.score = float(c.st[ST_OUTLAW]) * 2.f + (c.sick ? 100.f : 0.f) + (c.mad ? 200.f : 0.f); break;
        }
        if (!q.empty() && lower(w.nameOf(c)).find(q) == std::string::npos && lower(p.role).find(q) == std::string::npos) continue;
        list.push_back(p);
    }
    std::sort(list.begin(), list.end(), [](const Person& a, const Person& b) { return a.score > b.score; });
    if (list.size() > 60) list.resize(60);
    if (list.empty()) ImGui::TextDisabled("Nobody here yet. Raise peoples, wage wars, found libraries: they will turn up.");
    // cards, two columns
    const float cw = (ImGui::GetContentRegionAvail().x - 14 * scale) * 0.5f, chh = 178 * scale;
    ImGui::BeginChild("##cards", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
    for (size_t i = 0; i < list.size(); ++i) {
        const Person& p = list[i];
        const Creature& c = *p.c;
        if (i % 2) ImGui::SameLine(0, 14 * scale);
        ImGui::PushID(int(c.id));
        ImGui::BeginChild("##card", {cw, chh}, ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
        const ImVec2 o = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const bool mine = c.id == selected;
        // portrait on a coloured plinth
        const uint16_t kid = w.kingdomOf(const_cast<Creature&>(c));
        ImU32 trim = IM_COL32(214, 214, 214, 255);
        if (kid && kid <= w.kingdoms.size()) trim = IM_COL32(w.kingdoms[kid - 1].r, w.kingdoms[kid - 1].g, w.kingdoms[kid - 1].b, 255);
        dl->AddRectFilled({o.x, o.y}, {o.x + 86 * scale, o.y + chh - 10 * scale}, mine ? IM_COL32(74, 64, 40, 255) : IM_COL32(30, 34, 46, 255));
        dl->AddRectFilled({o.x, o.y + chh - 34 * scale}, {o.x + 86 * scale, o.y + chh - 10 * scale}, (trim & 0x00FFFFFFu) | 0x66000000u);
        static const float day[3] = {1, 1, 1};
        const KindDef& kd = w.kinds[c.kind];
        const unsigned flags = CF_NOSHADOW | (p.role.rfind("Ruler", 0) == 0 ? CF_KING : 0u) | (c.relic ? CF_HERO : 0u) | (c.job == J_SOLDIER ? CF_SOLDIER : 0u);
        drawCreature(dl, {o.x + 43 * scale, o.y + 52 * scale}, 24 * scale, c.kind, IM_COL32(kd.r, kd.g, kd.b, 255), trim, 1.f, float(ImGui::GetTime()), flags, day, c.id);
        ImGui::SetCursorScreenPos({o.x + 94 * scale, o.y});
        ImGui::BeginGroup();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(p.roleCol), "%s", w.nameOf(c).c_str());
        ImGui::TextDisabled("%s", p.role.c_str());
        const float yrs = c.age;
        const Village* v = c.village && c.village <= w.villages.size() ? &w.villages[c.village - 1] : nullptr;
        ImGui::Text("%s, age %.0f%s%s%s", kd.name, double(yrs), yrs >= kd.maxAge * 0.7f ? " (elder)" : yrs < kd.adultAge ? " (young)" : "", v ? ", " : "", v ? v->name.c_str() : "");
                if (c.fam && c.fam <= w.families.size()) ImGui::TextDisabled("House %s%s", w.families[c.fam - 1].name.c_str(), w.families[c.fam - 1].clan ? " (a clan)" : "");
        // skills as small bars
        const ImVec2 b = ImGui::GetCursorScreenPos();
        const float bw = (cw - 110 * scale) * 0.46f, bh = 5 * scale;
        struct S { const char* n; float v; ImU32 col; } sk[] = {{"Mind", float(c.intel), IM_COL32(120, 190, 255, 255)}, {"War", float(c.warfare), IM_COL32(255, 130, 100, 255)}, {"Rule", float(c.steward), IM_COL32(255, 214, 90, 255)}, {"Mood", float(c.joy), IM_COL32(130, 220, 140, 255)}};
        for (int s = 0; s < 4; ++s) {
            const ImVec2 q2(b.x + float(s % 2) * (bw + 46 * scale), b.y + float(s / 2) * 14 * scale);
            dl->AddText({q2.x, q2.y - 2 * scale}, IM_COL32(180, 186, 200, 255), sk[s].n);
            bar(dl, {q2.x + 30 * scale, q2.y + 3 * scale}, bw - 8 * scale, bh, sk[s].v / 100.f, sk[s].col);
        }
        ImGui::Dummy({0, 34 * scale});
        std::string tr;
        for (int t = 0; t < TR_COUNT; ++t)
            if (c.traits >> t & 1) tr += std::string(tr.empty() ? "" : ", ") + kTraits[t].name;
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + cw - 108 * scale);
        ImGui::TextColored({0.78f, 0.82f, 0.92f, 1.f}, "%s", tr.empty() ? (c.kills ? "" : "") : tr.c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        const ImVec2 cardMin = ImGui::GetWindowPos(), cardMax = {cardMin.x + cw, cardMin.y + chh};
        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) clicked = true, pick = c.id, fx = c.x, fy = c.y;
        if (ImGui::IsWindowHovered()) dl->AddRect(cardMin, cardMax, IM_COL32(255, 214, 90, 255), 0, 0, 2.f);
        ImGui::EndChild();
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::End();
    return clicked;
}

} // namespace dm
