// Worker 6's self-tests: determinism, save/load round trip, chronicle categories. Return false (after printing why) on failure.
#include <cstdio>
#include <filesystem>

#include "app/LogCat.hpp"
#include "sim/World.hpp"

namespace dm {

bool selftestW6() {
    bool ok = true;
    auto fail = [&](const char* what) { std::printf("selftestW6: %s\n", what), ok = false; };
    auto make = [](World& w) {
        w.rules.ages = w.rules.events = false; // chance-based passes off: the run depends on the seed only
        w.generate(96, 96, 7, true);
        for (int i = 0; i < 400; ++i) w.step();
    };
    World a, b;
    make(a), make(b);
    if (a.hash() != b.hash()) fail("same seed, different world hash");
    const std::string path = (std::filesystem::temp_directory_path() / "dm_selftest_w6.dmg").string();
    if (!a.save(path)) fail("save failed");
    else {
        World c;
        if (!c.load(path)) fail("load failed");
        else {
            if (c.hash() != a.hash()) fail("save/load changed the hash");
            for (int i = 0; i < 50; ++i) a.step(), c.step();
            if (a.hash() != c.hash()) fail("a loaded world drifts from the original");
        }
    }
    std::error_code ec;
    std::filesystem::remove(path, ec);
    if (logCategory("The realm of Aron declared war on Brin") != LC_WAR) fail("war line not filed under War");
    if (!logIsRealmFall("The realm of Aron has fallen")) fail("realm fall not detected");
    if (logCategory("A meteor struck") != LC_DISASTER) fail("meteor not a disaster");
    { // levels (Levels.cpp): xp rolls into levels, monsters stop at 10, Anoint adds a level, the level survives a save
        World w;
        w.rules.ages = w.rules.events = false;
        w.generate(96, 96, 7, true);
        Creature* h = nullptr;
        for (int t = 0; t < 400 && !h; ++t) h = w.spawn(K_HUMAN, 10.5f + float(t % 50), 10.5f + float(t / 50), true);
        Creature* d = nullptr;
        for (int t = 0; t < 400 && !d; ++t) d = w.spawn(K_TROLL, 20.5f + float(t % 50), 60.5f + float(t / 50), true);
        if (!h || !d) fail("levels: could not spawn");
        else {
            const uint32_t hid = h->id;
            const float hp0 = w.maxHp(*h);
            w.gainXp(*h, World::xpNeed(0)), w.gainXp(*h, World::xpNeed(1) - 1);
            if (h->lvl != 1 || h->xp != World::xpNeed(1) - 1) fail("levels: xp did not roll over");
            if (w.maxHp(*h) <= hp0) fail("levels: a level gave no health");
            w.gainXp(*h, 100000);
            if (h->lvl != 20) fail("levels: a person should reach 20");
            w.gainXp(*d, 1000000);
            if (d->lvl != 10) fail("levels: a monster should stop at 10");
            Creature* a = w.spawn(K_HUMAN, h->x + 1.f, h->y, true);
            if (a) { w.power(Power(250), int(a->x), int(a->y), 0); if (a->lvl != 1) fail("levels: Anoint did not add a level"); }
            const std::string lp = (std::filesystem::temp_directory_path() / "dm_selftest_levels.dmg").string();
            if (!w.save(lp)) fail("levels: save failed");
            else {
                World l;
                if (!l.load(lp)) fail("levels: load failed");
                else for (const Creature& c : l.cr) if (c.id == hid && c.lvl != 20) fail("levels: the level was not saved");
            }
            std::error_code e2;
            std::filesystem::remove(lp, e2);
        }
    }
    { // levels up to five: every discovery branch is five deep, and the doctrine tables name a fifth level
        int per[BRANCHES] = {};
        for (int t = 0; t < TECHS; ++t) ++per[kTech[t].branch];
        for (int b = 0; b < BRANCHES; ++b) if (per[b] != 5) fail("levels: a discovery branch is not five deep");
        if (!kTechNames[5][0] || !kArcanaNames[5][0] || !kAlienNames[5][0] || !kAgeNames[4][0]) fail("levels: a fifth level has no name");
        World w;
        w.rules.ages = w.rules.events = false;
        w.generate(96, 96, 7, true);
        for (int t = 0; t < 12; ++t) w.spawn(K_HUMAN, 30.5f + float(t % 4), 30.5f + float(t / 4), true);
        for (int t = 0; t < 6000 && w.kingdoms.empty(); ++t) w.step();
        if (w.kingdoms.empty()) fail("levels: no realm formed");
        for (Kingdom& k : w.kingdoms) k.tech = k.arcana = k.alien = 5, k.age = 4;
        for (Village& v : w.villages) v.tier = 4;
        { // the capstone works: raised by hand, they stand and do their work for a while
            const Village* hp = nullptr;
            for (const Village& v : w.villages) if (v.alive && !v.planned && !hp) hp = &v;
            if (!hp) fail("levels: no village to build in");
            const Village& home = hp ? *hp : w.villages[0];
            int made = 0;
            const auto& list = placeables();
            for (int k = 0; k < SKY_COUNT; ++k) {
                if (B_SKY0 + k < B_FUSION) continue;
                for (size_t li = 0; li < list.size(); ++li) {
                    if (list[li].bld != B_SKY0 + k) continue;
                    for (int d = 0; d < 441; ++d) { // the first free ground that takes it
                        const int cx = home.x + d % 21 - 10, cy = home.y + d / 21 - 10;
                        if (!w.in(cx, cy) || w.bld[size_t(w.idx(cx, cy))]) continue;
                        w.raiseBuilding(int(li), cx, cy);
                        if (w.bld[size_t(w.idx(cx, cy))] == B_SKY0 + k) { ++made; break; }
                    }
                }
            }
            for (Village& v : w.villages) v.food = v.stone = v.wood = 500.f;
            const float before = w.kingdoms[0].arcPts + w.kingdoms[0].techPts + w.kingdoms[0].alienPts;
            for (int t = 0; t < 400; ++t) w.step();
            int stand = 0;
            for (uint8_t b : w.bld) stand += b >= B_FUSION && b < B_SKY_END;
            if (made != 6 || stand < 4) fail(("levels: capstones raised " + std::to_string(made) + ", standing " + std::to_string(stand)).c_str());
            if (w.kingdoms[0].arcPts + w.kingdoms[0].techPts + w.kingdoms[0].alienPts <= before) fail("levels: the capstone works gave no research");
        }
        { // methods: learned the moment the school reaches the level, and they bite
            Kingdom& k0 = w.kingdoms[0];
            k0.tech = 3, k0.arcana = 3, k0.alien = 3;
            for (int m = 0; m < M_COUNT; ++m) if (w.knows(k0.id, Method(m))) fail("methods: known below its level");
            k0.tech = k0.arcana = k0.alien = 5;
            for (int m = 0; m < M_COUNT; ++m) if (!w.knows(k0.id, Method(m))) fail("methods: not known at level 5");
        }
        const std::string p5 = (std::filesystem::temp_directory_path() / "dm_selftest_l5.dmg").string();
        if (!w.save(p5)) fail("levels: save failed");
        else { World l; if (!l.load(p5)) fail("levels: a level-5 realm did not load"); }
        std::error_code e5;
        std::filesystem::remove(p5, e5);
    }
    { // stamina: a blow tires, being winded weakens, rest restores
        World w;
        w.rules.ages = w.rules.events = false;
        w.generate(96, 96, 7, true);
        Creature* h = nullptr;
        Creature* v = nullptr;
        for (int t = 0; t < 400 && !h; ++t) h = w.spawn(K_HUMAN, 10.5f + float(t % 50), 10.5f + float(t / 50), true);
        for (int t = 0; t < 400 && !v; ++t) v = w.spawn(K_HUMAN, 10.5f + float(t % 50), 70.5f + float(t / 50), true);
        if (!h || !v) fail("stamina: could not spawn");
        else {
            if (h->stam != 100) fail("stamina: should start full");
            const float full = w.dmgMul(*h);
            w.onHit(*h, *v, 1.f);
            if (h->stam != 97) fail("stamina: a blow should cost 3");
            h->stam = 10;
            if (w.dmgMul(*h) >= full) fail("stamina: winded should hit softer");
            h->stam = 0;
            for (int t = 0; t < 400; ++t) w.step();
            if (h->stam == 0 && !h->dead) fail("stamina: rest should restore it");
        }
    }
    return ok;
}

} // namespace dm
