// Experience and levels (wiki: Unit Stats, Level and Experience). Kills, blows, books and holding office teach; each level gives +4% health, +3% damage
// and +1% critical chance, a heal and full mana. People reach level 20, monsters stop at 10 so a dragon cannot snowball.
#include <algorithm>

#include "sim/World.hpp"

namespace dm {

void World::gainXp(Creature& c, int amount) {
    if (c.dead || amount <= 0) return;
    const int cap = isFolk(c.kind) ? 20 : 10;
    if (c.lvl >= cap) return;
    c.xp = uint16_t(std::min(60000, int(c.xp) + amount));
    while (c.lvl < cap && c.xp >= xpNeed(c.lvl)) {
        c.xp = uint16_t(c.xp - xpNeed(c.lvl));
        ++c.lvl;
        c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.25f), c.mana = 100;
        addFx(FX_SPARK, c.x, c.y - 0.4f, 1.1f);
        const bool ruler = c.village && c.village <= villages.size() && c.id == kingdoms[villages[c.village - 1].kingdom - 1].king;
        if (isFolk(c.kind) && (c.lvl % 5 == 0 || (ruler && c.lvl % 2 == 0))) addLog(nameOf(c) + " reached level " + std::to_string(c.lvl), c.x, c.y);
        else if (!isFolk(c.kind) && c.lvl == cap) addLog(std::string("A ") + kinds[c.kind].name + " has grown to its full power", c.x, c.y);
    }
    if (c.lvl >= cap) c.xp = 0;
}

void World::levelsYearly() { // office teaches: a ruler learns the most, a captain a little
    for (Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || !c.village || c.village > villages.size() || c.village >= ex.vs.size()) continue;
        if (c.id == kingdoms[villages[c.village - 1].kingdom - 1].king) gainXp(c, 10);
        else if (c.id == ex.vs[c.village].captain) gainXp(c, 6);
    }
}

} // namespace dm
