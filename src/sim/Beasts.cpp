// Colonies, bosses and the dragon life cycle, from the wiki's roster (original designs):
//  - ants forage for a mound that grows in three stages and breeds more ants; soldiers swarm anything that comes near it
//  - the brood mass is a stationary tumour: it turns the ground to mycelium, breeds mutants, and buds new masses
//  - acid blobs dissolve the ground they crawl over and split in two
//  - dragons build nests and lay eggs; eggs hatch into drakes; drakes grow into dragons; a mother defends her eggs
//  - leviathans rule the deep ocean and sink boats and docks; giant apes pound the ground; bandit lords gather outlaws
#include <cmath>

#include "sim/World.hpp"

namespace dm {
namespace {
constexpr float HATCH_YEARS = 3.f, DRAKE_YEARS = 6.f;

float dist2(float ax, float ay, float bx, float by) { return (ax - bx) * (ax - bx) + (ay - by) * (ay - by); }
bool landOk(int t) { return t != T_DEEP && t != T_WATER && t != T_LAVA && t != T_MOUNTAIN && t != T_SNOW && t != T_WALL; }
bool insectKin(int k) { return k == K_ANT || k == K_ANTSOLDIER || k == K_BUTTERFLY || k == K_BEE || k == K_FISH || k == K_UFO || k == K_DRAGONEGG; }
} // namespace

int World::spotNear(float x, float y, float r, int lo, int hi) {
    if (tick - spotsTick_ >= 256) { // the registry is rebuilt from the map now and then, so burnt, bombed or painted-over spots drop out
        spots_.clear();
        for (int i = 0; i < W * H; ++i)
            if (bld[i] >= B_MOUND1 && bld[i] <= B_NEST) spots_.push_back(i);
        spotsTick_ = tick;
    }
    int best = -1;
    float bd = r * r;
    for (int i : spots_) {
        if (bld[i] < lo || bld[i] > hi) continue;
        const float d = dist2(float(i % W) + 0.5f, float(i / W) + 0.5f, x, y);
        if (d < bd) bd = d, best = i;
    }
    return best;
}

Creature* World::later(Kind k, float x, float y) {
    Creature c{};
    c.id = nextId++;
    c.x = c.tx = x, c.y = c.ty = y;
    c.kind = k;
    c.dip = 50, c.joy = 60;
    if (isFolk(k)) rollStats(c), c.fam = newFamily(k);
    c.hp = maxHp(c);
    c.food = 0.8f;
    c.age = kinds[k].adultAge;
    born_.push_back(c);
    ++births[k];
    return &born_.back();
}

bool World::strike(Creature& c, Creature& prey, float hit) {
    hurt(prey, isFolk(prey.kind) && prey.armor ? hit * (1.f - armorGuard(prey.armor, prey.aq)) : hit);
    if (c.traits & TR_VENOM) prey.st[ST_POISON] = std::max<uint16_t>(prey.st[ST_POISON], 300);
    addFx(FX_HIT, prey.x, prey.y, 0);
    if (c.kind == K_DRAGON || c.kind == K_DRAKE)
        for (int n = 0; n < 3; ++n) ignite(int(prey.x) + rng.below(5) - 2, int(prey.y) + rng.below(5) - 2);
    if (c.kind == K_ANTSOLDIER || c.kind == K_ACIDBLOB || c.kind == K_MUTANT) prey.st[ST_POISON] = std::max<uint16_t>(prey.st[ST_POISON], 150); // formic acid, caustic ooze, mutant venom
    if (prey.hp > 0 || prey.dead) return false;
    prey.dead = true, ++c.kills, c.food = std::min(1.f, c.food + kinds[prey.kind].meat);
    return true;
}

bool World::beastThink(Creature& c) {
    const KindDef& k = kinds[c.kind];
    const bool calm = rules.peacefulMonsters || (c.traits & TR_GENTLE);
    const float hit = k.attack * (c.traits & TR_STRONG ? 1.4f : 1.f) * dmgMul(c);
    auto roam = [&](float cx, float cy, float r) { // wander near a point; leviathans keep to the deep
        for (int n = 0; n < 8; ++n) {
            const float x = cx + rng.range(-r, r), y = cy + rng.range(-r, r);
            if (passable(k, x, y) && (c.kind != K_LEVIATHAN || at(x, y) == T_DEEP)) return c.tx = x, c.ty = y, true;
        }
        return false;
    };
    auto nearestFoe = [&](float r, auto&& want) {
        Creature* best = nullptr;
        float bd = r * r;
        forNear(c.x, c.y, r, [&](Creature& o) {
            const float d = dist2(o.x, o.y, c.x, c.y);
            if (!o.dead && &o != &c && d < bd && want(o)) bd = d, best = &o;
        });
        return best;
    };
    auto fight = [&](Creature& foe, float reach) { // close in and bite; true if it killed
        c.tx = foe.x, c.ty = foe.y, c.follow = 0;
        return dist2(foe.x, foe.y, c.x, c.y) < reach * reach && strike(c, foe, hit);
    };
    auto preyOf = [&](const Creature& o) { return (k.prey >> o.kind & 1) != 0; };

    switch (c.kind) {
        case K_ANT: {
            const int m = spotNear(c.x, c.y, 40, B_MOUND1, B_MOUND3), ti = idx(int(c.x), int(c.y));
            if (c.carry) { // carrying food home; with no colony in reach, this ant founds one
                if (m < 0) {
                    if (!bld[ti] && !own[ti] && landOk(tile[ti]) && tile[ti] != T_ASH && rng.chance(0.4f)) {
                        bld[ti] = B_MOUND1, spots_.push_back(ti), c.carry = C_NONE;
                        if (rng.chance(0.3f)) addLog("Ants founded a new colony", c.x, c.y);
                    } else roam(c.x, c.y, 5);
                    return true;
                }
                const float mx = float(m % W) + 0.5f, my = float(m / W) + 0.5f;
                c.tx = mx, c.ty = my;
                if (dist2(c.x, c.y, mx, my) < 1.5f) { // delivered: the mound grows, and breeds more ants while it has room
                    c.carry = C_NONE;
                    if (bld[m] < B_MOUND3 && rng.chance(0.015f)) {
                        ++bld[m];
                        if (bld[m] == B_MOUND3 && rng.chance(0.3f)) addLog("An ant colony raised a great mound", mx, my);
                    } else if (bld[m] == B_MOUND3 && pop[K_ANT] < 120 && rng.chance(0.01f)) { // a great mound sends a queen to found a new colony
                        const float a = rng.range(0.f, 6.2831853f), d = rng.range(14.f, 24.f), nx = mx + std::cos(a) * d, ny = my + std::sin(a) * d;
                        if (in(int(nx), int(ny)) && passable(k, nx, ny) && landOk(tile[idx(int(nx), int(ny))]) && !bld[idx(int(nx), int(ny))] && !own[idx(int(nx), int(ny))]) {
                            bld[idx(int(nx), int(ny))] = B_MOUND1, spots_.push_back(idx(int(nx), int(ny)));
                            for (int q = 0; q < 3; ++q) later(K_ANT, nx + rng.range(-1.f, 1.f), ny + rng.range(-1.f, 1.f));
                        }
                    }
                    int ants = 0;
                    forNear(mx, my, 9, [&](Creature& o) { ants += !o.dead && (o.kind == K_ANT || o.kind == K_ANTSOLDIER); });
                    const int stage = bld[m] - B_MOUND1 + 1;
                    if (ants < 5 * stage && rng.chance(0.15f)) later(stage >= 2 && rng.chance(0.25f) ? K_ANTSOLDIER : K_ANT, mx + rng.range(-1.f, 1.f), my + rng.range(-1.f, 1.f));
                }
                return true;
            }
            const auto food = [&](int i) { return veg[i] >= 60 && !bld[i] && (tile[i] == T_GRASS || tile[i] == T_FOREST || tile[i] == T_SWAMP || tile[i] == T_GLOW); };
            if (food(ti)) return veg[ti] -= 40, c.carry = C_FOOD, true; // a pickup: veg regrows, so a colony does not eat the land bare
            const float ox = m >= 0 ? float(m % W) + 0.5f : c.x, oy = m >= 0 ? float(m / W) + 0.5f : c.y;
            for (int n = 0; n < 6; ++n) {
                const float x = ox + rng.range(-9.f, 9.f), y = oy + rng.range(-9.f, 9.f);
                if (passable(k, x, y) && food(idx(int(x), int(y)))) return c.tx = x, c.ty = y, true;
            }
            roam(ox, oy, 9);
            return true;
        }
        case K_ANTSOLDIER: {
            const int m = spotNear(c.x, c.y, 30, B_MOUND1, B_MOUND3);
            const float mx = m >= 0 ? float(m % W) + 0.5f : c.x, my = m >= 0 ? float(m / W) + 0.5f : c.y;
            if (!calm)
                if (Creature* foe = nearestFoe(k.sight, [&](Creature& o) { return !insectKin(o.kind) && !kinds[o.kind].aquatic && (m < 0 || dist2(o.x, o.y, mx, my) < 16.f * 16.f); })) {
                    fight(*foe, 1.3f); // every soldier near the mound picks the same intruder: a swarm
                    return true;
                }
            roam(mx, my, m >= 0 ? 7.f : 6.f);
            return true;
        }
        case K_MUTANT: {
            if (!calm)
                if (Creature* foe = nearestFoe(k.sight, preyOf)) {
                    const int kind = foe->kind;
                    const float fx = foe->x, fy = foe->y;
                    if (fight(*foe, 1.4f) && pop[K_MUTANT] < 50 && rng.chance(0.4f)) { // the victim is remade as one of them
                        if (isFolk(kind) || !insectKin(kind)) later(K_MUTANT, fx, fy);
                        if (rng.chance(0.15f)) addLog("A mutant spawned from its victim", fx, fy);
                    }
                    return true;
                }
            Creature* mass = nullptr;
            float bd = 20.f * 20.f;
            forNear(c.x, c.y, 20, [&](Creature& o) {
                const float d = dist2(o.x, o.y, c.x, c.y);
                if (!o.dead && o.kind == K_BROODMASS && d < bd) bd = d, mass = &o;
            });
            if (mass) roam(mass->x, mass->y, 10);
            else if (rng.chance(0.3f)) roam(c.x, c.y, 8);
            return true;
        }
        case K_ACIDBLOB: {
            if (!calm)
                if (Creature* foe = nearestFoe(k.sight, preyOf)) return fight(*foe, 1.4f), true;
            if (rng.chance(0.3f)) roam(c.x, c.y, 6);
            return true;
        }
        case K_BROODMASS: {
            if (!calm)
                if (Creature* foe = nearestFoe(2.4f, preyOf)) fight(*foe, 2.2f); // it bites whatever stands against it, but never moves
            c.tx = c.x, c.ty = c.y;
            return true;
        }
        case K_DRAGONEGG: return c.tx = c.x, c.ty = c.y, true;
        case K_DRAGON: { // a mother with eggs stays by the nest and burns anything that comes near
            if (calm) return false;
            const int n = spotNear(c.x, c.y, 18, B_NEST, B_NEST);
            if (n < 0) return false;
            const float nx = float(n % W) + 0.5f, ny = float(n / W) + 0.5f;
            int eggs = 0;
            forNear(nx, ny, 4, [&](Creature& o) { eggs += !o.dead && o.kind == K_DRAGONEGG; });
            if (!eggs) return false;
            Creature* foe = nullptr;
            float bd = 10.f * 10.f;
            forNear(nx, ny, 10, [&](Creature& o) {
                const float d = dist2(o.x, o.y, nx, ny);
                if (!o.dead && d < bd && o.kind != K_DRAGON && o.kind != K_DRAKE && !insectKin(o.kind) && !kinds[o.kind].aquatic) bd = d, foe = &o;
            });
            if (foe) fight(*foe, 1.6f);
            else if (dist2(c.x, c.y, nx, ny) > 36.f) c.tx = nx, c.ty = ny;
            else if (rng.chance(0.3f)) roam(nx, ny, 5);
            return true;
        }
        case K_LEVIATHAN: {
            if (!calm)
                if (Creature* foe = nearestFoe(k.sight, [&](Creature& o) { return preyOf(o) && (isFolk(o.kind) || c.food < 0.6f) && at(o.x, o.y) <= T_SAND; })) {
                    fight(*foe, 2.4f);
                    return true;
                }
            if (at(c.x, c.y) != T_DEEP) { // back to the deep
                for (int n = 0; n < 12; ++n) {
                    const float x = c.x + rng.range(-10.f, 10.f), y = c.y + rng.range(-10.f, 10.f);
                    if (at(x, y) == T_DEEP) return c.tx = x, c.ty = y, true;
                }
            } else if (rng.chance(0.3f)) roam(c.x, c.y, 14);
            return true;
        }
        case K_BANDITLORD: {
            if (calm) return false;
            if (Creature* foe = nearestFoe(k.sight * 0.7f, [&](Creature& o) { return isFolk(o.kind) && !o.st[ST_OUTLAW]; })) return fight(*foe, 1.5f), true;
            const Village* home = nullptr; // it camps a short walk from the nearest settlement
            float bd = 60.f * 60.f;
            for (const Village& v : villages)
                if (v.alive && !v.planned && dist2(float(v.x) + 0.5f, float(v.y) + 0.5f, c.x, c.y) < bd) bd = dist2(float(v.x) + 0.5f, float(v.y) + 0.5f, c.x, c.y), home = &v;
            if (!home) return roam(c.x, c.y, 10), true;
            const float hd = std::sqrt(bd);
            if (hd > 13.f) c.tx = float(home->x) + 0.5f, c.ty = float(home->y) + 0.5f;
            else if (hd < 7.f) c.tx = c.x + (c.x - float(home->x)) * 0.5f, c.ty = c.y + (c.y - float(home->y)) * 0.5f;
            else if (rng.chance(0.3f)) roam(c.x, c.y, 4);
            return true;
        }
        default: return false; // the drake and the ape hunt and roam like any predator
    }
}

void World::beastStep(Creature& c) {
    const KindDef& k = kinds[c.kind];
    const bool calm = rules.peacefulMonsters || (c.traits & TR_GENTLE);
    const bool beat = ((tick + c.id) & 31) == 0;
    const int ti = idx(std::clamp(int(c.x), 0, W - 1), std::clamp(int(c.y), 0, H - 1));
    switch (c.kind) {
        case K_DRAGONEGG:
            c.traits |= TR_FIREPROOF;
            if (bld[ti] == B_NEST) c.age += 1.f / YEAR; // a nest is warm: half the time to hatch
            if (c.age >= HATCH_YEARS) {
                c.kind = K_DRAKE, c.age = 0, c.hp = maxHp(c), c.food = 0.8f, ++births[K_DRAKE];
                addFx(FX_SPARK, c.x, c.y, 1.4f);
                if (rng.chance(0.4f)) addLog("A dragon egg hatched into a drake", c.x, c.y);
            }
            break;
        case K_DRAKE:
            c.traits |= TR_FIREPROOF;
            if (c.age >= DRAKE_YEARS) {
                c.kind = K_DRAGON, c.age = kinds[K_DRAGON].adultAge, c.hp = maxHp(c), c.food = 0.8f;
                addFx(FX_SPARK, c.x, c.y, 2.f);
                addLog("A drake has grown into a dragon", c.x, c.y);
            }
            break;
        case K_DRAGON: { // lay a clutch in a nest, building one if there is none beside her
            if (!beat || c.cool > 0 || calm || c.food < 0.6f || c.hp < maxHp(c) * 0.6f || pop[K_DRAGON] + pop[K_DRAKE] + pop[K_DRAGONEGG] >= 10 || !rng.chance(0.15f)) break;
            int n = spotNear(c.x, c.y, 8, B_NEST, B_NEST);
            if (n < 0) {
                if (bld[ti] || own[ti] || !landOk(tile[ti])) { c.cool = 300; break; }
                bld[ti] = B_NEST, spots_.push_back(ti), n = ti;
            }
            const float nx = float(n % W) + 0.5f, ny = float(n / W) + 0.5f;
            int eggs = 0;
            forNear(nx, ny, 4, [&](Creature& o) { eggs += !o.dead && o.kind == K_DRAGONEGG; });
            c.cool = YEAR + rng.below(YEAR); // a short wait, then try again
            if (eggs >= 4) break;
            for (int e = 1 + rng.below(3); e > 0; --e) later(K_DRAGONEGG, nx + rng.range(-0.7f, 0.7f), ny + rng.range(-0.5f, 0.5f));
            c.cool = 4 * YEAR + rng.below(YEAR), c.food -= 0.2f;
            addLog("A dragon laid her eggs in a nest", nx, ny);
            break;
        }
        case K_BROODMASS: {
            if (!beat) break;
            const int reach = 2 + std::min(4, int(c.age / 4.f)); // it spreads further as it ages
            for (int tries = 0; tries < 3; ++tries) {
                const int x = int(c.x) + rng.below(2 * reach + 1) - reach, y = int(c.y) + rng.below(2 * reach + 1) - reach;
                if (!in(x, y)) continue;
                const int i = idx(x, y);
                if (!landOk(tile[i]) || tile[i] == T_FUNGUS) continue;
                tile[i] = T_FUNGUS, veg[i] = 0, ore[i] = 0;
                if (bld[i] && bld[i] != B_MONOLITH && bld[i] != B_RUIN && bld[i] < B_MOUND1) bld[i] = bld[i] == B_FARM ? B_NONE : B_RUIN; // a monster ignores Gaia's covenant
                break;
            }
            int near = 0;
            forNear(c.x, c.y, 12, [&](Creature& o) { near += !o.dead && o.kind == K_MUTANT; });
            if (!calm && near < 4 && rng.chance(0.35f)) {
                const float x = c.x + rng.range(-1.6f, 1.6f), y = c.y + rng.range(-1.6f, 1.6f);
                if (passable(kinds[K_MUTANT], x, y)) later(K_MUTANT, x, y);
            }
            if (c.age >= 8.f && c.hp >= maxHp(c) * 0.9f && pop[K_BROODMASS] < 5 && rng.chance(0.03f)) { // it buds
                const float a = rng.range(0.f, 6.2831853f), d = rng.range(7.f, 12.f), x = c.x + std::cos(a) * d, y = c.y + std::sin(a) * d;
                if (passable(k, x, y) && landOk(at(x, y))) {
                    later(K_BROODMASS, x, y), c.age = 2.f;
                    addLog("A brood mass budded a new growth", x, y);
                }
            }
            break;
        }
        case K_ACIDBLOB: {
            if (!beat) break;
            if (tile[ti] <= T_WATER) { c.hp -= 4.f; break; } // water dilutes it
            auto dissolve = [&](int i) { // a monster ignores Gaia's covenant
                switch (tile[i]) {
                    case T_GRASS: case T_FOREST: case T_SWAMP: case T_GLOW: case T_FUNGUS: case T_TUNDRA: tile[i] = T_ASH, veg[i] = 0; break;
                    case T_HILL: tile[i] = T_SAND, veg[i] = 0; break;
                    case T_MOUNTAIN: tile[i] = T_HILL; break;
                    default: break;
                }
                ore[i] = 0;
                if (bld[i] && bld[i] != B_MONOLITH && bld[i] != B_RUIN && bld[i] < B_MOUND1) bld[i] = bld[i] == B_FARM ? B_NONE : B_RUIN;
            };
            dissolve(ti);
            const int nx = int(c.x) + rng.below(3) - 1, ny = int(c.y) + rng.below(3) - 1;
            if (in(nx, ny) && rng.chance(0.3f)) dissolve(idx(nx, ny));
            if (c.cool <= 0 && c.age >= k.adultAge && c.hp >= maxHp(c) * 0.9f && pop[K_ACIDBLOB] < 14 && rng.chance(0.15f)) { // splits in two
                later(K_ACIDBLOB, c.x + rng.range(-1.f, 1.f), c.y + rng.range(-1.f, 1.f));
                c.cool = 3 * YEAR, c.hp *= 0.6f;
            }
            break;
        }
        case K_LEVIATHAN: {
            if (!beat || calm) break;
            forNear(c.x, c.y, 6, [&](Creature& o) { // boats are no match for it
                if (o.dead || !o.sail || !rng.chance(0.5f)) return;
                o.dead = true, ++c.kills;
                addLog("A leviathan sank a settler boat", o.x, o.y);
                addFx(FX_BLAST, o.x, o.y, 1.2f);
            });
            for (int oy = -2; oy <= 2; ++oy)
                for (int ox = -2; ox <= 2; ++ox) {
                    const int x = int(c.x) + ox, y = int(c.y) + oy;
                    if (in(x, y) && bld[idx(x, y)] == B_DOCK && rng.chance(0.25f)) {
                        bld[idx(x, y)] = B_RUIN;
                        addLog("A leviathan dragged a dock beneath the waves", float(x), float(y));
                    }
                }
            break;
        }
        case K_APE: { // pounds the ground when anything it hunts closes in: the blow stuns everyone near
            if (((tick + c.id) % 48) != 0) break;
            if (c.hp < maxHp(c) * 0.5f) c.st[ST_RAGE] = std::max<uint16_t>(c.st[ST_RAGE], 200); // cornered, it enrages
            bool foe = false;
            forNear(c.x, c.y, 3.5f, [&](Creature& o) { foe |= !o.dead && o.kind != K_APE && (k.prey >> o.kind & 1) != 0; });
            if (!foe || calm) break;
            forNear(c.x, c.y, 3.2f, [&](Creature& o) {
                if (o.dead || o.kind == K_APE) return;
                o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 50);
                hurt(o, 6.f * dmgMul(c));
            });
            addFx(FX_DUST, c.x, c.y, 3.f);
            break;
        }
        case K_BANDITLORD: {
            if (calm) break;
            const Village* home = nullptr;
            float bd = 16.f * 16.f;
            for (const Village& v : villages)
                if (v.alive && !v.planned && dist2(float(v.x) + 0.5f, float(v.y) + 0.5f, c.x, c.y) < bd) bd = dist2(float(v.x) + 0.5f, float(v.y) + 0.5f, c.x, c.y), home = &v;
            if (((tick + c.id) & 127) == 0 && home) { // shakes down the nearest village
                Village& v = villages[home->id - 1];
                v.food = std::max(0.f, v.food - 3.f), v.loyalty = std::max(0.f, v.loyalty - 1.f), c.food = std::min(1.f, c.food + 0.2f);
                if (rng.chance(0.3f)) addLog("A bandit lord is shaking down " + v.name, c.x, c.y);
            }
            if (c.cool <= 0 && ((tick + c.id) & 63) == 0) { // gathers a gang of outlaws around him
                int gang = 0;
                forNear(c.x, c.y, 12, [&](Creature& o) { gang += !o.dead && isFolk(o.kind) && o.st[ST_OUTLAW]; });
                if (gang < 5) {
                    Creature* o = later(home ? Kind(home->kind) : K_HUMAN, c.x + rng.range(-2.f, 2.f), c.y + rng.range(-2.f, 2.f));
                    o->st[ST_OUTLAW] = 60000, o->food = 1.f;
                }
                c.cool = YEAR / 2;
            }
            break;
        }
        default: break;
    }
}

// New worlds start with a few ant colonies, leviathans in the open sea, a giant ape or two in the forests, and acid blobs in the swamps.
void World::seedBeasts() {
    auto pickTile = [&](int tries, auto&& ok) {
        for (int n = 0; n < tries; ++n) {
            const int x = rng.below(W), y = rng.below(H);
            if (ok(idx(x, y))) return idx(x, y);
        }
        return -1;
    };
    for (int n = std::max(2, W * H / 9000); n > 0; --n) { // ant colonies on open ground
        const int i = pickTile(60, [&](int t) { return (tile[t] == T_GRASS || tile[t] == T_DESERT) && !bld[t] && !own[t]; });
        if (i < 0) break;
        bld[i] = B_MOUND1, spots_.push_back(i);
        for (int a = 0; a < 4; ++a) spawn(K_ANT, float(i % W) + 0.5f + rng.range(-1.5f, 1.5f), float(i / W) + 0.5f + rng.range(-1.5f, 1.5f));
    }
    for (int n = std::max(1, W * H / 40000); n > 0; --n) { // leviathans, only in open deep water
        const int i = pickTile(200, [&](int t) {
            const int x = t % W, y = t / W;
            for (int oy = -4; oy <= 4; oy += 4)
                for (int ox = -4; ox <= 4; ox += 4)
                    if (!in(x + ox, y + oy) || tile[idx(x + ox, y + oy)] != T_DEEP) return false;
            return true;
        });
        if (i >= 0) spawn(K_LEVIATHAN, float(i % W) + 0.5f, float(i / W) + 0.5f);
    }
    for (int n = std::max(1, W * H / 50000); n > 0; --n) {
        const int i = pickTile(120, [&](int t) { return tile[t] == T_FOREST; });
        if (i >= 0) spawn(K_APE, float(i % W) + 0.5f, float(i / W) + 0.5f);
    }
    for (int n = W * H / 60000; n > 0; --n) {
        const int i = pickTile(150, [&](int t) { return tile[t] == T_SWAMP; });
        if (i >= 0) spawn(K_ACIDBLOB, float(i % W) + 0.5f, float(i / W) + 0.5f);
    }
}

} // namespace dm
