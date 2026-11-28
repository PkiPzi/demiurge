// Worker 1: powers 225-229. Add script verbs to kPowerNamesW1 (index = id - 225), a constexpr Power for each id, and cases in powersW1.
#include "sim/World.hpp"

namespace dm {

const char* const kPowerNamesW1[5] = {"", "", "", "", ""};

void World::powersW1(Power p, int cx, int cy, int r) {
    (void)p, (void)cx, (void)cy, (void)r;
}

} // namespace dm
