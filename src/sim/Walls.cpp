// City walls, gates and sieges. A town in danger (or any city) rings its hall with a stone wall with four gates. Walls and shut gates stop everything on
// foot; gates shut when enemies or monsters come near. Besiegers batter the wall where they stand: it breaks tile by tile, and defenders mend it in peace.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

static int ringRadius(const Village& v) { return 7 + 2 * v.tier; }

int World::wallHpAt(int t) const {
    for (const WallHp& h : ex.walls)
        if (h.tile == t) return int(h.hp);
    return 100;
}

void World::wallRing(Village& v, int maxNew) {
    const int R = ringRadius(v);
    int placed = 0;
    for (int k = 0; k < 8 * R && placed < maxNew; ++k) { // walk round the square ring of Chebyshev radius R
        int dx, dy;
        const int side = k / (2 * R), o = k % (2 * R);
        if (side == 0) dx = -R + o, dy = -R;
        else if (side == 1) dx = R, dy = -R + o;
        else if (side == 2) dx = R - o, dy = R;
        else dx = -R, dy = R - o;
        const int x = v.x + dx, y = v.y + dy;
        if (!in(x, y)) continue;
        const int i = idx(x, y);
        const Tile t = Tile(tile[i]);
        if (bld[i] || fire[i] || t <= T_WATER || t == T_MOUNTAIN || t == T_LAVA || t == T_WALL || t == T_SNOW || (own[i] && own[i] != v.id)) continue;
        const bool gate = dx == 0 || dy == 0;
        const float cost = gate ? 3.f : 1.f;
        if (maxNew < 1000 && v.stone < cost + 25.f) break; // keep a reserve for towers and libraries // a god's command (maxNew 1000) needs no stone
        if (maxNew < 1000) v.stone -= cost, v.money = std::max(0.f, v.money - 0.3f * cost); // masons are paid in coin when there is any
        if (t == T_FOREST) tile[i] = T_GRASS;
        bld[i] = gate ? B_GATE : B_CWALL, road[i] = gate ? road[i] : uint8_t(0), own[i] = v.id;
        v.blds.push_back(i);
        ++placed, ++ex.wallsBuilt;
    }
    if (placed) v.distTick = tick - 100000; // walking routes must be recomputed round the new wall
}

void World::wallsStep() { // every 16 ticks
    if (!rules.cityWalls && ex.walls.empty()) return;
    std::vector<std::pair<int, float>> hits;
    for (Village& v : villages) {
        if (!v.alive || v.planned || v.id >= ex.vs.size()) continue;
        const int R = ringRadius(v);
        // who is at the gates?
        bool threat = false;
        forNear(float(v.x), float(v.y), float(R + 6), [&](Creature& o) {
            if (o.dead || threat) return;
            if (isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) && o.job == J_SOLDIER) : (isMonster(o.kind) && !kinds[o.kind].flying && o.kind != K_BANDITLORD)) threat = true;
        });
        const bool war = !kingdoms[v.kingdom - 1].wars.empty();
        if (rules.cityWalls && (v.tier >= 2 || (v.tier == 1 && (war || v.pop >= 30))) && v.stone >= 35.f && (tick / 16 + v.id) % 4 == 0) wallRing(v, 4);
        bool any = false;
        for (int i : v.blds) {
            const uint8_t b = bld[i];
            if (!isWallBld(b)) continue;
            any = true;
            if (b != B_CWALL) { // gates shut against threats, open again in peace
                const uint8_t want = threat ? B_GATESHUT : B_GATE;
                if (b != want) bld[i] = want, v.distTick = tick - 100000;
            }
            if (threat) { // besiegers batter whatever stretch of wall they stand at
                float hit = 0;
                forNear(float(i % W) + 0.5f, float(i / W) + 0.5f, 1.9f, [&](Creature& o) {
                    if (o.dead) return;
                    const KindDef& k = kinds[o.kind];
                    if (isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) && o.job == J_SOLDIER) : (isMonster(o.kind) && !k.flying)) hit += k.attack * (isFolk(o.kind) ? 0.7f : 0.9f);
                });
                if (hit > 0) hits.push_back({i, hit * 1.5f});
            }
        }
        if (any) ex.vs[v.id].gatesShut = threat;
    }
    for (auto [tl, hit] : hits) {
        auto it = std::find_if(ex.walls.begin(), ex.walls.end(), [&](const WallHp& h) { return h.tile == tl; });
        if (it == ex.walls.end()) ex.walls.push_back({tl, 100.f}), it = ex.walls.end() - 1;
        it->hp -= hit;
        addFx(FX_DUST, float(tl % W) + 0.5f, float(tl / W) + 0.5f, 0.8f);
        if (it->hp <= 0) {
            Village* v = own[tl] ? &villages[own[tl] - 1] : nullptr;
            bld[tl] = B_RUIN, ++ex.wallsBreached;
            if (v) v->distTick = tick - 100000;
            if (v && rng.chance(0.5f)) addLog("The walls of " + v->name + " were breached", float(tl % W), float(tl / W));
            ex.walls.erase(it);
        }
    }
    // mending in peace: 2 hp a call, a stone for every ten
    for (size_t k = 0; k < ex.walls.size();) {
        WallHp& h = ex.walls[k];
        Village* v = own[h.tile] ? &villages[own[h.tile] - 1] : nullptr;
        const bool calm = v && !ex.vs[v->id].gatesShut;
        if (!isWallBld(bld[h.tile]) || !v) { ex.walls.erase(ex.walls.begin() + long(k)); continue; }
        if (calm && v->stone >= 0.2f) h.hp += 2.f, v->stone -= 0.2f;
        if (h.hp >= 100.f) { ex.walls.erase(ex.walls.begin() + long(k)); continue; }
        ++k;
    }
}

} // namespace dm
