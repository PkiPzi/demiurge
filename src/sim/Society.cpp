// Society: couples who marry and have children together, little ones who trail their elders, refugees who flee famine, war and plague to a safer
// village, and the yearly record of every realm's population, wealth and soldiers that feeds the history window.
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>

#include "sim/World.hpp"

namespace dm {

void World::pickParents(Village& v, Creature& child, uint32_t& ia, uint32_t& ib, uint16_t& pa, uint16_t& pb, uint16_t& fa, const Creature*& p1, const Creature*& p2) {
    if (!rules.marriage) return;
    std::vector<size_t> mine;
    for (size_t i = 0; i < ex.couples.size(); ++i)
        if (ex.couples[i].village == v.id) mine.push_back(i);
    if (mine.empty()) return;
    Couple& cp = ex.couples[mine[size_t(rng.below(int(mine.size())))]];
    const Creature *a = nullptr, *b = nullptr;
    for (const Creature& o : cr) {
        if (o.dead) continue;
        if (o.id == cp.a) a = &o;
        else if (o.id == cp.b) b = &o;
    }
    if (!a || !b) return;
    ia = a->id, ib = b->id, pa = a->traits, pb = b->traits, fa = a->fam ? a->fam : b->fam, p1 = a, p2 = b;
    child.x = child.tx = a->x + rng.range(-0.4f, 0.4f), child.y = child.ty = a->y + rng.range(-0.4f, 0.4f); // the baby is born at home, beside its parents
    if (!passable(kinds[child.kind], child.x, child.y)) child.x = child.tx = a->x, child.y = child.ty = a->y;
    ++cp.kids;
}

bool World::followElder(Creature& c, Village& v) {
    if (c.age > kinds[c.kind].adultAge * 0.6f && !rng.chance(0.3f)) return false;
    const Creature* best = nullptr;
    float bd = 36.f;
    forNear(c.x, c.y, 6.f, [&](Creature& o) {
        if (o.dead || o.village != v.id || o.age < kinds[o.kind].adultAge || o.job == J_SOLDIER) return;
        const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
        if (d < bd) bd = d, best = &o;
    });
    if (!best) return false;
    if (bd > 2.f) c.follow = 0, c.tx = best->x + rng.range(-0.8f, 0.8f), c.ty = best->y + rng.range(-0.8f, 0.8f);
    return true;
}

void World::societyStep() {
    const int64_t t = tick;
    // couples: every 64 ticks adults without a partner may find one; couples end when one dies
    if (rules.marriage && t % 64 == 17) {
        std::unordered_set<uint32_t> alive, wed;
        for (const Creature& c : cr)
            if (!c.dead && isFolk(c.kind)) alive.insert(c.id);
        std::erase_if(ex.couples, [&](const Couple& c) { return !alive.count(c.a) || !alive.count(c.b); });
        for (const Couple& c : ex.couples) wed.insert(c.a), wed.insert(c.b);
        std::vector<std::vector<Creature*>> singles(villages.size() + 1);
        for (Creature& c : cr)
            if (!c.dead && isFolk(c.kind) && c.village && c.village <= villages.size() && c.age >= kinds[c.kind].adultAge && c.age < kinds[c.kind].maxAge * 0.75f && c.job != J_SOLDIER && !wed.count(c.id))
                singles[c.village].push_back(&c);
        for (Village& v : villages) {
            auto& s = singles[v.id];
            if (!v.alive || v.planned || s.size() < 2 || !rng.chance(0.5f)) continue;
            Creature *a = s[size_t(rng.below(int(s.size())))], *b = s[size_t(rng.below(int(s.size())))];
            if (a == b) continue;
            const Lineage *la = parentsOf(a->id), *lb = parentsOf(b->id);
            if (la && lb && (la->mother == lb->mother || la->father == lb->father)) continue; // siblings do not wed
            ex.couples.push_back({a->id, b->id, t, v.id, 0});
            a->st[ST_LOVE] = b->st[ST_LOVE] = 2700;
            ++ex.weddings;
            addFx(FX_SPARK, a->x, a->y, 1.2f);
            if (isFolk(a->kind) && (a->relic || b->relic || rng.chance(0.15f))) addLog(nameOf(*a) + " and " + nameOf(*b) + " were wed in " + v.name, a->x, a->y);
        }
        std::unordered_map<uint32_t, Creature*> byId; // one pass instead of a scan of every creature per couple (thousands of couples, tens of thousands of creatures)
        byId.reserve(cr.size());
        for (Creature& c : cr)
            if (!c.dead && isFolk(c.kind)) byId.emplace(c.id, &c);
        for (const Couple& cp : ex.couples) { // lovers keep company: the second drifts to the first now and then
            const auto ia = byId.find(cp.a), ib = byId.find(cp.b);
            Creature *a = ia == byId.end() ? nullptr : ia->second, *b = ib == byId.end() ? nullptr : ib->second;
            if (a && b && a->job == J_IDLE && b->job == J_IDLE && rng.chance(0.4f) && std::hypot(a->x - b->x, a->y - b->y) < 14.f) b->follow = 0, b->tx = a->x + rng.range(-0.7f, 0.7f), b->ty = a->y + rng.range(-0.7f, 0.7f);
        }
    }
    // yearly record of every realm
    if (t % YEAR == 0 && t > 0) {
        std::vector<KSample> now(kingdoms.size() + 1, KSample{0, 0, int32_t(t / YEAR), 0, 0, 0, 0.f});
        for (const Village& v : villages)
            if (v.alive && !v.planned) {
                KSample& s = now[v.kingdom];
                ++s.villages, s.pop += v.pop, s.wealth += v.food + v.wood + v.stone * 2.f + v.rare * 3.f;
            }
        for (const Creature& c : cr)
            if (!c.dead && c.job == J_SOLDIER && c.village && c.village <= villages.size()) ++now[villages[c.village - 1].kingdom].soldiers;
        for (const Kingdom& k : kingdoms)
            if (k.alive) now[k.id].kingdom = k.id, now[k.id].wars = uint16_t(k.wars.size()), ex.history.push_back(now[k.id]);
        if (ex.history.size() > 24000) ex.history.erase(ex.history.begin(), ex.history.begin() + 4000);
    }
    // refugees: a few times a year, villages in dire trouble send people to a safer one
    if (rules.refugees && t % (YEAR / 4) == 40) {
        for (Village& v : villages) {
            if (!v.alive || v.planned || v.pop < 6 || v.id >= ex.vs.size()) continue;
            VStat& vs = ex.vs[v.id];
            if (vs.quarantine) continue;
            const bool starving = v.food < float(v.pop) * 0.4f, besieged = v.capture >= 10 || vs.gatesShut, sickly = vs.sick * 100 >= v.pop * 30, unrest = v.loyalty < 15.f;
            if (!starving && !besieged && !sickly && !unrest) continue;
            Village* dest = nullptr;
            int bd = 90 * 90;
            for (Village& u : villages) {
                if (&u == &v || !u.alive || u.planned || u.kind != v.kind || u.id >= ex.vs.size() || ex.vs[u.id].quarantine || ex.vs[u.id].gatesShut) continue;
                if (u.food < float(u.pop) * 2.f || u.capture > 0 || atWar(v.kingdom, u.kingdom) || u.pop + 4 > 5 + u.houses * 4 || v.d(u.x, u.y) == 0xFFFF) continue;
                const int d = (u.x - v.x) * (u.x - v.x) + (u.y - v.y) * (u.y - v.y) + (u.kingdom == v.kingdom ? 0 : 400);
                if (d < bd) bd = d, dest = &u;
            }
            if (!dest) continue;
            int sent = 0;
            const int want = std::max(2, v.pop / 8);
            for (Creature& c : cr)
                if (sent < want && !c.dead && c.village == v.id && c.age >= kinds[c.kind].adultAge && c.job != J_SOLDIER && !c.relic && rng.chance(0.5f)) {
                    c.village = c.follow = dest->id, c.job = J_HOME, c.carry = C_NONE, ++sent;
                }
            if (!sent) continue;
            vs.refOut = uint16_t(std::min(65535, vs.refOut + sent)), ex.vs[dest->id].refIn = uint16_t(std::min(65535, ex.vs[dest->id].refIn + sent)), ex.refugeesTotal += sent;
            v.food = std::max(0.f, v.food - 0.f);
            addLog(std::to_string(sent) + " refugees fled " + v.name + (starving ? " from hunger" : besieged ? " from the siege" : sickly ? " from plague" : " from unrest") + " to " + dest->name, float(v.x), float(v.y));
        }
    }
}

} // namespace dm
