#include "app/AdventureUi.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"

namespace dm {
namespace {

int gTab = 0, gSelect = -1; // 0 board, 1 expeditions, 2 hall of heroes, 3 ruins, 4 mysteries
bool gWant = false; // a screenshot asked for the window
bool gFallen = true;
int gRealm = 0;

const char* const kStateNames[4] = {"open", "under way", "fulfilled", "failed"};
const ImU32 kStateCol[4] = {IM_COL32(236, 190, 90, 255), IM_COL32(120, 200, 240, 255), IM_COL32(120, 210, 130, 255), IM_COL32(200, 110, 100, 255)};
const char* const kTypeIcon[QT_COUNT] = {"i_quest_clear", "i_quest_slay", "i_quest_escort", "i_quest_explore", "i_quest_relic"};
const char* const kMysteryIcon[MY_COUNT] = {"i_mystery_lights", "i_mystery_star", "i_mystery_merchant", "i_mystery_haunt", "i_mystery_dungeon"};
const char* const kMysteryText[MY_COUNT] = {"Lights over the hills drew the curious to a hidden ruin.", "A star fell and left a crater of strange metal.",
                                            "A merchant is on the road with rare goods and books.", "The dead walk on a hill; a barrow lies under the mist.", "The ground split and a buried place lies open."};

bool icon(const char* name, float box) { // a pixel icon in the layout, `box` pixels square
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy({box, box});
    return PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), name, {p.x + box * 0.5f, p.y + box * 0.5f}, box);
}

std::string yearsAgo(const World& w, int64_t t) {
    char b[48];
    const float y = float(w.tick - t) / float(YEAR);
    if (y < 1.f) std::snprintf(b, sizeof b, "this year");
    else std::snprintf(b, sizeof b, y < 1.5f ? "a year ago" : "%.0f years ago", double(y));
    return b;
}

const Kingdom* realmOf(const World& w, uint16_t id) { return id >= 1 && id <= w.kingdoms.size() ? &w.kingdoms[id - 1] : nullptr; }

void banner(const World& w, uint16_t realm, float cell) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy({10 * cell, 14 * cell});
    if (const Kingdom* k = realmOf(w, realm)) drawBanner(ImGui::GetWindowDrawList(), p, cell, *k);
}

// A row with a picture on the left (drawn by `art`) and lines of text on the right; returns true if clicked.
template <class Art, class Text> bool row(const char* id, float h, float artW, Art&& art, Text&& text) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::Selectable(id, false, 0, {0, h});
    ImGui::SetCursorScreenPos({p.x + 3, p.y + 2});
    art(p);
    ImGui::SetCursorScreenPos({p.x + artW, p.y + 1});
    ImGui::BeginGroup();
    text();
    ImGui::EndGroup();
    ImGui::SetCursorScreenPos({p.x, p.y + h + 2});
    ImGui::Dummy({0, 0});
    return clicked;
}

void pips(int n, float s) { // danger as skulls
    for (int i = 0; i < n; ++i) {
        icon("b_adv_skull", 11 * s);
        ImGui::SameLine(0, 1 * s);
    }
}

} // namespace

bool advUiOpen(const std::string& names) {
    const struct { const char* n; int tab; } t[] = {{"quests", 0}, {"parties", 1}, {"heroes", 2}, {"ruins", 3}, {"mysteries", 4}};
    for (auto& x : t)
        if (names.find(x.n) != std::string::npos) return gTab = gSelect = x.tab, gWant = true;
    return false;
}

std::string advBuildingSprite(const World& w, int tile) {
    static const char* n[AS_COUNT] = {"b_adv_temple", "b_adv_barrow", "b_adv_vault", "b_adv_wizard", "b_adv_shrine", "b_adv_star"};
    const int b = w.bld[size_t(tile)];
    return b >= B_ADV0 && b < B_ADV_END ? n[b - B_ADV0] : std::string();
}

bool advToast(const std::string& text, const char*& icon, ImU32& col, bool& major) {
    auto has = [&](const char* t) { return text.find(t) != std::string::npos; };
    static const char* mysteryIcon[MY_COUNT] = {ICON_MAGIC, ICON_STAR, ICON_GIFT, ICON_SKULL, ICON_WARNING};
    static const ImU32 mysteryCol[MY_COUNT] = {IM_COL32(170, 140, 255, 255), IM_COL32(130, 230, 255, 255), IM_COL32(240, 200, 110, 255), IM_COL32(190, 200, 220, 255), IM_COL32(240, 150, 80, 255)};
    for (int m = 0; m < MY_COUNT; ++m)
        if (has(mysteryKeyword(m)) && (has("near ") || has("in the wilds") || has("road to") || has("lay open") || has("glitters") || has("mist") || has("beneath"))) return icon = mysteryIcon[m], col = mysteryCol[m], major = true, true;
    if (has("fulfilled the expedition")) return icon = ICON_TROPHY, col = IM_COL32(252, 208, 62, 255), major = true, true;
    if (has("the Hall of Heroes keeps")) return icon = ICON_SKULL, col = IM_COL32(210, 120, 110, 255), major = true, true;
    if (has("A wandering hero")) return icon = ICON_STAR, col = IM_COL32(252, 208, 62, 255), major = true, true;
    if (has(" set out from ")) return icon = ICON_FLAG, col = IM_COL32(120, 200, 240, 255), major = false, true;
    if (has("rose to the rank of")) return icon = ICON_TROPHY, col = IM_COL32(252, 208, 62, 255), major = false, true;
    if (has("The expedition from")) return icon = ICON_TIMES, col = IM_COL32(200, 110, 100, 255), major = false, true;
    if (has("A curse settled over") || has("rose out of the earth")) return icon = ICON_MAGIC, col = IM_COL32(180, 120, 240, 255), major = false, true;
    return false;
}

void drawAdventureFx(ImDrawList* dl, World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, ImVec2 disp, float time, const float nt[3], float nightAmt) {
    if (zoom < 3.f) return;
    const ImU32 night = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255);
    PixelBuildings& pb = PixelBuildings::instance();
    auto onScreen = [&](ImVec2 p, float m) { return p.x > -m && p.y > -m && p.x < disp.x + m && p.y < disp.y + m; };
    for (const Site& s : w.adv.sites) {
        const ImVec2 a = toScreen(float(s.tile % w.W), float(s.tile / w.W));
        if (!onScreen(a, zoom * 4)) continue;
        const ImVec2 foot(a.x + zoom * 0.5f, a.y + zoom), top(foot.x, foot.y - zoom * 1.3f);
        const float pulse = 0.5f + 0.5f * std::sin(time * 2.f + float(s.tile) * 0.37f);
        if (s.state == SS_GUARDED) {
            dl->AddEllipseFilled({foot.x, foot.y - zoom * 0.1f}, {zoom * 1.1f, zoom * 0.4f}, IM_COL32(200, 40, 40, int(26 + 24 * pulse)), 0, 16);
            for (int i = 0; i < s.danger; ++i) pb.draw(dl, "b_adv_skull", {top.x + (float(i) - float(s.danger - 1) * 0.5f) * zoom * 0.5f, top.y}, zoom * 0.7f, night, IM_COL32_WHITE);
        } else if (s.state == SS_CLEARED && s.loot && std::fmod(time * 1.2f + float(s.tile % 7), 2.f) < 0.3f)
            dl->AddCircleFilled({foot.x + (float(s.tile % 5) - 2.f) * zoom * 0.15f, foot.y - zoom * 0.6f}, std::max(1.5f, zoom * 0.07f), IM_COL32(255, 230, 120, 230), 6);
        if (s.state == SS_LOOTED) dl->AddRectFilled({foot.x - zoom * 0.6f, foot.y - zoom * 1.1f}, {foot.x + zoom * 0.6f, foot.y}, IM_COL32(40, 40, 50, 70), zoom * 0.1f);
        if (s.flags & SF_CURSED || s.type == AS_CURSED) dl->AddCircleFilled({foot.x, foot.y - zoom * 0.6f}, zoom * (0.8f + 0.2f * pulse), IM_COL32(150, 60, 220, int(20 + 24 * pulse)), 20);
        if (s.type == AS_STAR && s.state != SS_LOOTED) dl->AddCircleFilled({foot.x, foot.y - zoom * 0.4f}, zoom * (0.6f + 0.3f * pulse), IM_COL32(120, 230, 255, int(24 + 34 * pulse)), 20);
        if (s.type == AS_WIZARD && s.state != SS_LOOTED) dl->AddCircleFilled({foot.x, foot.y - zoom * 1.0f}, zoom * (0.25f + 0.1f * pulse), IM_COL32(190, 120, 255, int(60 + 80 * pulse)), 12);
        if (s.flags & SF_HAUNTED)
            for (int k = 0; k < 3; ++k) { // mist rising off the mound
                float ph = time * 0.25f + float(k) / 3.f + float(s.tile % 11) * 0.1f;
                ph -= std::floor(ph);
                dl->AddCircleFilled({foot.x + std::sin(ph * 6.f + float(k) * 2.f) * zoom * 0.5f, foot.y - zoom * 0.2f - ph * zoom * 1.2f}, zoom * (0.18f + 0.2f * ph), IM_COL32(210, 220, 235, int(70 * (1.f - ph))), 10);
            }
    }
    for (const MysteryRec& m : w.adv.mysteries) { // fresh events: dancing lights, a falling star
        const int64_t age = w.tick - m.tick;
        const ImVec2 a = toScreen(m.x, m.y);
        if (age < 0 || age > 1100 || !onScreen(a, zoom * 6)) continue;
        const float fade = age < 900 ? 1.f : 1.f - float(age - 900) / 200.f;
        if (m.type == MY_LIGHTS)
            for (int k = 0; k < 4; ++k) {
                const float ang = time * (0.9f + 0.2f * float(k)) + float(k) * 1.6f;
                const ImU32 col = k % 3 == 0 ? IM_COL32(130, 235, 255, 0) : k % 3 == 1 ? IM_COL32(190, 140, 255, 0) : IM_COL32(150, 255, 170, 0);
                const ImVec2 p(a.x + std::cos(ang) * zoom * 1.6f, a.y - zoom * (1.2f + 0.5f * std::sin(ang * 1.3f)));
                dl->AddCircleFilled(p, zoom * 0.45f, (col & 0x00FFFFFF) | (ImU32(40 * fade) << IM_COL32_A_SHIFT), 14);
                dl->AddCircleFilled(p, std::max(2.f, zoom * 0.14f), (col & 0x00FFFFFF) | (ImU32(230 * fade) << IM_COL32_A_SHIFT), 8);
            }
        if (m.type == MY_STAR && age < 70) { // the streak across the sky
            const float f = float(age) / 70.f;
            const ImVec2 head(a.x - zoom * 6.f * (1.f - f), a.y - zoom * 9.f * (1.f - f)), tail(head.x - zoom * 2.f, head.y - zoom * 3.f);
            dl->AddLine(tail, head, IM_COL32(255, 240, 180, 200), std::max(2.f, zoom * 0.2f));
            dl->AddCircleFilled(head, std::max(3.f, zoom * 0.3f), IM_COL32(255, 255, 255, 240), 10);
        }
    }
    if (w.adv.parties.empty() && w.adv.wanderers.empty()) return;
    std::unordered_map<uint32_t, const Creature*> at; // the leaders and merchants on screen
    for (const Creature& c : w.cr) {
        if (c.dead || !isFolk(c.kind) || !w.adv.pmap.count(c.id)) continue;
        at[c.id] = &c;
    }
    for (const Wanderer& m : w.adv.wanderers)
        if (auto it = at.find(m.id); it != at.end()) {
            const ImVec2 a = toScreen(it->second->x, it->second->y);
            if (onScreen(a, zoom * 3)) pb.draw(dl, "b_adv_merchant", {a.x + zoom * 0.45f, a.y - zoom * 0.15f}, zoom * 0.55f, night, IM_COL32_WHITE);
        }
    for (const Party& p : w.adv.parties) {
        const Kingdom* k = realmOf(w, p.kingdom);
        const ImU32 col = k ? IM_COL32(k->r, k->g, k->b, 255) : IM_COL32_WHITE;
        const Quest* q = nullptr;
        for (const Quest& x : w.adv.quests) if (x.id == p.quest) q = &x;
        bool first = true;
        for (uint32_t id : p.member) {
            auto it = at.find(id);
            if (!id || it == at.end()) continue;
            const ImVec2 a = toScreen(it->second->x, it->second->y);
            if (!onScreen(a, zoom * 3)) { first = false; continue; }
            if (first) { // the leader carries the realm's pennant; an escort drags a wagon behind
                pb.draw(dl, "b_adv_pennant", {a.x + zoom * 0.2f, a.y - zoom * 0.55f}, zoom * 0.75f, night, col);
                if (q && q->type == QT_ESCORT && p.state == PS_MARCH) pb.draw(dl, "b_adv_wagon", {a.x - zoom * 0.9f, a.y + zoom * 0.45f}, zoom * 0.8f, night, IM_COL32_WHITE);
            }
            first = false;
        }
    }
    (void)nightAmt;
}

bool drawAdventureWindow(World& w, bool& open, float scale, float& fx, float& fy) {
    if (gWant) open = true, gWant = false;
    if (!open) return false;
    bool flew = false;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize({700 * scale, 540 * scale}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.48f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    bool keep = true;
    ImGui::Begin(ICON_FLAG "  Quests and heroes", &keep, ImGuiWindowFlags_NoSavedSettings);
    ImGui::TextDisabled("%d expeditions under way  -  %d fulfilled, %d failed  -  %d heroes remembered, %d fallen  -  %d sites", int(w.adv.parties.size()), int(w.adv.done), int(w.adv.failed), int(w.adv.heroes.size()), int(w.adv.fallen), int(w.adv.sites.size()));
    const float s = scale;
    auto fly = [&](float x, float y) { fx = x, fy = y, flew = true; };
    if (ImGui::BeginTabBar("advtabs")) {
        const char* names[] = {"Quest board", "Expeditions", "Hall of Heroes", "Ruins and dungeons", "Mysteries"};
        for (int t = 0; t < 5; ++t) {
            if (ImGui::BeginTabItem(names[t], nullptr, gSelect == t ? ImGuiTabItemFlags_SetSelected : 0)) {
                if (gTab != t) gTab = t;
                ImGui::BeginChild("advbody", {0, 0}, false);
                if (t == 0) { // the board of one realm
                    ImGui::SetNextItemWidth(260 * s);
                    const Kingdom* cur = nullptr;
                    int live = 0;
                    for (const Kingdom& k : w.kingdoms) live += k.alive;
                    if (gRealm < 1 || gRealm > int(w.kingdoms.size()) || !w.kingdoms[size_t(gRealm - 1)].alive) {
                        gRealm = 0;
                        for (const Kingdom& k : w.kingdoms) if (k.alive) { gRealm = k.id; break; }
                    }
                    cur = realmOf(w, uint16_t(gRealm));
                    if (cur && ImGui::BeginCombo("Realm", cur->name.c_str())) {
                        for (const Kingdom& k : w.kingdoms)
                            if (k.alive && ImGui::Selectable((k.name + "##k" + std::to_string(k.id)).c_str(), k.id == gRealm)) gRealm = k.id;
                        ImGui::EndCombo();
                    }
                    if (!live) ImGui::TextDisabled("No realm lives to post a quest.");
                    int shown = 0;
                    for (int pass = 0; pass < 2 && cur; ++pass)
                        for (size_t i = w.adv.quests.size(); i-- > 0;) {
                            Quest& q = w.adv.quests[i];
                            if (q.kingdom != gRealm || (pass == 0) != (q.state <= QS_ACTIVE) || (pass == 1 && shown > 18)) continue;
                            ++shown;
                            ImGui::PushID(int(q.id));
                            const bool hit = row("##q", 40 * s, 44 * s, [&](ImVec2) { icon(kTypeIcon[q.type], 32 * s); }, [&] {
                                ImGui::Text("%s", questText(w, q).c_str());
                                pips(q.rank, s);
                                ImGui::Text("%s  -  rank %d", kQuestNames[q.type], int(q.rank));
                                ImGui::SameLine();
                                ImGui::TextColored(ImColor(kStateCol[q.state]), "%s", kStateNames[q.state]);
                                ImGui::SameLine();
                                ImGui::TextDisabled("(%s)", yearsAgo(w, q.state >= QS_DONE ? q.closed : q.posted).c_str());
                            });
                            ImGui::PopID();
                            if (hit) fly(q.tx, q.ty);
                        }
                    if (cur && !shown) ImGui::TextDisabled("The board is empty. Heroes (anyone with a relic or a strong sword arm) look for quests: ruins, beasts, caravans.");
                } else if (t == 1) { // parties
                    if (w.adv.parties.empty()) ImGui::TextDisabled("No expeditions are out. Heroes of a realm gather into a party when a quest suits their strength.");
                    for (const Party& p : w.adv.parties) {
                        const Quest* q = nullptr;
                        for (const Quest& x : w.adv.quests) if (x.id == p.quest) q = &x;
                        const Creature* lead = nullptr;
                        for (const Creature& c : w.cr) if (c.id == p.member[0] || (!lead && c.id == p.member[1])) { lead = &c; if (c.id == p.member[0]) break; }
                        ImGui::PushID(int(p.id));
                        static const char* ps[] = {"gathering", "on the road", "returning", "ended"};
                        const bool hit = row("##p", 50 * s, 40 * s, [&](ImVec2) { banner(w, p.kingdom, 2.4f * s); }, [&] {
                            ImGui::Text("%s", q ? questText(w, *q).c_str() : "?");
                            std::string who;
                            for (uint32_t id : p.member) if (id) {
                                for (const Creature& c : w.cr) if (c.id == id) { who += (who.empty() ? "" : ", ") + w.nameOf(c); break; }
                            }
                            ImGui::TextDisabled("%s", who.c_str());
                            ImGui::Text("%s  -  %s  -  out %s", realmOf(w, p.kingdom) ? realmOf(w, p.kingdom)->name.c_str() : "", ps[p.state % 4], yearsAgo(w, p.formed).c_str());
                        });
                        ImGui::PopID();
                        if (hit) fly(lead ? lead->x : p.tx, lead ? lead->y : p.ty);
                    }
                } else if (t == 2) { // hall of heroes
                    ImGui::Checkbox("Show the fallen", &gFallen);
                    std::vector<const Hero*> hs;
                    for (const Hero& h : w.adv.heroes) if (gFallen || !h.fallen) hs.push_back(&h);
                    std::sort(hs.begin(), hs.end(), [](const Hero* a, const Hero* b) { return a->fallen != b->fallen ? a->fallen < b->fallen : a->fame > b->fame; });
                    if (hs.empty()) ImGui::TextDisabled("Nobody yet. Anyone who takes up a relic, or rides out with a party, is written here.");
                    for (const Hero* h : hs) {
                        ImGui::PushID(int(h->id));
                        const Village* hv = h->village && h->village <= w.villages.size() ? &w.villages[h->village - 1] : nullptr;
                        const bool hit = row("##h", 64 * s, 44 * s, [&](ImVec2) { banner(w, h->kingdom, 2.6f * s); }, [&] {
                            const ImVec4 tc = h->fallen ? ImVec4(0.62f, 0.62f, 0.66f, 1) : ImVec4(1.f, 0.9f, 0.55f, 1);
                            icon(("i_rank_" + std::to_string(h->rank)).c_str(), 16 * s);
                            ImGui::SameLine();
                            ImGui::TextColored(tc, "%s  -  %s", w.nameFor(h->id, h->kind, h->cult).c_str(), kRankNames[h->rank]);
                            ImGui::TextDisabled("fame %d  -  %d quests  -  %d beasts slain%s%s", int(h->fame), int(h->quests), int(h->slain), hv ? "  -  of " : "", hv ? hv->name.c_str() : "");
                            if (h->fallen) ImGui::TextColored(ImVec4(0.8f, 0.5f, 0.45f, 1), "fell %s%s%s", yearsAgo(w, h->died).c_str(), h->cause ? " on the quest: " : "", h->cause ? kQuestNames[h->cause - 1] : "");
                            else ImGui::TextColored(ImVec4(0.5f, 0.85f, 0.55f, 1), "named in the Hall %s", yearsAgo(w, h->since).c_str());
                        });
                        ImGui::PopID();
                        if (hit) {
                            for (const Creature& c : w.cr) if (c.id == h->id) { fly(c.x, c.y); break; }
                            if (!flew && hv) fly(float(hv->x), float(hv->y));
                        }
                    }
                } else if (t == 3) { // ruins
                    if (w.adv.sites.empty()) ImGui::TextDisabled("No ruins or dungeons are known. The Raise ruin power makes one.");
                    static const char* sn[AS_COUNT] = {"b_adv_temple", "b_adv_barrow", "b_adv_vault", "b_adv_wizard", "b_adv_shrine", "b_adv_star"};
                    std::vector<const Site*> ss;
                    for (const Site& st : w.adv.sites) ss.push_back(&st);
                    std::sort(ss.begin(), ss.end(), [](const Site* a, const Site* b) { return a->state != b->state ? a->state < b->state : a->danger > b->danger; });
                    for (const Site* st : ss) {
                        ImGui::PushID(st->tile);
                        const bool hit = row("##s", 44 * s, 52 * s, [&](ImVec2 p) {
                            PixelBuildings::instance().draw(ImGui::GetWindowDrawList(), sn[st->type], {p.x + 26 * s, p.y + 40 * s}, 16.f * s * 1.55f, IM_COL32_WHITE, IM_COL32_WHITE);
                        }, [&] {
                            ImGui::Text("%s", siteTitle(*st).c_str());
                            ImGui::SameLine();
                            pips(st->danger, s);
                            ImGui::NewLine();
                            const Village* by = st->claimVillage && st->claimVillage <= w.villages.size() ? &w.villages[st->claimVillage - 1] : nullptr;
                            if (st->state == SS_GUARDED) {
                                int g = 0;
                                for (uint32_t id : st->guard) g += id != 0;
                                ImGui::TextColored(ImVec4(0.9f, 0.45f, 0.4f, 1), "%s  -  guarded (%d known keepers)", kSiteNames[st->type], g);
                            } else if (st->state == SS_CLEARED) ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.4f, 1), "%s  -  cleared, treasure still within%s", kSiteNames[st->type], st->flags & SF_SPRUNG ? "" : "  -  trapped");
                            else ImGui::TextDisabled("%s  -  looted%s%s", kSiteNames[st->type], by ? " by " : "", by ? by->name.c_str() : "");
                        });
                        ImGui::PopID();
                        if (hit) fly(float(st->tile % w.W) + 0.5f, float(st->tile / w.W) + 0.5f);
                    }
                } else { // mysteries
                    if (w.adv.mysteries.empty()) ImGui::TextDisabled("Strange things happen now and then: lights, falling stars, merchants, haunted hills, buried dungeons.");
                    for (size_t i = w.adv.mysteries.size(); i-- > 0;) {
                        const MysteryRec& m = w.adv.mysteries[i];
                        ImGui::PushID(int(i));
                        const bool hit = row("##m", 40 * s, 44 * s, [&](ImVec2) { icon(kMysteryIcon[m.type % MY_COUNT], 32 * s); }, [&] {
                            ImGui::Text("%s  (%s)", kMysteryNames[m.type % MY_COUNT], yearsAgo(w, m.tick).c_str());
                            ImGui::TextDisabled("%s", kMysteryText[m.type % MY_COUNT]);
                        });
                        ImGui::PopID();
                        if (hit) fly(m.x, m.y);
                    }
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
    gSelect = -1;
    ImGui::End();
    open = keep;
    return flew;
}

} // namespace dm
