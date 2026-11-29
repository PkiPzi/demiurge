// Worker 4's self-tests: return false (after printing why) on failure.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "sim/W4.hpp"

namespace dm {

#define W4CHECK(c) do { if (!(c)) { std::printf("selftest W4 FAILED: %s (line %d)\n", #c, __LINE__); return false; } } while (0)

// A small realm to hang disasters on: two villages with people, built by hand.
static void town(World& t, int x, int y, int n) {
    for (int i = 0; i < n; ++i) t.spawn(K_HUMAN, float(x) + float(i % 4), float(y) + float(i / 4));
}

bool selftestW4() {
    { // creep: a tumor leaves creep ground, which withers without the tumor unless Forever creep is on
        World t; t.generateBlank(96, 96, 41, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        W4CHECK(w4RaiseTumor(t, 40, 40));
        W4CHECK(t.bld[t.idx(40, 40)] == B_TUMOR);
        for (int i = 0; i < 700; ++i) t.step();
        int creep = 0;
        for (uint8_t b : t.biome) creep += b == BIO_CREEP;
        W4CHECK(creep > 8);
        bool mutant = false;
        for (const Creature& c : t.cr) mutant |= !c.dead && c.kind == K_MUTANT;
        W4CHECK(mutant);
        Creature* d = t.spawn(K_DEER, 40.5f, 41.5f);
        W4CHECK(d && t.biome[t.idx(40, 41)] != 0);
        t.biome[t.idx(41, 41)] = BIO_CREEP;
        t.bld[t.idx(40, 40)] = B_NONE; // the tumor dies
        t.rules.foreverCreep = true;
        for (int i = 0; i < 640; ++i) t.step();
        int kept = 0;
        for (uint8_t b : t.biome) kept += b == BIO_CREEP;
        W4CHECK(kept >= creep);
        t.rules.foreverCreep = false;
        for (int i = 0; i < 3200; ++i) t.step();
        int gone = 0;
        for (uint8_t b : t.biome) gone += b == BIO_CREEP;
        W4CHECK(gone < kept / 2);
    }
    { // enchanted ground: the status and the mana; creep slows
        World t; t.generateBlank(64, 64, 42, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        Creature* a = t.spawn(K_HUMAN, 20.5f, 20.5f);
        W4CHECK(a);
        a->mana = 10;
        for (int i = 0; i < 40; ++i) t.biome[t.idx(int(a->x), int(a->y))] = BIO_ENCHANTED, t.step(); // it wanders: keep the ground under it
        a->mana = std::min<int>(a->mana, 99);
        W4CHECK(a->st[ST_ENCHANT] > 0 && a->mana > 10);
        for (int i = 0; i < 40; ++i) t.biome[t.idx(int(a->x), int(a->y))] = BIO_CREEP, t.step();
        W4CHECK(a->st[ST_CREEPED] > 0);
    }
    { // ages: every new age begins, logs, and Hope returns after it; Ice freezes the land for good
        World t; t.generateBlank(96, 96, 43, T_GRASS);
        t.rules.events = false;
        for (int ag : {int(AG_ICE), int(AG_DARK), int(AG_PLENTY)}) {
            t.setAge(uint8_t(ag), 1);
            W4CHECK(t.ex.worldAge == ag && t.ex.ageEnd > t.tick);
            for (int i = 0; i < YEAR + 10; ++i) t.step();
            W4CHECK(t.ex.worldAge == AG_HOPE);
        }
        t.setAge(AG_ICE, 2);
        for (int i = 0; i < 1500; ++i) t.step();
        int cold = 0;
        for (uint8_t b : t.tile) cold += b == T_TUNDRA || b == T_SNOW;
        W4CHECK(cold > 50);
        W4CHECK(t.ageTemp() < -0.2f);
    }
    { // disasters: gated by size, then visible
        World t; t.generateBlank(128, 128, 44, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        town(t, 30, 30, 8), town(t, 90, 90, 8);
        for (int i = 0; i < 40; ++i) t.step();
        W4CHECK(t.villages.size() >= 1);
        W4CHECK(!w4Disaster(t, WD_QUAKE)); // too few people and no city
        const size_t logs = t.log.size();
        W4CHECK(w4Disaster(t, WD_WILDFIRE, true));
        W4CHECK(t.log.size() > logs && !t.burning.empty());
        W4CHECK(w4Disaster(t, WD_TORNADOES, true));
        int tornadoes = 0;
        for (const Hazard& h : t.hazards) tornadoes += h.type == H_TORNADO;
        W4CHECK(tornadoes > 0);
        W4CHECK(w4Disaster(t, WD_HEATWAVE, true) && t.ex.wx == WX_HEAT);
        W4CHECK(w4Disaster(t, WD_LOCUSTS, true));
        t.power(P_HURRICANE, 60, 60, 3);
        int rain = 0;
        for (const Hazard& h : t.hazards) rain += h.type == H_RAIN;
        W4CHECK(rain > 0);
    }
    { // powers: heal the land and grow lake
        World t; t.generateBlank(64, 64, 45, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        t.biome[t.idx(30, 30)] = BIO_CREEP, t.biome[t.idx(31, 30)] = 12, t.tile[t.idx(30, 31)] = T_BLIGHT;
        t.power(P_HEALLAND, 30, 30, 3);
        W4CHECK(t.biome[t.idx(30, 30)] == 0 && t.biome[t.idx(31, 30)] == 0 && t.tile[t.idx(30, 31)] == T_GRASS);
        t.power(P_GROWLAKE, 10, 10, 3);
        W4CHECK(t.tile[t.idx(10, 10)] == T_WATER && t.tile[t.idx(10, 8)] == T_WATER);
        t.power(P_WILDFIRE, 45, 45, 3);
        W4CHECK(!t.burning.empty());
    }
    { // borders: a village's claim only ever grows out from the land it holds
        World t; t.generateBlank(96, 96, 46, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        town(t, 40, 40, 12);
        for (int i = 0; i < 40; ++i) t.step();
        int before = 0, after = 0;
        for (uint16_t o : t.own) before += o != 0;
        for (int i = 0; i < 1200; ++i) t.step();
        for (uint16_t o : t.own) after += o != 0;
        W4CHECK(before > 0 && after >= before);
    }
    return true;
}

} // namespace dm
