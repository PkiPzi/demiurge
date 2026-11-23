// The menagerie: eight creatures with behaviours of their own (original designs, after the wiki's roster of special monsters and spawners).
//  - mimic: passes for a treasure chest (villagers do not hunt it) until someone comes near, then ambushes; its hoard spills when it dies
//  - dune wyrm: burrows (hidden, shielded), tunnels under whatever walks near and erupts, stunning everything around and turning grass to sand
//  - cloud spirit: drifts to thirsty land and waters it; hurt, it thunders; three merge into a storm cloud
//  - lodestone: a golem that hunts monsters and devours ore deposits, taking a trait from each metal; it shatters back into the deposits it ate
//  - frost wyrm: flies, breathes frost (stuns, chills the ground to tundra), and winter follows it
//  - rootwalker: a walking tree that rewilds wasteland, roots to plant forests, and entangles woodcutters
//  - blast beetle: charges and detonates, chain-reacting with its kin
//  - mind leech: rides a host, keeps it in a madness and breeds; cleansing or a soldier's blade frees the host
// Hooks in the shared code are one line each: World::think, World::step, the death pass, World::generate, World::power.
#include <cmath>

#include "sim/World.hpp"

namespace dm {
namespace {
float d2(float ax, float ay, float bx, float by) { return (ax - bx) * (ax - bx) + (ay - by) * (ay - by); }
bool landTile(int t) { return t > T_WATER && t != T_MOUNTAIN && t != T_SNOW && t != T_LAVA && t != T_WALL; }
bool bareGround(int t) { return t == T_ASH || t == T_BLIGHT || t == T_FUNGUS || t == T_DESERT; }
// What a mimic, wyrm or beetle goes for: wildlife and people on foot; never monsters, flyers, swimmers or guardians.
bool quarryOf(const World& w, const Creature& o) {
    const KindDef& d = w.kinds[o.kind];
    return !o.dead && !isMonster(o.kind) && !isMenagerie(o.kind) && !d.aquatic && !d.flying && !(o.kind >= K_FIREEL && o.kind <= K_SPECTRE) && o.kind != K_GOLEM && !o.bound;
}
uint32_t hostOf(const Creature& c) { return uint32_t(c.wseed) << 16 | c.aseed; } // a leech keeps its host's id in the (otherwise unused) item-seed fields
void setHost(Creature& c, uint32_t id) { c.wseed = uint16_t(id >> 16), c.aseed = uint16_t(id & 0xFFFF); }

// A blast beetle going off: damages and sets fire to everything near, ruins what stands beside it, and sets off the beetles in reach.
void blast(World& w, Creature& c, float r, float dmg) {
    std::vector<Creature*> todo{&c};
    c.dead = true, c.carry = 9;
    for (size_t n = 0; n < todo.size() && n < 24; ++n) {
        Creature& b = *todo[n];
        w.addFx(FX_BLAST, b.x, b.y, r);
        w.forNear(b.x, b.y, r, [&](Creature& o) {
            if (o.dead) return;
            const float d = std::sqrt(d2(o.x, o.y, b.x, b.y));
            if (d > r) return;
            if (o.kind == K_BLASTBEETLE) return o.dead = true, o.carry = 9, todo.push_back(&o), void();
            w.hurt(o, dmg * (1.f - 0.5f * d / r));
            o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 20);
        });
        for (int k = 0; k < 2; ++k) w.ignite(int(b.x) + w.rng.below(3) - 1, int(b.y) + w.rng.below(3) - 1);
        if (w.rules.gaia == 0) continue;
        for (int oy = -1; oy <= 1; ++oy)
            for (int ox = -1; ox <= 1; ++ox) {
                const int x = int(b.x) + ox, y = int(b.y) + oy;
                if (!w.in(x, y) || !w.rng.chance(0.3f)) continue;
                uint8_t& bl = w.bld[w.idx(x, y)];
                if (bl && bl != B_MONOLITH && bl != B_RUIN && World::razable(bl)) bl = bl == B_FARM ? B_NONE : B_RUIN;
            }
    }
}

void freeze(World& w, float cx, float cy, int r, int tries) { // frost turns living ground to tundra and puts out fires
    for (int n = 0; n < tries; ++n) {
        const int x = int(cx) + w.rng.below(2 * r + 1) - r, y = int(cy) + w.rng.below(2 * r + 1) - r;
        if (!w.in(x, y)) continue;
        const int i = w.idx(x, y);
        w.fire[i] = 0;
        if (!w.bld[i] && !w.own[i] && (w.tile[i] == T_GRASS || w.tile[i] == T_FOREST || w.tile[i] == T_SWAMP || w.tile[i] == T_DESERT || w.tile[i] == T_SAND)) w.tile[i] = T_TUNDRA, w.veg[i] = 0;
    }
}
} // namespace

bool World::menagerieThink(Creature& c) {
    const KindDef& k = kinds[c.kind];
    const bool calm = rules.peacefulMonsters || (c.traits & TR_GENTLE);
    const float hit = k.attack * (c.traits & TR_STRONG ? 1.4f : 1.f) * dmgMul(c);
    auto roam = [&](float cx, float cy, float r) {
        for (int n = 0; n < 8; ++n) {
            const float x = cx + rng.range(-r, r), y = cy + rng.range(-r, r);
            if (passable(k, x, y) && (k.flying || landTile(at(x, y)) || at(x, y) == T_WATER)) return c.tx = x, c.ty = y, true;
        }
        return false;
    };
    auto nearestFoe = [&](float r, auto&& want) {
        Creature* best = nullptr;
        float bd = r * r;
        forNear(c.x, c.y, r, [&](Creature& o) {
            const float d = d2(o.x, o.y, c.x, c.y);
            if (!o.dead && &o != &c && d < bd && want(o)) bd = d, best = &o;
        });
        return best;
    };
    auto fight = [&](Creature& foe, float reach) {
        c.tx = foe.x, c.ty = foe.y, c.follow = 0;
        return d2(foe.x, foe.y, c.x, c.y) < reach * reach && strike(c, foe, hit);
    };
    auto quarry = [&](const Creature& o) { return quarryOf(*this, o); };
    auto preyOf = [&](const Creature& o) { return (k.prey >> o.kind & 1) != 0; };

    switch (c.kind) {
        case K_MIMIC: {
            if (calm) return c.tx = c.x, c.ty = c.y, true;
            if (c.cool == 0) { // a chest: it waits, and springs when something comes close
                c.tx = c.x, c.ty = c.y;
                if (Creature* foe = nearestFoe(2.f, quarry)) {
                    c.cool = 600;
                    strike(c, *foe, hit * 1.5f);
                    foe->st[ST_STUN] = std::max<uint16_t>(foe->st[ST_STUN], 40);
                    addFx(FX_DUST, c.x, c.y, 1.6f);
                    if (rng.chance(0.5f)) addLog("A treasure chest turned out to be a mimic", c.x, c.y);
                }
                return true;
            }
            if (Creature* foe = nearestFoe(k.sight, quarry)) {
                c.cool = std::max(c.cool, 200); // as long as prey is in sight it stays awake
                if (fight(*foe, 1.3f)) c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.2f);
            }
            return true;
        }
        case K_DUNEWYRM: {
            if (calm) return c.amount = 0, rng.chance(0.3f) && roam(c.x, c.y, 8), true;
            if (c.amount == 0) { // up: fights what is in reach, then goes back under
                if (c.cool == 0) return c.amount = 1, addFx(FX_DUST, c.x, c.y, 2.5f), true;
                if (Creature* foe = nearestFoe(k.sight, quarry)) fight(*foe, 2.2f);
                return true;
            }
            if (Creature* foe = nearestFoe(k.sight, quarry)) { // tunnelling after the footsteps
                c.tx = foe->x, c.ty = foe->y;
                if (d2(foe->x, foe->y, c.x, c.y) < 2.6f * 2.6f) { // erupt
                    c.amount = 0, c.cool = 240;
                    forNear(c.x, c.y, 2.6f, [&](Creature& o) {
                        if (o.dead || &o == &c || isMenagerie(o.kind) || kinds[o.kind].flying) return;
                        hurt(o, hit * 0.7f);
                        o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 40);
                    });
                    strike(c, *foe, hit * 0.5f);
                    addFx(FX_DUST, c.x, c.y, 3.2f), addFx(FX_BLAST, c.x, c.y, 1.4f);
                    const int ti = idx(int(c.x), int(c.y));
                    if (!bld[ti] && !own[ti] && (tile[ti] == T_GRASS || tile[ti] == T_FOREST || tile[ti] == T_SWAMP) && rng.chance(0.5f)) tile[ti] = T_SAND, veg[ti] = 0;
                    for (int oy = -1; oy <= 1; ++oy)
                        for (int ox = -1; ox <= 1; ++ox)
                            if (in(int(c.x) + ox, int(c.y) + oy) && rng.chance(0.3f)) { // the ground gives way under buildings
                                uint8_t& bl = bld[idx(int(c.x) + ox, int(c.y) + oy)];
                                if (bl && bl != B_MONOLITH && bl != B_RUIN && World::razable(bl)) bl = bl == B_FARM ? B_NONE : B_RUIN;
                            }
                }
            } else if (rng.chance(0.3f)) roam(c.x, c.y, 10);
            return true;
        }
        case K_NIMBUS: {
            if (c.cool == 0 && c.hp < maxHp(c) * 0.7f) c.cool = 450; // hurt: it thunders for a while
            if (c.cool > 0 && !calm && rng.chance(0.3f))
                if (Creature* foe = nearestFoe(5.f, [&](const Creature& o) { return o.kind != K_NIMBUS; })) {
                    hurt(*foe, 12.f * dmgMul(c)), addFx(FX_BOLT, foe->x, foe->y, 0);
                    if (rng.chance(0.3f)) ignite(int(foe->x), int(foe->y));
                }
            if (c.cool == 0 && rng.chance(0.3f))
                if (Creature* o = nearestFoe(1.6f, [&](const Creature& q) { return q.kind == K_NIMBUS && q.cool == 0; })) { // clouds gather
                    o->dead = true, ++c.kills, c.hp = std::min(maxHp(c), c.hp + o->hp);
                    if (c.kills >= 2 && hazards.size() < 80) {
                        hazards.push_back({H_RAIN, c.x, c.y, rng.range(-0.05f, 0.05f), rng.range(-0.05f, 0.05f), 1500, 9});
                        addLog("Cloud spirits gathered into a thunderstorm", c.x, c.y);
                        c.dead = true;
                    }
                    return true;
                }
            if (rng.chance(0.3f)) { // drifts toward the driest ground in reach
                float bx = c.x, by = c.y;
                int best = 256;
                for (int n = 0; n < 6; ++n) {
                    const float x = c.x + rng.range(-14.f, 14.f), y = c.y + rng.range(-14.f, 14.f);
                    if (!in(int(x), int(y)) || !landTile(tile[idx(int(x), int(y))])) continue;
                    if (veg[idx(int(x), int(y))] < best) best = veg[idx(int(x), int(y))], bx = x, by = y;
                }
                c.tx = bx, c.ty = by;
            }
            return true;
        }
        case K_LODESTONE: {
            if (!calm)
                if (Creature* foe = nearestFoe(k.sight, preyOf)) return fight(*foe, 1.8f), true;
            const int cx = int(c.x), cy = int(c.y);
            int bi = -1;
            float bd = 18.f * 18.f;
            for (int y = std::max(0, cy - 18); y <= std::min(H - 1, cy + 18); ++y)
                for (int x = std::max(0, cx - 18); x <= std::min(W - 1, cx + 18); ++x) {
                    const int o = ore[idx(x, y)];
                    const float d = d2(float(x) + 0.5f, float(y) + 0.5f, c.x, c.y);
                    if (o >= 1 && o <= 4 && d < bd) bd = d, bi = idx(x, y);
                }
            if (bi < 0) return rng.chance(0.3f) && roam(c.x, c.y, 8), true;
            c.tx = float(bi % W) + 0.5f, c.ty = float(bi / W) + 0.5f;
            if (bd < 1.5f * 1.5f) { // eat: stronger for it, and the metal marks it
                const int type = ore[bi], sh = 4 * (type - 1);
                ore[bi] = 0;
                if (((c.wseed >> sh) & 15) < 15) c.wseed = uint16_t(c.wseed + (1 << sh));
                c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.25f);
                static const uint16_t gift[4] = {TR_LUCKY, TR_IMMUNE, TR_SWIFT, TR_FIREPROOF}; // gold, silver, mythril, adamantine
                c.traits = addTraits(c.traits, gift[type - 1]);
                const int eaten = (c.wseed & 15) + (c.wseed >> 4 & 15) + (c.wseed >> 8 & 15) + (c.wseed >> 12 & 15);
                if (eaten >= 3) c.traits = addTraits(c.traits, TR_GIANT);
                if (eaten >= 6) c.traits = addTraits(c.traits, TR_STRONG | TR_REGEN);
                addFx(FX_SPARK, c.x, c.y, 1.2f);
                if (eaten == 3) addLog("A lodestone swelled on the ore it devoured", c.x, c.y);
            }
            return true;
        }
        case K_FROSTWYRM: {
            if (!calm)
                if (Creature* foe = nearestFoe(k.sight, preyOf)) {
                    if (c.cool == 0 && d2(foe->x, foe->y, c.x, c.y) < 36.f) { // frost breath
                        c.cool = 180;
                        forNear(foe->x, foe->y, 2.2f, [&](Creature& o) {
                            if (o.dead || o.kind == K_FROSTWYRM) return;
                            hurt(o, hit * 0.7f);
                            o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 50), o.st[ST_BURN] = 0;
                        });
                        freeze(*this, foe->x, foe->y, 2, 6);
                        addFx(FX_FROST, foe->x, foe->y, 2.4f);
                    }
                    fight(*foe, 1.8f);
                    return true;
                }
            if (rng.chance(0.3f)) { // it keeps to the cold
                float bx = c.x, by = c.y;
                bool cold = false;
                for (int n = 0; n < 6 && !cold; ++n) {
                    const float x = c.x + rng.range(-22.f, 22.f), y = c.y + rng.range(-22.f, 22.f);
                    if (!in(int(x), int(y))) continue;
                    const int t = tile[idx(int(x), int(y))];
                    bx = x, by = y, cold = t == T_TUNDRA || t == T_SNOW;
                }
                c.tx = bx, c.ty = by;
            }
            return true;
        }
        case K_ROOTWALKER: {
            if (c.amount == 1) { // rooted: it plants (menagerieStep) until the timer runs out
                c.tx = c.x, c.ty = c.y;
                if (c.cool == 0) c.amount = 0;
            }
            if (!calm && ((tick + c.id) % 96) == 0) { // entangles woodcutters at work in the forest
                bool any = false;
                forNear(c.x, c.y, 5.f, [&](Creature& o) {
                    if (o.dead || !isFolk(o.kind) || o.job != J_WOOD || tile[idx(int(o.x), int(o.y))] != T_FOREST) return;
                    o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 70), hurt(o, 4.f), any = true;
                });
                if (any) addFx(FX_DUST, c.x, c.y, 2.5f);
            }
            if (!calm)
                if (Creature* foe = nearestFoe(6.f, [&](const Creature& o) { return o.kind == K_ANTSOLDIER || o.kind == K_MUTANT || o.kind == K_BROODMASS || o.kind == K_ACIDBLOB; })) {
                    c.amount = 0, fight(*foe, 1.8f);
                    return true;
                }
            if (c.amount == 1) return true;
            if (rng.chance(0.15f)) { // look for wasteland to heal
                for (int n = 0; n < 10; ++n) {
                    const float x = c.x + rng.range(-24.f, 24.f), y = c.y + rng.range(-24.f, 24.f);
                    if (passable(k, x, y) && bareGround(tile[idx(int(x), int(y))]) && !own[idx(int(x), int(y))]) return c.tx = x, c.ty = y, true;
                }
                if (rng.chance(0.3f)) roam(c.x, c.y, 8);
            }
            if (d2(c.tx, c.ty, c.x, c.y) < 2.f && c.cool == 0 && rng.chance(0.4f)) c.amount = 1, c.cool = 900; // arrived (or idle): root
            return true;
        }
        case K_BLASTBEETLE: {
            if (!calm)
                if (Creature* foe = nearestFoe(k.sight, quarry)) {
                    c.tx = foe->x, c.ty = foe->y, c.follow = 0;
                    if (d2(foe->x, foe->y, c.x, c.y) < 1.3f * 1.3f) blast(*this, c, 2.6f, 30.f);
                    return true;
                }
            if (rules.breeding && c.cool == 0 && c.age >= k.adultAge && pop[K_BLASTBEETLE] < 60) {
                int near = 0;
                forNear(c.x, c.y, 6.f, [&](Creature& o) { near += !o.dead && o.kind == K_BLASTBEETLE; });
                c.cool = k.breedCool;
                if (near < k.crowd) later(K_BLASTBEETLE, c.x + rng.range(-0.5f, 0.5f), c.y + rng.range(-0.5f, 0.5f));
            }
            if (rng.chance(0.3f)) roam(c.x, c.y, 5);
            return true;
        }
        case K_LEECH: {
            if (hostOf(c)) return true; // riding: menagerieStep does the work
            if (calm) return rng.chance(0.3f) && roam(c.x, c.y, 4), true;
            const Creature* host = nearestFoe(k.sight, [&](const Creature& o) {
                if (!quarryOf(*this, o) || o.kind == K_LEECH) return false;
                bool taken = false;
                forNear(o.x, o.y, 1.6f, [&](Creature& q) { taken |= !q.dead && q.kind == K_LEECH && hostOf(q) == o.id; });
                return !taken;
            });
            if (!host) return rng.chance(0.3f) && roam(c.x, c.y, 6), true;
            c.tx = host->x, c.ty = host->y;
            if (d2(host->x, host->y, c.x, c.y) < 1.f) setHost(c, host->id), c.amount = 0;
            return true;
        }
        default: return false;
    }
}

void World::menagerieStep(Creature& c) {
    const bool beat = ((tick + c.id) & 31) == 0;
    const int ti = idx(std::clamp(int(c.x), 0, W - 1), std::clamp(int(c.y), 0, H - 1));
    switch (c.kind) {
        case K_DUNEWYRM:
            if (c.amount == 1) {
                c.st[ST_SHIELD] = std::max<uint16_t>(c.st[ST_SHIELD], 2); // underground, blows land at a third strength
                if (beat) addFx(FX_DUST, c.x, c.y, 0.9f);
            }
            break;
        case K_NIMBUS:
            if (!beat) break;
            for (int oy = -1; oy <= 1; ++oy)
                for (int ox = -1; ox <= 1; ++ox)
                    if (in(int(c.x) + ox, int(c.y) + oy)) fire[idx(int(c.x) + ox, int(c.y) + oy)] = 0; // rain puts out fires
            if (tile[ti] == T_GRASS || tile[ti] == T_FOREST || tile[ti] == T_SWAMP || tile[ti] == T_GLOW) {
                veg[ti] = uint8_t(std::min(255, veg[ti] + 25));
                if (veg[ti] >= 200 && pop[K_NIMBUS] < 14 && rng.chance(0.01f)) later(K_NIMBUS, c.x, c.y); // moisture gathers over lush land
            }
            else if (tile[ti] == T_ASH && rng.chance(0.1f)) tile[ti] = T_GRASS, veg[ti] = 30;
            else if (tile[ti] == T_DESERT && !bld[ti] && rng.chance(0.03f)) tile[ti] = T_GRASS, veg[ti] = 30; // slowly, a desert greens
            addFx(FX_RAIN, c.x, c.y, 1.f);
            break;
        case K_FROSTWYRM:
            if (c.st[ST_BURN]) c.hp -= maxHp(c) * 0.004f; // fire hurts it twice over
            if (beat) freeze(*this, c.x, c.y, 2, rng.chance(0.3f) ? 1 : 0), fire[ti] = 0; // winter follows it
            break;
        case K_ROOTWALKER: {
            if (c.st[ST_BURN]) c.hp -= maxHp(c) * 0.004f; // wood burns
            if (!beat) break;
            const bool rooted = c.amount == 1;
            const int reach = rooted ? 4 : 2;
            if (rooted)
                for (int oy = -3; oy <= 3; ++oy)
                    for (int ox = -3; ox <= 3; ++ox)
                        if (in(int(c.x) + ox, int(c.y) + oy)) fire[idx(int(c.x) + ox, int(c.y) + oy)] = 0; // full of sap: fires die around it
            for (int n = rooted ? 3 : 1; n > 0; --n) {
                const int x = int(c.x) + rng.below(2 * reach + 1) - reach, y = int(c.y) + rng.below(2 * reach + 1) - reach;
                if (!in(x, y)) continue;
                const int i = idx(x, y);
                if (bld[i] || own[i]) continue;
                if (bareGround(tile[i])) tile[i] = T_GRASS, veg[i] = 80;
                else if (tile[i] == T_GRASS) tile[i] = T_FOREST, veg[i] = 120;
            }
            break;
        }
        case K_LEECH: {
            const uint32_t id = hostOf(c);
            if (!id) break;
            Creature* host = nullptr;
            forNear(c.x, c.y, 2.5f, [&](Creature& o) { if (o.id == id && o.kind != K_LEECH) host = &o; });
            if (!host || host->dead) { // the host fell: the brood scatters
                for (int n = 0; n < 2 && pop[K_LEECH] < 30; ++n) later(K_LEECH, c.x + rng.range(-1.f, 1.f), c.y + rng.range(-1.f, 1.f));
                setHost(c, 0), c.amount = 0;
                break;
            }
            c.x = host->x, c.y = std::max(0.f, host->y - kinds[host->kind].size * 0.9f), c.tx = c.x, c.ty = c.y;
            c.age = std::min(c.age, 1.f);
            if (beat) {
                if (c.amount && host->mad == 0) { // cleansed: the leech lets go and dies
                    setHost(c, 0), c.amount = 0, c.dead = true;
                    break;
                }
                c.amount = 1;
                host->mad = std::max<uint16_t>(host->mad, 90), host->st[ST_SLEEP] = 0;
                host->hp -= maxHp(*host) * 0.005f;
            }
            if (((tick + c.id) % (2 * YEAR)) == 0 && pop[K_LEECH] < 30) later(K_LEECH, c.x, c.y);
            break;
        }
        default: break;
    }
}

void World::menagerieDeath(Creature& c) {
    auto scatter = [&](int type, int n, int r) { // deposits fall on the nearby ground
        for (int t = 0; t < 12 && n > 0; ++t) {
            const int x = int(c.x) + rng.below(2 * r + 1) - r, y = int(c.y) + rng.below(2 * r + 1) - r;
            if (!in(x, y)) continue;
            const int i = idx(x, y);
            if (landTile(tile[i]) && !bld[i] && !ore[i]) ore[i] = uint8_t(type), --n;
        }
    };
    switch (c.kind) {
        case K_MIMIC: { // the hoard
            const int roll = rng.below(100);
            scatter(roll < 55 ? 1 : roll < 85 ? 2 : roll < 97 ? 3 : 4, 2, 2);
            Village* best = nullptr;
            float bd = 40.f * 40.f;
            for (Village& v : villages)
                if (v.alive && !v.planned && d2(float(v.x), float(v.y), c.x, c.y) < bd) bd = d2(float(v.x), float(v.y), c.x, c.y), best = &v;
            if (best) best->rare += 2.f;
            addFx(FX_SPARK, c.x, c.y, 1.6f);
            if (rng.chance(0.5f)) addLog(best ? "Hunters cracked open a mimic: " + best->name + " has the treasure" : std::string("A mimic fell and spilled its hoard"), c.x, c.y);
            break;
        }
        case K_LODESTONE:
            for (int t = 0; t < 4; ++t) scatter(t + 1, (c.wseed >> (4 * t)) & 15, 4);
            addFx(FX_DUST, c.x, c.y, 2.f);
            break;
        case K_BLASTBEETLE:
            if (c.carry != 9) blast(*this, c, 2.f, 16.f); // even a dead one goes off
            break;
        case K_FROSTWYRM: freeze(*this, c.x, c.y, 3, 14), addFx(FX_FROST, c.x, c.y, 3.f); break;
        case K_ROOTWALKER: // it falls and seeds a grove
            for (int n = 0; n < 12; ++n) {
                const int x = int(c.x) + rng.below(7) - 3, y = int(c.y) + rng.below(7) - 3;
                if (!in(x, y) || bld[idx(x, y)] || own[idx(x, y)]) continue;
                const int i = idx(x, y);
                if (tile[i] == T_GRASS || bareGround(tile[i])) tile[i] = T_FOREST, veg[i] = 100;
            }
            addFx(FX_MEND, c.x, c.y, 2.f);
            break;
        default: break;
    }
}

// New worlds start with a few of each in the ground they like.
void World::seedMenagerie() {
    auto put = [&](int per, int tries, Kind kind, int count, auto&& ok) {
        for (int n = std::max(per > 0 ? 1 : 0, W * H / std::max(1, per)); n > 0; --n)
            for (int t = 0; t < tries; ++t) {
                const int x = rng.below(W), y = rng.below(H);
                if (!ok(tile[idx(x, y)])) continue;
                for (int g = 0; g < count; ++g) spawn(kind, float(x) + 0.5f + rng.range(-1.5f, 1.5f), float(y) + 0.5f + rng.range(-1.5f, 1.5f));
                break;
            }
    };
    put(60000, 200, K_MIMIC, 1, [](int t) { return t == T_GRASS || t == T_FOREST; });
    put(80000, 300, K_DUNEWYRM, 1, [](int t) { return t == T_DESERT; });
    put(20000, 100, K_NIMBUS, 1, [](int t) { return t == T_GRASS || t == T_FOREST || t == T_SWAMP; });
    put(70000, 200, K_LODESTONE, 1, [](int t) { return t == T_HILL; });
    put(90000, 300, K_FROSTWYRM, 1, [](int t) { return t == T_TUNDRA || t == T_SNOW; });
    put(30000, 150, K_ROOTWALKER, 1, [](int t) { return t == T_FOREST; });
    put(12000, 100, K_BLASTBEETLE, 3, [](int t) { return t == T_GRASS || t == T_HILL; });
    put(60000, 200, K_LEECH, 1, [](int t) { return t == T_SWAMP; });
}

void World::menageriePower(Power p, int cx, int cy, int r) {
    auto each = [&](float rad, auto&& f) {
        for (auto& c : cr)
            if (!c.dead && d2(c.x, c.y, float(cx), float(cy)) <= rad * rad) f(c);
    };
    auto wildlife = [&](const Creature& c) { return !isFolk(c.kind) && !isMonster(c.kind) && !isMenagerie(c.kind) && !c.bound && !(c.kind >= K_FIREEL && c.kind <= K_SPECTRE) && c.kind != K_UFO; };
    switch (p) {
        case P_TAME: { // wild animals turn gentle and drift to the nearest settlement
            const Village* home = nullptr;
            float bd = 60.f * 60.f;
            for (const Village& v : villages)
                if (v.alive && !v.planned && d2(float(v.x), float(v.y), float(cx), float(cy)) < bd) bd = d2(float(v.x), float(v.y), float(cx), float(cy)), home = &v;
            each(float(r), [&](Creature& c) {
                if (!wildlife(c)) return;
                c.traits = addTraits(c.traits, TR_GENTLE), c.mad = 0, c.st[ST_RAGE] = 0, c.joy = 100, c.hp = maxHp(c);
                if (home && !kinds[c.kind].aquatic) c.tx = float(home->x) + rng.range(-4.f, 4.f), c.ty = float(home->y) + rng.range(-4.f, 4.f), c.follow = 0;
                addFx(FX_MEND, c.x, c.y, 0.8f);
            });
            break;
        }
        case P_HORDE: { // a horde of whatever wild animal suits the ground under the brush
            static const Kind grass[] = {K_RABBIT, K_DEER, K_SHEEP, K_WOLF, K_HYENA, K_OSTRICH, K_BOAR, K_FOX, K_CAT}, forest[] = {K_DEER, K_BOAR, K_WOLF, K_BEAR, K_FOX, K_RACCOON, K_SNAKE},
                                        swamp[] = {K_FROG, K_SNAKE, K_TURTLE, K_CROC, K_BOAR}, cold[] = {K_PENGUIN, K_SEAL, K_FOX, K_WOLF, K_SNOWMAN}, beach[] = {K_CRAB, K_TURTLE},
                                        desert[] = {K_SNAKE, K_HYENA, K_OSTRICH, K_DUNEWYRM}, hills[] = {K_WOLF, K_BEAR, K_BOAR, K_DEER}, sea[] = {K_FISH}, other[] = {K_ANT};
            const Kind* list = other;
            int n = 1;
            switch (tile[idx(cx, cy)]) {
                case T_GRASS: list = grass, n = 9; break;
                case T_FOREST: case T_GLOW: list = forest, n = 7; break;
                case T_SWAMP: list = swamp, n = 5; break;
                case T_TUNDRA: case T_SNOW: list = cold, n = 5; break;
                case T_SAND: list = beach, n = 2; break;
                case T_DESERT: list = desert, n = 4; break;
                case T_HILL: list = hills, n = 4; break;
                case T_DEEP: case T_WATER: list = sea, n = 1; break;
                default: break;
            }
            const Kind kind = list[rng.below(n)];
            int count = kind == K_DUNEWYRM ? 1 : std::min(40, 4 + 2 * r);
            for (int tries = count * 6; tries > 0 && count > 0 && cr.size() < 14000; --tries)
                if (spawn(kind, float(cx) + 0.5f + rng.range(-float(r), float(r)), float(cy) + 0.5f + rng.range(-float(r), float(r)))) --count;
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            break;
        }
        case P_EVOLVE: { // animals step up a form (some forms need the right ground); the rest just grow stronger
            struct Evo { Kind from, to; int tileA, tileB; }; // tileA < 0 = any ground
            static const Evo kEvo[] = {{K_RABBIT, K_FOX, -1, -1}, {K_FOX, K_WOLF, -1, -1}, {K_WOLF, K_BEAR, -1, -1}, {K_CHICKEN, K_OSTRICH, -1, -1}, {K_FROG, K_CROC, T_SWAMP, T_SWAMP},
                                       {K_SNAKE, K_DUNEWYRM, T_DESERT, T_SAND}, {K_ANT, K_BLASTBEETLE, -1, -1}, {K_BUTTERFLY, K_NIMBUS, -1, -1}, {K_TURTLE, K_LODESTONE, T_HILL, T_HILL},
                                       {K_DEER, K_ROOTWALKER, T_FOREST, T_GLOW}, {K_SEAL, K_FROSTWYRM, T_TUNDRA, T_SNOW}};
            static const uint16_t boons[] = {TR_STRONG, TR_SWIFT, TR_HARDY, TR_GIANT, TR_ANCIENT, TR_IMMUNE, TR_REGEN, TR_VENOM, TR_LUCKY};
            int changed = 0;
            each(float(r), [&](Creature& c) {
                if (!wildlife(c) || !rng.chance(0.4f)) return;
                const int t = tile[idx(std::clamp(int(c.x), 0, W - 1), std::clamp(int(c.y), 0, H - 1))];
                for (const Evo& e : kEvo)
                    if (e.from == c.kind && (e.tileA < 0 || t == e.tileA || t == e.tileB)) {
                        c.kind = e.to, c.sub = 0, c.hp = maxHp(c), c.age = kinds[e.to].adultAge, c.food = 0.8f, ++changed;
                        addFx(FX_SPARK, c.x, c.y, 1.6f);
                        return;
                    }
                c.traits = addTraits(c.traits, boons[rng.below(9)]);
                addFx(FX_SPARK, c.x, c.y, 1.f);
            });
            if (changed) addLog("Evolution reshaped " + std::to_string(changed) + " creatures", float(cx), float(cy));
            break;
        }
        case P_EGGSTORM: // a meteor shower of dragon eggs: each leaves a spark of fire where it lands
            for (int n = 4 + r; n > 0 && pop[K_DRAGON] + pop[K_DRAKE] + pop[K_DRAGONEGG] < 30; --n) {
                const float x = float(cx) + 0.5f + rng.range(-float(r), float(r)), y = float(cy) + 0.5f + rng.range(-float(r), float(r));
                if (Creature* e = spawn(K_DRAGONEGG, x, y)) {
                    e->traits |= TR_FIREPROOF, e->age = 0;
                    ignite(int(x) + 1, int(y));
                    addFx(FX_BLAST, x, y, 1.f);
                }
            }
            break;
        default: break;
    }
}

} // namespace dm
