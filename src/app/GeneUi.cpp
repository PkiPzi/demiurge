#include "app/GeneUi.hpp"

#include <algorithm>
#include <cstdlib>
#include <random>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"
#include "app/PxDraw.hpp"

namespace dm {

namespace {

constexpr ImU32 kRarity[R_COUNT] = {IM_COL32(170, 178, 194, 255), IM_COL32(110, 205, 140, 255), IM_COL32(92, 152, 255, 255), IM_COL32(194, 104, 255, 255), IM_COL32(255, 192, 60, 255)};
constexpr ImU32 kCatCol[TC_COUNT] = {IM_COL32(120, 200, 120, 255), IM_COL32(230, 100, 90, 255), IM_COL32(120, 170, 240, 255), IM_COL32(240, 190, 90, 255),
                                     IM_COL32(250, 140, 60, 255), IM_COL32(200, 130, 240, 255), IM_COL32(210, 210, 220, 255)};

std::string lower(const char* s) {
    std::string r = s;
    for (auto& c : r) c = char(std::tolower(static_cast<unsigned char>(c)));
    return r;
}

bool matches(const char* name, const char* help, const char* q) {
    if (!*q) return true;
    const std::string n = lower(name), h = lower(help), s = lower(q);
    return n.find(s) != std::string::npos || h.find(s) != std::string::npos;
}

// One selectable card: icon, name, a coloured frame by rarity, green or red wash when on. state 0 off, 1 some, 2 on. Returns true on click.
bool card(const char* id, const char* icon, const char* name, int rarity, bool good, int state, float width, float scale, const char* badge = nullptr) {
    const ImVec2 size(width, 38 * scale);
    ImGui::PushID(id);
    const bool clicked = ImGui::InvisibleButton("##card", size);
    const bool hov = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 wash = state == 2 ? (good ? IM_COL32(48, 108, 62, 255) : IM_COL32(128, 54, 50, 255)) : state == 1 ? (good ? IM_COL32(44, 70, 54, 255) : IM_COL32(80, 50, 50, 255)) : hov ? IM_COL32(58, 66, 86, 255) : IM_COL32(36, 42, 56, 255);
    dl->AddRectFilled(a, b, wash);
    dl->AddRect(a, b, state ? kRarity[rarity] : (kRarity[rarity] & 0x00FFFFFF) | 0x70000000, 0.f, 0, state ? 2.f : 1.f);
    const ImVec2 mid(a.x + 20 * scale, (a.y + b.y) * 0.5f);
    if (!PixelBuildings::instance().drawIcon(dl, icon, mid, 28 * scale)) dl->AddRectFilled({mid.x - 10 * scale, mid.y - 10 * scale}, {mid.x + 10 * scale, mid.y + 10 * scale}, kRarity[rarity]);
    dl->PushClipRect({a.x + 36 * scale, a.y}, b, true);
    dl->AddText({a.x + 38 * scale, a.y + 4 * scale}, state ? IM_COL32(255, 255, 255, 255) : IM_COL32(190, 198, 212, 255), name);
    if (badge) dl->AddText({a.x + 38 * scale, a.y + 20 * scale}, IM_COL32(200, 210, 190, 255), badge);
    else dl->AddText({a.x + 38 * scale, a.y + 20 * scale}, (kRarity[rarity] & 0x00FFFFFF) | 0xB0000000, rarityName(rarity));
    dl->PopClipRect();
    ImGui::PopID();
    return clicked;
}

void traitTip(int i) {
    const TraitDef& t = kTraits[i];
    char fx[160];
    describeMods(t.m, fx, sizeof fx);
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(300 * ImGui::GetFontSize() / 13.f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRarity[t.rarity]), "%s", t.name);
    ImGui::TextDisabled("%s  -  %s  -  %s", rarityName(t.rarity), kTraitCatNames[t.cat], t.good ? "helpful" : "a handicap");
    ImGui::TextWrapped("%s", t.help);
    if (*fx) ImGui::TextColored(ImVec4(0.7f, 0.9f, 0.7f, 1.f), "%s", fx);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void geneTip(int i) {
    const GeneDef& g = kGenes[i];
    char fx[160];
    describeMods(g.m, fx, sizeof fx);
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(300 * ImGui::GetFontSize() / 13.f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRarity[g.rarity]), "%s", g.name);
    ImGui::TextDisabled("%s  -  %s gene  -  %s", rarityName(g.rarity), kGeneCatNames[g.cat], g.good ? "helpful" : "a handicap");
    ImGui::TextWrapped("%s", g.help);
    if (*fx) ImGui::TextColored(ImVec4(0.7f, 0.9f, 0.7f, 1.f), "%s", fx);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

Creature* find(World& w, uint32_t id) {
    if (!id) return nullptr;
    for (auto& c : w.cr)
        if (c.id == id && !c.dead) return &c;
    return nullptr;
}

} // namespace

ImU32 rarityColour(int rarity) { return kRarity[std::clamp(rarity, 0, int(R_COUNT) - 1)]; }

void drawTraitIcon(ImDrawList* dl, ImVec2 centre, float box, int trait) {
    char nm[64];
    traitIconName(trait, nm, sizeof nm);
    const float h = box * 0.5f + 1;
    if (!PixelBuildings::instance().drawIcon(dl, nm, centre, box)) dl->AddRectFilled({centre.x - h, centre.y - h}, {centre.x + h, centre.y + h}, kRarity[kTraits[trait].rarity]);
}

void drawGeneIcon(ImDrawList* dl, ImVec2 centre, float box, int gene) {
    char nm[64];
    geneIconName(gene, nm, sizeof nm);
    const float h = box * 0.5f + 1;
    if (!PixelBuildings::instance().drawIcon(dl, nm, centre, box)) dl->AddRectFilled({centre.x - h, centre.y - h}, {centre.x + h, centre.y + h}, kRarity[kGenes[gene].rarity]);
}

bool traitIconRow(const World&, CTraits traits, float scale) {
    bool any = false;
    for (int b = 0; b < TR_COUNT; ++b) {
        if (!(traits >> b & 1)) continue;
        if (any) ImGui::SameLine(0, 3 * scale);
        any = true;
        const float s = 22 * scale;
        ImGui::InvisibleButton(kTraits[b].name, {s, s});
        const ImVec2 a = ImGui::GetItemRectMin();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRect(a, {a.x + s, a.y + s}, (kRarity[kTraits[b].rarity] & 0x00FFFFFF) | 0x90000000);
        drawTraitIcon(dl, {a.x + s * 0.5f, a.y + s * 0.5f}, s - 4 * scale, b);
        if (ImGui::IsItemHovered()) traitTip(b);
    }
    return any;
}

void drawCreatureTraitEditor(World& w, bool& open, float scale, uint32_t selectedId, CTraits& brush, int target, int tab) {
    static int mode = 0, cat = 0, kindPick = -1, strainPick = 0;
    static char search[40] = "";
    static bool applyMembers = true;
    if (target >= 0) mode = target;
    if (tab >= 0) cat = tab;
    if (!open) return;
    ImGui::SetNextWindowSize({640 * scale, 560 * scale}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos({260 * scale, 90 * scale}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(ICON_FLASK "  Creature trait editor", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End();
    Creature* sel = find(w, selectedId);
    static const char* modes[] = {"Creature", "Strain", "Species", "Brush (gift / strip)"};
    for (int m = 0; m < 4; ++m) {
        if (m) ImGui::SameLine();
        ImGui::RadioButton(modes[m], &mode, m);
    }
    // what the clicks change
    int strain = -1, kind = -1;
    std::string head;
    if (mode == 0) head = sel ? (isFolk(sel->kind) ? w.nameOf(*sel) + " the " + w.kinds[sel->kind].name : std::string(w.kinds[sel->kind].name) + " #" + std::to_string(sel->id)) : "";
    if (mode == 1) {
        static uint32_t lastSelId = 0;
        if (sel && sel->id != lastSelId && sel->sub && sel->sub <= w.subspecies.size()) strainPick = sel->sub - 1; // follow the selected creature's strain when the selection changes, not every frame (that undid the dropdown)
        lastSelId = sel ? sel->id : 0;
        strainPick = std::clamp(strainPick, 0, std::max(0, int(w.subspecies.size()) - 1));
        if (sel && !sel->sub && w.subspecies.size() < 200) { // a creature of no strain: offer to start one from it
            if (ImGui::Button(ICON_NEW "  New strain from the selected creature")) {
                if (const int made = w.newStrain(*sel)) strainPick = made - 1;
            }
            ImGui::SetItemTooltip("Founds a strain with this creature's own genes and traits; it and its descendants belong to it.");
        }
        if (!w.subspecies.empty()) {
            strain = strainPick;
            ImGui::SetNextItemWidth(220 * scale);
            if (ImGui::BeginCombo("Strain", w.subspecies[size_t(strain)].name.c_str())) {
                for (size_t i = 0; i < w.subspecies.size(); ++i)
                    if (ImGui::Selectable((w.subspecies[i].name + "##" + std::to_string(i)).c_str(), int(i) == strainPick)) strainPick = int(i), strain = strainPick;
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            ImGui::Checkbox("Also change living members", &applyMembers);
            head = w.subspecies[size_t(strain)].name;
        }
    }
    if (mode == 2) {
        if (kindPick < 0) kindPick = sel ? sel->kind : K_WOLF;
        if (sel && ImGui::IsWindowAppearing()) kindPick = sel->kind;
        kind = kindPick;
        ImGui::SetNextItemWidth(160 * scale);
        if (ImGui::BeginCombo("Species", w.kinds[kind].name)) {
            for (int k = 0; k < K_COUNT; ++k)
                if (ImGui::Selectable(w.kinds[k].name, k == kindPick)) kindPick = k, kind = k;
            ImGui::EndCombo();
        }
        head = w.kinds[kind].name;
    }
    if (mode == 3) head = brush ? "what the Gift and Strip powers hand out" : "nothing picked yet";
    // state of every trait for the target
    int cnt[TR_COUNT] = {};
    int total = 0;
    CTraits cur = 0;
    if (mode == 0 && sel) cur = sel->traits;
    if (mode == 1 && strain >= 0) cur = w.subspecies[size_t(strain)].traits;
    if (mode == 3) cur = brush;
    if (mode == 2) {
        for (const Creature& c : w.cr) {
            if (c.dead || c.kind != kind) continue;
            ++total;
            for (CTraits t = c.traits; t; t &= t - 1) ++cnt[__builtin_ctzll(t)];
        }
        for (int b = 0; b < TR_COUNT; ++b) cur |= (cnt[b] > 0 || (w.kindTraits[size_t(kind)] >> b & 1)) ? 1ull << b : 0;
    }
    const bool usable = (mode == 0 && sel) || (mode == 1 && strain >= 0) || mode == 2 || mode == 3;
    if (usable) ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.45f, 1.f), "%s", head.c_str());
    else ImGui::TextDisabled(mode == 0 ? "Select a creature with Inspect first." : "No strains yet. Select an animal with Inspect and press \"New strain from the selected creature\", or wait: strains branch off by themselves.");
    if (mode == 2) ImGui::SameLine(), ImGui::TextDisabled("%d alive. Clicking changes all of them, and every newborn after.", total);
    if (mode == 3) ImGui::SameLine(), ImGui::TextDisabled("%d picked", __builtin_popcountll(brush));
    // filters
    ImGui::Separator();
    for (int c = 0; c <= TC_COUNT; ++c) {
        if (c) ImGui::SameLine(0, 4 * scale);
        const bool on = cat == c;
        ImGui::PushStyleColor(ImGuiCol_Button, on ? IM_COL32(120, 92, 40, 255) : IM_COL32(40, 46, 60, 255));
        if (ImGui::Button(c ? kTraitCatNames[c - 1] : "All")) cat = c;
        ImGui::PopStyleColor();
    }
    ImGui::SetNextItemWidth(170 * scale);
    ImGui::InputTextWithHint("##search", ICON_SEARCH "  search traits", search, sizeof search);
    ImGui::SameLine();
    ImGui::BeginDisabled(!usable);
    if (ImGui::Button("Clear all")) {
        if (mode == 0 && sel) sel->traits = 0;
        if (mode == 1 && strain >= 0) {
            w.subspecies[size_t(strain)].traits = 0;
            if (applyMembers)
                for (auto& c : w.cr)
                    if (c.sub == strain + 1) c.traits = 0;
        }
        if (mode == 2) {
            w.kindTraits[size_t(kind)] = 0;
            for (auto& c : w.cr)
                if (c.kind == kind) c.traits = 0;
        }
        if (mode == 3) brush = 0;
    }
    ImGui::SameLine();
    if (ImGui::Button(ICON_RANDOM "  Add a random one")) {
        const CTraits t = randomTrait(w.rng);
        if (mode == 0 && sel) sel->traits = addTraits(sel->traits, t);
        if (mode == 1 && strain >= 0) w.subspecies[size_t(strain)].traits = addTraits(w.subspecies[size_t(strain)].traits, t);
        if (mode == 2) {
            w.kindTraits[size_t(kind)] = addTraits(w.kindTraits[size_t(kind)], t);
            for (auto& c : w.cr)
                if (c.kind == kind) c.traits = addTraits(c.traits, t);
        }
        if (mode == 3) brush = addTraits(brush, t);
    }
    ImGui::EndDisabled();
    ImGui::Separator();
    // the cards
    ImGui::BeginChild("cards", {0, 0}, false, ImGuiWindowFlags_HorizontalScrollbar);
    const float avail = ImGui::GetContentRegionAvail().x;
    const int cols = std::max(1, int(avail / (176 * scale)));
    const float cw = (avail - float(cols - 1) * 6 * scale - 4 * scale) / float(cols);
    for (int c = 0; c < TC_COUNT; ++c) {
        if (cat && cat - 1 != c) continue;
        int shown = 0;
        for (int b = 0; b < TR_COUNT; ++b)
            if (kTraits[b].cat == c && matches(kTraits[b].name, kTraits[b].help, search)) ++shown;
        if (!shown) continue;
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kCatCol[c]), "%s", kTraitCatNames[c]);
        int n = 0;
        for (int b = 0; b < TR_COUNT; ++b) {
            if (kTraits[b].cat != c || !matches(kTraits[b].name, kTraits[b].help, search)) continue;
            if (n++ % cols) ImGui::SameLine(0, 6 * scale);
            const int state = mode == 2 ? (cnt[b] == 0 ? ((w.kindTraits[size_t(kind)] >> b & 1) ? 1 : 0) : cnt[b] >= total ? 2 : 1) : (cur >> b & 1) ? 2 : 0;
            char badge[24] = "", nm[64];
            if (mode == 2 && state) std::snprintf(badge, sizeof badge, "%d of %d", cnt[b], total);
            if (card(kTraits[b].name, traitIconName(b, nm, sizeof nm), kTraits[b].name, kTraits[b].rarity, kTraits[b].good, state, cw, scale, mode == 2 && state ? badge : nullptr) && usable) {
                const CTraits bit = 1ull << b;
                if (mode == 0 && sel) sel->traits = (sel->traits & bit) ? (sel->traits & ~bit) : addTraits(sel->traits, bit);
                if (mode == 3) brush = (brush & bit) ? (brush & ~bit) : addTraits(brush, bit);
                if (mode == 1) {
                    Subspecies& sp = w.subspecies[size_t(strain)];
                    const bool remove = sp.traits & bit;
                    sp.traits = remove ? (sp.traits & ~bit) : addTraits(sp.traits, bit);
                    if (applyMembers)
                        for (auto& m : w.cr)
                            if (m.sub == strain + 1) m.traits = remove ? (m.traits & ~bit) : addTraits(m.traits, bit);
                }
                if (mode == 2) {
                    const bool remove = state == 2;
                    CTraits& kt = w.kindTraits[size_t(kind)];
                    kt = remove ? (kt & ~bit) : addTraits(kt, bit);
                    for (auto& m : w.cr)
                        if (m.kind == kind) m.traits = remove ? (m.traits & ~bit) : addTraits(m.traits, bit);
                }
            }
            if (ImGui::IsItemHovered()) traitTip(b);
        }
        ImGui::Spacing();
    }
    ImGui::EndChild();
    ImGui::End();
}

bool drawStrainEditor(World& w, bool& open, float scale, uint32_t selectedId, float& fx, float& fy, uint32_t& pick, bool& wantTraits) {
    static int cur = -1, kindFilter = -1, lastSel = -1;
    if (cur < 0 && std::getenv("DM_STRAIN0") && !w.subspecies.empty()) cur = 0; // test aid: open on the first strain
    static char filter[40] = "", nameBuf[48] = "";
    static int named = -2, dissolveArm = -1;
    bool jump = false;
    wantTraits = false;
    if (!open) return false;
    ImGui::SetNextWindowSize({820 * scale, 540 * scale}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos({300 * scale, 100 * scale}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(ICON_LEAF "  Subspecies editor", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) return ImGui::End(), false;
    Creature* sel = find(w, selectedId);
    if (sel && sel->sub && sel->sub <= w.subspecies.size() && int(selectedId) != lastSel) cur = sel->sub - 1;
    lastSel = int(selectedId);
    if (cur >= int(w.subspecies.size())) cur = -1;
    // left: every strain
    ImGui::BeginChild("strains", {250 * scale, 0}, true, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##f", ICON_SEARCH "  filter", filter, sizeof filter);
    ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo("##kind", kindFilter < 0 ? "Every species" : w.kinds[kindFilter].name)) {
        if (ImGui::Selectable("Every species", kindFilter < 0)) kindFilter = -1;
        for (int k = 0; k < K_COUNT; ++k)
            if (ImGui::Selectable(w.kinds[k].name, kindFilter == k)) kindFilter = k;
        ImGui::EndCombo();
    }
    ImGui::BeginDisabled(!sel);
    if (ImGui::Button(ICON_PLUS_SQ "  New strain from selected", {-1, 0})) {
        if (const int i = w.newStrain(*sel)) cur = i - 1;
    }
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Splits the selected creature off as the founder of a new strain: it keeps its traits and its old strain's genes, which you can then edit.");
    ImGui::Separator();
    ImGui::BeginChild("list", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (size_t i = 0; i < w.subspecies.size(); ++i) {
        const Subspecies& s = w.subspecies[i];
        if ((kindFilter >= 0 && s.kind != kindFilter) || !matches(s.name.c_str(), "", filter)) continue;
        const int members = i < w.subCount.size() ? w.subCount[i] : 0;
        char label[96];
        const int goldN = __builtin_popcount(s.gold & s.genes);
        std::snprintf(label, sizeof label, "      %s  (%d)%s##s%zu", s.name.c_str(), members, goldN ? (std::string("  ") + std::to_string(goldN) + " gold").c_str() : "", i);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable(label, int(i) == cur)) cur = int(i);
        dl->AddRectFilled({p.x + 2 * scale, p.y + 2 * scale}, {p.x + 16 * scale, p.y + 16 * scale}, IM_COL32(s.r, s.g, s.b, 255));
        dl->AddRect({p.x + 2 * scale, p.y + 2 * scale}, {p.x + 16 * scale, p.y + 16 * scale}, IM_COL32(0, 0, 0, 120));
    }
    if (w.subspecies.empty()) ImGui::TextDisabled("No strains yet. They branch off by themselves now and then (the Mutation rate in the Genes tab sets how often), or make one from a creature.");
    ImGui::EndChild();
    ImGui::EndChild();
    ImGui::SameLine();
    // right: the chosen strain
    ImGui::BeginChild("detail", {0, 0}, false, ImGuiWindowFlags_HorizontalScrollbar);
    if (cur < 0) {
        ImGui::TextDisabled("Pick a strain on the left, or select a creature with Inspect.");
    } else {
        Subspecies& sp = w.subspecies[size_t(cur)];
        if (named != cur) std::snprintf(nameBuf, sizeof nameBuf, "%s", sp.name.c_str()), named = cur, dissolveArm = -1;
        const int members = size_t(cur) < w.subCount.size() ? w.subCount[size_t(cur)] : 0;
        ImGui::SetNextItemWidth(220 * scale);
        if (ImGui::InputText("Name", nameBuf, sizeof nameBuf) && *nameBuf) sp.name = nameBuf;
        float col[3] = {float(sp.r) / 255.f, float(sp.g) / 255.f, float(sp.b) / 255.f};
        ImGui::SameLine();
        if (ImGui::ColorEdit3("Colour", col, ImGuiColorEditFlags_NoInputs)) sp.r = uint8_t(col[0] * 255.f + 0.5f), sp.g = uint8_t(col[1] * 255.f + 0.5f), sp.b = uint8_t(col[2] * 255.f + 0.5f);
        ImGui::TextDisabled("A strain of %s  -  %d living member%s", w.kinds[sp.kind].name, members, members == 1 ? "" : "s");
        if (ImGui::Button(ICON_CROSSHAIRS "  Go to a member")) {
            for (const Creature& c : w.cr)
                if (!c.dead && c.sub == cur + 1) {
                    fx = c.x, fy = c.y, pick = c.id, jump = true;
                    break;
                }
        }
        ImGui::SameLine();
        if (ImGui::Button(ICON_FLASK "  Edit its traits")) wantTraits = true;
        ImGui::SetItemTooltip("Opens the Trait editor on this strain: its traits are handed to every newborn.");
        ImGui::SameLine();
        if (ImGui::Button("Give traits to members now")) {
            for (auto& c : w.cr)
                if (c.sub == cur + 1) c.traits = addTraits(c.traits, sp.traits);
        }
        if (ImGui::Button(ICON_RANDOM "  Mutate")) sp.genes = addGenes(sp.genes, randomGene(w.rng, sp.genes));
        ImGui::SetItemTooltip("Adds one random gene, like a mutation at breeding.");
        ImGui::SameLine();
        if (dissolveArm == cur) {
            if (ImGui::Button(ICON_TRASH "  Really dissolve?")) {
                w.removeStrain(cur);
                cur = -1, named = -2, dissolveArm = -1;
                ImGui::EndChild(), ImGui::End();
                return jump;
            }
        } else if (ImGui::Button(ICON_TRASH "  Dissolve")) dissolveArm = cur;
        ImGui::SetItemTooltip("Its members go back to the stock species. Click twice.");
        ImGui::Text("Traits it hands down:");
        ImGui::SameLine();
        if (!traitIconRow(w, sp.traits, scale)) ImGui::TextDisabled("none");
        { // how the strain is made: its kind's way of reproducing, and how often a birth in it founds a branch (the Genes tab's mutation rate)
            const float branch = isFolk(sp.kind) ? 0.f : 0.004f * (w.mutationRate / 0.08f) * (w.rules.mutantBox ? 4.f : 1.f) * (w.rules.geneSpaghetti ? 4.f : 1.f);
            ImGui::TextDisabled("Reproduces by %s  -  %d inherited trait%s  -  %.2f%% of births found a branch", kReproNames[reproModeOf(sp.kind)], __builtin_popcountll(sp.traits), __builtin_popcountll(sp.traits) == 1 ? "" : "s", branch * 100.f);
            ImGui::SetItemTooltip("%s Every newborn takes the strain's traits on top of its parents'. A branch is a new strain with one gene gained or lost.", kReproHelp[reproModeOf(sp.kind)]);
        }
        ImGui::Separator();
        { // selective breeding: bred for sorcery or for intellect, a line grows steadily more gifted
            ImGui::Text("Selective breeding");
            ImGui::SetItemTooltip("Bloodlines grow gifted over the generations. Choose what the strain is bred for: every birth in it may deepen that gift (harder the higher it is). Or set the levels yourself.");
            const bool folk = isFolk(sp.kind);
            if (!folk) ImGui::TextDisabled("Only the peoples cast spells and study: animal strains gain nothing."), ImGui::SetItemTooltip("Humans, elves, dwarves, orcs, magi and the other peoples.");
            static const char* focusNames[] = {"Nothing: the line stays as it is", "Sorcery: births deepen its magic", "Intellect: births sharpen its minds"};
            int fo = std::clamp<int>(sp.focus, 0, 2);
            ImGui::SetNextItemWidth(320 * scale);
            if (ImGui::Combo("Bred for", &fo, focusNames, 3)) sp.focus = uint8_t(fo);
            int sl = sp.sorc, il = sp.intel;
            ImGui::SetNextItemWidth(220 * scale);
            if (ImGui::SliderInt("Sorcery", &sl, 0, 10)) sp.sorc = uint8_t(sl);
            ImGui::SetItemTooltip("Level 1+: members cast spells even without a staff. Spells hit %d%% harder at this level, and the realm gains sorcery research. Level 3 unlocks Curse and Heal, 5 Lightning and Silence, 7 Tornado and Blink.", 12 * sl);
            ImGui::SetNextItemWidth(220 * scale);
            if (ImGui::SliderInt("Intellect", &il, 0, 10)) sp.intel = uint8_t(il);
            ImGui::SetItemTooltip("Members learn war skills %d%% faster, read blows coming (more dodging), and their realm researches discoveries and gains lore faster.", 15 * il);
            if (sp.sorc >= 10 || sp.intel >= 10) ImGui::TextColored(ImVec4(1.f, 0.85f, 0.4f, 1.f), "%s", sp.sorc >= 10 && sp.intel >= 10 ? "A line of archmages and sages." : sp.sorc >= 10 ? "A line of archmages." : "A line of sages.");
        }
        ImGui::Separator();
        { // the chromosome: pick a gene up (from the grid or the unplaced row), drop it on a cell; matching side colours make golden genes
            synergize(sp);
            static int hold = -1; // gene index being carried
            static const char* colName[4] = {"red", "yellow", "green", "blue"};
            static const char* sideName[4] = {"top", "right", "bottom", "left"};
            int gold = 0, weak = 0, placed = 0;
            for (int g = 0; g < GENES; ++g) gold += sp.gold >> g & 1, weak += sp.weak >> g & 1;
            for (uint8_t l : sp.loci) placed += l != 0;
            ImGui::TextDisabled("Chromosome: %d of %d genes placed, %d golden (double bonus), %d weakened (half)", placed, __builtin_popcount(sp.genes), gold, weak);
            ImGui::SetItemTooltip("Each gene has a colour on all four sides. A good gene whose neighbours all match the colour on the touching side turns golden and gives twice its bonus. Next to a harmful gene it gives only half. Pick a gene up by clicking it, then click a cell to drop it (a gene already there swaps places). Right-click a cell to lift its gene out.");
            static const ImU32 nodeCol[4] = {IM_COL32(230, 80, 70, 255), IM_COL32(240, 210, 70, 255), IM_COL32(90, 200, 100, 255), IM_COL32(80, 150, 240, 255)};
            const float cell = 44 * scale, gap = 6 * scale;
            // the unplaced genes: a row of chips; a chip in hand shows a bright frame
            ImGui::TextDisabled("Unplaced:");
            int shown = 0;
            ImDrawList* dl2 = ImGui::GetWindowDrawList();
            for (int g = 0; g < GENES; ++g) {
                if (!(sp.genes >> g & 1)) continue;
                bool used = false;
                for (uint8_t l : sp.loci) used |= l == g + 1;
                if (used) continue;
                ImGui::SameLine(0, 4 * scale);
                const ImVec2 a(ImGui::GetCursorScreenPos());
                ImGui::PushID(1000 + g);
                if (ImGui::InvisibleButton("##chip", {cell * 0.7f, cell * 0.7f})) hold = hold == g ? -1 : g;
                ImGui::PopID();
                char nm[64];
                dl2->AddRectFilled(a, {a.x + cell * 0.7f, a.y + cell * 0.7f}, IM_COL32(28, 32, 42, 255));
                PixelBuildings::instance().drawIcon(dl2, geneIconName(g, nm, sizeof nm), {a.x + cell * 0.35f, a.y + cell * 0.35f}, cell * 0.6f);
                dl2->AddRect(a, {a.x + cell * 0.7f, a.y + cell * 0.7f}, hold == g ? IM_COL32(255, 255, 255, 255) : IM_COL32(74, 80, 98, 255), 0, 0, hold == g ? 2.f : 1.f);
                if (ImGui::IsItemHovered()) geneTip(g);
                ++shown;
            }
            if (!shown) ImGui::SameLine(0, 4 * scale), ImGui::TextDisabled("none");
            const ImVec2 o = ImGui::GetCursorScreenPos();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImGui::Dummy({float(LOCI_W) * (cell + gap), float(LOCI_H) * (cell + gap)});
            for (int y = 0; y < LOCI_H; ++y)
                for (int x = 0; x < LOCI_W; ++x) {
                    const int i = y * LOCI_W + x, g = sp.loci[i] - 1;
                    const ImVec2 a(o.x + float(x) * (cell + gap), o.y + float(y) * (cell + gap)), b(a.x + cell, a.y + cell);
                    const bool gl = g >= 0 && (sp.gold >> g & 1), wk = g >= 0 && (sp.weak >> g & 1);
                    dl->AddRectFilled(a, b, gl ? IM_COL32(70, 58, 24, 255) : wk ? IM_COL32(60, 28, 28, 255) : IM_COL32(28, 32, 42, 255));
                    dl->AddRect(a, b, gl ? IM_COL32(255, 214, 90, 255) : wk ? IM_COL32(220, 90, 80, 255) : IM_COL32(74, 80, 98, 255), 0, 0, gl || wk ? 2.f : 1.f);
                    if (g >= 0) {
                        char nm[64];
                        PixelBuildings::instance().drawIcon(dl, geneIconName(g, nm, sizeof nm), {(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f}, cell - 16 * scale);
                        const float m = cell * 0.5f, sz = 5 * scale;
                        dl->AddRectFilled({a.x + m - sz, a.y}, {a.x + m + sz, a.y + sz}, nodeCol[geneNode(g, SIDE_UP)]);
                        dl->AddRectFilled({b.x - sz, a.y + m - sz}, {b.x, a.y + m + sz}, nodeCol[geneNode(g, SIDE_RIGHT)]);
                        dl->AddRectFilled({a.x + m - sz, b.y - sz}, {a.x + m + sz, b.y}, nodeCol[geneNode(g, SIDE_DOWN)]);
                        dl->AddRectFilled({a.x, a.y + m - sz}, {a.x + sz, a.y + m + sz}, nodeCol[geneNode(g, SIDE_LEFT)]);
                        const int rn = x + 1 < LOCI_W ? sp.loci[i + 1] - 1 : -1, dn = y + 1 < LOCI_H ? sp.loci[i + LOCI_W] - 1 : -1; // match markers in the gaps to the right and below
                        if (rn >= 0) dl->AddRectFilled({b.x + 1, a.y + m - sz * 0.6f}, {b.x + gap - 1, a.y + m + sz * 0.6f}, geneNode(g, SIDE_RIGHT) == geneNode(rn, SIDE_LEFT) ? IM_COL32(120, 230, 140, 255) : IM_COL32(110, 70, 70, 255));
                        if (dn >= 0) dl->AddRectFilled({a.x + m - sz * 0.6f, b.y + 1}, {a.x + m + sz * 0.6f, b.y + gap - 1}, geneNode(g, SIDE_DOWN) == geneNode(dn, SIDE_UP) ? IM_COL32(120, 230, 140, 255) : IM_COL32(110, 70, 70, 255));
                    }
                    if (hold >= 0 && ImGui::IsMouseHoveringRect(a, b)) dl->AddRect(a, b, IM_COL32(255, 255, 255, 200), 0, 0, 2.f);
                    ImGui::SetCursorScreenPos(a);
                    ImGui::PushID(i);
                    if (ImGui::InvisibleButton("##loc", {cell, cell}) ) {
                        if (hold >= 0) { // drop: the gene leaves wherever it was, whatever stood here goes back to the unplaced row
                            for (uint8_t& l : sp.loci) if (l == hold + 1) l = 0;
                            sp.loci[i] = uint8_t(hold + 1);
                            hold = -1;
                        } else if (g >= 0) hold = g, sp.loci[i] = 0; // pick up
                    }
                    if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && g >= 0) sp.loci[i] = 0;
                    if (ImGui::IsItemHovered() && g >= 0) {
                        geneTip(g);
                        ImGui::BeginTooltip();
                        ImGui::Separator();
                        ImGui::TextDisabled("Sides: top %s, right %s, bottom %s, left %s", colName[geneNode(g, SIDE_UP)], colName[geneNode(g, SIDE_RIGHT)], colName[geneNode(g, SIDE_DOWN)], colName[geneNode(g, SIDE_LEFT)]);
                        ImGui::TextColored(gl ? ImVec4(1.f, 0.85f, 0.4f, 1.f) : wk ? ImVec4(1.f, 0.5f, 0.45f, 1.f) : ImVec4(0.8f, 0.8f, 0.85f, 1.f), "%s", gl ? "Golden: its bonus counts double" : wk ? "Weakened: a harmful gene sits beside it" : kGenes[g].good ? "Normal: match the touching colours of every neighbour to turn it golden" : "A harmful gene: it weakens the good genes beside it");
                        (void)sideName;
                        ImGui::EndTooltip();
                    }
                    ImGui::PopID();
                }
            ImGui::SetCursorScreenPos({o.x, o.y + float(LOCI_H) * (cell + gap)});
            if (hold >= 0) ImGui::TextColored(ImVec4(1.f, 0.9f, 0.5f, 1.f), "Carrying: %s. Click a cell to drop it.", kGenes[hold].name);
            if (ImGui::Button(ICON_RANDOM "  Auto-arrange")) { // many random layouts, keep the one with the most golden genes and the fewest weakened
                std::vector<int> have;
                for (int g = 0; g < GENES; ++g)
                    if (sp.genes >> g & 1) have.push_back(g);
                Subspecies best = sp, tryS = sp;
                int bestScore = -1000;
                std::mt19937 rng(uint32_t(cur) * 7919u + uint32_t(have.size()));
                for (int it = 0; it < 6000 && !have.empty(); ++it) {
                    std::fill(std::begin(tryS.loci), std::end(tryS.loci), uint8_t(0));
                    std::vector<int> cells(LOCI);
                    for (int c2 = 0; c2 < LOCI; ++c2) cells[size_t(c2)] = c2;
                    std::shuffle(cells.begin(), cells.end(), rng);
                    for (size_t k = 0; k < have.size() && k < size_t(LOCI); ++k) tryS.loci[cells[k]] = uint8_t(have[k] + 1);
                    synergize(tryS);
                    const int score = 3 * __builtin_popcount(tryS.gold) - 4 * __builtin_popcount(tryS.weak);
                    if (score > bestScore) bestScore = score, best = tryS;
                }
                if (!have.empty()) std::copy(std::begin(best.loci), std::end(best.loci), std::begin(sp.loci));
                hold = -1;
            }
            ImGui::SetItemTooltip("Tries thousands of layouts and keeps the one with the most golden genes and the fewest weakened ones.");
            ImGui::SameLine();
            if (ImGui::Button("Clear the chromosome")) std::fill(std::begin(sp.loci), std::end(sp.loci), uint8_t(0)), hold = -1;
            synergize(sp);
        }
        ImGui::Separator();
        ImGui::TextDisabled("Genes (click to switch on or off; they act on every member at once)");
        const float avail = ImGui::GetContentRegionAvail().x;
        const int cols = std::max(1, int(avail / (176 * scale)));
        const float cw = (avail - float(cols - 1) * 6 * scale - 4 * scale) / float(cols);
        ImGui::BeginChild("genes", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
        for (int c = 0; c < GC_COUNT; ++c) {
            ImGui::TextColored(ImVec4(0.7f, 0.85f, 0.7f, 1.f), "%s", kGeneCatNames[c]);
            int n = 0;
            for (int g = 0; g < GENES; ++g) {
                if (kGenes[g].cat != c) continue;
                if (n++ % cols) ImGui::SameLine(0, 6 * scale);
                char nm[64];
                if (card(kGenes[g].name, geneIconName(g, nm, sizeof nm), kGenes[g].name, kGenes[g].rarity, kGenes[g].good, (sp.genes >> g & 1) ? 2 : 0, cw, scale)) sp.genes = (sp.genes >> g & 1) ? (sp.genes & ~(1u << g)) : addGenes(sp.genes, 1u << g);
                if (ImGui::IsItemHovered()) geneTip(g);
            }
            ImGui::Spacing();
        }
        ImGui::EndChild();
    }
    ImGui::EndChild();
    ImGui::End();
    return jump;
}

} // namespace dm
