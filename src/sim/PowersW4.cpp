// Worker 4: powers 240-244: Wildfire, Hurricane, Heal the land, Grow lake, Tumor. Script verbs: wildfire, hurricane, healland, growlake, tumor.
#include <algorithm>
#include <cmath>

#include "sim/W4.hpp"

namespace dm {

const char* const kPowerNamesW4[5] = {"wildfire", "hurricane", "healland", "growlake", "tumor"};

void World::powersW4(Power p, int cx, int cy, int r) {
    auto disc = [&](int rad, auto&& f) {
        for (int y = std::max(0, cy - rad); y <= std::min(H - 1, cy + rad); ++y)
            for (int x = std::max(0, cx - rad); x <= std::min(W - 1, cx + rad); ++x)
                if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= rad * rad) f(idx(x, y), x, y);
    };
    switch (p) {
        case P_WILDFIRE: { // dry fire catches across the brush and forest, far more than a spark does
            int lit = 0;
            disc(r * 2 + 3, [&](int i, int x, int y) {
                if ((tile[i] == T_FOREST || tile[i] == T_GRASS) && !bld[i] && !fire[i] && rng.chance(tile[i] == T_FOREST ? 0.45f : 0.2f)) ignite(x, y), ++lit;
            });
            addFx(FX_BLAST, float(cx) + 0.5f, float(cy) + 0.5f, float(r) + 2.f);
            if (lit) addLog("A wildfire swept the brush", float(cx), float(cy));
            break;
        }
        case P_HURRICANE: {
            const float a = rng.range(0.f, 6.2831853f);
            w4Hurricane(*this, float(cx), float(cy), float(cx) + std::cos(a) * 20.f, float(cy) + std::sin(a) * 20.f);
            addLog("A hurricane formed over the land", float(cx), float(cy));
            break;
        }
        case P_HEALLAND: { // creep, goo, spores, corruption and blight are washed away and the ground greens again
            const int R = std::max(4, r + 2);
            disc(R, [&](int i, int, int) {
                fire[i] = 0;
                const uint8_t b = biome[i];
                if (b == 6 || b == 12 || b == 13 || b == BIO_CREEP) biome[i] = 0;
                if (tile[i] == T_BLIGHT || tile[i] == T_ASH || tile[i] == T_FUNGUS) tile[i] = T_GRASS, veg[i] = 120;
                else if (tile[i] == T_GRASS || tile[i] == T_FOREST) veg[i] = uint8_t(std::min(255, veg[i] + 80));
            });
            forNear(float(cx), float(cy), float(R), [&](Creature& c) {
                if (c.dead || std::hypot(c.x - float(cx), c.y - float(cy)) > float(R)) return;
                c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.25f), c.sick = 0, c.st[ST_POISON] = c.st[ST_CURSE] = c.st[ST_CREEPED] = 0;
            });
            addFx(FX_MEND, float(cx), float(cy), float(R));
            addLog("The land was healed", float(cx), float(cy));
            break;
        }
        case P_GROWLAKE: { // low ground floods into a lake with a sandy rim
            const int R = std::max(2, r);
            disc(R + 1, [&](int i, int x, int y) {
                const int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                const Tile t = Tile(tile[i]);
                if (bld[i] || t <= T_WATER || t == T_MOUNTAIN || t == T_SNOW || t == T_WALL || t == T_LAVA) return;
                if (d2 <= R * R) tile[i] = T_WATER, elev[i] = kTiles[T_WATER].elev, veg[i] = 0, biome[i] = 0, fire[i] = 0;
                else if (t == T_GRASS || t == T_FOREST) tile[i] = T_SAND, veg[i] = 0;
            });
            addFx(FX_RAIN, float(cx), float(cy), float(R));
            addLog("A lake welled up from the ground", float(cx), float(cy));
            break;
        }
        case P_TUMOR:
            if (w4RaiseTumor(*this, cx, cy)) addLog("A tumor burst from the ground", float(cx), float(cy));
            break;
        default: break;
    }
}

} // namespace dm
