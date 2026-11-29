// Worker 1: powers 225-229. Sow plot (a village leader starts a scheme), Raise banner (rally a village and end its plots), Seal pact (ally the realm with its nearest neighbour).
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kPowerNamesW1[5] = {"sowplot", "banner", "pact", "", ""};

void World::powersW1(Power p, int cx, int cy, int r) {
    Village* t = nullptr;
    int bd = (r + 8) * (r + 8);
    for (Village& v : villages) {
        const int d = (v.x - cx) * (v.x - cx) + (v.y - cy) * (v.y - cy);
        if (v.alive && !v.planned && d <= bd) bd = d, t = &v;
    }
    if (!t) return;
    addFx(FX_SPARK, float(cx), float(cy), float(r) + 1.f);
    switch (p) {
        case P_SOWPLOT: { // the village's best fighter (rebellion) or best mind (the rest) starts the scheme whatever their stats; the village's stores are topped up to pay for it
            const PlotType type = PlotType(PL_REBEL + r % 5);
            Creature* lead = nullptr;
            for (Creature& c : cr) {
                if (c.dead || !isFolk(c.kind) || c.village != t->id || c.age < kinds[c.kind].adultAge) continue;
                const int score = type == PL_REBEL ? c.warfare + c.dip : c.intel;
                if (!lead || score > (type == PL_REBEL ? lead->warfare + lead->dip : lead->intel)) lead = &c;
            }
            if (!lead) return;
            t->food = std::max(t->food, 20.f), t->wood = std::max(t->wood, 12.f);
            if (!startVillagePlot(type, *t, *lead, true)) addLog("A scheme in " + t->name + " could not be sown: the village already plots, or lacks what it needs", float(t->x), float(t->y));
            break;
        }
        case P_RAISEBANNER: {
            int n = 0;
            for (Creature& c : cr)
                if (!c.dead && isFolk(c.kind) && c.village == t->id) c.st[ST_RALLIED] = 1800, c.st[ST_SCHEMING] = 0, bump(c, 8), ++n;
            t->loyalty = std::min(100.f, t->loyalty + 20.f);
            std::erase_if(plots, [&](const Plot& pl) { const Creature* c = pl.type >= PL_REBEL && pl.type != PL_PACT ? plotterOf(pl) : nullptr; return c && c->village == t->id; });
            addLog("The banner of " + kingdoms[t->kingdom - 1].name + " was raised over " + t->name + ": " + std::to_string(n) + " rallied to it", float(t->x), float(t->y));
            break;
        }
        default: { // P_SEALPACT
            const uint16_t a = t->kingdom;
            uint16_t best = 0;
            int bestD = 1 << 30;
            for (const Village& u : villages) {
                if (!u.alive || u.planned || u.kingdom == a || !kingdoms[u.kingdom - 1].alive || allied(a, u.kingdom)) continue;
                const int d = (u.x - t->x) * (u.x - t->x) + (u.y - t->y) * (u.y - t->y);
                if (d < bestD) bestD = d, best = u.kingdom;
            }
            if (!best) return;
            if (atWar(a, best)) setWar(a, best, false);
            setAlly(a, best, true);
            addLog(kingdoms[a - 1].name + " and " + kingdoms[best - 1].name + " swore " + pactName(a, best), float(t->x), float(t->y));
            break;
        }
    }
}

} // namespace dm
