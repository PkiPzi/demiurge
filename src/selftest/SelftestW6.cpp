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
    return ok;
}

} // namespace dm
