#pragma once
// Ships on the map (boats, wrecks, whirlpools) and the Fleet window. Free functions so App.cpp only needs two calls.
#include <functional>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

// Draws wrecks, whirlpools and boats; nt = the night/winter colour multiplier the rest of the map uses.
void drawSeaLife(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, ImVec2 disp, float time, const float nt[3]);
// The window body: every boat with its pixel icon, port, task and hull. Returns true if a row was clicked (x, y = where the boat is).
bool fleetTable(const World& w, float scale, float& x, float& y);

} // namespace dm
