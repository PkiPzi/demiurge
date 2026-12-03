// Level methods and building mastery: what reaching level 4 or 5 teaches a realm (kMethods, derived from the levels) and what a building upgraded to level 4 or 5 can do
// that lower levels cannot (upgradeMastery, once a village step). Ideas from the WorldBox wiki's high-level culture knowledge (Offensive Strategy, Defense Strategy,
// Way of Life, Ancestors Knowledge, Dense Dwellings), carried out in this game's own terms.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const MethodDef kMethods[M_COUNT] = {
    {"Combined arms", 0, 4, "Technology 4: the realm's soldiers drill as one force: +5% damage."},
    {"Automation", 0, 5, "Technology 5: machines build and maintain: every house holds a fifth more people."},
    {"Ancestral lore", 1, 4, "Sorcery 4: children of the realm are born already schooled: they start at level 2."},
    {"Way of life", 1, 5, "Sorcery 5: the elixir of years: the realm's people live a seventh longer."},
    {"Phase doctrine", 2, 4, "Alien 4: armour that bends the blow: the realm's people take 5% less damage."},
    {"Symbiosis", 2, 5, "Alien 5: the soldiers' flesh knits itself: they mend 3% each step."},
};

void World::announceMethods(const Kingdom& k, int school, int level) {
    for (int m = 0; m < M_COUNT; ++m)
        if (kMethods[m].school == school && kMethods[m].level == level) addLog(k.name + " learned the method of " + kMethods[m].name + ": " + kMethods[m].help, 0, 0);
}

// Level 4 and 5 buildings (blvl 3 and 4) gain a trick of their own, on top of the steady gains every upgrade gives.
void World::upgradeMastery(Village& v, Kingdom& realm) {
    int ups = 0;
    for (int u = 0; u < 8; ++u) ups += v.up[u];
    if (v.planned || ups < 3) return; // a level-4 building means at least three steps of upgrades in the village
    for (int i : v.blds) {
        const int lv = bldLevel(i); // 0..4
        if (lv < 3) continue;
        const uint8_t b = builtType(i);
        const bool top = lv >= 4;
        const float bx = float(i % W) + 0.5f, by = float(i / W) + 0.5f;
        auto folk = [&](float r, auto fn) { forNear(bx, by, r, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && o.village == v.id) fn(o); }); };
        switch (b) {
            case B_TOWER: { // level 4 lobs fire arrows, level 5 a double volley
                int shots = top ? 2 : 1;
                forNear(bx, by, 14.f, [&](Creature& o) {
                    if (shots <= 0 || o.dead || !rng.chance(0.5f)) return;
                    if (!(isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) || o.st[ST_OUTLAW]) : isMonster(o.kind))) return;
                    --shots, o.hp -= top ? 30.f : 20.f, o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 90);
                    addFx(FX_FIREBALL, bx, by - 1.f, 0.5f), addFx(FX_HIT, o.x, o.y, 0);
                });
                break;
            }
            case B_BARRACKS: // veterans drill here; the top hall also rests the host between fights
                folk(10, [&](Creature& o) {
                    if (o.job != J_SOLDIER) return;
                    if (rng.chance(top ? 0.12f : 0.06f)) o.warfare = uint8_t(std::min(100, o.warfare + 1));
                    if (top) o.stam = uint8_t(std::min(100, o.stam + 6));
                });
                break;
            case B_TEMPLE: // the great cathedral mends the faithful and calls a festival now and then
                folk(12, [&](Creature& o) { if (o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + (top ? 4.f : 2.f)); });
                if (top && !v.festival && rng.chance(0.01f)) v.festival = 300;
                break;
            case B_LIBRARY: // the athenaeum copies books and feeds both schools
                realm.lore += top ? 1.2f : 0.6f;
                if (rng.chance(top ? 0.08f : 0.04f)) writeBook(v);
                if (top) realm.techPts += 0.3f, realm.arcPts += 0.3f;
                break;
            case B_MARKET: v.stone += top ? 3.f : 1.5f; if (top) v.rare += 0.2f, v.loyalty = std::min(100.f, v.loyalty + 0.1f); break;
            case B_MILL: v.food += top ? 3.f : 1.5f; break;
            case B_FARM: v.food += top ? 1.f : 0.5f; break;
            case B_HOUSE: if (top) v.loyalty = std::min(100.f, v.loyalty + 0.02f); break;
            default: break;
        }
    }
}

} // namespace dm
