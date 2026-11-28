// Worker 5's self-tests: war score and outcomes, Join or Die and prisoners, hiring caps, spies, armies by sea, and saving all of it.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "sim/Traits.hpp"
#include "sim/World.hpp"

namespace dm {

#define W5CHECK(cond) do { if (!(cond)) { std::printf("selftest W5 FAILED line %d: %s\n", __LINE__, #cond); return false; } } while (0)

static bool logged(const World& w, const char* s) {
    return std::any_of(w.log.begin(), w.log.end(), [&](const LogEntry& e) { return e.text.find(s) != std::string::npos; });
}

static void people(World& n, Kind k, uint16_t vid, float x, float y, int count, bool soldiers) {
    for (int i = 0; i < count; ++i)
        if (Creature* p = n.spawn(k, x + float(i % 3), y + float(i / 3))) {
            p->village = vid;
            if (soldiers) p->job = J_SOLDIER;
        }
}

bool selftestW5() {
    { // an island war: a transport carries a host over the sea, it lands, and the chronicle says so
        World n;
        n.generate(120, 64, 5, false);
        n.rules.storms = n.rules.ages = n.rules.events = false;
        n.paint(60, 32, 70, T_DEEP);
        n.paint(30, 32, 10, T_GRASS), n.paint(90, 32, 10, T_GRASS);
        Village* a = n.foundVillage(K_HUMAN, 30, 32, 0, false);
        Village* b = n.foundVillage(K_ORC, 90, 32, 0, false);
        W5CHECK(a && b);
        const uint16_t ia = a->id, ib = b->id, ka = a->kingdom, kb = b->kingdom;
        auto dock = [&](Village& v, int x) { n.bld[n.idx(x, 32)] = B_DOCK, n.own[n.idx(x, 32)] = v.id, v.blds.push_back(n.idx(x, 32)); };
        dock(*a, 40), dock(*b, 80);
        people(n, K_HUMAN, ia, 28.f, 30.f, 12, false);
        people(n, K_ORC, ib, 88.f, 30.f, 3, false);
        n.villages[ia - 1].wood = 60.f;
        n.setWar(ka, kb, true);
        W5CHECK(n.seaReach(n.villages[ia - 1], n.villages[ib - 1])); // a boat route links the two coasts
        W5CHECK(n.seaLanding(n.villages[ia - 1], n.villages[ib - 1]));
        int riders = 0, ashore = 0;
        for (int i = 0; i < 3000; ++i) {
            if (!n.atWar(ka, kb)) n.setWar(ka, kb, true);
            n.step();
            int r = 0, s = 0;
            for (const Creature& c : n.cr)
                if (!c.dead && c.sail && c.job == J_SOLDIER) (n.tile[size_t(n.idx(int(c.x), int(c.y)))] <= T_WATER ? r : s) += 1;
            riders = std::max(riders, r), ashore = std::max(ashore, s);
        }
        W5CHECK(riders >= 3); // soldiers rode the boat
        W5CHECK(logged(n, "landed at") && ashore >= 1); // and landed
        World m;
        const std::string nf = "/tmp/demiurge-selftest-w5.dmg";
        W5CHECK(n.save(nf) && m.load(nf) && m.hash() == n.hash() && m.wars.size() == n.wars.size());
        std::remove(nf.c_str());
        for (int i = 0; i < 300; ++i) n.step(), m.step();
        W5CHECK(m.hash() == n.hash()); // the campaign resumes exactly after a save
    }
    { // two realms on one plain: war score, outcomes, Join or Die, prisoners, hiring, spies
        World n;
        n.generateBlank(96, 96, 7, T_GRASS);
        n.rules.storms = n.rules.ages = n.rules.events = n.rules.rebellions = false;
        Village* a = n.foundVillage(K_HUMAN, 30, 40, 0, false);
        Village* b = n.foundVillage(K_ORC, 60, 40, 0, false);
        W5CHECK(a && b);
        const uint16_t ia = a->id, ib = b->id, ka = a->kingdom, kb = b->kingdom;
        people(n, K_HUMAN, ia, 28.f, 38.f, 9, false);
        people(n, K_ORC, ib, 58.f, 38.f, 9, false);
        n.setWar(ka, kb, true);
        War* w = n.activeWar(ka, kb);
        W5CHECK(w && w->outcome == WO_RAGING && n.warScore(*w) == 0);
        w->takenA = 1;
        W5CHECK(n.warScore(*w) == 10 && n.warWeariness(ka) == 0.f);
        // hiring: the cap and the cooldown
        n.ex.vs.resize(n.villages.size() + 1);
        VStat& s = n.ex.vs[ia];
        s.cap = 3, s.soldiers = 3;
        W5CHECK(!n.hireSoldier(n.villages[ia - 1]));
        s.soldiers = 0, s.hireAt = 0;
        W5CHECK(n.hireSoldier(n.villages[ia - 1]) && !n.hireSoldier(n.villages[ia - 1])); // hired one; the next must wait
        n.villages[ia - 1].capture = 5, s.hireAt = 0;
        W5CHECK(!n.hireSoldier(n.villages[ia - 1])); // a village under attack replenishes nothing
        n.villages[ia - 1].capture = 0;
        // Join or Die and prisoners
        n.cultures[n.villages[ia - 1].culture - 1].traits |= 1ull << CI_JOINORDIE;
        Creature* sa = n.spawn(K_HUMAN, 45.f, 40.f);
        W5CHECK(sa);
        const uint32_t sid = sa->id;
        sa->village = ia, sa->job = J_SOLDIER;
        bool joined = false, jailed = false;
        uint32_t jailedId = 0;
        for (int t = 0; t < 600 && !(joined && jailed); ++t) {
            n.tick = 1000 + t;
            Creature* f = n.spawn(K_ORC, 46.f, 40.f); // (spawning may move the creatures, so look the soldier up after)
            W5CHECK(f);
            Creature* c = nullptr;
            for (Creature& o : n.cr) if (o.id == sid) c = &o;
            W5CHECK(c);
            f->village = ib, f->job = J_SOLDIER, f->hp = 0.f;
            const uint32_t fid = f->id;
            uint64_t& tr = n.cultures[n.villages[ia - 1].culture - 1].traits;
            tr = t % 2 ? (tr | (1ull << CI_JOINORDIE)) : (tr & ~(1ull << CI_JOINORDIE));
            if (!n.spareFoe(*c, *f)) continue;
            if (f->village == ia && f->hp > 0.f) joined = true;
            if (f->st[ST_CAPTIVE]) jailed = true, jailedId = fid;
        }
        W5CHECK(joined && jailed);
        W5CHECK(n.activeWar(ka, kb)->jailA >= 1);
        n.setWar(ka, kb, false); // peace: a decisive war for A, the prisoner is let go
        const War& done = n.wars.back();
        W5CHECK(done.end >= 0 && done.outcome == WO_ATTACKERS);
        for (const Creature& o : n.cr)
            if (o.id == jailedId) W5CHECK(!o.st[ST_CAPTIVE]);
        W5CHECK(logged(n, "prevailed over"));
        // a war that drags on wears the realm down
        n.wars.back().end = -1, n.wars.back().start = n.tick - 5 * YEAR;
        if (!n.atWar(ka, kb)) n.setWar(ka, kb, true), n.wars.back().start = n.tick - 5 * YEAR;
        W5CHECK(n.warWeariness(ka) > 3.f && n.warWeariness(ka) <= 6.f);
    }
    { // a spy: sent to the enemy village, it either counts the host or hangs
        World n;
        n.generateBlank(96, 96, 8, T_GRASS);
        n.rules.storms = n.rules.ages = n.rules.events = n.rules.rebellions = false;
        Village* a = n.foundVillage(K_HUMAN, 30, 40, 0, false);
        Village* b = n.foundVillage(K_ORC, 60, 40, 0, false);
        W5CHECK(a && b);
        const uint16_t ia = a->id, ib = b->id, ka = a->kingdom, kb = b->kingdom;
        people(n, K_HUMAN, ia, 28.f, 38.f, 9, false);
        people(n, K_ORC, ib, 58.f, 38.f, 9, false);
        n.setWar(ka, kb, true);
        n.ex.vs.resize(n.villages.size() + 1);
        n.ex.vs[ib].soldiers = 7;
        W5CHECK(n.sendSpy(ka));
        bool seen = false;
        for (int i = 0; i < 2500 && !seen; ++i) {
            if (!n.atWar(ka, kb)) n.setWar(ka, kb, true);
            n.step();
            seen = n.ex.vs[ib].spyUntil > n.tick || logged(n, "was hanged in");
        }
        W5CHECK(seen);
        n.ex.vs[ib].spyUntil = n.tick + 100, n.ex.vs[ib].spyBy = ka;
        W5CHECK(n.soldiersSeen(kb) >= 0);
    }
    return true;
}

} // namespace dm
