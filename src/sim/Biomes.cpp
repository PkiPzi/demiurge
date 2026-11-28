// Biomes with behaviour (wiki, Biomes): infernal ground starts its own fires but cannot burn away (the burn-out rule is in stepTiles), corrupted ground curses
// the living and its dead rise as spectres, permafrost never thaws (tempAt and the heat shifts are in Weather.cpp).
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::biomeStep() {
    if (tick % 16 != 0) return;
    for (int n = W * H / 800 + 6; n > 0; --n) { // sample a few tiles
        const int x = rng.below(W), y = rng.below(H), i = idx(x, y);
        if (biome[i] == 5 && !bld[i] && !fire[i] && tile[i] > T_WATER && rng.chance(0.05f)) ignite(x, y); // infernal ground lights itself
    }
    if (!ghosts.empty()) { // the corrupted dead rise
        for (const auto& g : ghosts) {
            int spectres = 0;
            for (const Creature& c : cr) spectres += !c.dead && c.kind == K_SPECTRE;
            if (spectres < 24 && spawn(K_SPECTRE, g.first, g.second)) addFx(FX_DUST, g.first, g.second, 1.2f);
        }
        ghosts.clear();
    }
}

} // namespace dm
