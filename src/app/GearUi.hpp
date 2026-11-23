#pragma once
// Equipment UI: the paper doll in the inspector, the Armoury window (notable items with their histories, workshops and queues, loot), the village gear lines and
// the loot piles drawn on the map. Item icons are assets/sprites/i_it_<slot>_<doctrine>_<tier>.png (tools/pixel_items.py).
#include <functional>
#include <string>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

struct ArmouryState {
    int tab = 0;
    int minQ = Q_EPIC;      // quality filter for the notable list
    int slot = 0;           // slot filter: 0 = all, then one per slot
    bool living = false;    // only items somebody carries
    int sel = -1;           // selected notable (index into World::gs.notables)
    int orderVillage = 0, orderSlot = 2, orderDoc = 0, orderTier = 0; // the commission form
};
std::string gearIconName(int slot, int item);
// Draws an item icon centred in a box; an empty slot draws its silhouette. Returns the quality colour.
ImU32 drawGearIcon(ImDrawList* dl, int slot, int item, int q, ImVec2 centre, float box);
void drawPaperDoll(World& w, Creature& c, float scale);
void drawVillageGear(World& w, const Village& v, float scale);
// Returns true when a "go to" button was pressed, with the place in (fx, fy).
bool drawArmoury(World& w, bool& open, float scale, ArmouryState& st, float& fx, float& fy);
void drawLootPiles(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, float time, ImVec2 disp);

} // namespace dm
