#pragma once
// The adventure layer's interface (sim/Adventure.hpp): the Quests and heroes window (board, expeditions, Hall of Heroes, ruins, mysteries), the
// on-map extras (site auras, lights, merchants, party pennants and wagons), the sprite names of the sites, and the toast styling of its chronicle lines.
#include <functional>
#include <string>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

void drawBanner(ImDrawList* dl, ImVec2 p, float cell, const Kingdom& k); // App.cpp: a realm's pennant, 10 x 14 cells

bool advUiOpen(const std::string& names);                  // "quests,parties,heroes,ruins,mysteries" (screenshots): returns true if the window should open; selects that tab
// Draws the window; returns true when a row was clicked, with the place to fly to in (fx, fy).
bool drawAdventureWindow(World& w, bool& open, float scale, float& fx, float& fy);
std::string advBuildingSprite(const World& w, int tile);   // sprite name of the site standing on a tile
void drawAdventureFx(ImDrawList* dl, World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, ImVec2 disp, float time, const float nt[3], float nightAmt);
bool advToast(const std::string& text, const char*& icon, ImU32& col, bool& major); // styling for a chronicle line of this layer

} // namespace dm
