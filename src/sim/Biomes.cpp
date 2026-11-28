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
    for (int n = W * H / 400 + 8; n > 0; --n) { // grey goo and MUSH spores spread on their own, goo hungrily
        const uint32_t hsh = uint32_t(tick) * 2654435761u + uint32_t(n) * 40503u * 2246822519u; // a cheap scatter that spends no rng unless goo or spores are really there
        const int x = int((hsh >> 3) % uint32_t(W)), y = int((hsh >> 13) % uint32_t(H)), i = idx(x, y);
        const uint8_t b = biome[i];
        if (b != 12 && b != 13) continue;
        static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
        const int d = rng.below(4), nx = x + DX[d], ny = y + DY[d];
        if (b == 12) { // goo: razes what it sits on
            if (bld[i] && bld[i] != B_MONOLITH) bld[i] = B_NONE;
            if (tile[i] == T_GRASS || tile[i] == T_FOREST) tile[i] = T_ASH, veg[i] = 0;
        }
        if (in(nx, ny) && biome[idx(nx, ny)] != b && tile[idx(nx, ny)] > T_WATER && tile[idx(nx, ny)] != T_MOUNTAIN && rng.chance(b == 12 ? 0.35f : 0.18f)) biome[idx(nx, ny)] = b;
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
