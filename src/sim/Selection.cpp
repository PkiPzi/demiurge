// Selective breeding: a strain of a people can be bred for sorcery or for intellect. Each birth in a strain with a breeding focus may deepen that bloodline
// (level 0..10, harder the higher it gets); the god can also set the levels outright in the strain editor. Members of a bred line cast spells without a staff,
// hit with stronger spells, study faster and make their realm learn faster. Only saved state is touched (the levels live in the strain), so saves just work.
#include <algorithm>

#include "sim/World.hpp"

namespace dm {

int World::sorcLevel(const Creature& c) const { return c.sub && c.sub <= subspecies.size() ? subspecies[c.sub - 1].sorc : 0; }
int World::intelLevel(const Creature& c) const { return c.sub && c.sub <= subspecies.size() ? subspecies[c.sub - 1].intel : 0; }

void World::selectionGain(const Creature& kid) { // a newborn of a bred line: the bloodline may deepen
    if (!kid.sub || kid.sub > subspecies.size()) return;
    Subspecies& s = subspecies[kid.sub - 1];
    if (!s.focus) return;
    uint8_t& lvl = s.focus == 1 ? s.sorc : s.intel;
    if (lvl >= 10 || !rng.chance(0.12f / (1.f + 0.25f * float(lvl)))) return;
    ++lvl;
    if (lvl == 5 || lvl == 10) addLog("The " + s.name + " line " + (lvl == 10 ? std::string("reached the height of ") : std::string("grew gifted in ")) + (s.focus == 1 ? "sorcery" : "intellect"), kid.x, kid.y);
}

void World::selectionStep() { // every 32 ticks: bred lines feed their realm's learning
    for (const Creature& c : cr) {
        if (c.dead || !c.sub || !isFolk(c.kind) || !c.village || c.village > villages.size()) continue;
        const int sl = sorcLevel(c), il = intelLevel(c);
        if (!sl && !il) continue;
        const uint16_t kd = villages[c.village - 1].kingdom;
        if (!kd) continue;
        Kingdom& k = kingdoms[kd - 1];
        k.arcPts += 0.04f * float(sl);
        k.sci += 0.05f * float(il), k.techPts += 0.02f * float(il), k.lore += 0.02f * float(il);
    }
}

} // namespace dm
