#include "app/GearUi.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>

#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"
#include "app/PxDraw.hpp"

namespace dm {
namespace {
const ImU32 kQualU32[Q_COUNT] = {IM_COL32(184, 190, 200, 255), IM_COL32(115, 217, 128, 255), IM_COL32(102, 166, 255, 255), IM_COL32(191, 128, 255, 255), IM_COL32(255, 158, 51, 255)};
ImVec4 qv(int q) { return ImGui::ColorConvertU32ToFloat4(kQualU32[std::clamp(q, 0, Q_COUNT - 1)]); }
const char* const kSlotKey[SL_COUNT] = {"weapon", "armor", "helm", "boots", "ring", "amulet"};
const char* const kDocKey[DO_COUNT] = {"martial", "tech", "arcane", "alien"};

const Notable* noteFor(const World& w, int slot, int item, int q, uint16_t seed) {
    for (const Notable& n : w.gs.notables)
        if (n.slot == slot && n.item == item && n.q == q && n.seed == seed) return &n;
    return nullptr;
}

// Everything worth saying about one item, as a tooltip.
void itemTip(const World& w, const Creature* c, int slot, int item, int q, uint16_t seed, int rune) {
    ImGui::BeginTooltip();
    if (!item) {
        ImGui::TextDisabled("%s: empty", kSlotNames[slot]);
        ImGui::EndTooltip();
        return;
    }
    ImGui::TextColored(qv(q), "%s", gearLabel(slot, item, q, seed, rune).c_str());
    ImGui::TextDisabled("%s %s, %s quality, tier %d", kDoctrineNames[itemDoctrine(item)], kSlotNames[slot], kQualityNames[std::clamp(q, 0, Q_COUNT - 1)], itemTier(item) + 1);
    if (slot == SL_WEAPON) ImGui::Text("Hits x%.2f, reach %.1f tiles", double(weaponPower(item, q)), double(weaponRange(item)));
    else if (slot == SL_ARMOR) ImGui::Text("Turns aside %.0f%% of the damage", double(armorGuard(item, q)) * 100.0);
    else ImGui::Text("%s", gearEffectText(slot, item, q).c_str());
    if (c && c->wear[slot]) ImGui::TextColored(c->wear[slot] > 60 ? ImVec4(1, 0.5f, 0.4f, 1) : ImVec4(0.9f, 0.8f, 0.5f, 1), "Worn: %d%% (works at x%.2f; a workshop can mend it)", int(c->wear[slot]), double(condMul(*c, slot)));
    if (c && rune && slot == SL_WEAPON) ImGui::TextWrapped("%s", kRuneWeaponHelp[rune]);
    if (c && rune && slot == SL_ARMOR) ImGui::TextWrapped("%s", kRuneArmorHelp[rune]);
    if (c && !w.canUse(*c, item)) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "%s", itemDoctrine(item) == DO_ARCANE ? "Needs a calling or a quick mind (55+)" : "Needs a quick mind (40+)");
    if (const Notable* n = noteFor(w, slot, item, q, seed)) {
        ImGui::Separator();
        const size_t from = n->notes.size() > 6 ? n->notes.size() - 6 : 0;
        if (from) ImGui::TextDisabled("...");
        for (size_t i = from; i < n->notes.size(); ++i) ImGui::TextWrapped("%s.", n->notes[i].c_str());
    }
    ImGui::EndTooltip();
}
} // namespace

std::string gearIconName(int slot, int item) {
    if (!item) return std::string("i_slot_") + kSlotKey[std::clamp(slot, 0, SL_COUNT - 1)];
    return std::string("i_it_") + kSlotKey[std::clamp(slot, 0, SL_COUNT - 1)] + "_" + std::to_string(itemDoctrine(item)) + "_" + std::to_string(itemTier(item));
}

ImU32 drawGearIcon(ImDrawList* dl, int slot, int item, int q, ImVec2 centre, float box) {
    PixelBuildings::instance().drawIcon(dl, gearIconName(slot, item), centre, box);
    return kQualU32[std::clamp(item ? q : 0, 0, Q_COUNT - 1)];
}

void drawPaperDoll(World& w, Creature& c, float scale) {
    static const int col[SL_COUNT] = {0, 1, 1, 1, 2, 0}, row[SL_COUNT] = {2, 1, 0, 2, 1, 1};
    const float cell = 44 * scale, gap = 4 * scale;
    const ImVec2 o = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::Dummy({3 * cell + 2 * gap, 3 * cell + 2 * gap});
    for (int s = 0; s < SL_COUNT; ++s) {
        const ImVec2 a(o.x + float(col[s]) * (cell + gap), o.y + float(row[s]) * (cell + gap)), b(a.x + cell, a.y + cell);
        const int item = itemOf(c, s), q = qualOf(c, s);
        dl->AddRectFilled(a, b, IM_COL32(26, 28, 36, 230));
        const ImU32 qc = drawGearIcon(dl, s, item, q, {(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f}, cell - 8 * scale);
        dl->AddRect(a, b, item ? qc : IM_COL32(70, 74, 88, 255), 0.f, 0, item ? 2.f : 1.f);
        if (item && c.wear[s]) { // condition: a bar along the top edge, green when sound and red when about to break
            const float f = 1.f - float(c.wear[s]) / 100.f;
            dl->AddRectFilled({a.x + 3 * scale, a.y + 3 * scale}, {b.x - 3 * scale, a.y + 6 * scale}, IM_COL32(20, 20, 26, 220));
            dl->AddRectFilled({a.x + 3 * scale, a.y + 3 * scale}, {a.x + 3 * scale + (cell - 6 * scale) * f, a.y + 6 * scale}, f > 0.6f ? IM_COL32(110, 200, 100, 255) : f > 0.3f ? IM_COL32(230, 190, 70, 255) : IM_COL32(220, 80, 70, 255));
        }
        if (item) // tier pips along the bottom edge
            for (int t = 0; t <= itemTier(item); ++t) dl->AddRectFilled({a.x + 4 * scale + float(t) * 5 * scale, b.y - 6 * scale}, {a.x + 7 * scale + float(t) * 5 * scale, b.y - 3 * scale}, qc);
        if (ImGui::IsMouseHoveringRect(a, b)) itemTip(w, &c, s, item, q, seedOf(c, s), s == SL_WEAPON ? c.rune : s == SL_ARMOR ? c.arune : 0);
    }
    const ImVec2 sa(o.x + 2 * (cell + gap), o.y + 2 * (cell + gap)); // the spare corner: the sum of what the trinkets give
    std::string sum;
    for (int f = GF_SPEED; f < GF_COUNT; ++f)
        if (const float m = w.gearMod(c, f); m > 0.f) sum += (sum.empty() ? "" : "\n") + gearFxText(f, m);
    if (const float g = w.guardOf(c); g > 0.f) sum = (sum.empty() ? "" : sum + "\n") + gearFxText(GF_GUARD, g);
    dl->AddText({sa.x + 2 * scale, sa.y}, IM_COL32(200, 204, 216, 255), sum.empty() ? "" : sum.c_str());
    if (ImGui::TreeNode("Edit trinkets")) {
        for (int s = SL_HELM; s < SL_COUNT; ++s) {
            std::string list = "Nothing";
            list.push_back('\0');
            for (int i = 1; i <= NITEMS; ++i) list += gearBaseName(s, i), list.push_back('\0');
            int idx = itemOf(c, s), qi = qualOf(c, s);
            ImGui::SetNextItemWidth(150 * scale);
            if (ImGui::Combo(kSlotNames[s], &idx, list.c_str())) itemRef(c, s) = uint8_t(idx), seedRef(c, s) = uint16_t(c.id * (13u + uint32_t(s)));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(90 * scale);
            if (ImGui::Combo((std::string("##q") + kSlotKey[s]).c_str(), &qi, kQualityNames, Q_COUNT)) qualRef(c, s) = uint8_t(qi);
        }
        ImGui::TreePop();
    }
}

void drawVillageGear(World& w, const Village& v, float scale) {
    if (v.id >= w.gs.vg.size()) return;
    const VGear& g = w.gs.vg[v.id];
    ImGui::Text("Workshops %d   craftsmen %d   made %u", g.shops, g.crafters, g.crafted);
    ImGui::SetItemTooltip("Towns raise workshops. Craftsmen turn stone, wood and rare metal into helmets, boots, rings, amulets, weapons and armour, one order at a time.");
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float box = 22 * scale;
    auto rowOf = [&](const char* label, auto&& get, size_t n) {
        ImGui::TextDisabled("%s", label);
        for (size_t i = 0; i < n; ++i) {
            ImGui::SameLine(0, 3 * scale);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::Dummy({box, box});
            int slot, item, q;
            uint16_t seed;
            get(i, slot, item, q, seed);
            const ImU32 qc = drawGearIcon(dl, slot, item, q, {p.x + box * 0.5f, p.y + box * 0.5f}, box);
            dl->AddRect(p, {p.x + box, p.y + box}, qc);
            if (ImGui::IsItemHovered()) itemTip(w, nullptr, slot, item, q, seed, 0);
        }
    };
    if (!g.queue.empty()) rowOf("Queue", [&](size_t i, int& s, int& it, int& q, uint16_t& sd) { s = g.queue[i].slot, it = g.queue[i].item, q = 0, sd = 0; }, g.queue.size());
    if (!g.stock.empty()) rowOf("Stock", [&](size_t i, int& s, int& it, int& q, uint16_t& sd) { s = g.stock[i].slot, it = g.stock[i].item, q = g.stock[i].q, sd = g.stock[i].seed; }, std::min<size_t>(g.stock.size(), 8));
}

bool drawArmoury(World& w, bool& open, float scale, ArmouryState& st, float& fx, float& fy) {
    if (!open) return false;
    bool go = false;
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos({io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.45f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({900 * scale, 560 * scale}, ImGuiCond_Appearing);
    if (!ImGui::Begin(ICON_CROSSHAIRS "  Armoury", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) {
        ImGui::End();
        return false;
    }
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (ImGui::BeginTabBar("armtabs")) {
        if (ImGui::BeginTabItem("Notable items")) {
            ImGui::SetNextItemWidth(120 * scale);
            ImGui::Combo("Quality", &st.minQ, "Common+\0Fine+\0Rare+\0Epic+\0Legendary\0");
            ImGui::SameLine(), ImGui::SetNextItemWidth(120 * scale);
            ImGui::Combo("Slot", &st.slot, "All\0Weapon\0Armour\0Helmet\0Boots\0Ring\0Amulet\0");
            ImGui::SameLine(), ImGui::Checkbox("Carried only", &st.living);
            std::unordered_map<uint32_t, const Creature*> holders;
            for (const Creature& c : w.cr)
                if (!c.dead && isFolk(c.kind))
                    for (int s = 0; s < SL_COUNT; ++s)
                        if (qualOf(c, s) >= Q_EPIC && itemOf(c, s)) { holders[c.id] = &c; break; }
            std::vector<int> rows;
            for (size_t i = 0; i < w.gs.notables.size(); ++i) {
                const Notable& n = w.gs.notables[i];
                if (n.q < st.minQ || (st.slot > 0 && n.slot != st.slot - 1)) continue;
                if (st.living && !(n.state == 0 && holders.count(n.holder))) continue;
                rows.push_back(int(i));
            }
            std::stable_sort(rows.begin(), rows.end(), [&](int a, int b) { return w.gs.notables[size_t(a)].q != w.gs.notables[size_t(b)].q ? w.gs.notables[size_t(a)].q > w.gs.notables[size_t(b)].q : w.gs.notables[size_t(a)].made > w.gs.notables[size_t(b)].made; });
            ImGui::TextDisabled("%zu of %zu great items", rows.size(), w.gs.notables.size());
            const float listH = ImGui::GetContentRegionAvail().y * 0.55f;
            if (ImGui::BeginTable("notables", 4, ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit, {0, listH})) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Item", 0, 340 * scale), ImGui::TableSetupColumn("Slot", 0, 80 * scale), ImGui::TableSetupColumn("Now", 0, 280 * scale), ImGui::TableSetupColumn("Made", 0, 60 * scale);
                ImGui::TableHeadersRow();
                for (int i : rows) {
                    const Notable& n = w.gs.notables[size_t(i)];
                    ImGui::TableNextRow(), ImGui::TableNextColumn();
                    const ImVec2 p = ImGui::GetCursorScreenPos();
                    const float rh = ImGui::GetTextLineHeight();
                    drawGearIcon(ImGui::GetWindowDrawList(), n.slot, n.item, n.q, {p.x + rh * 0.6f, p.y + rh * 0.5f}, rh * 1.2f);
                    ImGui::Dummy({rh * 1.3f, 0}), ImGui::SameLine(0, 2);
                    ImGui::PushStyleColor(ImGuiCol_Text, kQualU32[n.q]);
                    if (ImGui::Selectable((gearLabel(n.slot, n.item, n.q, n.seed) + "##n" + std::to_string(i)).c_str(), st.sel == i, ImGuiSelectableFlags_SpanAllColumns)) st.sel = i;
                    ImGui::PopStyleColor();
                    ImGui::TableNextColumn(), ImGui::TextUnformatted(kSlotNames[n.slot]);
                    ImGui::TableNextColumn();
                    auto h = holders.find(n.holder);
                    if (n.state == 0 && h != holders.end()) ImGui::Text("carried by %s", w.nameOf(*h->second).c_str());
                    else if (n.state == 1) ImGui::TextDisabled("lying on the ground");
                    else if (n.state == 2) ImGui::TextDisabled("kept in store");
                    else ImGui::TextDisabled(n.state == 3 ? "lost" : "carrier gone");
                    ImGui::TableNextColumn(), ImGui::Text("y%lld", (long long)(n.made / YEAR));
                }
                ImGui::EndTable();
            }
            if (st.sel >= 0 && size_t(st.sel) < w.gs.notables.size()) {
                const Notable& n = w.gs.notables[size_t(st.sel)];
                ImGui::Separator();
                const ImVec2 p = ImGui::GetCursorScreenPos();
                drawGearIcon(dl, n.slot, n.item, n.q, {p.x + 24 * scale, p.y + 24 * scale}, 48 * scale);
                ImGui::Dummy({56 * scale, 48 * scale}), ImGui::SameLine();
                ImGui::BeginGroup();
                ImGui::TextColored(qv(n.q), "%s", gearLabel(n.slot, n.item, n.q, n.seed).c_str());
                ImGui::TextDisabled("%s %s, %s", kDoctrineNames[itemDoctrine(n.item)], kSlotNames[n.slot], kQualityNames[n.q]);
                if (n.slot == SL_WEAPON) ImGui::Text("Hits x%.2f", double(weaponPower(n.item, n.q)));
                else if (n.slot == SL_ARMOR) ImGui::Text("Turns aside %.0f%% of the damage", double(armorGuard(n.item, n.q)) * 100.0);
                else ImGui::Text("%s", gearEffectText(n.slot, n.item, n.q).c_str());
                ImGui::EndGroup();
                float tx = -1, ty = -1;
                auto h = holders.find(n.holder);
                if (n.state == 0 && h != holders.end()) tx = h->second->x, ty = h->second->y;
                else if (n.state == 1)
                    for (const Loot& l : w.gs.loot)
                        if (l.slot == n.slot && l.item == n.item && l.q == n.q && l.seed == n.seed) { tx = l.x, ty = l.y; break; }
                if (tx >= 0) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Go there")) fx = tx, fy = ty, go = true;
                }
                if (ImGui::BeginChild("hist", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar)) {
                    for (const std::string& line : n.notes) ImGui::TextWrapped(ICON_HISTORY "  %s.", line.c_str());
                }
                ImGui::EndChild();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Workshops")) {
            if (ImGui::BeginTable("shops", 7, ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit, {0, ImGui::GetContentRegionAvail().y - 70 * scale})) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Village", 0, 130 * scale), ImGui::TableSetupColumn("Realm", 0, 150 * scale), ImGui::TableSetupColumn("Shops", 0, 44 * scale), ImGui::TableSetupColumn("Crew", 0, 44 * scale),
                    ImGui::TableSetupColumn("Made", 0, 50 * scale), ImGui::TableSetupColumn("Queue", 0, 130 * scale), ImGui::TableSetupColumn("Stock", 0, 220 * scale);
                ImGui::TableHeadersRow();
                const float box = 20 * scale;
                for (const Village& v : w.villages) {
                    if (!v.alive || v.id >= w.gs.vg.size() || (!w.gs.vg[v.id].shops && w.gs.vg[v.id].stock.empty())) continue;
                    const VGear& g = w.gs.vg[v.id];
                    ImGui::TableNextRow(), ImGui::TableNextColumn();
                    if (ImGui::Selectable((v.name + "##s" + std::to_string(v.id)).c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) fx = float(v.x), fy = float(v.y), go = true, st.orderVillage = v.id;
                    ImGui::TableNextColumn(), ImGui::TextUnformatted(w.kingdoms[v.kingdom - 1].name.c_str());
                    ImGui::TableNextColumn(), ImGui::Text("%d", g.shops);
                    ImGui::TableNextColumn(), ImGui::Text("%d", g.crafters);
                    ImGui::TableNextColumn(), ImGui::Text("%u", g.crafted);
                    for (int which = 0; which < 2; ++which) {
                        ImGui::TableNextColumn();
                        const size_t n = which ? std::min<size_t>(g.stock.size(), 9) : g.queue.size();
                        for (size_t i = 0; i < n; ++i) {
                            if (i) ImGui::SameLine(0, 2);
                            const ImVec2 p = ImGui::GetCursorScreenPos();
                            ImGui::Dummy({box, box});
                            const int slot = which ? g.stock[i].slot : g.queue[i].slot, item = which ? g.stock[i].item : g.queue[i].item, q = which ? g.stock[i].q : 0;
                            ImDrawList* tdl = ImGui::GetWindowDrawList(); // the table clips its own list
                            const ImU32 qc = drawGearIcon(tdl, slot, item, q, {p.x + box * 0.5f, p.y + box * 0.5f}, box);
                            tdl->AddRect(p, {p.x + box, p.y + box}, qc);
                            if (ImGui::IsItemHovered()) itemTip(w, nullptr, slot, item, q, which ? g.stock[i].seed : 0, 0);
                        }
                    }
                }
                ImGui::EndTable();
            }
            ImGui::SeparatorText("Commission an order");
            std::vector<int> vids;
            std::string vl;
            for (const Village& v : w.villages)
                if (v.alive && v.id < w.gs.vg.size() && w.gs.vg[v.id].shops) vids.push_back(v.id), vl += v.name + '\0';
            if (vids.empty()) ImGui::TextDisabled("No village has a workshop yet; towns raise them once their realm has bronze.");
            else {
                int vi = int(std::find(vids.begin(), vids.end(), st.orderVillage) - vids.begin());
                if (vi >= int(vids.size())) vi = 0;
                ImGui::SetNextItemWidth(130 * scale), ImGui::Combo("##ov", &vi, vl.c_str());
                st.orderVillage = vids[size_t(vi)];
                ImGui::SameLine(), ImGui::SetNextItemWidth(100 * scale), ImGui::Combo("##os", &st.orderSlot, "Weapon\0Armour\0Helmet\0Boots\0Ring\0Amulet\0");
                ImGui::SameLine(), ImGui::SetNextItemWidth(100 * scale), ImGui::Combo("##od", &st.orderDoc, "Martial\0Technology\0Sorcery\0Alien\0");
                ImGui::SameLine(), ImGui::SetNextItemWidth(70 * scale), ImGui::Combo("##ot", &st.orderTier, "Tier 1\0Tier 2\0Tier 3\0Tier 4\0Tier 5\0");
                ImGui::SameLine();
                VGear& g = w.gs.vg[size_t(st.orderVillage)];
                if (ImGui::Button("Add order") && g.queue.size() < 8) g.queue.push_back({uint8_t(st.orderSlot), uint8_t(1 + st.orderDoc * ITIERS + st.orderTier)});
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Worn and loot")) {
            int worn[SL_COUNT][Q_COUNT] = {};
            for (const Creature& c : w.cr)
                if (!c.dead && isFolk(c.kind))
                    for (int s = 0; s < SL_COUNT; ++s)
                        if (itemOf(c, s)) ++worn[s][std::clamp<int>(qualOf(c, s), 0, Q_COUNT - 1)];
            if (ImGui::BeginTable("worn", 2 + Q_COUNT, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
                ImGui::TableSetupColumn("Slot", 0, 100 * scale), ImGui::TableSetupColumn("All", 0, 60 * scale);
                for (int q = 0; q < Q_COUNT; ++q) ImGui::TableSetupColumn(kQualityNames[q], 0, 80 * scale);
                ImGui::TableHeadersRow();
                for (int s = 0; s < SL_COUNT; ++s) {
                    ImGui::TableNextRow(), ImGui::TableNextColumn(), ImGui::TextUnformatted(kSlotNames[s]);
                    int all = 0;
                    for (int q = 0; q < Q_COUNT; ++q) all += worn[s][q];
                    ImGui::TableNextColumn(), ImGui::Text("%d", all);
                    for (int q = 0; q < Q_COUNT; ++q) ImGui::TableNextColumn(), ImGui::TextColored(qv(q), "%d", worn[s][q]);
                }
                ImGui::EndTable();
            }
            ImGui::Spacing();
            ImGui::Text("Loot piles on the ground: %zu", w.gs.loot.size());
            ImGui::Text("Crafted %d   dropped by the fallen %d   picked up %d   carried by caravans %d   scrapped %d", w.gs.crafted, w.gs.dropped, w.gs.looted, w.gs.traded, w.gs.scrapped);
            ImGui::TextDisabled("Piles left alone for six years rust away. Anyone who can use an item and would gain by it takes it; Loot drop and Relic rain (Powers) scatter more.");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
    return go;
}

void drawLootPiles(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, float time, ImVec2 disp) {
    PixelBuildings& pb = PixelBuildings::instance();
    for (const Loot& l : w.gs.loot) {
        const ImVec2 p = toScreen(l.x, l.y);
        if (p.x < -40 || p.y < -40 || p.x > disp.x + 40 || p.y > disp.y + 40) continue;
        const bool great = l.q >= Q_EPIC;
        if (zoom < 5.f) { // zoomed out: a dot in the quality colour
            px::disc(dl, p, std::max(1.5f, zoom * 0.3f), kQualU32[l.q]);
            continue;
        }
        const float box = std::max(zoom * 0.9f, 12.f);
        if (great) px::disc(dl, {p.x, p.y - box * 0.3f}, box * (0.55f + 0.12f * std::sin(time * 3.f + l.x)), (kQualU32[l.q] & 0x00FFFFFF) | (50u << IM_COL32_A_SHIFT));
        px::ellipse(dl, {p.x, p.y + box * 0.1f}, {box * 0.38f, box * 0.12f}, IM_COL32(0, 0, 0, 60));
        pb.drawIcon(dl, great ? "i_loot_pile_great" : "i_loot_pile", {p.x, p.y - box * 0.3f}, box);
        if (zoom >= 14.f) pb.drawIcon(dl, gearIconName(l.slot, l.item), {p.x, p.y - box * 1.0f}, box * 0.6f); // close in, the item itself floats above the pile
    }
}

} // namespace dm
