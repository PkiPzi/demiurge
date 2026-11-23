#pragma once
#include <functional>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {
// On the map: a pulsing ring, two realm banners and a "12 v 9" badge over every live battle.
void drawBattleMarkers(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, float time, ImVec2 disp);
// The Battles window: every live fight with its two sides; click one to fly there. `watch` turns on the follow-the-war camera. Returns true when a row was clicked.
bool drawBattleWindow(const World& w, bool& open, float scale, bool& watch, float& fx, float& fy);
}
