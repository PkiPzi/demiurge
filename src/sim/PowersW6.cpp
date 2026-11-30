// Worker 6: powers 250-254. Add script verbs to kPowerNamesW6 (index = id - 250), a constexpr Power for each id, and cases in powersW6.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kPowerNamesW6[5] = {"anoint", "", "", "", ""};
constexpr Power P_ANOINT = Power(250);

void World::powersW6(Power p, int cx, int cy, int r) {
    const float rad = float(std::max(1, r));
    if (p == P_ANOINT) { // everyone under the brush learns as if from a lifetime of battle: one level up (Levels.cpp); not forNear: the hash is only built by a step
        for (size_t i = 0, n0 = cr.size(); i < n0; ++i)
            if (!cr[i].dead && std::hypot(cr[i].x - float(cx), cr[i].y - float(cy)) <= rad) {
                Creature& c = cr[i];
                if (c.lvl < (isFolk(c.kind) ? 20 : 10)) gainXp(c, xpNeed(c.lvl) - int(c.xp));
            }
        addFx(FX_SIGIL, float(cx), float(cy), rad);
    }
}

} // namespace dm
