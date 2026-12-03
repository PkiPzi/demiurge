#include "app/TraitUi.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"

namespace dm {

ImU32 rarityColor(int r) {
    static const ImU32 c[R_COUNT] = {IM_COL32(200, 204, 216, 255), IM_COL32(110, 212, 122, 255), IM_COL32(104, 166, 252, 255), IM_COL32(196, 124, 248, 255), IM_COL32(255, 210, 72, 255)};
    return c[std::clamp(r, 0, int(R_COUNT) - 1)];
}

namespace {

const char* const kSetNames[TS_COUNT] = {"Realms", "Cultures", "Clans", "Faiths"};
const char* const kSetHelp[TS_COUNT] = {"A realm's customs: how it picks its ruler, builds, fights and learns.", "A people's ways, shared by the villages that speak its tongue.",
                                        "A bloodline's talents. They work on its members and in the village where its chief lives.", "A faith's blessings, held by every village that follows it."};

bool contains(const char* hay, const char* needle) { // case-insensitive substring
    if (!*needle) return true;
    for (const char* h = hay; *h; ++h) {
        const char *a = h, *b = needle;
        while (*a && *b && std::tolower(static_cast<unsigned char>(*a)) == std::tolower(static_cast<unsigned char>(*b))) ++a, ++b;
        if (!*b) return true;
    }
    return false;
}

uint64_t bitsOf(const World& w, TraitSet s, uint16_t id) {
    switch (s) {
        case TS_REALM: return id <= w.kingdoms.size() ? w.kingdoms[id - 1].customs : 0;
        case TS_CULTURE: return id <= w.cultures.size() ? w.cultures[id - 1].traits : 0;
        case TS_CLAN: return id <= w.families.size() ? w.families[id - 1].traits : 0;
        default: return id <= w.religions.size() ? w.religions[id - 1].traits : 0;
    }
}

void icon(ImDrawList* dl, const std::string& name, ImVec2 c, float box) {
    PixelBuildings::instance().drawIcon(dl, name, c, box);
}

// tooltip for one trait
void traitTip(TraitSet s, int i, const char* action) {
    const TraitInfo& t = traitInfo(s, i);
    ImGui::BeginTooltip();
    ImGui::PushStyleColor(ImGuiCol_Text, rarityColor(t.rarity));
    ImGui::Text("%s", t.name);
    ImGui::PopStyleColor();
    ImGui::TextDisabled("%s  -  %s", categoryNames()[t.cat], rarityName(t.rarity));
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 22.f);
    ImGui::TextUnformatted(t.help);
    const std::string fx = traitEffects(t);
    if (!fx.empty()) ImGui::TextColored(ImVec4(0.6f, 0.85f, 1.f, 1.f), "%s", fx.c_str());
    if (t.group) ImGui::TextDisabled("Replaces any other trait of the same kind.");
    if (action) ImGui::TextDisabled("%s", action);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// One row for a trait: icon, coloured name, category and effects. Returns true when clicked.
bool traitRow(TraitSet s, int i, float scale, bool dim, const char* action) {
    const TraitInfo& t = traitInfo(s, i);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float h = 36 * scale;
    ImGui::PushID(i);
    const bool clicked = ImGui::Selectable("##t", false, dim ? ImGuiSelectableFlags_Disabled : 0, {0, h});
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) traitTip(s, i, action);
    ImGui::PopID();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    icon(dl, traitIcon(s, i), {p.x + 20 * scale, p.y + h * 0.5f}, 34 * scale);
    ImU32 col = rarityColor(t.rarity);
    if (dim) col = (col & 0x00FFFFFF) | 0x80000000;
    dl->AddText({p.x + 44 * scale, p.y + 3 * scale}, col, t.name);
    char line[160];
    const std::string fx = traitEffects(t);
    std::snprintf(line, sizeof line, "%s%s%s", categoryNames()[t.cat], fx.empty() ? "" : "  -  ", fx.c_str());
    dl->AddText({p.x + 44 * scale, p.y + 18 * scale}, IM_COL32(150, 156, 172, dim ? 120 : 255), line);
    return clicked;
}

struct Entry {
    uint16_t id;
    int weight;
    std::string label;
};

const Village* homeOf(const World& w, TraitSet s, uint16_t id) {
    const Village* best = nullptr;
    for (const Village& v : w.villages) {
        if (!v.alive || v.planned) continue;
        const bool mine = s == TS_REALM ? v.kingdom == id : s == TS_CULTURE ? v.culture == id : s == TS_FAITH ? v.faith == id : (id <= w.families.size() && v.id == w.families[id - 1].seat);
        if (mine && (!best || v.pop > best->pop)) best = &v;
    }
    return best;
}

} // namespace

bool drawTraitEditor(World& w, bool& open, float scale, TraitEditorState& st, float& fx, float& fy) {
    if (!open) return false;
    bool flew = false;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize({760 * scale, 560 * scale}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.5f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    bool keep = true;
    ImGui::Begin(ICON_MAGIC "  Trait editor", &keep, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar);
    if (ImGui::BeginTabBar("##traitsets")) {
        for (int ti = 0; ti < TS_COUNT; ++ti) {
            if (!ImGui::BeginTabItem(kSetNames[ti], nullptr, st.want == ti ? ImGuiTabItemFlags_SetSelected : 0)) continue;
            st.tab = ti;
            const TraitSet s = TraitSet(ti);
            // ---- who can be edited
            std::vector<Entry> list;
            std::vector<int> pop(std::max({w.kingdoms.size(), w.cultures.size(), w.religions.size()}) + 1, 0);
            if (s == TS_CULTURE || s == TS_FAITH)
                for (const Village& v : w.villages)
                    if (v.alive && !v.planned) pop[s == TS_CULTURE ? v.culture : v.faith] += v.pop;
            if (s == TS_REALM)
                for (const Kingdom& k : w.kingdoms) { if (k.alive) list.push_back({k.id, k.pop, k.name}); }
            else if (s == TS_CULTURE)
                for (size_t i = 0; i < w.cultures.size(); ++i) { if (pop[i + 1] > 0) list.push_back({uint16_t(i + 1), pop[i + 1], "The " + w.cultures[i].name}); }
            else if (s == TS_FAITH)
                for (size_t i = 0; i < w.religions.size(); ++i) { if (pop[i + 1] > 0) list.push_back({uint16_t(i + 1), pop[i + 1], w.religions[i].name}); }
            else
                for (size_t i = 0; i < w.families.size(); ++i) { const Family& f = w.families[i]; if (f.members >= 4 || f.traits || f.clan) list.push_back({uint16_t(i + 1), f.members + (f.clan ? 1000 : 0), "House " + f.name}); }
            std::sort(list.begin(), list.end(), [](const Entry& a, const Entry& b) { return a.weight > b.weight; });
            if (list.size() > 120) list.resize(120);
            bool have = false;
            for (const Entry& e : list) have |= e.id == st.sel[s];
            if (!have) st.sel[s] = list.empty() ? 0 : list[0].id;

            ImGui::BeginChild("##list", {210 * scale, 0}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
            for (const Entry& e : list) {
                char lab[96];
                std::snprintf(lab, sizeof lab, "%s##e%d", e.label.c_str(), e.id);
                const ImVec2 p = ImGui::GetCursorScreenPos();
                if (ImGui::Selectable(lab, st.sel[s] == e.id, 0, {0, 18 * scale})) st.sel[s] = e.id;
                const uint64_t b = bitsOf(w, s, e.id);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - 6 * scale);
                ImGui::TextDisabled("%d", __builtin_popcountll(b));
                (void)p;
            }
            if (list.empty()) ImGui::TextDisabled("Nothing here yet.");
            ImGui::EndChild();
            ImGui::SameLine();
            ImGui::BeginChild("##edit", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            const uint16_t id = st.sel[s];
            if (!id) {
                ImGui::TextDisabled("%s", kSetHelp[s]);
                ImGui::EndChild();
                ImGui::EndTabItem();
                continue;
            }
            const uint64_t bits = bitsOf(w, s, id);
            const int held = __builtin_popcountll(bits);
            // ---- header
            std::string title;
            switch (s) {
                case TS_REALM: title = w.kingdoms[id - 1].name; break;
                case TS_CULTURE: title = "The " + w.cultures[id - 1].name; break;
                case TS_CLAN: title = "House " + w.families[id - 1].name; break;
                default: title = w.religions[id - 1].name; break;
            }
            ImGui::Text("%s", title.c_str());
            if (const Village* home = homeOf(w, s, id)) {
                ImGui::SameLine();
                if (ImGui::SmallButton(ICON_CROSSHAIRS " Go there")) fx = float(home->x), fy = float(home->y), flew = true;
            }
            ImGui::TextDisabled("%s", kSetHelp[s]);
            if (s == TS_REALM) {
                const Kingdom& k = w.kingdoms[id - 1];
                ImGui::TextDisabled("%s realm, %d people. Ruler: %s", kKinds[k.kind].name, k.pop, k.king ? k.kingName.c_str() : "none");
                if (k.royal && k.royal <= w.families.size()) ImGui::Text(ICON_TROPHY "  Royal house: House %s%s", w.families[k.royal - 1].name.c_str(), k.customs & CU_ROYAL ? " (the crown stays in it)" : "");
                if (k.heir) ImGui::Text("Heir: %s", w.nameFor(k.heir, k.kind).c_str());
                ImGui::SetItemTooltip("Worked out every year by the realm's succession custom.");
            } else if (s == TS_CLAN) {
                const Family& f = w.families[id - 1];
                ImGui::TextDisabled("%s, %d living%s", kKinds[f.kind].name, f.members, f.clan ? ", a clan (hits a tenth harder)" : ", not yet a clan");
                if (f.chief) ImGui::Text(ICON_TROPHY "  Chief: %s%s", w.nameFor(f.chief, f.kind).c_str(), f.seat && f.seat <= w.villages.size() ? (" of " + w.villages[f.seat - 1].name).c_str() : "");
                for (const Kingdom& k : w.kingdoms)
                    if (k.alive && k.royal == id) ImGui::TextColored(ImVec4(1.f, 0.82f, 0.3f, 1.f), "Royal house of %s", k.name.c_str());
            } else if (s == TS_CULTURE) {
                const Culture& c = w.cultures[id - 1];
                ImGui::TextDisabled("%s people, %d people in %d villages, festival: %s", kKinds[c.kind].name, pop[id], c.villages, kFestivalNames[c.festSeason % 4]);
            } else {
                const Religion& r = w.religions[id - 1];
                ImGui::TextDisabled("%s, %d people, holy day in %s", kCreedNames[r.creed % CREEDS], pop[id], kSeasonNames[r.holy % 4]);
            }
            ImGui::Separator();
            // ---- held traits
            ImGui::Text("Traits  (%d of %d)", held, traitCap(s));
            ImGui::SameLine();
            if (ImGui::SmallButton(ICON_RANDOM " Whisper a random trait")) w.whisper(s, id);
            ImGui::SetItemTooltip("Adds one trait chosen by rarity (common ones are likelier). A full set forgets one first.");
            ImGui::BeginChild("##held", {0, 150 * scale}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
            for (int i = 0; i < traitCount(s); ++i)
                if (bits >> i & 1 && traitRow(s, i, scale, false, "Click to take it away.")) w.editTrait(s, id, i, false);
            if (!held) ImGui::TextDisabled("None. Pick some below.");
            ImGui::EndChild();
            // ---- the catalogue
            ImGui::Text("Add a trait");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(160 * scale);
            ImGui::InputTextWithHint("##search", "search", st.search, sizeof st.search);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(130 * scale);
            const char* cur = st.cat < 0 ? "All categories" : categoryNames()[st.cat];
            if (ImGui::BeginCombo("##cat", cur)) {
                if (ImGui::Selectable("All categories", st.cat < 0)) st.cat = -1;
                for (int c = 0; c < CAT_COUNT; ++c)
                    if (ImGui::Selectable(categoryNames()[c], st.cat == c)) st.cat = c;
                ImGui::EndCombo();
            }
            ImGui::BeginChild("##catalogue", {0, 0}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
            const bool full = held >= traitCap(s);
            for (int pass = 0; pass < R_COUNT; ++pass) // rarest last, so the rare finds stand out at the bottom
                for (int i = 0; i < traitCount(s); ++i) {
                    const TraitInfo& t = traitInfo(s, i);
                    if (t.rarity != pass || bits >> i & 1) continue;
                    if (st.cat >= 0 && t.cat != st.cat) continue;
                    if (!contains(t.name, st.search) && !contains(t.help, st.search) && !contains(categoryNames()[t.cat], st.search)) continue;
                    if (traitRow(s, i, scale, full, full ? "This one is full: take a trait away first." : "Click to add it.")) w.editTrait(s, id, i, true);
                }
            ImGui::EndChild();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
        st.want = -1;
    }
    ImGui::End();
    open = keep;
    return flew;
}

} // namespace dm
