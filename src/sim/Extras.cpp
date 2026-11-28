// Glue for the world and civilisation features: the per-tick driver, power dispatch and the check a loaded file must pass.
#include <algorithm>

#include "sim/World.hpp"

namespace dm {

const char* const kWorldPowerNames[PW_COUNT] = {"hot", "cold", "heatwave", "coldsnap", "stormfront", "aurora", "cough", "fever", "pox", "wasting",
                                                "road", "pave", "walls", "famine", "cupid", "island", "range", "river", "shower", "tsunami", "erupt"};

void World::extrasStep() {
    if (ex.vs.size() != villages.size() + 1) ex.vs.resize(villages.size() + 1);
    if (ex.policy.size() != kingdoms.size() + 1) ex.policy.resize(kingdoms.size() + 1, 0);
    weatherStep();
    cataclysmStep();
    if (tick % 16 == 0) diseaseStep();
    if (tick % 16 == 8) wallsStep();
    if (tick % 32 == 3) armiesStep();
    if (tick % 64 == 5) roadsStep();
    societyStep();
}

bool World::extrasValid() const {
    const size_t n = tile.size();
    bool ok = (ex.heat.empty() || ex.heat.size() == n) && ex.wx < WX_COUNT && ex.wxLen > 0 && ex.wxTemp == ex.wxTemp && ex.wxGoal == ex.wxGoal;
    for (const Infection& f : ex.infected) ok &= f.disease < DISEASES;
    for (const WallHp& h : ex.walls) ok &= h.tile >= 0 && size_t(h.tile) < n && h.hp == h.hp;
    ok &= ex.vs.size() <= villages.size() + 1 && ex.policy.size() <= kingdoms.size() + 1;
    for (const VStat& s : ex.vs) ok &= s.morale == s.morale;
    for (uint8_t p : ex.policy) ok &= p <= 2;
    for (const KSample& s : ex.history) ok &= s.kingdom >= 1 && s.kingdom <= kingdoms.size();
    for (const Couple& c : ex.couples) ok &= c.village <= villages.size();
    for (const Cataclysm& c : ex.cata) ok &= c.type <= CA_CRACKS && c.x == c.x && c.y == c.y && c.dx == c.dx && c.dy == c.dy;
    return ok;
}

void World::worldPower(int p, int cx, int cy, int r) {
    auto disc = [&](int rad, auto&& f) {
        for (int y = cy - rad; y <= cy + rad; ++y)
            for (int x = cx - rad; x <= cx + rad; ++x)
                if (in(x, y) && (x - cx) * (x - cx) + (y - cy) * (y - cy) <= rad * rad) f(idx(x, y), (x - cx) * (x - cx) + (y - cy) * (y - cy));
    };
    if (ex.heat.size() != tile.size()) ex.heat.assign(tile.size(), 0);
    switch (p) {
        case PW_HOT: case PW_COLD: {
            const int R = std::max(2, r), sgn = p == PW_HOT ? 1 : -1;
            disc(R, [&](int i, int d2) {
                const int add = int(55.f * (1.f - std::sqrt(float(d2)) / float(R + 1)) + 12.f);
                ex.heat[i] = int8_t(std::clamp(int(ex.heat[i]) + sgn * add, -127, 127));
                ex.active.push_back(i);
            });
            addFx(sgn > 0 ? FX_BLAST : FX_FROST, float(cx), float(cy), float(R));
            break;
        }
        case PW_HEATWAVE: startWeather(WX_HEAT, YEAR / 2), addLog("A heat wave settled over the land", float(cx), float(cy)); break;
        case PW_COLDSNAP: startWeather(WX_COLD, YEAR / 2), addLog("A bitter cold snap gripped the land", float(cx), float(cy)); break;
        case PW_STORMFRONT: startWeather(WX_STORM, YEAR / 2), addLog("A storm front rolled in", float(cx), float(cy)); break;
        case PW_AURORA: startWeather(WX_AURORA, YEAR / 2), addLog("Lights of an aurora shimmered across the sky", float(cx), float(cy)); break;
        case PW_COUGH: case PW_FEVER: case PW_POX: case PW_WASTING: {
            const int d = p - PW_COUGH + 1;
            for (auto& c : cr)
                if (!c.dead && !c.immune && !c.sick && (c.x - cx) * (c.x - cx) + (c.y - cy) * (c.y - cy) <= float(r * r + 2)) infect(c, d);
            addFx(FX_ACID, float(cx), float(cy), float(std::max(1, r)));
            break;
        }
        case PW_ROAD: case PW_PAVE:
            disc(r, [&](int i, int) {
                if (tile[i] <= T_WATER || tile[i] == T_LAVA || tile[i] == T_MOUNTAIN || tile[i] == T_WALL || bld[i]) return;
                road[i] = uint8_t(std::max<int>(road[i], p == PW_PAVE ? kRoadPaved : kRoadDirt));
            });
            break;
        case PW_WALLS: // the village under the brush raises its whole ring of walls at once
            for (auto& v : villages)
                if (v.alive && !v.planned && std::abs(v.x - cx) <= r + 2 && std::abs(v.y - cy) <= r + 2) wallRing(v, 1000);
            break;
        case PW_FAMINE:
            for (auto& v : villages)
                if (v.alive && !v.planned && std::abs(v.x - cx) <= r + 2 && std::abs(v.y - cy) <= r + 2) {
                    v.food = 0;
                    addLog("Famine struck " + v.name, float(v.x), float(v.y));
                }
            break;
        case PW_CUPID: { // adults under the brush pair off
            std::vector<Creature*> single;
            for (auto& c : cr)
                if (!c.dead && isFolk(c.kind) && c.village && c.age >= kinds[c.kind].adultAge && (c.x - cx) * (c.x - cx) + (c.y - cy) * (c.y - cy) <= float(r * r + 2)) {
                    bool wed = false;
                    for (const Couple& k : ex.couples) wed |= k.a == c.id || k.b == c.id;
                    if (!wed) single.push_back(&c);
                }
            for (size_t i = 0; i + 1 < single.size(); i += 2) {
                if (single[i]->village != single[i + 1]->village) continue;
                ex.couples.push_back({single[i]->id, single[i + 1]->id, tick, single[i]->village, 0});
                single[i]->st[ST_LOVE] = single[i + 1]->st[ST_LOVE] = 2700;
                ++ex.weddings;
                addFx(FX_SPARK, single[i]->x, single[i]->y, 1.4f);
            }
            break;
        }
        default: break;
    }
    if (p >= PW_ISLAND) worldTerrainPower(p, cx, cy, r); // island, range, river and the cataclysms (MapTools.cpp, Cataclysm.cpp)
}

} // namespace dm
