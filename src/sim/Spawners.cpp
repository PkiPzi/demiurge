// Spawner and desire buildings (wiki, Buildings): towers that breed monsters (ice, flame, angle), mounds that breed hordes (biomass, super pumpkin, beehive), and
// the minds-controlling desire tower and brains. They are raised by gods and by world events; every one works on its own timer.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const SpawnDef kSpawners[SPAWNERS] = {
    {"Ice tower", "ice", "A cold spire that spawns snowmen and Cold Ones now and then.", K_SNOWMAN, 160, 14, 2},
    {"Flame tower", "flame", "A tower of living flame: fire elementals step out of it.", K_FIREEL, 240, 8, 1},
    {"Angle tower", "angle", "A white spire: healers in white robes come out of it and mend everyone near.", K_WHITEMAGE, 300, 6, 1},
    {"Biomass", "biomass", "A growing mass of flesh that throws out mutants.", K_MUTANT, 220, 12, 2},
    {"Super pumpkin", "pumpkin", "A giant pumpkin that hatches swarms of little ones, which blast when they die.", K_BLASTBEETLE, 120, 20, 3},
    {"Beehive", "hive", "A hive of bees: they pollinate the land around it.", K_BEE, 100, 10, 1},
    {"Desire tower", "desire", "A tower that wants: everyone who comes near is lured in, dazed and unable to leave.", 0, 0, 0, 0},
    {"Golden brain", "goldbrain", "A golden brain that calls animals from far away.", 0, 0, 0, 0},
    {"Corrupted brain", "corrbrain", "A rotten brain that drives everyone near it mad.", 0, 0, 0, 0},
};

bool World::raiseSpawner(int type, int x, int y) {
    if (type < 0 || type >= SPAWNERS || !in(x, y)) return false;
    const int i = idx(x, y);
    const Tile t = Tile(tile[i]);
    if (t <= T_WATER || t == T_LAVA || t == T_MOUNTAIN || t == T_SNOW || t == T_WALL || (bld[i] && bld[i] != B_RUIN)) return false;
    bld[i] = uint8_t(B_SP0 + type), own[i] = 0;
    spawners.push_back(i);
    addFx(FX_BLAST, float(x) + 0.5f, float(y) + 0.5f, 1.6f);
    return true;
}

void World::spawnersStep() {
    for (size_t k = 0; k < spawners.size();) {
        const int i = spawners[k];
        if (!isSpawner(bld[size_t(i)])) { spawners[k] = spawners.back(), spawners.pop_back(); continue; } // pulled down or burnt
        ++k;
        const int type = bld[size_t(i)] - B_SP0;
        const float cx = float(i % W) + 0.5f, cy = float(i / W) + 0.5f;
        const SpawnDef& d = kSpawners[type];
        if (d.every > 0) { // a breeder
            if ((tick + i) % d.every != 0) continue;
            int n = 0;
            forNear(cx, cy, 14.f, [&](Creature& o) { n += !o.dead && o.kind == d.kind; });
            if (n >= d.cap) continue;
            for (int b = 0; b < d.batch; ++b) spawn(Kind(d.kind), cx + rng.range(-2.f, 2.f), cy + rng.range(-2.f, 2.f));
            if (type == B_SP_ANGLE - B_SP0) forNear(cx, cy, 8.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind)) o.hp = std::min(maxHp(o), o.hp + 12.f); }); // the white tower heals
            if (type == B_SP_HIVE - B_SP0) { // the bees pollinate: plants spring up around the hive
                for (int g = 0; g < 6; ++g) {
                    const int x = int(cx) + rng.below(9) - 4, y = int(cy) + rng.below(9) - 4;
                    if (in(x, y) && tile[idx(x, y)] == T_GRASS && !bld[idx(x, y)] && rng.chance(0.4f)) veg[idx(x, y)] = 255;
                }
            }
            continue;
        }
        if ((tick + i) % 16 != 0) continue;
        if (type == B_SP_DESIRE - B_SP0) { // minds are drawn in: they walk to the tower and stand, dazed
            forNear(cx, cy, 9.f, [&](Creature& o) {
                if (o.dead || o.kind == K_UNDEAD || o.kind == K_SPECTRE || o.kind == K_GOLEM) return;
                o.tx = cx + rng.range(-0.8f, 0.8f), o.ty = cy + 1.2f + rng.range(-0.4f, 0.4f), o.follow = 0;
                if (std::hypot(o.x - cx, o.y - cy) < 2.5f) o.st[ST_CONFUSED] = std::max<uint16_t>(o.st[ST_CONFUSED], 60);
            });
        } else if (type == B_SP_GOLDBRAIN - B_SP0) { // the animals of the whole region come
            forNear(cx, cy, 30.f, [&](Creature& o) {
                if (o.dead || isFolk(o.kind) || isMonster(o.kind) || kinds[o.kind].aquatic || kinds[o.kind].flying) return;
                if (rng.chance(0.4f)) o.tx = cx + rng.range(-3.f, 3.f), o.ty = cy + rng.range(-3.f, 3.f);
            });
        } else if (type == B_SP_CORRBRAIN - B_SP0) { // madness for all who come close
            forNear(cx, cy, 7.f, [&](Creature& o) { if (!o.dead && !(o.traits & TR_MADPROOF) && o.kind != K_UNDEAD) o.mad = std::max<uint16_t>(o.mad, 600), addFx(FX_DUST, o.x, o.y, 0.5f); });
        }
    }
}

} // namespace dm
