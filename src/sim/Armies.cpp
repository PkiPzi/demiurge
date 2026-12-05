// Armies: each village's soldiers have a captain (its best fighter), a morale that rises and falls with the war, and a realm-wide call to arms
// (volunteers, levy, total war). A captain inspires the soldiers beside him; a host whose morale breaks throws down its arms and flees home.
#include <algorithm>
#include <cmath>

#include <unordered_map>

#include "sim/World.hpp"

namespace dm {

int World::armyQuota(const Village& v) const { // percent of adults who answer the call to arms: customs and traits (fx), barracks, and the realm's policy
    const int pol = v.kingdom < ex.policy.size() ? ex.policy[v.kingdom] : 0; // a levy calls one in five more, total war two
    const float levy = v.kingdom ? 0.1f * float(kingdoms[v.kingdom - 1].techs >> TC_CONSCRIPTION & 1) : 0.f;
    return int(100.f * std::clamp(0.4f + (v.barracks ? 0.2f : 0.f) + v.fx[MOD_ARMY] + 0.2f * float(pol) + levy, 0.1f, 1.f));
}

std::string World::hostName(uint16_t village) const {
    static const char* const adj[] = {"Iron", "Ashen", "Crimson", "Gilded", "Grey", "Hollow", "Thorn", "Storm", "Pale", "Ember", "Silent", "Wild"};
    static const char* const noun[] = {"Host", "Banner", "Vanguard", "Wardens", "Spears", "Company", "Legion", "Shield"};
    const uint32_t h = village * 2654435761u + 0x9E3779B9u;
    const Village* v = village && village <= villages.size() ? &villages[village - 1] : nullptr;
    return std::string("The ") + adj[(h >> 8) % 12] + " " + noun[(h >> 16) % 8] + (v ? " of " + v->name : std::string());
}

void World::armiesStep() { // every 32 ticks
    std::vector<Creature*> best(villages.size() + 1, nullptr);
    std::vector<int> soldiers(villages.size() + 1, 0);
    std::vector<uint8_t> captainSeen(villages.size() + 1, 0);
    std::vector<const Creature*> capPtr(villages.size() + 1, nullptr);
    std::vector<int> adults(villages.size() + 1, 0);
    for (Creature& c : cr) {
        if (!c.dead && isFolk(c.kind) && c.village && c.village <= villages.size() && c.age >= kinds[c.kind].adultAge) ++adults[c.village];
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
        if (capPtr[v.id]) s.capX = capPtr[v.id]->x, s.capY = capPtr[v.id]->y;
        if (s.captain && !captainSeen[v.id]) { // the captain is dead, or hung up the sword
            if (s.soldiers > 0 && n > 0) s.morale = std::max(0.f, s.morale - 12.f);
            s.captain = 0;
        }
        if (!s.captain && best[v.id] && n >= 3) {
            Creature* pickC = best[v.id];
            if (s.capX > 0.f || s.capY > 0.f) { // the soldier closest to where the captain fell steps up (wiki: Armies)
                float bd = 1e9f;
                for (Creature& c : cr)
                    if (!c.dead && isFolk(c.kind) && c.job == J_SOLDIER && c.village == v.id) { const float d = (c.x - s.capX) * (c.x - s.capX) + (c.y - s.capY) * (c.y - s.capY); if (d < bd) bd = d, pickC = &c; }
            }
            s.captain = pickC->id;
            if (rng.chance(0.4f)) addLog(nameOf(*pickC) + " was named captain of " + v.name + "'s host", pickC->x, pickC->y);
        }
        const bool marching = n > 0 && v.attack;
        { // the host marches only once most of its quota has gathered (70%), and keeps going until losses cut it below 40%
            const int maxArmy = std::max(3, std::min(adults[v.id] * armyQuota(v) / 100, s.cap > 0 ? int(s.cap) : 1000)); // (the host never has to be bigger than the village may keep)
            s.pad[0] = v.attack && n > 0 && (s.pad[0] ? n * 10 >= maxArmy * 4 : n * 10 >= maxArmy * 7);
        }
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
            if (const Village* t = village(v.attack); t && ex.vs[t->id].spyUntil > tick && ex.vs[t->id].spyBy == v.kingdom) m += 0.5f; // spies have counted the enemy's host
            if (kingdoms[v.kingdom - 1].persona == 2) m += 0.4f;            // a militarist ruler's host fights with more nerve
        }
        s.morale = std::clamp(m, 0.f, 100.f);
        s.soldiers = n;
        if (s.morale <= 15.f && marching && n >= 3) { // the host breaks
            s.routUntil = tick + YEAR / 3, s.morale = 45.f, ++ex.armiesBroken;
            addLog("The host of " + v.name + " broke and fled", float(v.x), float(v.y));
        }
    }
    warW5Step(adults); // army cap, watch towers, healing at home, sea hosts, spies, oil and fire arrows (WarW5.cpp)
    battleStep();
    selectionStep();
    for (Creature& c : cr) { // a captain's presence steadies the soldiers beside him
        if (c.dead || c.job != J_SOLDIER || !isFolk(c.kind) || !c.village || c.village > villages.size()) continue;
        if (c.hp < maxHp(c) && knows(kingdomOf(c), M_SYMBIOSIS)) c.hp = std::min(maxHp(c), c.hp + 0.03f * maxHp(c)); // alien symbiosis: soldiers knit between blows
        const uint32_t cap = ex.vs[c.village].captain;
        if (!cap) continue;
        if (c.id == cap) c.st[ST_INSPIRED] = std::max<uint16_t>(c.st[ST_INSPIRED], 120);
        else if (ex.vs[c.village].morale >= 70.f && capPtr[c.village] && std::fabs(capPtr[c.village]->x - c.x) < 6 && std::fabs(capPtr[c.village]->y - c.y) < 6) c.st[ST_INSPIRED] = std::max<uint16_t>(c.st[ST_INSPIRED], 80);
    }
}

void World::battleStep() { // find the fights: soldiers of realms at war standing close together
    struct Cell { uint16_t k[3] = {0, 0, 0}; int n[3] = {0, 0, 0}; float sx = 0, sy = 0; int total = 0; };
    std::unordered_map<int, Cell> cells;
    for (Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || c.job != J_SOLDIER || !c.village || c.village > villages.size()) continue;
        const uint16_t kd = kingdomOf(c);
        if (!kd) continue;
        Cell& q = cells[int(c.y) / 10 * 4096 + int(c.x) / 10];
        int slot = -1;
        for (int j = 0; j < 3 && slot < 0; ++j)
            if (q.k[j] == kd || !q.k[j]) slot = j, q.k[j] = kd;
        if (slot >= 0) ++q.n[slot];
        q.sx += c.x, q.sy += c.y, ++q.total;
    }
    struct Cand { float x, y; uint16_t ka, kb; int na, nb; };
    std::vector<Cand> cand;
    for (auto& [key, q] : cells) {
        for (int i = 0; i < 3; ++i)
            for (int j = i + 1; j < 3; ++j) {
                if (!q.k[i] || !q.k[j] || q.n[i] < 2 || q.n[j] < 2 || !atWar(q.k[i], q.k[j])) continue;
                Cand c{q.sx / float(q.total), q.sy / float(q.total), std::min(q.k[i], q.k[j]), std::max(q.k[i], q.k[j]), 0, 0};
                c.na = q.k[i] < q.k[j] ? q.n[i] : q.n[j], c.nb = q.k[i] < q.k[j] ? q.n[j] : q.n[i];
                bool merged = false;
                for (Cand& o : cand)
                    if (o.ka == c.ka && o.kb == c.kb && std::hypot(o.x - c.x, o.y - c.y) < 14.f) {
                        o.x = (o.x * float(o.na + o.nb) + c.x * float(c.na + c.nb)) / float(o.na + o.nb + c.na + c.nb), o.y = (o.y * float(o.na + o.nb) + c.y * float(c.na + c.nb)) / float(o.na + o.nb + c.na + c.nb);
                        o.na += c.na, o.nb += c.nb, merged = true;
                        break;
                    }
                if (!merged) cand.push_back(c);
            }
    }
    auto place = [&](float x, float y) { // the village nearest a spot, for naming the battle
        const Village* best = nullptr;
        float bd = 1e9f;
        for (const Village& v : villages)
            if (v.alive && !v.planned) {
                const float d = std::hypot(float(v.x) - x, float(v.y) - y);
                if (d < bd) bd = d, best = &v;
            }
        return best ? best->name : std::string("the fields");
    };
    std::vector<uint8_t> seen(battles.size(), 0);
    for (const Cand& c : cand) {
        Battle* hit = nullptr;
        for (size_t i = 0; i < battles.size(); ++i)
            if (!seen[i] && battles[i].ka == c.ka && battles[i].kb == c.kb && std::hypot(battles[i].x - c.x, battles[i].y - c.y) < 18.f) { hit = &battles[i], seen[i] = 1; break; }
        if (hit) {
            hit->x = c.x, hit->y = c.y, hit->na = c.na, hit->nb = c.nb, hit->peakA = std::max(hit->peakA, c.na), hit->peakB = std::max(hit->peakB, c.nb), hit->last = tick;
        } else {
            Battle b;
            b.id = nextBattle++, b.x = c.x, b.y = c.y, b.ka = c.ka, b.kb = c.kb, b.na = b.peakA = c.na, b.nb = b.peakB = c.nb, b.start = b.last = tick;
            battles.push_back(b);
            seen.push_back(1);
            if (c.na + c.nb >= 6) addLog("A battle began near " + place(c.x, c.y) + ": " + kingdoms[c.ka - 1].name + " against " + kingdoms[c.kb - 1].name, c.x, c.y);
        }
    }
    for (size_t i = battles.size(); i-- > 0;) { // a battle nobody has fought in for two steps is over
        if (i < seen.size() && seen[i]) continue;
        const Battle& b = battles[i];
        if (tick - b.last >= 64) {
            if (b.peakA + b.peakB >= 10 && b.last - b.start >= 64) {
                const bool aWon = b.na > b.nb;
                addLog("The battle near " + place(b.x, b.y) + " ended: " + kingdoms[(aWon ? b.ka : b.kb) - 1].name + " held the field (" + std::to_string(aWon ? b.na : b.nb) + " left, against " + std::to_string(aWon ? b.nb : b.na) + ")", b.x, b.y);
            }
            battles.erase(battles.begin() + long(i));
        }
    }
    std::sort(battles.begin(), battles.end(), [](const Battle& a, const Battle& b) { return a.na + a.nb > b.na + b.nb; });
}

} // namespace dm
