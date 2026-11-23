#pragma once
#include "sim/World.hpp"

namespace dm {
// The technology window: pick a realm, see its six branches, click a discovery to research it next, shift-click to grant it (and what it needs) outright.
void drawTechWindow(World& w, bool& open, float scale, uint16_t& pick, uint16_t hint);
}
