#pragma once
// The People window: a browsable gallery of the world's notable individuals (rulers, heroes, sorcerers, champions, scholars, elders, troubled souls)
// with portraits, roles, skills and traits. Click a card to select the person and fly to them.
#include <cstdint>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

// Returns true when a card was clicked: `pick` is the creature id and (fx, fy) where they stand.
bool drawPeopleWindow(World& w, bool& open, float scale, uint32_t selected, uint32_t& pick, float& fx, float& fy);

} // namespace dm
