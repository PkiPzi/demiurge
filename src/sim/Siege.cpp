// Siege engines. A village marching on an enemy with its army gathered (and Engineering known) rolls out rams, catapults and siege towers. They walk
// slowly to the enemy hall; a ram splinters walls and buildings at the gate, a catapult stands off and hurls stone, a tower adds weight to the occupation
// and steadies the soldiers beside it. Enemy soldiers and watch towers wreck them; a war that ends sends them home.
#include <algorithm>
#include <cmath>

#include "sim/TechTree.hpp"
#include "sim/World.hpp"

namespace dm {

const char* const kEngineNames[EN_COUNT] = {"Battering ram", "Catapult", "Siege tower", "Tank", "Walker", "Arcane colossus", "Saucer"};

const float kEngineHp[EN_COUNT] = {140.f, 80.f, 180.f, 320.f, 520.f, 640.f, 260.f};

bool World::spawnEngine(Village& from, const Village& to, uint8_t type) {
    if (engines.size() >= 96) return false;
    Engine e;
    e.id = nextEngine++, e.from = from.id, e.to = to.id, e.type = type, e.hp = kEngineHp[type] * (type == EN_TANK && kingdoms[from.kingdom - 1].tech >= 5 ? 1.4f : 1.f);
    e.x = float(from.x) + 0.5f + (float(rng.below(5)) - 2.f) * 0.5f, e.y = float(from.y) + 0.5f + (float(rng.below(5)) - 2.f) * 0.5f;
    e.face = to.x >= from.x ? 1 : -1;
    engines.push_back(e);
    return true;
}

int World::engineForce(const Village& v, uint16_t realm) const {
    int f = 0;
    for (const Engine& e : engines)
        if (e.to == v.id && e.from <= villages.size() && villages[e.from - 1].kingdom == realm && std::hypot(e.x - float(v.x), e.y - float(v.y)) <= 7.f) f += engineWeight(e.type);
    return f;
}

void World::engineStep() {
    if (rules.war && rules.armies && tick % 64 == 17) // villages that are marching with a gathered host build engines
        for (Village& v : villages) {
            if (!v.alive || v.planned || !v.attack || !v.barracks || !muster(v) || v.wood < 70.f || v.stone < 50.f) continue;
            Village* t = village(v.attack);
            const Kingdom& k = kingdoms[v.kingdom - 1];
            if (!t || !t->alive || !(k.techs >> TC_ENGINEERING & 1) || !rng.chance(0.5f) || !landRoute(v, *t) || std::hypot(float(v.x - t->x), float(v.y - t->y)) < 12.f) continue;
            int mine = 0, ofRealm = 0, haveType[EN_COUNT] = {};
            for (const Engine& e : engines)
                if (e.from == v.id && e.to == t->id) ++mine, ++haveType[e.type];
            for (const Engine& e : engines) ofRealm += e.from <= villages.size() && villages[e.from - 1].kingdom == v.kingdom;
            if (mine >= 1 + v.tier || ofRealm >= 8) continue;
            const bool armoured = k.tech >= 2; // technology realms field tanks first: they are what the host fights beside
            uint8_t type = armoured && !haveType[EN_TANK] ? EN_TANK : !haveType[EN_RAM] ? EN_RAM : !haveType[EN_CATAPULT] ? EN_CATAPULT : !haveType[EN_TOWER] ? EN_TOWER : uint8_t(rng.below(EN_COUNT));
            if (type == EN_TANK && !armoured) type = EN_RAM;
            uint8_t elite[3], ne = 0; // level 5 brings its own engine, fielded before the common ones
            if (k.tech >= 5 && !haveType[EN_WALKER]) elite[ne++] = EN_WALKER;
            if (k.arcana >= 5 && !haveType[EN_COLOSSUS]) elite[ne++] = EN_COLOSSUS;
            if (k.alien >= 5 && !haveType[EN_SAUCER]) elite[ne++] = EN_SAUCER;
            if (ne && rng.chance(0.7f)) type = elite[rng.below(ne)];
            if (type > EN_TANK && v.stone < 90.f) continue; // the great engines cost more stone
            if (!spawnEngine(v, *t, type)) continue;
            v.wood -= 70.f, v.stone -= type > EN_TANK ? 90.f : 50.f;
            if (mine == 0 && rng.chance(0.6f)) addLog(v.name + " rolled out siege engines against " + t->name, float(v.x), float(v.y));
        }
    for (size_t k = 0; k < engines.size();) {
        Engine& e = engines[k];
        Village* from = e.from <= villages.size() ? &villages[e.from - 1] : nullptr;
        Village* to = e.to <= villages.size() ? &villages[e.to - 1] : nullptr;
        if (!from || !to || !from->alive || !to->alive || to->planned || !atWar(from->kingdom, to->kingdom) || to->kingdom == from->kingdom) { // the war is over, or the target fell: the engines are towed home and broken up
            engines.erase(engines.begin() + long(k));
            continue;
        }
        const float tx = float(to->x) + 0.5f, ty = float(to->y) + 0.5f, dx = tx - e.x, dy = ty - e.y, d = std::hypot(dx, dy);
        static const float kStop[EN_COUNT] = {1.6f, 8.f, 2.2f, 5.f, 6.f, 4.f, 7.f}, kSpeed[EN_COUNT] = {0.06f, 0.05f, 0.04f, 0.08f, 0.07f, 0.05f, 0.11f};
        const float stop = kStop[e.type], sp = kSpeed[e.type];
        const int ahead = in(int(e.x + dx / std::max(d, 0.1f) * 0.8f), int(e.y + dy / std::max(d, 0.1f) * 0.8f)) ? idx(int(e.x + dx / std::max(d, 0.1f) * 0.8f), int(e.y + dy / std::max(d, 0.1f) * 0.8f)) : -1;
        const bool blocked = e.type != EN_SAUCER && (ahead < 0 || (isWallBld(bld[size_t(ahead)]) && own[size_t(ahead)] == to->id) || tile[size_t(ahead)] <= T_WATER || tile[size_t(ahead)] == T_MOUNTAIN || tile[size_t(ahead)] == T_LAVA); // a saucer flies over walls and water
        if (heavyEngine(e.type) && e.type != EN_SAUCER && (tick & 7) == 0) { // a tank keeps to its infantry: it waits at the start until friendly soldiers are beside it (Engine::pad[0] = escorted)
            int esc = 0;
            forNear(e.x, e.y, 9.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && o.job == J_SOLDIER && kingdomOf(o) == from->kingdom) ++esc; });
            e.pad[0] = esc > 0;
        }
        const bool waits = heavyEngine(e.type) && e.type != EN_SAUCER && !e.pad[0] && d > 20.f;
        if (d > stop && !blocked && !waits) e.x += dx / d * sp, e.y += dy / d * sp, e.face = dx >= 0 ? 1 : -1;
        if (blocked && ahead >= 0 && !isWallBld(bld[size_t(ahead)]) && (tick & 31) == 0) e.hp -= 4.f; // stuck on bad ground: the engine slowly falls apart
        // Defenders: enemy soldiers at the wheels and watch towers wreck an engine; friendly soldiers close by keep them off.
        if ((tick & 3) == 0) {
            int foes = 0, guards = 0;
            forNear(e.x, e.y, 2.6f, [&](Creature& o) {
                if (o.dead || !isFolk(o.kind) || o.job != J_SOLDIER) return;
                const uint16_t kd = kingdomOf(o);
                if (kd == from->kingdom || allied(kd, from->kingdom)) ++guards;
                else if (atWar(kd, from->kingdom)) ++foes;
            });
            if (foes) e.hp -= (heavyEngine(e.type) ? 1.5f : 4.f) * float(foes) / (1.f + 0.35f * float(guards)), addFx(FX_HIT, e.x, e.y, 0); // plate turns most blows
        }
        if (heavyEngine(e.type) && (tick + e.id) % (e.type == EN_WALKER ? 16 : e.type == EN_COLOSSUS ? 24 : e.type == EN_SAUCER ? 18 : 20) == 0) { // the cannon and the machine gun: the nearest enemy soldier first, else a building of the hall it besieges
            Creature* tgt = nullptr;
            float bd = 11.f * 11.f;
            forNear(e.x, e.y, 11.f, [&](Creature& o) {
                if (o.dead || !isFolk(o.kind) || (o.job != J_SOLDIER && !o.st[ST_OUTLAW])) return;
                const uint16_t kd = kingdomOf(o);
                if (kd == from->kingdom || !atWar(kd, from->kingdom)) return;
                const float dd = (o.x - e.x) * (o.x - e.x) + (o.y - e.y) * (o.y - e.y);
                if (dd < bd) bd = dd, tgt = &o;
            });
            if (tgt && e.type != EN_TANK) { // the level-5 engines: a walker's pulse laser, a colossus's hurled boulder and stomp, a saucer's beam
                const float hx = tgt->x, hy = tgt->y;
                const float r = e.type == EN_COLOSSUS ? 2.4f : e.type == EN_WALKER ? 2.f : 1.2f, dmg = e.type == EN_COLOSSUS ? 26.f : e.type == EN_WALKER ? 22.f : 30.f;
                if (e.type == EN_COLOSSUS) addShot(FX_STONE, e.x, e.y - 0.8f, hx, hy), addFx(FX_BLAST, hx, hy, 1.6f);
                else addShot(FX_ARROW, e.x + float(e.face) * 0.6f, e.y - (e.type == EN_SAUCER ? 1.2f : 0.9f), hx, hy, e.type == EN_SAUCER ? 4.f : 2.f), addFx(FX_BOLT, hx, hy, 1.4f);
                forNear(hx, hy, r, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && atWar(kingdomOf(o), from->kingdom)) o.hp -= dmg, o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 24); });
                if (e.type == EN_COLOSSUS) forNear(e.x, e.y, 3.2f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && atWar(kingdomOf(o), from->kingdom)) o.hp -= 10.f, o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 20); }); // the stomp
            } else if (tgt) {
                const float hx = tgt->x, hy = tgt->y;
                addShot(FX_STONE, e.x + float(e.face) * 0.8f, e.y - 0.4f, hx, hy);
                addFx(FX_BLAST, hx, hy, 1.f);
                forNear(hx, hy, 1.8f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && atWar(kingdomOf(o), from->kingdom)) o.hp -= 16.f, o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 18); });
                for (int b = 0; b < 3; ++b) addShot(FX_ARROW, e.x + float(e.face) * 0.5f, e.y - 0.5f, hx + float(rng.below(5)) * 0.2f - 0.4f, hy + float(rng.below(5)) * 0.2f - 0.4f, 1.f); // tracers
            } else if (std::hypot(float(to->x) - e.x, float(to->y) - e.y) < 13.f && rng.chance(0.5f)) {
                std::vector<int> mark;
                for (int i : to->blds) {
                    const uint8_t bl = bld[size_t(i)];
                    if (bl && bl != B_HALL && bl != B_RUIN && bl != B_RUBBLE && bl != B_MONOLITH && razable(bl)) mark.push_back(i);
                }
                if (!mark.empty()) {
                    const int i = mark[size_t(rng.below(int(mark.size())))];
                    const float hx = float(i % W) + 0.5f, hy = float(i / W) + 0.5f;
                    bld[size_t(i)] = bld[size_t(i)] == B_FARM ? B_NONE : B_RUIN;
                    addShot(FX_STONE, e.x + float(e.face) * 0.8f, e.y - 0.4f, hx, hy), addFx(FX_BLAST, hx, hy, 1.2f);
                    forNear(hx, hy, 2.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && kingdomOf(o) == to->kingdom) o.hp -= 8.f; });
                }
            }
        }
        if ((tick + e.id) % 24 == 0) {
            if (std::hypot(float(to->x) - e.x, float(to->y) - e.y) < 12.f && to->towers) e.hp -= std::min(14.f, 3.f * float(to->towers)) * (heavyEngine(e.type) ? 0.4f : 1.f); // arrows and stones from the towers
            if (d <= stop + 1.5f) {
                if (e.type == EN_RAM) { // the ram: walls first, then whatever stands at the gate
                    int wt = -1;
                    float wd = 9.f;
                    for (int oy = -3; oy <= 3; ++oy)
                        for (int ox = -3; ox <= 3; ++ox) {
                            const int x = int(e.x) + ox, y = int(e.y) + oy;
                            if (!in(x, y) || !isWallBld(bld[size_t(idx(x, y))]) || own[size_t(idx(x, y))] != to->id) continue;
                            const float dd = std::hypot(float(ox), float(oy));
                            if (dd < wd) wd = dd, wt = idx(x, y);
                        }
                    if (wt >= 0) {
                        auto it = std::find_if(ex.walls.begin(), ex.walls.end(), [&](const WallHp& h) { return h.tile == wt; });
                        if (it == ex.walls.end()) ex.walls.push_back({wt, 100.f}), it = ex.walls.end() - 1;
                        it->hp -= 24.f;
                        addFx(FX_DUST, float(wt % W) + 0.5f, float(wt / W) + 0.5f, 1.f);
                        if (it->hp <= 0) {
                            bld[size_t(wt)] = B_RUIN, ++ex.wallsBreached, to->distTick = tick - 100000;
                            addLog("A battering ram broke the walls of " + to->name, float(wt % W), float(wt / W));
                            ex.walls.erase(it);
                        }
                    } else {
                        for (int i : to->blds) {
                            const uint8_t bl = bld[size_t(i)];
                            if (bl && bl != B_HALL && bl != B_RUIN && bl != B_MONOLITH && razable(bl) && std::hypot(float(i % W) - e.x, float(i / W) - e.y) < 4.f && rng.chance(0.7f)) {
                                bld[size_t(i)] = bl == B_FARM ? B_NONE : B_RUIN;
                                addFx(FX_DUST, float(i % W) + 0.5f, float(i / W) + 0.5f, 1.2f);
                                break;
                            }
                        }
                    }
                } else if (e.type == EN_CATAPULT && rng.chance(0.5f)) { // the catapult: a stone on a building, and whoever stands under it
                    std::vector<int> mark;
                    for (int i : to->blds) {
                        const uint8_t bl = bld[size_t(i)];
                        if (bl && bl != B_HALL && bl != B_RUIN && bl != B_MONOLITH && razable(bl) && std::hypot(float(i % W) - e.x, float(i / W) - e.y) < 14.f) mark.push_back(i);
                    }
                    if (!mark.empty()) {
                        const int i = mark[size_t(rng.below(int(mark.size())))];
                        const float hx = float(i % W) + 0.5f, hy = float(i / W) + 0.5f;
                        bld[size_t(i)] = bld[size_t(i)] == B_FARM ? B_NONE : B_RUIN;
                        addShot(FX_STONE, e.x, e.y, hx, hy);
                        addFx(FX_BLAST, hx, hy, 1.2f);
                        forNear(hx, hy, 2.2f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && kingdomOf(o) == to->kingdom) o.hp -= 9.f; });
                    }
                } else if (e.type == EN_TOWER) { // the tower covers the attackers: soldiers beside it fight with a ward on them
                    forNear(e.x, e.y, 5.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && o.job == J_SOLDIER && kingdomOf(o) == from->kingdom) o.st[ST_SHIELD] = std::max<uint16_t>(o.st[ST_SHIELD], 40); });
                }
            }
        }
        if (e.hp <= 0) {
            addFx(FX_BLAST, e.x, e.y, 1.f);
            if (rng.chance(0.4f)) addLog(std::string("A ") + kEngineNames[e.type] + " of " + from->name + " was destroyed before " + to->name, e.x, e.y);
            engines.erase(engines.begin() + long(k));
            continue;
        }
        ++k;
    }
}

} // namespace dm
