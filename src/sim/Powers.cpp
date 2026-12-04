// God powers and disasters.
#include <algorithm>
#include <cmath>

#include "sim/W4.hpp"

namespace dm {

const char* const kPowerNames[P_COUNT] = {"lightning", "fire",  "rain",   "bless",   "plague",  "madness", "smite",
                                          "meteor",    "bomb",  "quake",  "volcano", "tornado", "discord", "harmony",
                                          "raise",     "lower", "acid",   "gift",    "strip",
                                          "crown",     "uprising", "drought", "frost",  "storm",
                                          "locusts",
                                          "verdant",   "oasis", "enchant", "cleanse", "resurrect", "shape", "banish", "mutate", "stasis", "timewarp", "ward", "charm", "flood", "monolith", "aegis", "fury", "muse", "venom", "hex", "snowcloud", "acidcloud", "hellcloud", "lifecloud", "loot", "legend", "clone", "ragecloud", "magiccloud", "ashcloud", "lavacloud", "geyser", "acidgeyser", "savanna", "jungle", "crystal", "candy", "bush", "friendship", "spite", "gold", "silver", "mythril", "adamant", "crashsite", "runestorm", "circle", "shipwreck", "whirlpool", "prophet", "festival", "tome", "babel", "tame", "horde", "evolve", "eggstorm",
                                          "boonbomb", "banebomb", "mutategene", "clonestrain", "purgestrain", "whisper_realm", "whisper_culture", "whisper_clan", "whisper_faith",
                                          "raiseruin", "planttreasure", "wanderhero", "cursesite", "teleport", "skeletons", "sever", "unity"};
const char* const kBigPowerNames[PX_COUNT] = {"infernal", "corrupt", "permafrost", "freeze", "napalm", "atomic", "antimatter", "tsar", "infinity", "crabbomb", "zombie",
    "paradox", "singular", "lemon", "arcane", "", "", "", "",
    "icetower", "flametower", "angletower", "biomass", "pumpkin", "hive", "desire", "goldbrain", "corrbrain", "reforge", "goo", "mush", "possess", "dispel", "divine", "poke"};

void World::power(Power p, int cx, int cy, int r) {
    if (!in(cx, cy)) return;
    if (isBigPower(p)) return bigPower(p, cx, cy, r); // Toys.cpp
    if (p >= PW_BUILD0) return raiseBuilding(int(p) - PW_BUILD0, cx, cy); // the Build tab (Skyline.cpp)
    if (p >= GP_LOOTDROP) return gearPower(p, cx, cy, r);
    if (p >= PW_HOT) return worldPower(p, cx, cy, r); // Extras: weather, plagues, roads, cataclysms, map tools
    auto disc = [&](int rad, auto&& f) { // f(tile index, squared distance)
        for (int y = cy - rad; y <= cy + rad; ++y)
            for (int x = cx - rad; x <= cx + rad; ++x)
                if (in(x, y) && (x - cx) * (x - cx) + (y - cy) * (y - cy) <= rad * rad) f(idx(x, y), (x - cx) * (x - cx) + (y - cy) * (y - cy));
    };
    auto each = [&](float rad, auto&& f) { // every creature within rad
        for (auto& c : cr)
            if ((c.x - cx) * (c.x - cx) + (c.y - cy) * (c.y - cy) <= rad * rad) f(c);
    };
    auto land = [&](int i) { return tile[i] > T_WATER; };
    auto set = [&](int i, Tile t) { if (tile[i] == T_WALL) return; tile[i] = t, elev[i] = uint8_t(kTiles[t].elev + rng.below(8)), veg[i] = 0, fire[i] = 0; };
    const Kingdom* realm = own[idx(cx, cy)] ? kingdom(villages[own[idx(cx, cy)] - 1].kingdom) : nullptr;

    const bool spare = rules.gaia == 0; // Gaia's covenant: disasters hurt the living but leave the land alone
    if (rules.gaia == 2 && (p == P_BOMB || p == P_METEOR || p == P_QUAKE || p == P_VOLCANO)) r = r * 3 / 2 + 1; // and amplified, they reach further
    switch (p) {
        case P_LIGHTNING:
            each(1.6f, [](Creature& c) { c.hp -= 200; });
            addFx(FX_BOLT, float(cx), float(cy), 1);
            disc(1, [&](int i, int) { ignite(i % W, i / W); });
            break;
        case P_FIRE: disc(r, [&](int i, int) { ignite(i % W, i / W); }); break;
        case P_RAIN:
            addFx(FX_RAIN, float(cx), float(cy), float(r));
            disc(r, [&](int i, int) {
                fire[i] = 0; // stepTiles drops it from the burning list
                if (tile[i] == T_BLIGHT && rng.chance(0.3f)) tile[i] = T_ASH; // rain washes blight out
                if (tile[i] == T_ASH && rng.chance(0.3f)) tile[i] = T_GRASS;
                if (tile[i] == T_GRASS || tile[i] == T_FOREST) veg[i] = uint8_t(std::min(255, veg[i] + 60));
            });
            break;
        case P_BLESS:
            each(float(r), [&](Creature& c) { c.hp = maxHp(c), c.food = 1, c.sick = c.mad = 0, c.cool = 0; c.st[ST_CURSE] = c.st[ST_POISON] = c.st[ST_BURN] = 0; c.st[ST_SHIELD] = 600; c.joy = uint8_t(std::min(100, c.joy + 15)); });
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            disc(r, [&](int i, int) {
                fire[i] = 0;
                if (tile[i] == T_ASH || tile[i] == T_BLIGHT) tile[i] = T_GRASS;
                if (tile[i] == T_GRASS || tile[i] == T_FOREST) veg[i] = 255;
                if (bld[i] == B_HALL) villages[own[i] - 1].food += 30;
            });
            break;
        case P_RAISE:
        case P_LOWER: { // walk each tile one step up or down the height ladder
            static const Tile ladder[] = {T_DEEP, T_WATER, T_SAND, T_GRASS, T_HILL, T_MOUNTAIN, T_SNOW};
            disc(r, [&](int i, int) {
                if (!rng.chance(0.25f)) return;
                int at = 3; // forest, swamp, desert and the rest count as lowland
                for (int n = 0; n < 7; ++n)
                    if (ladder[n] == tile[i]) at = n;
                at = std::clamp(at + (p == P_RAISE ? 1 : -1), 0, 6);
                if (ladder[at] == tile[i]) return;
                set(i, ladder[at]);
                if (at <= 1 || at >= 5) bld[i] = B_NONE, road[i] = 0;
                if (at == 3) veg[i] = 120;
            });
            break;
        }
        case P_GIFT:
        case P_STRIP:
            each(float(r), [&](Creature& c) { c.traits = p == P_GIFT ? addTraits(c.traits, brushTraits) : CTraits(c.traits & ~brushTraits); });
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            break;
        case P_CROWN: { // the nearest adult under the brush takes the throne of their realm
            Creature* best = nullptr;
            float bd = float(std::max(2, r) * std::max(2, r));
            each(float(std::max(2, r)), [&](Creature& c) {
                float d = (c.x - cx) * (c.x - cx) + (c.y - cy) * (c.y - cy);
                if (isFolk(c.kind) && kingdomOf(c) && c.age >= kinds[c.kind].adultAge && d <= bd) bd = d, best = &c;
            });
            if (!best) break;
            crown(*best);
            addLog("The gods crowned " + kingdoms[kingdomOf(*best) - 1].kingName + " of " + kingdoms[kingdomOf(*best) - 1].name, best->x, best->y);
            addFx(FX_SPARK, best->x, best->y, 2);
            break;
        }
        case P_UPRISING: {
            Village* v = own[idx(cx, cy)] ? village(own[idx(cx, cy)]) : nullptr;
            if (!v || v->planned) break;
            const uint16_t old = v->kingdom;
            if (Kingdom* nk = secede(*v, 0)) setWar(old, nk->id, true, WT_REBELLION), marchingOrders();
            break;
        }
        case P_DROUGHT:
            disc(r, [&](int i, int) {
                veg[i] = uint8_t(veg[i] * 0.8f);
                if (!rng.chance(0.06f) || bld[i]) return;
                if (tile[i] == T_GRASS || tile[i] == T_TUNDRA) set(i, T_DESERT);
                else if (tile[i] == T_FOREST || tile[i] == T_SWAMP) set(i, T_GRASS);
            });
            break;
        case P_FROST:
            each(float(r), [&](Creature& c) { if (!(c.traits & TR_FROSTHARDY) && !(genesOf(c) & GN_COLDRES)) c.hp -= 1; });
            disc(r, [&](int i, int) {
                fire[i] = 0, veg[i] = uint8_t(veg[i] * 0.9f);
                if (rng.chance(0.06f) && !bld[i] && (tile[i] == T_GRASS || tile[i] == T_DESERT || tile[i] == T_SAND || tile[i] == T_SWAMP)) set(i, T_TUNDRA);
            });
            break;
        case P_ACID:
            addFx(FX_ACID, float(cx), float(cy), float(r));
            each(float(r), [](Creature& c) { c.hp -= 2; c.st[ST_POISON] = 600; });
            disc(r, [&](int i, int) {
                fire[i] = 0, veg[i] = 0;
                if (tile[i] == T_FOREST && rng.chance(0.15f)) tile[i] = T_GRASS;
                if (bld[i] == B_FARM && rng.chance(0.1f)) bld[i] = B_NONE;
            });
            break;
        case P_PLAGUE: each(float(r), [](Creature& c) { if (!c.immune) c.sick = 600; }); break;
        case P_MADNESS: each(float(r), [](Creature& c) { c.mad = 1500; }); break;
        case P_SMITE: each(float(r), [](Creature& c) { c.hp = -1; }); break;
        case P_BOMB: {
            int R = std::max(2, r);
            each(R + 1.f, [](Creature& c) { c.hp -= 300; });
            addFx(FX_BLAST, float(cx), float(cy), R + 2.f);
            if (!spare) disc(R, [&](int i, int) { wreck(i); if (land(i) && tile[i] != T_MOUNTAIN && tile[i] != T_SNOW && tile[i] != T_WALL) set(i, T_ASH); });
            disc(R + 2, [&](int i, int d) { if (d > R * R) ignite(i % W, i / W); });
            break;
        }
        case P_METEOR: {
            int R = std::max(3, r);
            each(R + 2.f, [](Creature& c) { c.hp -= 500; });
            addFx(FX_BLAST, float(cx), float(cy), R + 5.f);
            if (!spare) disc(R + 2, [&](int i, int d) {
                wreck(i);
                if (d <= R * R / 4) set(i, T_LAVA);
                else if (d <= R * R) set(i, T_HILL);
                else if (land(i) && tile[i] < T_HILL) set(i, T_ASH);
            });
            disc(R + 5, [&](int i, int d) { if (d > (R + 2) * (R + 2)) ignite(i % W, i / W); });
            addLog("A meteor struck" + (realm ? " " + realm->name : std::string(" the wilds")), float(cx), float(cy));
            break;
        }
        case P_QUAKE: {
            int R = std::max(6, r * 2);
            each(float(R), [](Creature& c) { c.hp -= 8; });
            addFx(FX_DUST, float(cx), float(cy), float(R));
            ex.cata.push_back({CA_CRACKS, 0, uint16_t(R), 0, 420, float(cx) + 0.5f, float(cy) + 0.5f, 0, 0, uint32_t(rng.next())});
            if (!spare) disc(R, [&](int i, int) { if (bld[i] && rng.chance(0.7f)) wreck(i); });
            for (int n = 0, x = cx, y = cy; n < R && !spare; ++n) { // a fissure opens and fills with lava
                if (in(x, y) && land(idx(x, y))) wreck(idx(x, y)), set(idx(x, y), T_LAVA);
                x += rng.below(3) - 1, y += rng.below(3) - 1;
            }
            addLog("An earthquake shook" + (realm ? " " + realm->name : std::string(" the wilds")), float(cx), float(cy));
            break;
        }
        case P_VOLCANO: {
            int R = std::max(4, r);
            if (!spare) disc(R, [&](int i, int d) { wreck(i), set(i, d <= 2 ? T_LAVA : d <= R * R / 4 ? T_MOUNTAIN : T_HILL); });
            if (!spare) hazards.push_back({H_VENT, float(cx), float(cy), 0, 0, 1500, R});
            addFx(FX_BLAST, float(cx), float(cy), R + 2.f);
            addLog("A volcano erupted" + (realm ? " in " + realm->name : std::string(" in the wilds")), float(cx), float(cy));
            break;
        }
        case P_STORM:
            hazards.push_back({H_RAIN, float(cx), float(cy), rng.range(-0.08f, 0.08f), rng.range(-0.08f, 0.08f), 1800, std::max(6, r + 4)});
            break;
        case P_GEYSER: case P_ACIDGEYSER: // a vent that spouts for a few years: water douses fires and mends, acid eats everything near
            hazards.push_back({uint8_t(p == P_GEYSER ? H_GEYSER : H_ACIDGEYSER), float(cx) + 0.5f, float(cy) + 0.5f, 0, 0, 2700, 4});
            addFx(p == P_GEYSER ? FX_RAIN : FX_ACID, float(cx), float(cy), 3.f);
            break;
        case P_SNOWCLOUD: case P_ACIDCLOUD: case P_HELLCLOUD: case P_LIFECLOUD: case P_RAGECLOUD: case P_MAGICCLOUD: case P_ASHCLOUD: case P_LAVACLOUD: {
            const uint8_t type = p == P_SNOWCLOUD ? H_SNOWC : p == P_ACIDCLOUD ? H_ACIDC : p == P_HELLCLOUD ? H_HELLC : p == P_LIFECLOUD ? H_LIFEC : p == P_RAGECLOUD ? H_RAGEC : p == P_MAGICCLOUD ? H_MAGICC : p == P_ASHCLOUD ? H_ASHC : H_LAVAC;
            hazards.push_back({type, float(cx), float(cy), rng.range(-0.06f, 0.06f), rng.range(-0.06f, 0.06f), 2400, std::max(6, r + 4)});
            break;
        }
        case P_LOCUST:
            hazards.push_back({H_LOCUST, float(cx), float(cy), rng.range(-0.15f, 0.15f), rng.range(-0.15f, 0.15f), 1200, std::max(3, r)});
            break;
        case P_TORNADO:
            hazards.push_back({H_TORNADO, float(cx), float(cy), rng.range(-0.2f, 0.2f), rng.range(-0.2f, 0.2f), 700, std::max(2, r / 2)});
            break;
        case P_DISCORD:
        case P_HARMONY: {
            if (!realm) break;
            if (p == P_HARMONY) {
                while (!kingdoms[realm->id - 1].wars.empty()) {
                    uint16_t o = realm->wars.back();
                    setWar(realm->id, o, false);
                    addLog(realm->name + " and " + kingdoms[o - 1].name + " made peace", float(cx), float(cy));
                }
            } else {
                const Village* target = nullptr;
                int bd = 1 << 30;
                for (auto& u : villages) {
                    int d = (u.x - cx) * (u.x - cx) + (u.y - cy) * (u.y - cy);
                    if (u.alive && !u.planned && u.kingdom != realm->id && !atWar(realm->id, u.kingdom) && d < bd) bd = d, target = &u;
                }
                if (!target) break;
                setWar(realm->id, target->kingdom, true, WT_DIVINE);
                addLog(realm->name + " was driven to war with " + kingdoms[target->kingdom - 1].name, float(cx), float(cy));
            }
            marchingOrders();
            break;
        }
        case P_VERDANT: // life surges back: bare ground greens, grass grows into forest
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            disc(r, [&](int i, int) {
                fire[i] = 0;
                if (bld[i] || !rng.chance(0.3f)) return;
                const Tile t = Tile(tile[i]);
                if (t == T_ASH || t == T_BLIGHT || t == T_DESERT || t == T_TUNDRA || t == T_SAND || t == T_HILL) set(i, T_GRASS);
                else if (t == T_GRASS && rng.chance(0.4f)) set(i, T_FOREST);
                if (tile[i] == T_GRASS || tile[i] == T_FOREST) veg[i] = 255;
            });
            break;
        case P_OASIS: { // a spring wells up in the middle, and green spreads around it
            const int core = std::max(1, r / 3);
            addFx(FX_RAIN, float(cx), float(cy), float(r));
            disc(r, [&](int i, int d2) {
                if (bld[i] || tile[i] == T_DEEP) return;
                if (d2 <= core * core) set(i, T_WATER);
                else if (land(i) && tile[i] != T_MOUNTAIN && tile[i] != T_LAVA && tile[i] != T_SNOW) {
                    if (tile[i] != T_FOREST && tile[i] != T_GRASS) set(i, T_GRASS);
                    else if (rng.chance(0.2f)) set(i, T_FOREST);
                    veg[i] = 255;
                }
            });
            break;
        }
        case P_ENCHANT: // forest and grass turn to glowing groves that heal whoever walks in them
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            disc(r, [&](int i, int) {
                if (!bld[i] && (tile[i] == T_FOREST || tile[i] == T_GRASS) && rng.chance(0.2f)) set(i, T_GLOW);
            });
            break;
        case P_CLEANSE: // washes out plague, madness and blight, and leaves its subjects immune
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            each(float(r), [](Creature& c) { c.sick = c.mad = 0, c.immune = true; });
            disc(r, [&](int i, int) {
                fire[i] = 0;
                if (tile[i] == T_BLIGHT) set(i, T_GRASS);
            });
            break;
        case P_RESURRECT: { // the fallen under the brush stand up again, as their own people
            for (size_t i = graves.size(); i-- > 0;) {
                const Grave g = graves[i];
                if ((g.x - cx) * (g.x - cx) + (g.y - cy) * (g.y - cy) > float(r * r)) continue;
                const int t = idx(int(g.x), int(g.y));
                Kind k = K_HUMAN;
                if (own[t]) k = Kind(villages[own[t] - 1].kind);
                if (spawn(k, g.x, g.y)) addFx(FX_SPARK, g.x, g.y, 1.5f), graves.erase(graves.begin() + long(i));
            }
            break;
        }
        case P_SHAPE: // animals take a new form
            each(float(r), [&](Creature& c) {
                static const Kind forms[] = {K_RABBIT, K_DEER, K_WOLF, K_BEAR, K_BOAR};
                if (isFolk(c.kind) || kKinds[c.kind].aquatic || c.kind == K_DRAGON || c.kind == K_UNDEAD || c.kind == K_TROLL) return;
                c.kind = forms[rng.below(5)], c.hp = maxHp(c);
                addFx(FX_SPARK, c.x, c.y, 1.f);
            });
            break;
        case P_BANISH: // everyone under the brush is flung to a random corner of the world
            each(float(r), [&](Creature& c) {
                for (int tries = 0; tries < 60; ++tries) {
                    const int x = rng.below(W), y = rng.below(H);
                    if (!passable(kinds[c.kind], float(x) + 0.5f, float(y) + 0.5f)) continue;
                    addFx(FX_SPARK, c.x, c.y, 1.2f);
                    c.x = c.tx = float(x) + 0.5f, c.y = c.ty = float(y) + 0.5f, c.village = 0, c.follow = 0;
                    addFx(FX_SPARK, c.x, c.y, 1.2f);
                    break;
                }
            });
            break;
        case P_SEVER: { // Discord: the realm under the brush loses every alliance it has
            if (!realm || realm->allies.empty()) break;
            const uint16_t id = realm->id;
            for (uint16_t o : std::vector<uint16_t>(kingdoms[id - 1].allies)) {
                addLog("Discord split " + pactName(id, o) + ": " + kingdoms[id - 1].name + " left " + kingdoms[o - 1].name, float(cx), float(cy));
                setAlly(id, o, false);
            }
            addFx(FX_BLAST, float(cx), float(cy), 2.f);
            break;
        }
        case P_UNITY: { // Unity: every realm with a village near the brush swears an alliance with the others (up to three each), even out of war
            std::vector<uint16_t> near;
            for (const Village& u : villages)
                if (u.alive && !u.planned && std::hypot(float(u.x - cx), float(u.y - cy)) < 14.f + float(r) * 2.f && std::find(near.begin(), near.end(), u.kingdom) == near.end()) near.push_back(u.kingdom);
            for (size_t i = 0; i < near.size(); ++i)
                for (size_t j = i + 1; j < near.size(); ++j) {
                    const uint16_t a = near[i], b = near[j];
                    if (allied(a, b) || kingdoms[a - 1].allies.size() >= 3 || kingdoms[b - 1].allies.size() >= 3) continue;
                    if (atWar(a, b)) setWar(a, b, false);
                    setAlly(a, b, true);
                    addLog(kingdoms[a - 1].name + " and " + kingdoms[b - 1].name + " swore " + pactName(a, b), float(cx), float(cy));
                }
            marchingOrders();
            addFx(FX_SPARK, float(cx), float(cy), 3.f + float(r));
            break;
        }
        case P_TELEPORT: // everyone under the brush blinks to open ground a short way off (20-60 tiles), keeping home, kin and work; Banish is the far, homeless version
            each(float(r), [&](Creature& c) {
                for (int tries = 0; tries < 40; ++tries) {
                    const float a = rng.uniform() * 6.2832f, d = 20.f + rng.uniform() * 40.f;
                    const float x = std::clamp(c.x + std::cos(a) * d, 1.f, float(W) - 2.f), y = std::clamp(c.y + std::sin(a) * d, 1.f, float(H) - 2.f);
                    if (!passable(kinds[c.kind], x, y)) continue;
                    addFx(FX_SPARK, c.x, c.y, 1.2f);
                    c.x = c.tx = x, c.y = c.ty = y, c.follow = 0;
                    addFx(FX_SPARK, c.x, c.y, 1.2f);
                    break;
                }
            });
            break;
        case P_SKELETONS: // the dead claw out of the ground: a few skeletons per brush radius, hostile to the living
            for (int i = 0, n = 2 + r; i < n; ++i) {
                const float x = float(cx) + (rng.uniform() - 0.5f) * float(r) * 2.f, y = float(cy) + (rng.uniform() - 0.5f) * float(r) * 2.f;
                if (in(int(x), int(y)) && passable(kinds[K_UNDEAD], x, y) && spawn(K_UNDEAD, x, y)) addFx(FX_DUST, x, y, 1.5f);
            }
            break;
        case P_AEGIS: each(float(r), [](Creature& c) { c.st[ST_SHIELD] = 1500; }), addFx(FX_SPARK, float(cx), float(cy), float(r)); break;
        case P_FURY: each(float(r), [](Creature& c) { c.st[ST_RAGE] = 1200; }), addFx(FX_BLAST, float(cx), float(cy), float(r) * 0.6f); break;
        case P_MUSE: each(float(r), [](Creature& c) { c.st[ST_INSPIRED] = 1500; c.joy = uint8_t(std::min(100, c.joy + 20)); }), addFx(FX_SPARK, float(cx), float(cy), float(r)); break;
        case P_VENOM: each(float(r), [](Creature& c) { c.st[ST_POISON] = 900; }), addFx(FX_ACID, float(cx), float(cy), float(r)); break;
        case P_HEX: each(float(r), [](Creature& c) { c.st[ST_CURSE] = 1500; c.joy = uint8_t(std::max(0, int(c.joy) - 25)); }), addFx(FX_DUST, float(cx), float(cy), float(r)); break;
        case P_LOOT: // loot rain: everyone under the brush finds a full kit (all six slots), any doctrine, mostly ordinary but sometimes epic
            each(float(r), [&](Creature& c) {
                if (isFolk(c.kind)) giveRandomKit(c);
            });
            addFx(FX_SPARK, float(cx), float(cy), float(r) + 1.f);
            break;
        case P_CLONE: { // clone rain: every creature under the brush gets a twin: same traits, skills and kit
            std::vector<Creature> twins;
            each(float(r), [&](Creature& c) {
                if (!c.dead && twins.size() < 40 && cr.size() + twins.size() < 14000) {
                    Creature t = c;
                    t.id = nextId++, t.x += rng.range(-0.8f, 0.8f), t.y += rng.range(-0.8f, 0.8f), t.tx = t.x, t.ty = t.y, t.kills = 0, t.relic = 0, t.follow = 0;
                    if (passable(kinds[t.kind], t.x, t.y)) twins.push_back(t);
                }
            });
            for (auto& t : twins) born_.push_back(t), ++births[t.kind];
            addFx(FX_SPARK, float(cx), float(cy), float(r) + 1.f);
            break;
        }
        case P_SAVANNA: case P_JUNGLE: case P_CRYSTAL: case P_CANDY: // biome seeds: a skin of savanna, jungle, crystal or candy over the land
            disc(r, [&](int i, int) {
                const Tile t = Tile(tile[i]);
                if (t > T_WATER && t != T_WALL && t != T_LAVA && t != T_MOUNTAIN && t != T_SNOW && t != T_GLOW && t != T_FUNGUS && rng.chance(0.75f)) biome[i] = uint8_t(p == P_SAVANNA ? 1 : p == P_JUNGLE ? 2 : p == P_CRYSTAL ? 3 : 4);
            });
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            break;
        case P_FRIENDSHIP: case P_SPITE: { // the realm under the brush and the nearest other realm: made friends (an alliance), or made enemies (a war)
            if (!realm) break;
            const Village* other = nullptr;
            int bd = 1 << 30;
            for (auto& u : villages)
                if (u.alive && !u.planned && u.kingdom != realm->id && realmsConnected(realm->id, u.kingdom)) {
                    const int d = (u.x - cx) * (u.x - cx) + (u.y - cy) * (u.y - cy);
                    if (d < bd) bd = d, other = &u;
                }
            if (!other) break;
            const uint16_t a = realm->id, b = other->kingdom;
            if (p == P_FRIENDSHIP && !allied(a, b) && kingdoms[a - 1].allies.size() < 3 && kingdoms[b - 1].allies.size() < 3) {
                if (atWar(a, b)) setWar(a, b, false);
                setAlly(a, b, true);
                addLog(kingdoms[a - 1].name + " and " + kingdoms[b - 1].name + " became friends", float(cx), float(cy));
            } else if (p == P_SPITE && !atWar(a, b)) {
                if (allied(a, b)) setAlly(a, b, false);
                setWar(a, b, true, WT_SPITE);
                addLog("Spite poisoned the hearts of " + kingdoms[a - 1].name + " and " + kingdoms[b - 1].name, float(cx), float(cy));
            }
            addFx(FX_SPARK, float(cx), float(cy), 3.f);
            break;
        }
        case P_TAME: case P_HORDE: case P_EVOLVE: case P_EGGSTORM: menageriePower(p, cx, cy, r); break; // Menagerie.cpp
        case P_PROPHET: case P_FESTIVAL: case P_TOME: case P_BABEL: culturePower(p, cx, cy, r); break; // Culture.cpp
        case P_RAISERUIN: case P_PLANTTREASURE: case P_WANDERHERO: case P_CURSESITE: adventurePower(p, cx, cy, r); break; // Adventure.cpp
        case P_WHISPER_REALM: case P_WHISPER_CULTURE: case P_WHISPER_CLAN: case P_WHISPER_FAITH: traitPower(p, cx, cy, r); break; // Traits.cpp
        case P_SHIPWRECK: // every boat under the brush goes down; the debris floats for a while
            sinkBoats(float(cx) + 0.5f, float(cy) + 0.5f, float(r) + 1.f, "was wrecked by the gods");
            if (tile[idx(cx, cy)] <= T_WATER) flotsam.push_back({float(cx) + 0.5f, float(cy) + 0.5f, tick});
            addFx(FX_DUST, float(cx), float(cy), float(r));
            break;
        case P_WHIRLPOOL: whirlpool(float(cx) + 0.5f, float(cy) + 0.5f, std::max(3, r)); break;
        case P_BUSH: // fruit bushes on grass and in forest: villages and wanderers eat from them
            disc(r, [&](int i, int) {
                if ((tile[i] == T_GRASS || tile[i] == T_FOREST) && !bld[i] && !ore[i] && rng.chance(0.3f)) ore[i] = 5;
            });
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            break;
        case P_GOLD: case P_SILVER: case P_MYTHRIL: case P_ADAMANT: // ore deposits on the land under the brush
            disc(r, [&](int i, int) {
                if (land(i) && tile[i] != T_WALL && tile[i] != T_LAVA && !bld[i] && rng.chance(0.35f)) ore[i] = uint8_t(p == P_GOLD ? 1 : p == P_SILVER ? 2 : p == P_MYTHRIL ? 3 : 4);
            });
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            break;
        case P_RUNESTORM: runeStorm(cx, cy, r); break;
        case P_CIRCLE: raiseCircle(cx, cy); break;
        case P_CRASH: // crash site: a stricken UFO plunges to earth and leaves a wreck for villages to salvage
            crashUfo(float(cx), float(cy));
            break;
        case P_LEGEND: { // forge legend: the nearest person is given a legendary weapon and armour of the highest tier
            Creature* best = nullptr;
            float bd = 36.f;
            for (auto& c : cr) {
                const float d = (c.x - cx) * (c.x - cx) + (c.y - cy) * (c.y - cy);
                if (!c.dead && isFolk(c.kind) && d < bd) bd = d, best = &c;
            }
            if (!best) break;
            const int doc = rng.below(DO_COUNT);
            best->weapon = uint8_t(1 + doc * ITIERS + ITIERS - 1), best->armor = uint8_t(1 + doc * ITIERS + ITIERS - 1), best->wq = best->aq = Q_LEGEND;
            best->wseed = uint16_t(rng.below(4096)), best->aseed = uint16_t(rng.below(4096));
            addFx(FX_BLAST, best->x, best->y, 2.f);
            addLog(nameOf(*best) + " was armed by the gods with " + itemLabel(best->weapon, best->wq, best->wseed, false), best->x, best->y);
            break;
        }
        case P_MONOLITH: { // a standing stone that rewrites whoever lingers near it, while the monoliths law is on
            const int i = idx(cx, cy);
            if (bld[i] || !land(i) || tile[i] == T_MOUNTAIN || tile[i] == T_LAVA) break;
            bld[i] = B_MONOLITH, monolithsKnown_ = false;
            addFx(FX_BLAST, float(cx), float(cy), 2.f);
            break;
        }
        case P_FLOOD: { // the sea rises over low coast: beaches and lowland drown, buildings wash away, the rest turns to sand
            const int R = std::max(3, r);
            addFx(FX_RAIN, float(cx), float(cy), float(R));
            disc(R, [&](int i, int d2) {
                if (!land(i) || tile[i] == T_MOUNTAIN || tile[i] == T_SNOW || tile[i] == T_HILL || tile[i] == T_LAVA || elev[i] > 140) return;
                const float depth = 1.f - float(d2) / float(R * R + 1); // deepest at the centre
                if (!rng.chance(0.25f + 0.6f * depth)) return;
                wreck(i), fire[i] = 0;
                set(i, tile[i] == T_SAND || depth > 0.6f ? T_WATER : T_SAND);
            });
            each(float(R), [&](Creature& c) { if (!kinds[c.kind].aquatic && !kinds[c.kind].flying && tile[idx(int(c.x), int(c.y))] <= T_WATER && rng.chance(0.4f)) c.hp -= 25; });
            break;
        }
        case P_WARD: // a standing dome for a hundred and twenty seconds: monsters are driven out and hurt, fire dies, villagers heal
            hazards.push_back({H_WARD, float(cx), float(cy), 0, 0, 3600, std::max(4, r)});
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            break;
        case P_CHARM: // monsters under the brush turn gentle: they stop fighting and hunting
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            each(float(r), [&](Creature& c) {
                if (isMonster(c.kind) || c.kind == K_WOLF || c.kind == K_BEAR) c.traits = addTraits(c.traits, TR_GENTLE), c.mad = 0;
            });
            break;
        case P_MUTATE: // a gene bomb: two random traits, good or bad, land on everyone under the brush
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            each(float(r), [&](Creature& c) {
                for (int i = 0; i < 2; ++i) c.traits = addTraits(c.traits, randomTrait(rng));
            });
            break;
        case P_BOON: case P_BANE: // boon bomb: two good traits (rarity decides which); bane bomb: two handicaps
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            each(float(r), [&](Creature& c) {
                for (int i = 0; i < 2; ++i) c.traits = addTraits(c.traits, randomTrait(rng, p == P_BOON ? 1 : 2));
            });
            break;
        case P_GENE: { // mutate gene: every strain under the brush gains a gene; stock animals found a new strain (one per kind) with one
            addFx(FX_SPARK, float(cx), float(cy), float(r));
            std::vector<int> founded(K_COUNT, 0);
            std::vector<char> done(subspecies.size() + 1, 0); // one new gene per strain, however many of its members stand under the brush
            each(float(r), [&](Creature& c) {
                if (isFolk(c.kind)) return;
                if (!c.sub) {
                    if (!founded[c.kind]) founded[c.kind] = strainFrom(c, randomGene(rng), 0);
                    c.sub = uint16_t(founded[c.kind]);
                } else if (c.sub <= subspecies.size() && !done[c.sub]) {
                    done[c.sub] = 1;
                    subspecies[c.sub - 1].genes = addGenes(subspecies[c.sub - 1].genes, randomGene(rng, subspecies[c.sub - 1].genes)); // all its members share the strain, so the whole strain changes
                }
            });
            break;
        }
        case P_CLONESTRAIN: { // the nearest creature under the brush founds a strain (if it has none) and eight kin of it appear around it
            Creature* best = nullptr;
            float bd = float(std::max(2, r) * std::max(2, r));
            each(float(std::max(2, r)), [&](Creature& c) {
                const float d = (c.x - cx) * (c.x - cx) + (c.y - cy) * (c.y - cy);
                if (!isFolk(c.kind) && d <= bd) bd = d, best = &c;
            });
            if (!best) break;
            if (!best->sub) newStrain(*best);
            const Creature src = *best;
            for (int n = 0; n < 8 && cr.size() + born_.size() < 14000; ++n) {
                Creature t = src;
                t.id = nextId++, t.x += rng.range(-1.5f, 1.5f), t.y += rng.range(-1.5f, 1.5f), t.tx = t.x, t.ty = t.y, t.kills = 0, t.age = std::min(t.age, kinds[t.kind].adultAge), t.cool = rng.below(100);
                if (passableFor(t, t.x, t.y)) born_.push_back(t), ++births[t.kind];
            }
            addFx(FX_SPARK, src.x, src.y, 2.f);
            break;
        }
        case P_PURGE: // purge strain: everyone under the brush returns to the stock species, its genes gone
            addFx(FX_DUST, float(cx), float(cy), float(r));
            each(float(r), [](Creature& c) { c.sub = 0; });
            break;
        case P_STASIS: // frozen in time for a hundred seconds: no hunger, no ageing, no blows
            addFx(FX_DUST, float(cx), float(cy), float(r));
            each(float(r), [](Creature& c) { c.frozen = 3000; });
            break;
        case P_TIMEWARP: // a year passes under the brush: the young grow up, the old die, forests spread
            addFx(FX_DUST, float(cx), float(cy), float(r));
            each(float(r), [](Creature& c) { c.age += 1.f; });
            disc(r, [&](int i, int) {
                if (tile[i] == T_GRASS || tile[i] == T_FOREST) veg[i] = 255;
                if (!bld[i] && tile[i] == T_GRASS && rng.chance(0.06f)) tile[i] = T_FOREST;
            });
            break;
        default: break;
    }
}

void World::stepHazards() {
    if (rules.storms && rng.chance(1.f / (2 * YEAR))) {
        int x = rng.below(W), y = rng.below(H);
        for (auto& c : cr) // the cursed draw the bolt
            if (c.traits & TR_CURSED) { x = int(c.x), y = int(c.y); break; }
        power(P_LIGHTNING, x, y, 1);
    }
    if ((rules.storms || rules.cloudsOfLife) && rng.chance((rules.cloudsOfLife ? 3.f : 1.f) / (YEAR / 2))) power(P_STORM, rng.below(W), rng.below(H), 4 + rng.below(6)); // rain clouds come and go
    if (rules.disasters && rng.chance(1.f / (6 * YEAR))) {
        static const Power kinds[] = {P_METEOR, P_QUAKE, P_TORNADO, P_PLAGUE, P_LOCUST};
        int x = rng.below(W), y = rng.below(H);
        if (tile[idx(x, y)] > T_WATER) power(kinds[rng.below(5)], x, y, 4 + rng.below(4));
    }
    uint32_t hi = 0;
    for (auto& h : hazards) {
        if (!h.seed) h.seed = uint16_t(((uint32_t(tick) * 2654435761u) ^ (++hi * 40503u)) % 65535u + 1);
        --h.life;
        if (h.type == H_VENT) {
            if (h.life % 12) continue;
            int x = int(h.x), y = int(h.y); // a lava stream wanders out from the crater
            for (int n = 0; n < h.r * 3; ++n) {
                x += rng.below(3) - 1, y += rng.below(3) - 1;
                if (!in(x, y) || tile[idx(x, y)] == T_DEEP) break;
                if (n > 1 && tile[idx(x, y)] != T_MOUNTAIN && tile[idx(x, y)] != T_WALL) wreck(idx(x, y)), tile[idx(x, y)] = T_LAVA, veg[idx(x, y)] = 0;
            }
            continue;
        }
        if (h.type == H_WARD) {
            if (h.life % 4) continue;
            const float R2 = float(h.r * h.r);
            for (auto& c : cr) {
                const float dx = c.x - h.x, dy = c.y - h.y, d2 = dx * dx + dy * dy;
                if (c.dead || d2 > R2) continue;
                if (isFolk(c.kind)) c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.01f), c.st[ST_SHIELD] = std::max<uint16_t>(c.st[ST_SHIELD], 120);
                else if (kinds[c.kind].prey & FOLK_MASK) { // hunters of people are shoved out and singed
                    const float d = std::max(0.1f, std::sqrt(d2));
                    const float nx = c.x + dx / d * 0.6f, ny = c.y + dy / d * 0.6f;
                    if (passable(kinds[c.kind], nx, ny)) c.x = nx, c.y = ny;
                    c.tx = c.x + dx / d * 4, c.ty = c.y + dy / d * 4, c.hp -= 1.5f;
                }
            }
            for (int n = 0; n < h.r * 2; ++n) {
                const int x = int(h.x) + rng.below(2 * h.r + 1) - h.r, y = int(h.y) + rng.below(2 * h.r + 1) - h.r;
                if (in(x, y) && (x - int(h.x)) * (x - int(h.x)) + (y - int(h.y)) * (y - int(h.y)) <= h.r * h.r) fire[idx(x, y)] = 0;
            }
            continue;
        }
        if (h.type == H_WHIRL) continue; // a whirlpool acts in boatsStep
        if (h.type >= H_GEYSER) { // vents stay put
            if (h.life % 4 == 0) {
                const bool acid = h.type == H_ACIDGEYSER;
                for (int y = int(h.y) - 5; y <= int(h.y) + 5; ++y)
                    for (int x = int(h.x) - 5; x <= int(h.x) + 5; ++x)
                        if (in(x, y) && (x - int(h.x)) * (x - int(h.x)) + (y - int(h.y)) * (y - int(h.y)) <= 25) {
                            if (!acid) fire[idx(x, y)] = 0;
                            else if ((x - int(h.x)) * (x - int(h.x)) + (y - int(h.y)) * (y - int(h.y)) <= 9) {
                                veg[idx(x, y)] = 0;
                                if (bld[idx(x, y)] && bld[idx(x, y)] != B_RUIN && rng.chance(0.01f)) wreck(idx(x, y));
                            }
                        }
                forNear(float(h.x), float(h.y), 4.f, [&](Creature& c) {
                    if (c.dead) return;
                    if (acid) c.hp -= 3.f, c.st[ST_POISON] = std::max<uint16_t>(c.st[ST_POISON], 300);
                    else c.hp = std::min(maxHp(c), c.hp + 3.f);
                });
            }
            continue;
        }
        h.vx = clampf(h.vx + rng.range(-0.03f, 0.03f), -0.3f, 0.3f), h.vy = clampf(h.vy + rng.range(-0.03f, 0.03f), -0.3f, 0.3f);
        h.x += h.vx, h.y += h.vy;
        if (h.x < 2 || h.x > W - 3) h.vx = -h.vx, h.x = clampf(h.x, 2, W - 3.f);
        if (h.y < 2 || h.y > H - 3) h.vy = -h.vy, h.y = clampf(h.y, 2, H - 3.f);
        if (h.type >= H_SNOWC) { // weather clouds: each rains something different on the land beneath
            for (int n = 0; n < h.r; ++n) {
                const int x = int(h.x) + rng.below(2 * h.r + 1) - h.r, y = int(h.y) + rng.below(2 * h.r + 1) - h.r;
                if (!in(x, y) || (x - int(h.x)) * (x - int(h.x)) + (y - int(h.y)) * (y - int(h.y)) > h.r * h.r) continue;
                const int i = idx(x, y);
                if (h.type == H_SNOWC) {
                    fire[i] = 0;
                    if ((tile[i] == T_GRASS || tile[i] == T_FOREST || tile[i] == T_SAND || tile[i] == T_SWAMP) && !bld[i] && rng.chance(0.05f)) tile[i] = T_TUNDRA;
                    else if (tile[i] == T_TUNDRA && rng.chance(0.02f)) tile[i] = T_SNOW;
                    if (rng.chance(0.02f)) forNear(float(x), float(y), 1.5f, [&](Creature& c) { if (!c.dead && !c.st[ST_FROZEN] && !(c.traits & TR_FROSTHARDY) && !(genesOf(c) & GN_COLDRES) && c.kind != K_SNOWMAN && c.kind != K_FROSTWYRM && c.kind != K_FROSTBORN) c.st[ST_FROZEN] = 240; }); // caught in the snow
                } else if (h.type == H_ACIDC) {
                    if (rng.chance(0.08f)) power(P_ACID, x, y, 1);
                } else if (h.type == H_HELLC) {
                    if (!bld[i] && rng.chance(0.12f)) ignite(x, y);
                } else if (h.type == H_ASHC) {
                    if ((tile[i] == T_GRASS || tile[i] == T_FOREST || tile[i] == T_SWAMP) && !bld[i] && rng.chance(0.05f)) tile[i] = T_ASH, veg[i] = 0;
                } else if (h.type == H_LAVAC) {
                    if (tile[i] > T_WATER && tile[i] != T_WALL && tile[i] != T_MOUNTAIN && tile[i] != T_SNOW && rng.chance(0.03f)) wreck(i), tile[i] = T_LAVA, veg[i] = 0, elev[i] = uint8_t(kTiles[T_LAVA].elev);
                } else if (h.type == H_RAGEC || h.type == H_MAGICC) {
                    if (h.type == H_MAGICC && tile[i] == T_GRASS && !bld[i] && rng.chance(0.01f)) tile[i] = T_GLOW;
                } else {
                    veg[i] = uint8_t(std::min(255, veg[i] + 40));
                    if (tile[i] == T_GRASS && !bld[i] && rng.chance(0.04f)) tile[i] = T_FOREST;
                    else if (tile[i] == T_ASH && rng.chance(0.2f)) tile[i] = T_GRASS;
                    else if (tile[i] == T_BLIGHT && !rules.foreverCreep && rng.chance(0.1f)) tile[i] = T_ASH;
                }
            }
            if ((h.type == H_RAGEC || h.type == H_MAGICC || h.type == H_ASHC) && h.life % 8 == 0)
                forNear(h.x, h.y, float(h.r), [&](Creature& c) {
                    if (c.dead) return;
                    if (h.type == H_RAGEC) c.st[ST_RAGE] = std::max<uint16_t>(c.st[ST_RAGE], 300);
                    else if (h.type == H_MAGICC) c.st[ST_ENCHANT] = std::max<uint16_t>(c.st[ST_ENCHANT], 240), c.joy = uint8_t(std::min(100, c.joy + 2));
                    else if (!(c.traits & TR_FIREPROOF)) c.hp -= maxHp(c) * 0.01f; // ash chokes
                });
            if (h.type == H_LIFEC && h.life % 8 == 0) {
                forNear(h.x, h.y, float(h.r), [&](Creature& c) { if (!c.dead) c.hp = std::min(maxHp(c), c.hp + 3.f), c.sick = std::max<int>(0, c.sick - 100); });
                if (rng.chance(0.05f)) {
                    const int x = int(h.x) + rng.below(2 * h.r + 1) - h.r, y = int(h.y) + rng.below(2 * h.r + 1) - h.r;
                    if (in(x, y)) spawn(tile[idx(x, y)] <= T_WATER ? K_FISH : K_RABBIT, float(x) + 0.5f, float(y) + 0.5f);
                }
            }
            continue;
        }
        if (h.type == H_RAIN) { // a rain cloud: puts out fires, waters plants, washes out blight, throws the odd bolt
            for (int n = 0; n < h.r; ++n) {
                int x = int(h.x) + rng.below(2 * h.r + 1) - h.r, y = int(h.y) + rng.below(2 * h.r + 1) - h.r;
                if (!in(x, y) || (x - int(h.x)) * (x - int(h.x)) + (y - int(h.y)) * (y - int(h.y)) > h.r * h.r) continue;
                int i = idx(x, y);
                fire[i] = 0;
                if (tile[i] == T_GRASS || tile[i] == T_FOREST || tile[i] == T_SWAMP || tile[i] == T_GLOW) veg[i] = uint8_t(std::min(255, veg[i] + 30));
                else if (tile[i] == T_BLIGHT && !rules.foreverCreep && rng.chance(0.05f)) tile[i] = T_ASH;
                else if (tile[i] == T_ASH && rng.chance(0.05f)) tile[i] = T_GRASS;
            }
            if (rules.cloudsOfLife) { // pollen, spores and aeroplankton: the cloud seeds life wherever it drifts
                const int x = int(h.x) + rng.below(2 * h.r + 1) - h.r, y = int(h.y) + rng.below(2 * h.r + 1) - h.r;
                if (in(x, y)) {
                    const int i = idx(x, y);
                    if (tile[i] == T_GRASS && !bld[i] && rng.chance(0.2f)) tile[i] = T_FOREST;
                    else if (tile[i] == T_ASH && rng.chance(0.3f)) tile[i] = T_GRASS;
                    if (rng.chance(0.01f)) spawn(tile[i] <= T_WATER ? K_FISH : K_RABBIT, float(x) + 0.5f, float(y) + 0.5f);
                }
            }
            if (rng.chance(0.002f)) w4Bolt(*this, int(h.x) + rng.below(h.r) - h.r / 2, int(h.y) + rng.below(h.r) - h.r / 2); // the bolt looks for the tallest thing near
            continue;
        }
        if (h.life % 4) continue;
        if (h.type == H_LOCUST) { // a swarm strips every plant and crop it passes over
            for (int y = int(h.y) - h.r; y <= int(h.y) + h.r; ++y)
                for (int x = int(h.x) - h.r; x <= int(h.x) + h.r; ++x)
                    if (in(x, y)) veg[idx(x, y)] = uint8_t(veg[idx(x, y)] * 0.6f);
            continue;
        }
        for (int y = int(h.y) - h.r; y <= int(h.y) + h.r; ++y)
            for (int x = int(h.x) - h.r; x <= int(h.x) + h.r; ++x) {
                if (!in(x, y)) continue;
                int i = idx(x, y);
                fire[i] = 0;
                if (tile[i] == T_FOREST && rng.chance(0.2f)) tile[i] = T_GRASS, veg[i] = 30;
                if (bld[i] && rng.chance(0.1f)) wreck(i);
            }
        for (auto& c : cr) // picked up and thrown
            if (std::fabs(c.x - h.x) <= h.r + 1 && std::fabs(c.y - h.y) <= h.r + 1) {
                c.hp -= 2, c.follow = 0;
                c.x = clampf(c.x + rng.range(-2, 2), 0, W - 0.01f), c.y = clampf(c.y + rng.range(-2, 2), 0, H - 0.01f);
                c.tx = c.x, c.ty = c.y;
            }
    }
    std::erase_if(hazards, [](const Hazard& h) { return h.life <= 0; });
}

} // namespace dm
