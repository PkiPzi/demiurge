// Faith in the world (adapted from the Worldbox wiki's Religions page): faiths travel with pilgrims and merchants, enter the dreams of sleepers, and are
// founded by learned people in temple towns. (Holy days reshaping the land are in Culture.cpp, holyDayFor.)
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::pilgrims(Village& from, Village& to) { // a caravan from a bigger faith may leave a convert village behind
    if (!from.faith || !to.faith || from.faith == to.faith || from.faith > religions.size() || to.faith > religions.size()) return;
    if (religions[from.faith - 1].followers <= religions[to.faith - 1].followers || !rng.chance(0.08f)) return;
    to.faith = from.faith;
    addLog("Pilgrims and merchants from " + from.name + " carried the " + religions[from.faith - 1].name + " to " + to.name, float(to.x), float(to.y));
}

void World::faithStep(Village& v) { // one village step
    if (v.faith == 0 || v.faith > religions.size()) return;
    if (tick % 450 > 300 && rng.chance(0.02f)) { // dream weavers: a seer's dreams carry the faith to the nearest village that holds another
        bool seer = false;
        forNear(float(v.x), float(v.y), 9.f, [&](Creature& o) { seer |= !o.dead && o.village == v.id && o.calling == CL_SEER; });
        if (seer) {
            Village* target = nullptr;
            float bd = 26.f * 26.f;
            for (Village& u : villages) {
                const float d = float((u.x - v.x) * (u.x - v.x) + (u.y - v.y) * (u.y - v.y));
                if (u.alive && !u.planned && u.id != v.id && u.faith && u.faith != v.faith && d < bd) bd = d, target = &u;
            }
            if (target) {
                target->faith = v.faith;
                addLog("Dreams from " + v.name + " turned " + target->name + " to the " + religions[v.faith - 1].name, float(target->x), float(target->y));
            }
        }
    }
    if (tick % YEAR < 32 && v.temples && v.libraries && v.pop >= 25 && rng.chance(0.012f)) // a learned temple town may bring forth a prophet
        culturePower(P_PROPHET, v.x, v.y, 12);
}

} // namespace dm
