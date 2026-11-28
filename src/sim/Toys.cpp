// The big toys (wiki, Powers: Destruction and Chaos): napalm, atomic, antimatter and Tsar bombs, the Infinity Coin, the crab bomb and zombie infection.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::bigPower(Power p, int cx, int cy, int r) {
    if (isQPower(p)) { // the parallel workers' blocks
        const int w = (int(p) - PQ_FIRST) / 5;
        if (w == 0) powersW1(p, cx, cy, r); else if (w == 1) powersW2(p, cx, cy, r); else if (w == 2) powersW3(p, cx, cy, r);
        else if (w == 3) powersW4(p, cx, cy, r); else if (w == 4) powersW5(p, cx, cy, r); else powersW6(p, cx, cy, r);
        return;
    }
    const bool spare = rules.gaia == 0;
    auto disc = [&](int rad, auto&& f) {
        for (int y = std::max(0, cy - rad); y <= std::min(H - 1, cy + rad); ++y)
            for (int x = std::max(0, cx - rad); x <= std::min(W - 1, cx + rad); ++x) {
                const int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (d2 <= rad * rad) f(idx(x, y), d2);
            }
    };
    auto each = [&](float rad, auto&& f) { forNear(float(cx), float(cy), rad, [&](Creature& c) { if (!c.dead && std::hypot(c.x - float(cx), c.y - float(cy)) <= rad) f(c); }); };
    auto land = [&](int i) { return tile[i] > T_WATER && tile[i] != T_WALL; };
    switch (p) {
        case P_INFERNAL: case P_CORRUPT: case P_PERMAFROST: // three more biomes: ground that cannot burn away, ground that curses, ground that never thaws
            disc(r, [&](int i, int) {
                const Tile tl = Tile(tile[i]);
                if (tl > T_WATER && tl != T_WALL && tl != T_LAVA && tl != T_MOUNTAIN && tl != T_GLOW && tl != T_FUNGUS && rng.chance(0.75f)) {
                    biome[i] = uint8_t(p == P_INFERNAL ? 5 : p == P_CORRUPT ? 6 : 7);
                    if (p == P_PERMAFROST && (tl == T_GRASS || tl == T_FOREST || tl == T_SAND || tl == T_SWAMP) && !bld[i] && rng.chance(0.6f)) tile[i] = T_TUNDRA;
                }
            });
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            break;
        case P_FREEZE: // a block of ice for a few seconds
            each(float(r), [&](Creature& c) { if (!(c.traits & TR_FROSTHARDY) && !(genesOf(c) & GN_COLDRES)) c.st[ST_FROZEN] = 450; });
            addFx(FX_DUST, float(cx), float(cy), float(r));
            break;
        case P_PARADOX: case P_SINGULAR: case P_LEMON: case P_ARCANE: case P_GOO: case P_MUSH: { // more biomes, and the two that spread and consume
            const uint8_t id = uint8_t(p == P_PARADOX ? 8 : p == P_SINGULAR ? 9 : p == P_LEMON ? 10 : p == P_ARCANE ? 11 : p == P_GOO ? 12 : 13);
            disc(r, [&](int i, int) {
                const Tile tl = Tile(tile[i]);
                if (tl > T_WATER && tl != T_WALL && tl != T_LAVA && tl != T_MOUNTAIN && tl != T_GLOW && tl != T_FUNGUS && rng.chance(0.75f)) {
                    biome[i] = id;
                    if (p == P_ARCANE && (tl == T_GRASS || tl == T_FOREST) && !bld[i] && rng.chance(0.6f)) tile[i] = T_DESERT;
                    if (p == P_SINGULAR && (tl == T_GRASS || tl == T_FOREST) && !bld[i] && rng.chance(0.6f)) tile[i] = T_SWAMP;
                }
            });
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            if (p == P_GOO) addLog("Grey goo was released", float(cx), float(cy));
            break;
        }
        case Power(PY_ICE): case Power(PY_FLAME): case Power(PY_ANGLE): case Power(PY_BIOMASS): case Power(PY_PUMPKIN): case Power(PY_HIVE): case Power(PY_DESIRE): case Power(PY_GOLDBRAIN): case Power(PY_CORRBRAIN): {
            const int type = int(p) - PY_ICE;
            bool ok = raiseSpawner(type, cx, cy);
            for (int k = 0; k < 12 && !ok; ++k) ok = raiseSpawner(type, cx + rng.below(7) - 3, cy + rng.below(7) - 3);
            if (ok) addLog(std::string("A ") + kSpawners[type].name + " rose from the ground", float(cx), float(cy));
            break;
        }
        case P_REFORGE: // the weapon and armour of everyone under the brush are reforged: a new quality, and fresh from the forge
            each(float(r) + 1.f, [&](Creature& c) {
                if (!isFolk(c.kind)) return;
                const float roll = rng.uniform();
                const uint8_t q = roll < 0.02f ? uint8_t(Q_LEGEND) : roll < 0.1f ? uint8_t(Q_EPIC) : roll < 0.3f ? uint8_t(Q_RARE) : roll < 0.6f ? uint8_t(Q_FINE) : uint8_t(Q_COMMON);
                if (c.weapon) c.wq = q, c.wear[SL_WEAPON] = 0;
                if (c.armor) c.aq = q, c.wear[SL_ARMOR] = 0;
                addFx(FX_SPARK, c.x, c.y, 0.8f);
            });
            break;
        case P_POKE: // a poke: a little damage and a little sulk (wiki: Poke)
            each(float(r) + 0.5f, [&](Creature& c) { c.hp -= 1.f; bump(c, -5); addFx(FX_HIT, c.x, c.y, 0); });
            break;
        case P_DISPEL: // every blessing and boost under the brush is stripped away
            each(float(r) + 1.f, [&](Creature& c) {
                for (int st : {int(ST_ENCHANT), int(ST_SHIELD), int(ST_INSPIRED), int(ST_RAGE), int(ST_CAFF), int(ST_FESTIVE), int(ST_DREAM), int(ST_LOVE)}) c.st[st] = 0;
            });
            addFx(FX_SIGIL, float(cx), float(cy), float(r));
            break;
        case P_DIVINE: // divine light: madness, plague, curses, flames, possession and the rest of the afflictions are burnt away, and wounds close a little
            each(float(r) + 1.f, [&](Creature& c) {
                c.mad = 0, c.sick = 0, c.immune = true;
                for (int st : {int(ST_BURN), int(ST_POISON), int(ST_CURSE), int(ST_CONFUSED), int(ST_STARVE), int(ST_NIGHTMARE), int(ST_TANTRUM), int(ST_POSSESSED), int(ST_FOLLOWER), int(ST_SOUL), int(ST_FROZEN), int(ST_STUN), int(ST_SILENCE)}) c.st[st] = 0;
                c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.3f);
                addFx(FX_SPARK, c.x, c.y, 0.9f);
            });
            disc(r, [&](int i, int) { if (tile[i] == T_BLIGHT && rng.chance(0.4f)) tile[i] = T_ASH; });
            addFx(FX_SPARK, float(cx), float(cy), float(r) + 1.f);
            break;
        case P_POSSESS: { // one person is possessed: the people of the village follow them, and at the end of it they are sacrificed
            Creature* best = nullptr;
            float bd = 16.f;
            each(4.f, [&](Creature& c) {
                const float d = (c.x - float(cx)) * (c.x - float(cx)) + (c.y - float(cy)) * (c.y - float(cy));
                if (isFolk(c.kind) && d < bd) bd = d, best = &c;
            });
            if (!best) break;
            best->st[ST_POSSESSED] = 1800;
            const uint16_t vid = best->village;
            forNear(best->x, best->y, 14.f, [&](Creature& c) { if (!c.dead && c.village == vid && &c != best && isFolk(c.kind)) c.st[ST_FOLLOWER] = 1800; });
            addLog(nameOf(*best) + " was possessed and the people began to follow", best->x, best->y);
            break;
        }
        case P_NAPALM: { // a sea of fire: everything in a wide ring burns for a long time
            const int R = std::max(7, r * 2 + 3);
            addFx(FX_BLAST, float(cx), float(cy), float(R));
            each(float(R), [](Creature& c) { c.hp -= 120; c.st[ST_BURN] = 600; });
            disc(R, [&](int i, int) { if (rng.chance(0.7f)) ignite(i % W, i / W); });
            addLog("Napalm lit the sky", float(cx), float(cy));
            break;
        }
        case P_ATOMIC: case P_TSAR: {
            const int R = p == P_TSAR ? std::max(26, r * 7) : std::max(10, r * 3 + 4);
            addFx(FX_BLAST, float(cx), float(cy), float(R));
            each(float(R), [&](Creature& c) { c.hp -= 100000; });
            if (!spare) disc(R, [&](int i, int d2) {
                wreck(i);
                if (!land(i)) return;
                if (d2 <= R * R / 6) tile[i] = T_LAVA, veg[i] = 0, elev[i] = uint8_t(kTiles[T_LAVA].elev);      // the core melts
                else if (d2 <= R * R / 2) tile[i] = T_ASH, veg[i] = 0, biome[i] = 0;                            // the fireball
                else if (tile[i] == T_GRASS || tile[i] == T_FOREST) tile[i] = T_BLIGHT, veg[i] = 0;             // fallout poisons the rest
            });
            disc(R + 4, [&](int i, int d2) { if (d2 > R * R && rng.chance(0.2f)) ignite(i % W, i / W); });
            for (Creature& c : cr) if (!c.dead && std::hypot(c.x - float(cx), c.y - float(cy)) <= float(R) * 2.2f) c.sick = std::max<uint16_t>(c.sick, 900), c.immune = false; // radiation sickness
            addLog(p == P_TSAR ? "A Tsar bomb split the world" : "An atomic bomb fell", float(cx), float(cy));
            break;
        }
        case P_ANTIMATTER: { // the ground is simply gone
            const int R = std::max(6, r * 2 + 2);
            addFx(FX_BLAST, float(cx), float(cy), float(R));
            each(float(R), [](Creature& c) { c.hp -= 100000; });
            if (!spare) disc(R, [&](int i, int) {
                if (tile[i] == T_WALL) return;
                bld[i] = 0, biome[i] = 0, ore[i] = 0, fire[i] = 0, veg[i] = 0, tile[i] = T_DEEP, elev[i] = uint8_t(kTiles[T_DEEP].elev);
            });
            addLog("Antimatter annihilated the land", float(cx), float(cy));
            break;
        }
        case P_INFINITY: { // half of everything alive snaps away
            int gone = 0;
            for (Creature& c : cr)
                if (!c.dead && rng.chance(0.5f)) c.hp = -1, c.dead = true, ++gone;
            addFx(FX_BLAST, float(W) * 0.5f, float(H) * 0.5f, 6.f);
            addLog("The Infinity Coin took half of all life (" + std::to_string(gone) + ")", float(cx), float(cy));
            break;
        }
        case P_CRABBOMB: { // a rave of crabs
            const int n = 40 + r * 8;
            for (int i = 0; i < n; ++i) spawn(K_CRAB, float(cx) + rng.range(-float(r) - 4.f, float(r) + 4.f), float(cy) + rng.range(-float(r) - 4.f, float(r) + 4.f));
            addFx(FX_SPARK, float(cx), float(cy), float(r) + 4.f);
            addLog("A crab bomb went off", float(cx), float(cy));
            break;
        }
        case P_ZOMBIE: { // everyone under the brush rises as the undead; the bite spreads (undead already hunt the living)
            each(float(r) + 1.f, [&](Creature& c) {
                if (c.kind == K_UNDEAD || c.kind == K_SPECTRE) return;
                c.kind = K_UNDEAD, c.age = 1.f, c.hp = maxHp(c), c.village = 0, c.follow = 0, c.job = J_IDLE, c.st[ST_OUTLAW] = 0, c.food = 0.8f;
            });
            addFx(FX_DUST, float(cx), float(cy), float(r) + 1.f);
            break;
        }
        default: break;
    }
}

} // namespace dm
