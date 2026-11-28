// Strange ways of reproducing (wiki, Subspecies Traits): Rootwalkers bud, splitting off a copy once grown (vegetative reproduction). Parthenogenesis
// (a lone crab, snake, frog or ant breeds without a partner) is in the breeding code in World.cpp.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::reproStep(Creature& c) {
    if (c.kind != K_ROOTWALKER || ((tick + c.id) & 63) != 0 || c.age < kinds[c.kind].adultAge * 1.5f || !rng.chance(0.04f)) return;
    int n = 0;
    forNear(c.x, c.y, 8.f, [&](Creature& o) { n += !o.dead && o.kind == K_ROOTWALKER; });
    if (n >= 6) return;
    if (Creature* bud = spawn(K_ROOTWALKER, c.x + rng.range(-1.5f, 1.5f), c.y + rng.range(-1.5f, 1.5f), false)) { // a bud grows on it, then breaks away
        bud->traits = c.traits, bud->hp = maxHp(*bud) * 0.6f;
        addFx(FX_SPARK, bud->x, bud->y, 0.9f);
    }
}

} // namespace dm
