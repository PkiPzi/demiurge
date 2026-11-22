#pragma once
// The Faiths and cultures window (faiths, cultures, festival calendar, library catalogue) and the procedural pixel emblems it draws.
#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

// A faith's symbol: a 12x12 pixel disc-or-shield (shape and colour from its creed) with a mirrored rune made from its id.
void drawFaithEmblem(ImDrawList* dl, ImVec2 p, float cell, const Religion& r, uint16_t id);
// A culture's symbol: a 12x12 rune tablet in the culture's colours, with writing made from its name.
void drawCultureEmblem(ImDrawList* dl, ImVec2 p, float cell, const Culture& c, uint16_t id);
// Draws the window; returns true when a row was clicked, with the place to fly to in (fx, fy).
bool drawFaithsWindow(const World& w, bool& open, float scale, int& tab, float& fx, float& fy);

} // namespace dm
