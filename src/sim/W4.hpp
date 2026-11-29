// Worker 4: world, nature, ages and disasters (W4.cpp). Ids owned here: powers 240-244, building 150 (Tumor), biomes 14 (creep) and 15 (enchanted ground).
#pragma once
#include "sim/World.hpp"

namespace dm {

constexpr Power P_WILDFIRE = Power(240), P_HURRICANE = Power(241), P_HEALLAND = Power(242), P_GROWLAKE = Power(243), P_TUMOR = Power(244);
constexpr uint8_t B_TUMOR = 150;                    // a mound of flesh: breeds mutants and leaves creep ground around it (sprite b_x150)
constexpr uint8_t BIO_CREEP = 14, BIO_ENCHANTED = 15; // the biome ids (4 bits: 14 and 15 are the last two)

enum W4Disaster { WD_HEATWAVE, WD_TORNADOES, WD_QUAKE, WD_HURRICANE, WD_LOCUSTS, WD_WILDFIRE, WD_TUMOR, WD_COUNT };
extern const char* const kW4DisasterNames[WD_COUNT];

void w4Step(World& w);                                  // called once per tick from World::step
bool w4Disaster(World& w, int kind, bool force = false); // kind -1 = pick by the age and the dice; force skips the size gates (a test aid). True if it struck.
bool w4RaiseTumor(World& w, int x, int y);
void w4Hurricane(World& w, float x, float y, float tx, float ty); // a great rain cloud with twisters in it, heading from (x, y) toward (tx, ty)
void w4Bolt(World& w, int x, int y);                    // a storm's bolt: it prefers a tall building within a few tiles
void w4PaintBiome(World& w, int cx, int cy, int r, uint8_t biome, float chance); // land tiles of a disc (never over water, lava or peaks)

} // namespace dm
