// Roads between villages. A village links itself to its nearest friendly neighbour by wearing a dirt road along the shortest walk between them;
// once both are towns and the realm has left the first age, the road is paved with stone. Walkers on a dirt road go 1.4x as fast, on paving 1.85x.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::roadsStep() { // every 64 ticks: one village per call, round-robin
    if (!rules.roads || villages.empty()) return;
    Village& a = villages[size_t(tick / 64) % villages.size()];
    if (!a.alive || a.planned || a.pop < 8 || a.dist.empty()) return;
    const Village* b = nullptr;
    int bd = 70 * 70;
    for (const Village& u : villages) {
        if (&u == &a || !u.alive || u.planned) continue;
        if (u.kingdom != a.kingdom && !allied(u.kingdom, a.kingdom)) continue;
        const int d = (u.x - a.x) * (u.x - a.x) + (u.y - a.y) * (u.y - a.y);
        if (d < bd && a.d(u.x, u.y) != 0xFFFF) bd = d, b = &u;
    }
    if (!b) return;
    const bool pave = kingdoms[a.kingdom - 1].age >= 1 && a.tier >= 1 && b->tier >= 1;
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    int built = 0, limit = 14;
    for (int x = b->x, y = b->y, n = 0; n < 500 && a.d(x, y) != 0xFFFF && a.d(x, y) > 0 && limit > 0; ++n) {
        const int i = idx(x, y);
        const bool land = tile[i] > T_WATER && tile[i] != T_LAVA && tile[i] != T_MOUNTAIN && tile[i] != T_WALL && !bld[i];
        if (land) {
            if (road[i] == 0 && a.wood >= 0.2f) road[i] = kRoadDirt, a.wood -= 0.2f, ++built, --limit;
            else if (pave && road[i] == kRoadDirt && a.stone >= 0.5f) road[i] = kRoadPaved, a.stone -= 0.5f, ++built, --limit;
        }
        int best = a.d(x, y), bx = x, by = y;
        for (int d = 0; d < 4; ++d)
            if (a.d(x + DX[d], y + DY[d]) < best) best = a.d(x + DX[d], y + DY[d]), bx = x + DX[d], by = y + DY[d];
        if (bx == x && by == y) break;
        x = bx, y = by;
    }
    ex.roadTiles += built;
    if (built && ex.roadTiles % 40 < built) addLog(a.name + " and " + b->name + " are joined by a " + (pave ? "paved " : "") + "road", float(a.x), float(a.y));
}

} // namespace dm
