#pragma once
// Skyline buildings: tall and civic works beyond the first wave (houses, halls, towers): apartment blocks and skyscrapers, factories, an academy, an
// observatory, banks, airfields and launch pads for the technologists; wizards' towers, alchemists and crystal pylons for the sorcerers; cathedrals,
// monasteries, keeps, colosseums and prisons for the devout and the martial; plus inns, theatres, granaries, sawmills, quarries and aqueducts.
// Placement and effects are in Skyline.cpp; the pixel art is tools/pixel_skyline.py (b_sky_<name>).
#include <cstdint>
#include <vector>

namespace dm {

enum BldSky : uint8_t {
    B_SKY0 = 80,
    B_APARTMENT = 80, B_SKYSCRAPER, B_FACTORY, B_ACADEMY, B_OBSERVATORY, B_GREENHOUSE, B_BANK, B_AIRFIELD, B_LAUNCHPAD,
    B_WIZTOWER, B_ALCHEMIST, B_PYLON, B_CATHEDRAL, B_MONASTERY, B_KEEP, B_COLOSSEUM, B_PRISON, B_LIGHTHOUSE,
    B_INN, B_THEATRE, B_GRANARY, B_SAWMILL, B_QUARRY, B_AQUEDUCT,
    B_FUSION, B_LEYOBELISK, B_ASTRALGATE, B_MOTHERSHIP, B_SEEDVAULT, B_PALACE, B_SKY_END // the level-four and level-five works: one capstone for each branch (ids 104-109, the last free before the spawners)
};
constexpr int SKY_COUNT = B_SKY_END - B_SKY0;
inline bool isSky(uint8_t b) { return b >= B_SKY0 && b < B_SKY_END; }

struct SkyDef {
    const char* name;   // shown in the buildings window
    const char* sprite; // b_sky_<sprite>; a second frame b_sky_<sprite>_1 exists for the ones that animate
    bool animated;
    const char* blurb;  // what it needs and what it does
};
extern const SkyDef kSky[SKY_COUNT];

// God tools that raise a building by hand (the Build tab). Power ids PW_BUILD0 + index into placeables().
constexpr int PW_BUILD0 = 160;
struct Placeable {
    uint8_t bld;
    const char* name;
    const char* sprite; // the building's own picture, also the tool's icon
    const char* help;
};
const std::vector<Placeable>& placeables();

} // namespace dm
