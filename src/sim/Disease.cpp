// Named plagues. A sick creature has a disease (no entry = the old grey plague); each spreads its own way, hurts its own way, and is cured by
// infirmaries, healers and time. Villages quarantine themselves when many fall ill.
#include <algorithm>
#include <cmath>
#include <unordered_set>

#include "sim/World.hpp"

namespace dm {

const DiseaseDef kDiseases[DISEASES] = {
    {"Grey plague", "The old pestilence: slow to spread, hard on the weak.", 0.25f, 2.4f, 600, 1.f},
    {"Frostcough", "A winter cough that races through crowds, worst in the cold months. Seldom kills.", 0.45f, 3.f, 420, 0.25f},
    {"Bogshake", "Marsh fever: fevers and tremors for those who live by mire and water.", 0.22f, 2.6f, 700, 0.6f},
    {"Scarlet pox", "A red pox that spreads by touch and kills the old and the young. Survivors are marked and immune.", 0.4f, 3.2f, 800, 1.9f},
    {"Hollow wasting", "A hunger sickness. It does not spread: it takes the starving.", 0.f, 0.f, 900, 1.3f},
};

bool World::infect(Creature& c, int d) {
    if (c.dead || c.sick || d < 0 || d >= DISEASES) return false;
    c.sick = kDiseases[d].dur;
    ex.dmap[c.id] = uint8_t(d), ex.infected.push_back({c.id, uint8_t(d), {}});
    ++ex.dis[d].cases;
    if (ex.dis[d].started < 0 || tick - ex.dis[d].started > 2 * YEAR) {
        ex.dis[d].started = tick;
        if (isFolk(c.kind)) {
            const Village* v = village(c.village);
            addLog(std::string(kDiseases[d].name) + " broke out" + (v ? " in " + v->name : ""), c.x, c.y);
        }
    }
    return true;
}

void World::diseaseStep() { // every 16 ticks
    if (ex.dmap.size() != ex.infected.size()) { // after loading
        ex.dmap.clear();
        for (const Infection& f : ex.infected) ex.dmap[f.id] = f.disease;
    }
    std::vector<int> sickIn(villages.size() + 1, 0), popIn(villages.size() + 1, 0);
    std::vector<Infection> now;
    const size_t before = ex.infected.size();
    std::unordered_set<uint32_t> seen;
    std::vector<std::pair<float, float>> cures; // infirmaries
    for (const Village& v : villages)
        if (v.alive && !v.planned)
            for (int i : v.blds)
                if (bld[i] == B_INFIRM) cures.push_back({float(i % W) + 0.5f, float(i / W) + 0.5f});
    const float s = season();
    const bool old = tick % (YEAR / 4) < 16;
    for (size_t n = 0; n < cr.size(); ++n) {
        Creature& c = cr[n];
        if (c.dead) continue;
        if (c.village && c.village < popIn.size()) ++popIn[c.village];
        if (c.immune && old && rng.chance(0.012f)) c.immune = false; // immunity wanes over the years
        if (!c.sick) continue;
        const int d = diseaseOf(c.id);
        const DiseaseDef& def = kDiseases[d];
        seen.insert(c.id);
        now.push_back({c.id, uint8_t(d), {}});
        if (c.village && c.village < sickIn.size()) ++sickIn[c.village];
        const float mh = maxHp(c);
        const bool frail = c.age < kinds[c.kind].adultAge || c.age > kinds[c.kind].maxAge * 0.7f;
        c.hp += mh / 800.f * 16.f * (1.f - def.severity * (frail && d == 3 ? 1.3f : 1.f)); // the old base loss (1.0) is already applied each tick
        bool cured = false;
        for (const auto& p : cures)
            if (std::fabs(p.first - c.x) < 7.f && std::fabs(p.second - c.y) < 7.f) {
                c.sick = uint16_t(std::max(0, int(c.sick) - 90)), c.hp = std::min(mh, c.hp + mh * 0.02f);
                cured = true;
                if (!c.sick) c.immune = true;
                break;
            }
        if (!c.sick || def.spread <= 0.f) continue;
        float p = def.spread * 0.25f;
        if (d == 1) p *= s > 0.7f ? 1.7f : s > 0.2f && s < 0.45f ? 0.4f : 1.f;
        if (d == 2) p *= tile[idx(int(c.x), int(c.y))] == T_SWAMP || tile[idx(int(c.x), int(c.y))] <= T_WATER ? 2.f : 0.6f;
        if (c.village && c.village < ex.vs.size() && ex.vs[c.village].quarantine) p *= 0.3f; // the sick keep to their homes
        if (cured) p *= 0.3f;
        forNear(c.x, c.y, def.reach, [&](Creature& o) {
            if (o.dead || o.sick || o.immune || &o == &c || !rng.chance(p)) return;
            if (isFolk(c.kind) ? isFolk(o.kind) : o.kind == c.kind) infect(o, d);
        });
    }
    // bookkeeping: whoever was infected before this pass and is no longer sick has recovered or died
    std::unordered_set<uint32_t> keep;
    for (const Infection& f : now) keep.insert(f.id);
    for (size_t k = 0; k < before; ++k) {
        const Infection f = ex.infected[k];
        if (seen.count(f.id)) continue;
        bool alive = false;
        for (const Creature& c : cr) if (c.id == f.id && !c.dead) { alive = true; break; }
        ++(alive ? ex.dis[f.disease].recovered : ex.dis[f.disease].deaths);
        ex.dmap.erase(f.id);
    }
    for (size_t k = before; k < ex.infected.size(); ++k) if (!keep.count(ex.infected[k].id)) now.push_back(ex.infected[k]); // infected during this pass
    ex.infected = now;

    // quarantine, outbreaks, infirmaries (a few times a year)
    if (tick % (YEAR / 8) >= 16) return;
    for (Village& v : villages) {
        if (!v.alive || v.planned || v.id >= ex.vs.size()) continue;
        VStat& vs = ex.vs[v.id];
        vs.sick = sickIn[v.id];
        const bool shelter = v.wells || v.temples || [&] { for (int i : v.blds) if (bld[i] == B_INFIRM) return true; return false; }();
        vs.quarantine = uint8_t(popIn[v.id] >= 6 && sickIn[v.id] * 100 >= popIn[v.id] * (vs.quarantine ? 8 : 18) && shelter);
        if (rules.wildPlagues) {
            int d = -1;
            if (v.food < float(v.pop) * 0.3f && v.pop >= 8 && rng.chance(0.25f)) d = 4;
            else if (v.pop >= 30 + 20 * v.tier && rng.chance(v.wells ? 0.012f : 0.03f)) d = 3;
            else if (s > 0.7f && v.tier >= 1 && rng.chance(0.06f)) d = 1;
            else if (rng.chance(0.02f)) {
                int swamp = 0;
                for (int dy = -6; dy <= 6; ++dy)
                    for (int dx = -6; dx <= 6; ++dx) swamp += in(v.x + dx, v.y + dy) && tile[idx(v.x + dx, v.y + dy)] == T_SWAMP;
                if (swamp >= 14) d = 2;
            }
            if (d >= 0)
                for (auto& c : cr)
                    if (c.village == v.id && !c.dead && !c.sick && !c.immune && rng.chance(0.15f)) { infect(c, d); break; }
        }
        bool has = false;
        for (int i : v.blds) has |= bld[i] == B_INFIRM;
        if (!has && v.tier >= 1 && sickIn[v.id] >= 3 && v.stone >= 30 && v.wood >= 15 && place(v, Bld(B_INFIRM))) v.stone -= 25, v.wood -= 12, addLog(v.name + " raised an infirmary", float(v.x), float(v.y));
    }
}

} // namespace dm
