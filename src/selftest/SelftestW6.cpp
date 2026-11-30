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
    return ok;
}

} // namespace dm
