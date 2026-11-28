// Worker 1's self-tests (civilisation and diplomacy): alliance depth, realm mottos, culture leader rules, village plots, the banner power, relief marches, war outcomes.
#include <cstdio>

#include "app/Options.hpp"
#include "sim/World.hpp"

namespace dm {

#define W1CHECK(c) do { if (!(c)) { std::printf("selftest W1 FAIL line %d: %s\n", __LINE__, #c); return false; } } while (0)

static std::string groups() { // nine eight-person groups, far apart: nine villages and realms once they settle
    std::string s = "blank land";
    const char* where[] = {"human 40 40", "orc 120 40", "elf 200 40", "human 40 120", "dwarf 120 120", "orc 200 120", "human 40 200", "elf 120 200", "dwarf 200 200"};
    for (const char* p : where) {
        char kind[16];
        int x, y;
        std::sscanf(p, "%15s %d %d", kind, &x, &y);
        for (int i = 0; i < 8; ++i) s += "; spawn " + std::string(kind) + " " + std::to_string(x + i % 3) + " " + std::to_string(y + i / 3);
    }
    return s;
}

bool selftestW1() {
    { // alliance depth: the record is made with the pact, the level grows with its years, a broken pact leaves nothing, and allies share a small bonus
        World w;
        w.generate(64, 64, 5, false);
        w.kingdoms.clear();
        for (int i = 1; i <= 3; ++i) { Kingdom k; k.id = uint16_t(i), k.founded = i * 100, k.creed = uint8_t(i % CREEDS); w.kingdoms.push_back(k); }
        const float armyBefore = w.realmExtraMods(w.kingdoms[0])[MOD_ARMY];
        w.setAlly(1, 2, true);
        W1CHECK(w.plots.size() == 1 && w.plots[0].type == PL_PACT && w.pactLevel(1, 2) == 1 && w.pactLevel(2, 1) == 1 && w.pactLevel(1, 3) == 0);
        w.setAlly(2, 1, true); // swearing again does not make a second record or reset the clock
        W1CHECK(w.plots.size() == 1);
        w.tick = 13 * YEAR;
        W1CHECK(w.pactYears(1, 2) == 13 && w.pactLevel(1, 2) == 3);
        W1CHECK(w.realmExtraMods(w.kingdoms[0])[MOD_ARMY] > armyBefore + 0.04f); // level 3: 3 x 0.015
        w.tick = 40 * YEAR;
        W1CHECK(w.pactLevel(1, 2) == 4);
        w.kingdoms[0].allies.clear(); // an old world, or a pact dropped without a record: the sync makes both agree
        w.syncPactsW1();
        W1CHECK(w.plots.empty());
        w.setAlly(1, 3, true), w.setAlly(1, 3, false);
        W1CHECK(w.plots.empty() && w.pactLevel(1, 3) == 0);
    }
    { // realm mottos are fixed by the realm, and cultures pick leaders by a rule with a decade-long dice roll
        World w;
        w.generate(64, 64, 5, false);
        w.kingdoms.clear();
        for (int i = 1; i <= 24; ++i) { Kingdom k; k.id = uint16_t(i), k.founded = i * 37, k.creed = uint8_t(i % CREEDS); w.kingdoms.push_back(k); }
        int seen[REALM_MOTTOS] = {};
        for (const Kingdom& k : w.kingdoms) {
            const int m = w.realmMotto(k);
            W1CHECK(m >= 0 && m < REALM_MOTTOS && m == w.realmMotto(k));
            ++seen[m];
        }
        int kinds = 0;
        for (int n : seen) kinds += n > 0;
        W1CHECK(kinds >= 5);
        for (int i = 0; i < 6; ++i) w.cultures.push_back(Culture{});
        w.cultures[3].parent = 2;
        int rules = 0;
        for (uint16_t c = 1; c <= 6; ++c) { W1CHECK(w.cultureRule(c) == w.cultureRule(c) && w.cultureRule(c) >= 0 && w.cultureRule(c) < 6); rules |= 1 << w.cultureRule(c); }
        W1CHECK(rules != 0);
        Creature young{}, old{};
        young.id = 11, young.age = 5, old.id = 12, old.age = 60, young.warfare = 90, old.warfare = 10;
        W1CHECK(w.leaderScore(old, 1) > w.leaderScore(young, 1) && w.leaderScore(young, 2) > w.leaderScore(old, 2) && w.leaderScore(young, 4) > w.leaderScore(old, 4)); // eldest, youngest, warrior
        W1CHECK(w.leaderScore(young, 4) == w.leaderScore(young, 4));
    }
    { // village plots: a Sow Plot scheme ripens into a new culture; a rebellion splits the realm; a raised banner ends a scheme
        World w;
        w.generate(256, 256, 12, false);
        w.rules.storms = w.rules.ages = w.rules.events = false, w.rules.hunger = false;
        runScript(w, groups());
        for (int i = 0; i < 4000; ++i) w.step();
        W1CHECK(w.villages.size() >= 4 && w.kingdoms.size() >= 4);
        w.rules.plots = w.rules.diplomacy = w.rules.rebellions = true;
        Village& v = w.villages[1];
        const uint16_t oldCulture = v.culture;
        w.power(P_SOWPLOT, v.x, v.y, 1); // brush 1: a new culture
        size_t mine = 0;
        for (const Plot& p : w.plots) mine += p.type == PL_CULTURE;
        W1CHECK(mine == 1);
        for (Plot& p : w.plots) if (p.type == PL_CULTURE) p.progress = 59.f;
        const size_t cultures = w.cultures.size();
        w.plotsStep();
        W1CHECK(w.cultures.size() == cultures + 1 && v.culture != oldCulture);
        for (const Plot& p : w.plots) W1CHECK(p.type != PL_CULTURE);

        // a scheme and a banner
        w.power(P_SOWPLOT, v.x, v.y, 3); // brush 3: a new language
        mine = 0;
        for (const Plot& p : w.plots) mine += p.type == PL_LANG;
        W1CHECK(mine == 1);
        w.power(P_RAISEBANNER, v.x, v.y, 1);
        for (const Plot& p : w.plots) W1CHECK(p.type != PL_LANG);
        bool rallied = false;
        for (const Creature& c : w.cr) rallied |= !c.dead && c.village == v.id && c.st[ST_RALLIED] > 0;
        W1CHECK(rallied);

        // a rebellion: put the second village in the first one's realm (the first is the capital), and let the plot ripen
        w.villages[2].kingdom = w.villages[0].kingdom, w.villages[3].kingdom = w.villages[0].kingdom;
        Village& rv = w.villages[2];
        rv.pop = std::max(rv.pop, 8), rv.loyalty = 20.f, w.villages[0].loyalty = w.villages[3].loyalty = 80.f;
        const size_t realms = w.kingdoms.size();
        const uint16_t old = rv.kingdom;
        w.power(P_SOWPLOT, rv.x, rv.y, 0);
        mine = 0;
        for (Plot& p : w.plots) if (p.type == PL_REBEL) ++mine, p.progress = 59.f;
        W1CHECK(mine == 1);
        w.plotsStep();
        W1CHECK(w.kingdoms.size() == realms + 1 && rv.kingdom != old && w.atWar(old, rv.kingdom));
    }
    { // wars end with a summary
        World w;
        w.generate(64, 64, 5, false);
        War x;
        x.a = 1, x.b = 2, x.end = 100, x.lossA = 2, x.lossB = 20;
        W1CHECK(w.warOutcome(x) == "attackers prevailed");
        x.lossA = 20, x.lossB = 2;
        W1CHECK(w.warOutcome(x) == "defenders held");
        x.lossA = 5, x.lossB = 5;
        W1CHECK(w.warOutcome(x) == "ended in peace");
        x.end = -1;
        W1CHECK(w.warOutcome(x) == "still raging");
    }
    { // allies march to relieve a besieged partner
        World w;
        w.generate(256, 256, 12, false);
        w.rules.storms = w.rules.ages = w.rules.events = false, w.rules.hunger = false;
        runScript(w, groups());
        for (int i = 0; i < 4000; ++i) w.step();
        W1CHECK(w.villages.size() >= 3);
        Village &t = w.villages[0], &u = w.villages[1], &e = w.villages[2];
        const uint16_t a = t.kingdom, b = u.kingdom, c = e.kingdom;
        W1CHECK(a != b && b != c && a != c);
        u.x = t.x + 4, u.y = t.y, u.pop = std::max(u.pop, 8);
        w.setAlly(a, b, true), w.setWar(a, c, true), w.setWar(b, c, true);
        t.captor = c, t.capture = 12;
        w.allyReliefW1(true);
        W1CHECK(w.reliefW1[u.id] == t.id && w.reliefW1[t.id] == 0);
        t.capture = 0;
        w.allyReliefW1(true);
        W1CHECK(w.reliefW1[u.id] == 0);
    }
    return true;
}

} // namespace dm
