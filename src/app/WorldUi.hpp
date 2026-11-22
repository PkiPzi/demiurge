#pragma once
// The interface and on-map drawing for the world and civilisation features (sim/Extras.hpp): weather, plagues, armies, realm history, city
// overview, world info, cataclysms, lovers and captains, save-slot thumbnails. App.cpp only needs the calls below.
#include <functional>
#include <string>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

struct WorldTools { bool fill = false, mirrorX = false, mirrorY = false; }; // map editing modes for the terrain brushes
WorldTools& worldTools();

void worldUiOpen(const std::string& names);               // "plague,armies,history,city,info": opens those windows (for screenshots)
void worldTabUi(World& w, float scale);                   // the buttons and toggles in the World tab
// Draws every open window. selVillage = the village the player has selected (for the city overview). Returns true if a row asked the camera to fly to (x, y).
bool worldWindows(World& w, float scale, uint16_t selVillage, float& x, float& y);
void openCity(); // from the village panel

// Weather and cataclysms over the map, and lovers, captains and damaged walls on it. toScreen maps tile to screen pixels.
void drawWorldFx(ImDrawList* dl, const World& w, const std::function<ImVec2(float, float)>& toScreen, float zoom, ImVec2 disp, float time, const float nt[3], float nightAmt);
std::string worldBuildingSprite(const World& w, int tile); // sprite name for the wall, gate and infirmary tiles

void writeThumb(const World& w, const std::string& savePath);        // beside a save: a small picture of the map
ImTextureID slotThumb(const std::string& savePath, ImVec2& size);    // 0 if the slot has no picture

} // namespace dm
