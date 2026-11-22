#pragma once
// The Trait Editor window: pick a realm, culture, clan or faith and add or remove its traits (rarity colours, tooltips, search, category filter, Whisper).
#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

struct TraitEditorState {
    int tab = 0;                    // TraitSet shown; set to a value >= 0 in `want` to jump there once
    int want = -1;
    uint16_t sel[TS_COUNT] = {};    // selected realm / culture / clan / faith (1-based)
    char search[40] = "";
    int cat = -1;                   // category filter, -1 = all
};
ImU32 rarityColor(int rarity);
// Draws the window; returns true when a "fly to" button was pressed, with the place in (fx, fy).
bool drawTraitEditor(World& w, bool& open, float scale, TraitEditorState& st, float& fx, float& fy);

} // namespace dm
