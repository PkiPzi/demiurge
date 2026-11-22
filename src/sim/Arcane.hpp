#pragma once
// Sorcery doctrine: runes on kit, sorcerers' spells, and the realm-wide great rituals. The logic lives in Arcane.cpp.
#include <cstdint>

namespace dm {

// Runes are graven on a weapon or armour (Creature::rune and ::arune). A weapon rune fires when the wielder strikes; an armour rune when its wearer is struck.
enum Rune : uint8_t { RU_NONE, RU_FLAME, RU_FROST, RU_VAMP, RU_WARD, RU_COUNT };
extern const char* const kRuneNames[RU_COUNT];
extern const char* const kRuneWeaponHelp[RU_COUNT];
extern const char* const kRuneArmorHelp[RU_COUNT];
extern const uint8_t kRuneColor[RU_COUNT][3];

// A sorcerer's active spells: each calling has two or three, gated by the realm's mastery of sorcery and slowed by cooldowns (counted in 32-tick casts).
enum Spell : uint8_t {
    SP_MEND, SP_SUNBURST, SP_SANCTUARY, SP_FIREBOLT, SP_FIRENOVA, SP_ROOT, SP_BLOOM, SP_HEX, SP_INSIGHT,
    SP_CHAIN, SP_GALE, SP_STORMCALL, SP_WARD, SP_DISPEL, SP_BANISH, SP_COUNT
};
struct SpellDef {
    const char* name;
    const char* help;
    uint8_t cool;   // casts (32 ticks each) before it can be used again
    uint8_t arcana; // the realm's sorcery level it needs
};
extern const SpellDef kSpells[SP_COUNT];
int callingSpell(int calling, int slot); // the Spell in a calling's slot (0..2), or -1

// Great rituals: a realm with high arcana and a few sorcerers works one of these every few years.
enum Ritual : uint8_t { RT_HARVEST, RT_RUNES, RT_STORM, RT_HOST, RT_VEIL, RT_COUNT };
extern const char* const kRitualNames[RT_COUNT];

} // namespace dm
