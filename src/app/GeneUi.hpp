#pragma once
// The Trait editor (one creature, a strain, a whole species, or the Gift/Strip brush) and the Subspecies editor, with pixel icons for every trait and gene.
#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

// A trait or gene icon (assets/sprites/i_t_*.png, i_g_*.png from tools/pixel_icons.py) in a rarity-coloured frame.
void drawTraitIcon(ImDrawList* dl, ImVec2 centre, float box, int trait);
void drawGeneIcon(ImDrawList* dl, ImVec2 centre, float box, int gene);
ImU32 rarityColour(int rarity);
// A row of small trait icons for whatever is set in `traits`; hover for names. Returns true if any were drawn.
bool traitIconRow(const World& w, CTraits traits, float scale);
// Trait editor window. target: -1 keep, 0 creature, 1 strain, 2 species, 3 brush; tab -1 keep. brush is the Gift/Strip mask.
void drawCreatureTraitEditor(World& w, bool& open, float scale, uint32_t selected, CTraits& brush, int target = -1, int tab = -1);
// Subspecies editor. Returns true when a member was asked for: the camera goes to (fx, fy) and `pick` is selected. wantTraits is set when the user wants the trait editor on the strain.
bool drawStrainEditor(World& w, bool& open, float scale, uint32_t selected, float& fx, float& fy, uint32_t& pick, bool& wantTraits);

} // namespace dm
