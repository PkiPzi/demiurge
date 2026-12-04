#pragma once
// Items, crafting and equipment slots. Everyone carries up to six things: weapon and armour (Arms.cpp) plus a helmet, boots, a ring and an amulet.
// An item id is 1 + doctrine * ITIERS + tier in every slot (five tiers a doctrine), so each slot has twenty items. The four new slots give effects (speed, sight, regeneration,
// crits, burn and poison resistance, luck, charisma, intellect); workshops craft items from stone, wood and rare metal; the fallen drop their kit as
// loot piles anyone may pick up; surplus travels by caravan; epic and legendary items keep a written history. Code: Gear.cpp. Art: tools/pixel_items.py.
#include <cstdint>
#include <string>
#include <vector>

namespace dm {

enum Slot : uint8_t { SL_WEAPON, SL_ARMOR, SL_HELM, SL_BOOTS, SL_RING, SL_AMULET, SL_COUNT };
constexpr int EXTRA_SLOTS = 4; // helm, boots, ring, amulet live in Creature::gear
enum GearFx : uint8_t { GF_GUARD, GF_SPEED, GF_SIGHT, GF_REGEN, GF_CRIT, GF_RESBURN, GF_RESPOIS, GF_LUCK, GF_CHARM, GF_INTEL, GF_COUNT };
extern const char* const kSlotNames[SL_COUNT];
extern const char* const kGearFxNames[GF_COUNT];

constexpr uint8_t B_WORKSHOP = 72; // building id (the ids between the wild block and here belong to other features)
enum PowerG : uint8_t { GP_LOOTDROP = 140, GP_RELICRAIN, GP_FULLKIT, GP_END };
constexpr int GP_COUNT = GP_END - GP_LOOTDROP;
extern const char* const kGearPowerNames[GP_COUNT]; // script verbs

// Item seed layout (uint16_t): bits 0-11 name the item, bits 12-14 are its material (MT_*, crafted from village stores), bit 15 is the curse flag
// (one in fifty new non-legendary items). Every seed in the game is born through World::itemSeed, so the top four bits are never random.
enum Material : uint8_t { MT_NONE, MT_LEATHER, MT_BONE, MT_SCALES, MT_GEM, MT_COUNT };
enum ItemMod : uint8_t { IM_NONE, IM_FLAME, IM_ICE, IM_SLOW, IM_STUN, IM_ETERNAL, IM_COUNT };
extern const char* const kMatNames[MT_COUNT];
extern const char* const kModNames[IM_COUNT];
extern const char* const kModHelp[IM_COUNT];
inline bool itemCursed(uint16_t seed) { return (seed & 0x8000) != 0; }
inline int itemMat(uint16_t seed) { const int m = (seed >> 12) & 7; return m < MT_COUNT ? m : 0; }
inline uint16_t seedWith(uint16_t seed, int mat, bool cursed) { return uint16_t((seed & 0x0FFF) | (mat << 12) | (cursed ? 0x8000 : 0)); }
int itemModOf(int slot, int q, uint16_t seed);       // IM_*: a modifier rolled from the seed (fine and better items; weapons may carry any, other slots only Eternal)
std::string itemTags(int slot, int q, uint16_t seed); // " [bone, Flame, cursed]" or ""; appended to every item label

struct Loot { // a pile on the ground
    float x = 0, y = 0;
    uint8_t slot = 0, item = 0, q = 0, pad = 0;
    uint16_t seed = 0, pad2 = 0;
    int64_t dropped = 0;
};
struct Order { uint8_t slot, item, mat, pad; };
struct Stock { uint8_t slot, item, q, pad; uint16_t seed, pad2; };
struct VGear { // per village, indexed by village id (slot 0 unused)
    std::vector<Order> queue; // the first order is being made
    std::vector<Stock> stock; // finished items waiting for an owner or a caravan
    float progress = 0;
    uint32_t crafted = 0;
    int32_t shop = -1;        // tile of its first workshop (saved: it is only refreshed now and then, so a loaded world would otherwise craft differently)
    uint8_t shops = 0, started = 0, crafters = 0, pad = 0;
};
struct Notable { // an epic or legendary item and what became of it
    uint8_t slot = 0, item = 0, q = 0, state = 0; // state: 0 carried, 1 on the ground, 2 kept in store, 3 lost
    uint16_t seed = 0, village = 0;
    uint32_t maker = 0, holder = 0;
    int64_t made = 0;
    std::vector<std::string> notes;
};
struct GearState {
    std::vector<Loot> loot;
    std::vector<VGear> vg;
    std::vector<Notable> notables;
    int32_t crafted = 0, dropped = 0, looted = 0, traded = 0, scrapped = 0;
    int32_t broken = 0, mended = 0, sold = 0; // worn out and lost, repaired at a workshop, surplus sold off
};

template <class A> void archiveGear(A& a, GearState& g) {
    a.vec(g.loot);
    a.each(g.vg, [&](VGear& v) { a.vec(v.queue), a.vec(v.stock), a.pod(v.progress), a.pod(v.crafted), a.pod(v.started), a.pod(v.shop), a.pod(v.shops), a.pod(v.crafters); });
    a.each(g.notables, [&](Notable& n) {
        a.pod(n.slot), a.pod(n.item), a.pod(n.q), a.pod(n.state), a.pod(n.seed), a.pod(n.village), a.pod(n.maker), a.pod(n.holder), a.pod(n.made);
        a.each(n.notes, [&](std::string& s) { a.str(s); });
    });
    a.pod(g.crafted), a.pod(g.dropped), a.pod(g.looted), a.pod(g.traded), a.pod(g.scrapped), a.pod(g.broken), a.pod(g.mended), a.pod(g.sold);
}

// Item facts (Gear.cpp). Slot 0 and 1 are weapon and armour, whose numbers live in Arms.cpp.
std::string gearLabel(int slot, int item, int q, uint16_t seed, int rune = 0); // "fine bronze helm", or a legend's name
const char* gearBaseName(int slot, int item);
float gearMag(int slot, int item, int q, int fx);   // how much one item gives in one channel (slots 2-5 only; weapon and armour act through their own tables)
float gearScore(int slot, int item, int q);          // a rough worth, for deciding who takes what
std::string gearEffectText(int slot, int item, int q); // "+12% speed, +6% guard"
std::string gearFxText(int fx, float v);

} // namespace dm
