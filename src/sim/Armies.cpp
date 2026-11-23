// Armies: each village's soldiers have a captain (its best fighter), a morale that rises and falls with the war, and a realm-wide call to arms
// (volunteers, levy, total war). A captain inspires the soldiers beside him; a host whose morale breaks throws down its arms and flees home.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

int World::armyQuota(const Village& v) const { // percent of adults who answer the call to arms: customs and traits (fx), barracks, and the realm's policy
    const int pol = v.kingdom < ex.policy.size() ? ex.policy[v.kingdom] : 0; // a levy calls one in five more, total war two
    return int(100.f * std::clamp(0.4f + (v.barracks ? 0.2f : 0.f) + v.fx[MOD_ARMY] + 0.2f * float(pol), 0.1f, 1.f));
}

void World::armiesStep() { // every 32 ticks
    std::vector<Creature*> best(villages.size() + 1, nullptr);
    std::vector<int> soldiers(villages.size() + 1, 0);
    std::vector<uint8_t> captainSeen(villages.size() + 1, 0);
    std::vector<const Creature*> capPtr(villages.size() + 1, nullptr);
    for (Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || c.job != J_SOLDIER || !c.village || c.village > villages.size()) continue;
        ++soldiers[c.village];
        if (c.id == ex.vs[c.village].captain) captainSeen[c.village] = 1, capPtr[c.village] = &c;
        Creature*& b = best[c.village];
        if (!b || c.warfare + c.kills > b->warfare + b->kills) b = &c;
    }
    for (Village& v : villages) {
        if (!v.alive || v.planned) continue;
        VStat& s = ex.vs[v.id];
        const int n = soldiers[v.id];
        if (s.captain && !captainSeen[v.id]) { // the captain is dead, or hung up the sword
            if (s.soldiers > 0 && n > 0) s.morale = std::max(0.f, s.morale - 12.f);
            s.captain = 0;
        }
        if (!s.captain && best[v.id] && n >= 3) {
            s.captain = best[v.id]->id;
            if (rng.chance(0.4f)) addLog(nameOf(*best[v.id]) + " was named captain of " + v.name + "'s host", best[v.id]->x, best[v.id]->y);
        }
        const bool marching = n > 0 && v.attack;
        if (s.routUntil > tick) { s.soldiers = n; continue; }
        float m = s.morale;
        if (!marching) m += 3.f;                                            // at home an army recovers its nerve
        else {
            if (s.captain) m += 0.8f;
            if (n >= 8) m += 0.5f;
            if (v.food < float(v.pop)) m -= 1.f;                            // hungry soldiers grumble
            if (s.soldiers > n) m -= 4.f * float(s.soldiers - n);           // every fallen comrade shakes the rest
            if (const Village* t = village(v.attack); t && t->id < ex.vs.size() && ex.vs[t->id].gatesShut) m -= 0.3f; // a walled town is hard to stomach
            if (kingdoms[v.kingdom - 1].creed == 1) m += 0.6f;              // the War Cult never tires of it
        }
        s.morale = std::clamp(m, 0.f, 100.f);
        s.soldiers = n;
        if (s.morale <= 15.f && marching && n >= 3) { // the host breaks
            s.routUntil = tick + YEAR / 3, s.morale = 45.f, ++ex.armiesBroken;
            addLog("The host of " + v.name + " broke and fled", float(v.x), float(v.y));
        }
    }
    for (Creature& c : cr) { // a captain's presence steadies the soldiers beside him
        if (c.dead || c.job != J_SOLDIER || !isFolk(c.kind) || !c.village || c.village > villages.size()) continue;
        const uint32_t cap = ex.vs[c.village].captain;
        if (!cap) continue;
        if (c.id == cap) c.st[ST_INSPIRED] = std::max<uint16_t>(c.st[ST_INSPIRED], 120);
        else if (ex.vs[c.village].morale >= 70.f && capPtr[c.village] && std::fabs(capPtr[c.village]->x - c.x) < 6 && std::fabs(capPtr[c.village]->y - c.y) < 6) c.st[ST_INSPIRED] = std::max<uint16_t>(c.st[ST_INSPIRED], 80);
    }
}

} // namespace dm
