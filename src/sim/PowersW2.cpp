// Worker 2: powers 230-234 (creatures, subspecies and reproduction): Hatch eggs, Seed spores, Uplift, Fertility.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kPowerNamesW2[5] = {"hatch", "spores", "uplift", "fertility", ""};
constexpr Power P_HATCH = Power(230), P_SPORES = Power(231), P_UPLIFT = Power(232), P_FERTILITY = Power(233);

void World::powersW2(Power p, int cx, int cy, int r) {
    const float rad = float(std::max(1, r));
    auto each = [&](auto&& f) { for (size_t i = 0, n0 = cr.size(); i < n0; ++i) if (!cr[i].dead && std::hypot(cr[i].x - float(cx), cr[i].y - float(cy)) <= rad) f(cr[i]); }; // not forNear: the hash is only built by a step
    int n = 0;
    switch (p) {
        case P_HATCH: // every egg under the brush hatches now: dragon eggs into drakes, the eggs of hens, turtles and crocodiles into chicks and hatchlings
            each([&](Creature& c) { if (c.kind == K_DRAGONEGG) hatchEgg(c); });
            break;
        case P_SPORES: // everything under the brush has just eaten; spore-bearers send a spore at once
            each([&](Creature& c) {
                c.food = std::max(c.food, 1.f);
                if (reproModeOf(c.kind) == RM_SPORE && pop[c.kind] < 8 && n < 3) sporeFrom(c), ++n;
            });
            break;
        case P_UPLIFT: // up to three wild animals under the brush gain a sage's mind, and may join the nearest village
            each([&](Creature& c) { if (n < 3 && uplift(c)) ++n; });
            break;
        case P_FERTILITY: // adults of the peoples under the brush are expecting (eight at most); animals are ready to breed
            each([&](Creature& c) {
                if (isFolk(c.kind)) {
                    if (n >= 8 || !c.village || c.age < kinds[c.kind].adultAge || c.st[ST_PREGNANT] || c.st[ST_AFTERGLOW] || !roomForPeople(n + 1)) return;
                    c.st[ST_PREGNANT] = 180, ++n;
                    addFx(FX_MEND, c.x, c.y, 0.8f);
                } else if (c.cool > 0 || c.food < 0.7f)
                    c.cool = 0, c.food = std::max(c.food, 0.7f);
            });
            break;
        default: break;
    }
}

} // namespace dm
