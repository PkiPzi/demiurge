#pragma once
// Clicking a building: its panel (what it is, who owns it, what it does, live numbers), and finding buildings on the map: a village's building list can
// fly the camera to one and flash every building of that kind.
#include <string>
#include <vector>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

struct BuildingInfo {
    std::string name, sprite, what;       // what = a plain sentence or two on its job
    std::vector<std::string> facts;       // live numbers, one per line
};
BuildingInfo describeBuilding(const World& w, int tile);
std::string buildingTypeName(uint8_t bld); // "Windmill", "Skyscraper"...

// The panel for the building on `tile`. Returns 1 when "Show village" was pressed, 2 when "Find more like this" was pressed, 3 when closed, 0 otherwise.
int drawBuildingPanel(World& w, int tile, float scale);

// All tiles of building type `bld` in village `village` (0 = anywhere), nearest to (fromX, fromY) first.
std::vector<int> findBuildings(const World& w, int bld, uint16_t village, float fromX, float fromY);

// The city overview asks for a building to be found by setting this; the app polls it every frame (0 = none).
int& locateRequest();
uint16_t& locateRequestVillage();

} // namespace dm
