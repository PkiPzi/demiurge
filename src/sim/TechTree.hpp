#pragma once
// A technology tree per realm: thirty discoveries in six branches, five levels deep in each. A realm's villages add research points every step (libraries, academies and
// numbers help); the realm works on one discovery at a time, chosen by its people's leanings or by the gods, and each gives a lasting bonus.
#include <cstdint>

namespace dm {

enum TechBranch : uint8_t { BR_FARM, BR_CRAFT, BR_SEA, BR_WAR, BR_LORE, BR_ARCANE, BRANCHES };
enum TechId : uint8_t {
    TC_IRRIGATION, TC_ROTATION, TC_MASONRY, TC_ENGINEERING, TC_PAVING, TC_SEAFARING, TC_SHIPWRIGHTS, TC_NAVIGATION, TC_BRONZE, TC_IRON, TC_TACTICS,
    TC_WRITING, TC_MEDICINE, TC_CURRENCY, TC_PHILOSOPHY, TC_RUNES, TC_WARDING, TC_HIGHMAGIC, TC_HORSEMANSHIP,
    TC_TERRACING, TC_COMPOST, TC_SEEDBREEDING, TC_ARCHITECTURE, TC_MECHANICS, TC_CARTOGRAPHY, TC_NAVALDOCTRINE, TC_CONSCRIPTION, TC_PRINTING, TC_LEYLINES, TC_ASTRAL, TECHS
};
struct TechDef {
    const char* name;
    uint8_t branch;
    int8_t pre;       // the discovery it builds on, -1 = none
    uint16_t cost;    // research points
    const char* effect;
};
extern const TechDef kTech[TECHS];
extern const char* const kBranchNames[BRANCHES];
constexpr int8_t kNoResearch = -1;

} // namespace dm
