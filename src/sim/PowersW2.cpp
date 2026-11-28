// Worker 2: powers 230-234. Add script verbs to kPowerNamesW2 (index = id - 230), a constexpr Power for each id, and cases in powersW2.
#include "sim/World.hpp"

namespace dm {

const char* const kPowerNamesW2[5] = {"", "", "", "", ""};

void World::powersW2(Power p, int cx, int cy, int r) {
    (void)p, (void)cx, (void)cy, (void)r;
}

} // namespace dm
