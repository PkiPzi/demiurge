#pragma once
// Creature traits (64 bits, inherited and editable per creature, strain or species) and strain genes (32 bits, shared by a whole subspecies).
// Both are data tables of multipliers plus a few bit tests in the simulation; see Traits.cpp for the numbers and World.cpp / Beasts.cpp / Civ.cpp for the specials.
#include <cstdint>

#include "core/Random.hpp"
#include "sim/Traits.hpp" // TraitRarity (R_COMMON..R_LEGEND) is shared with the realm, culture, clan and faith catalogue

namespace dm {

using CTraits = uint64_t;

// Bits 0-15 are the original sixteen (their values are unchanged); 16-63 are the wider set.
enum Trait : uint64_t {
    TR_STRONG = 1ull << 0, TR_SWIFT = 1ull << 1, TR_HARDY = 1ull << 2, TR_GIANT = 1ull << 3, TR_ANCIENT = 1ull << 4, TR_FIREPROOF = 1ull << 5, TR_IMMUNE = 1ull << 6,
    TR_FIERCE = 1ull << 7, TR_GENTLE = 1ull << 8, TR_FRAIL = 1ull << 9, TR_SLOW = 1ull << 10, TR_GLUTTON = 1ull << 11, TR_CURSED = 1ull << 12, TR_REGEN = 1ull << 13,
    TR_VENOM = 1ull << 14, TR_LUCKY = 1ull << 15,
    // body
    TR_AGILE = 1ull << 16, TR_NIMBLE = 1ull << 17, TR_HEAVY = 1ull << 18, TR_TINY = 1ull << 19, TR_COLOSSAL = 1ull << 20, TR_CLUMSY = 1ull << 21, TR_WEIGHTLESS = 1ull << 22,
    TR_THICK = 1ull << 23, TR_THORNY = 1ull << 24,
    // combat
    TR_BLOODLUST = 1ull << 25, TR_BERSERK = 1ull << 26, TR_VAMPIRIC = 1ull << 27, TR_CRUSHING = 1ull << 28, TR_CARRIER = 1ull << 29,
    // mind
    TR_WISE = 1ull << 30, TR_AMBITIOUS = 1ull << 31, TR_HEROIC = 1ull << 32, TR_CHARISMA = 1ull << 33, TR_EAGLE = 1ull << 34, TR_MYOPIC = 1ull << 35, TR_LIGHTSLEEP = 1ull << 36,
    TR_MADPROOF = 1ull << 37, TR_PEACEFUL = 1ull << 38, TR_PACIFIST = 1ull << 39, TR_MENDER = 1ull << 40,
    // life
    TR_LONGLIVED = 1ull << 41, TR_SHORTLIVED = 1ull << 42, TR_TIMELESS = 1ull << 43, TR_FERTILE = 1ull << 44, TR_BARREN = 1ull << 45, TR_FRUGAL = 1ull << 46,
    TR_VENOMPROOF = 1ull << 47, TR_TROLLBLOOD = 1ull << 48, TR_COLDBLOOD = 1ull << 49, TR_UNDYING = 1ull << 50, TR_VOLATILE = 1ull << 51,
    // element
    TR_PYRO = 1ull << 52, TR_FIREBREATH = 1ull << 53, TR_FROSTHARDY = 1ull << 54, TR_LAVAWALK = 1ull << 55,
    // fortune
    TR_CHARMED = 1ull << 56, TR_FAVOURITE = 1ull << 57, TR_JINXED = 1ull << 58, TR_HEXPROOF = 1ull << 59,
    // look
    TR_EYEPATCH = 1ull << 60, TR_SCARRED = 1ull << 61, TR_ALBINO = 1ull << 62, TR_LUMINOUS = 1ull << 63,
};
constexpr int TR_COUNT = 64;
// Traits that need a per-tick special (World::traitStep); the rest are plain multipliers or bit tests elsewhere.
constexpr CTraits TR_STEP_MASK = TR_LIGHTSLEEP | TR_MADPROOF | TR_VENOMPROOF | TR_HEXPROOF | TR_TROLLBLOOD | TR_PYRO | TR_CLUMSY | TR_MENDER | TR_WISE | TR_AMBITIOUS | TR_HEROIC |
                                   TR_CHARISMA | TR_FROSTHARDY | TR_LAVAWALK;

enum CrTraitCat : uint8_t { TC_BODY, TC_COMBAT, TC_MIND, TC_LIFE, TC_ELEMENT, TC_FORTUNE, TC_LOOK, TC_COUNT };
extern const char* const kTraitCatNames[TC_COUNT];

// Plain multipliers (1 = no change) that a trait or gene applies; joy is added to the mood target.
struct CrMods {
    float hp = 1, speed = 1, atk = 1, def = 1, life = 1, breed = 1, metab = 1, sight = 1, size = 1, crowd = 1, joy = 0;
};

struct TraitDef {
    const char* name;
    const char* help;
    bool good;
    uint8_t cat, rarity;
    CrMods m;
};
extern const TraitDef kTraits[TR_COUNT];

// Strain genes: shared by every member of a subspecies, so they are edited per strain.
enum Gene : uint32_t {
    GN_FECUND = 1u << 0, GN_LONG = 1u << 1, GN_HEAL = 1u << 2, GN_FENIX = 1u << 3, GN_FLUTTER = 1u << 4, GN_SMALL = 1u << 5, // the original six
    GN_LOWFERT = 1u << 6, GN_SHORT = 1u << 7, GN_HERB = 1u << 8, GN_CARN = 1u << 9, GN_OMNI = 1u << 10, GN_SCAVENGE = 1u << 11, GN_POLLEN = 1u << 12,
    GN_AQUATIC = 1u << 13, GN_HOVER = 1u << 14, GN_FINS = 1u << 15, GN_COLDRES = 1u << 16, GN_HEATRES = 1u << 17, GN_HERD = 1u << 18, GN_SOLITARY = 1u << 19,
    GN_EXO = 1u << 20, GN_TOUGH = 1u << 21, GN_FLEET = 1u << 22, GN_KEEN = 1u << 23, GN_VENOM = 1u << 24, GN_AGGRO = 1u << 25, GN_DOCILE = 1u << 26, GN_GLOW = 1u << 27,
    GN_BEEMORPH = 1u << 28, GN_FROGMORPH = 1u << 29, GN_CRABMORPH = 1u << 30,
};
constexpr int GENES = 31;
enum GeneCat : uint8_t { GC_DIET, GC_HABITAT, GC_BODY, GC_LIFE, GC_MORPH, GC_COUNT };
extern const char* const kGeneCatNames[GC_COUNT];
struct GeneDef {
    const char* name;
    const char* help;
    bool good;
    uint8_t cat, rarity;
    CrMods m;
    uint64_t implies; // traits the whole strain counts as having
};
extern const GeneDef kGenes[GENES];
constexpr uint32_t GN_MORPH_MASK = GN_FLUTTER | GN_BEEMORPH | GN_FROGMORPH | GN_CRABMORPH;

// Add traits to a set; where two contradict (swift and slow), the newly added one wins.
CTraits addTraits(CTraits have, CTraits add);
// A random trait, weighted by rarity. mode: 0 any, 1 good only, 2 bad only.
CTraits randomTrait(Rng& rng, int mode = 0);
uint32_t randomGene(Rng& rng, uint32_t notHave = 0);
uint64_t impliedTraits(uint32_t genes);
// Add genes; contradictory ones (long and short lifespan, herbivore and carnivore...) are resolved in favour of the new one.
uint32_t addGenes(uint32_t have, uint32_t add);
inline int traitIndex(CTraits bit) { return __builtin_ctzll(bit); }
// "+25% health, -10% speed": what a trait or gene's multipliers amount to, for tooltips.
const char* describeMods(const CrMods& m, char* buf, int n);
// The icon name (i_t_agile, i_g_exoskeleton) the pixel art tools export for a trait or gene.
const char* traitIconName(int index, char* buf, int n);
const char* geneIconName(int index, char* buf, int n);

inline float modProd(CTraits t, float CrMods::*f) {
    float v = 1.f;
    while (t) v *= kTraits[__builtin_ctzll(t)].m.*f, t &= t - 1;
    return v;
}
inline float modSum(CTraits t, float CrMods::*f) {
    float v = 0.f;
    while (t) v += kTraits[__builtin_ctzll(t)].m.*f, t &= t - 1;
    return v;
}
// Chromosome: a strain's genes can be laid out on a grid of loci. Every gene has a colour on each of its four sides (red, yellow, green, blue); a good gene
// whose neighbours all show the same colour on the touching sides, with at least one neighbour, turns golden and gives double its bonus; next to a harmful
// gene it is weakened to half. (World::synergize in GeneFx.cpp works it out.)
constexpr int LOCI_W = 6, LOCI_H = 4, LOCI = LOCI_W * LOCI_H;
enum Side : uint8_t { SIDE_UP, SIDE_RIGHT, SIDE_DOWN, SIDE_LEFT };
inline int geneNode(int gene, int side) { return int(((uint32_t(gene) + 7u) * 2654435761u >> (side * 5 + 3)) & 3u); }

inline float geneProd(uint32_t g, float CrMods::*f) {
    float v = 1.f;
    while (g) v *= kGenes[__builtin_ctz(g)].m.*f, g &= g - 1;
    return v;
}
inline float geneSum(uint32_t g, float CrMods::*f) {
    float v = 0.f;
    while (g) v += kGenes[__builtin_ctz(g)].m.*f, g &= g - 1;
    return v;
}

} // namespace dm
