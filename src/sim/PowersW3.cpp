// Worker 3: powers 235-239 (items, crafting and economy). The reforging itself lives in Economy.cpp.
#include <algorithm>
#include <cmath>

#include "sim/PowersW3.hpp"
#include "sim/World.hpp"

namespace dm {

const char* const kPowerNamesW3[5] = {"transmute", "divinereforge", "mint", "thieves", ""};

void World::powersW3(Power p, int cx, int cy, int r) {
    r = std::max(1, r);
    switch (int(p)) {
        case int(P_TRANSMUTE): powersW3Reforge(cx, cy, r, 5); break;
        case int(P_DIVINEREFORGE): powersW3Reforge(cx, cy, r, 30); break;
        case int(P_MINT):
            for (Village& v : villages)
                if (v.alive && !v.planned && std::hypot(float(v.x - cx), float(v.y - cy)) <= float(r) + 3.f) v.money += 60.f, addFx(FX_SPARK, float(v.x), float(v.y), 2.f);
            break;
        case int(P_THIEVES): // everyone adult under the brush helps themselves to their village's stores and has to run
            for (auto& c : cr) {
                if (c.dead || !isFolk(c.kind) || !c.village || c.village > villages.size() || c.age < kinds[c.kind].adultAge || std::hypot(c.x - float(cx), c.y - float(cy)) > float(r)) continue;
                if (Village* v = village(c.village)) stealFrom(c, *v, 3.f, 1.f), bump(c, -5), addFx(FX_DUST, c.x, c.y, 1.f);
            }
            break;
        default: break;
    }
}

} // namespace dm
