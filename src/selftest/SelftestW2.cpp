// Worker 2's self-tests: return false (after printing why) on failure.
#include <cmath>
#include <cstdio>

#include "sim/World.hpp"

namespace dm {

namespace {
bool ok = true;
#define W2CHECK(c) do { if (!(c)) { std::fprintf(stderr, "selftestW2 FAILED: %s (line %d)\n", #c, __LINE__); ok = false; } } while (0)

void calm(World& t) { t.rules.ages = false, t.rules.events = false; }
} // namespace

bool selftestW2() {
    ok = true;
    // the table: parthenogenesis, eggs, budding, fission, spores and vegetative budding live in kRepro
    W2CHECK(reproModeOf(K_CRAB) == RM_PARTHENO && reproModeOf(K_ANT) == RM_PARTHENO);
    W2CHECK(reproModeOf(K_CHICKEN) == RM_EGG && reproModeOf(K_ACIDBLOB) == RM_BUD && reproModeOf(K_LEECH) == RM_FISSION);
    W2CHECK(reproModeOf(K_BROODMASS) == RM_SPORE && reproModeOf(K_ROOTWALKER) == RM_VEGE && reproModeOf(K_RABBIT) == RM_SEXUAL && reproModeOf(K_HUMAN) == RM_SEXUAL);
    { // two-phase births: a conception makes one adult Pregnant, nobody is born at once, the child comes when it ends and the mother has an Afterglow
        World t; t.generateBlank(96, 96, 21, T_GRASS);
        calm(t);
        for (int i = 0; i < 8; ++i) W2CHECK(t.spawn(K_HUMAN, 40.f + i % 3, 40.f + i / 3));
        for (int i = 0; i < 4 * YEAR && t.villages.empty(); ++i) t.step();
        W2CHECK(!t.villages.empty());
        if (!t.villages.empty()) {
            Village& v = t.villages[0];
            for (Creature& c : t.cr) c.age = t.kinds[c.kind].adultAge + 1.f, c.food = 1.f;
            v.food = 500.f;
            int before = 0;
            for (const Creature& c : t.cr) before += !c.dead && isFolk(c.kind);
            t.conceive(v);
            int expecting = 0;
            for (const Creature& c : t.cr) expecting += !c.dead && c.st[ST_PREGNANT] > 0;
            W2CHECK(expecting == 1);
            W2CHECK(v.food < 500.f);
            bool afterglow = false;
            for (int i = 0; i < 300; ++i) {
                t.step();
                for (const Creature& c : t.cr) afterglow |= c.st[ST_AFTERGLOW] > 0;
            }
            int after = 0;
            for (const Creature& c : t.cr) after += !c.dead && isFolk(c.kind);
            W2CHECK(after > before);
            W2CHECK(afterglow);
        }
    }
    { // eggs: a hen's egg is a dragon-egg creature that hatches into a chick of the same strain; Hatch eggs does it at once
        World t; t.generateBlank(64, 64, 22, T_GRASS);
        calm(t);
        Creature* e = t.spawn(K_DRAGONEGG, 30.5f, 30.5f);
        W2CHECK(e);
        if (e) { e->kills = K_CHICKEN + 1, e->sub = 0; }
        Creature* d = t.spawn(K_DRAGONEGG, 34.5f, 30.5f);
        { // a species egg must survive a save and load (Save.cpp validates creature fields)
            World m;
            const std::string f = "/tmp/demiurge-selftest-w2.dmg";
            W2CHECK(t.save(f) && m.load(f) && m.hash() == t.hash());
            int eggs = 0, tagged = 0;
            for (const Creature& c : m.cr) eggs += c.kind == K_DRAGONEGG, tagged += c.kind == K_DRAGONEGG && c.kills == K_CHICKEN + 1;
            W2CHECK(eggs == 2 && tagged == 1);
        }
        t.power(Power(230), 32, 30, 6);
        int chicks = 0, drakes = 0, eggs = 0;
        for (const Creature& c : t.cr) chicks += !c.dead && c.kind == K_CHICKEN, drakes += !c.dead && c.kind == K_DRAKE, eggs += !c.dead && c.kind == K_DRAGONEGG;
        W2CHECK(chicks == 1 && drakes == 1 && eggs == 0);
        (void)d;
    }
    { // budding: an acid blob at full health grows a copy, both Budding with doubled health and damage
        World t; t.generateBlank(64, 64, 23, T_GRASS);
        calm(t);
        Creature* b = t.spawn(K_ACIDBLOB, 30.5f, 30.5f);
        W2CHECK(b);
        if (b) {
            const uint32_t id = b->id;
            const float base = t.maxHp(*b);
            for (int i = 0; i < 12000 && t.pop[K_ACIDBLOB] < 2; ++i) {
                for (Creature& c : t.cr) if (c.id == id) c.hp = t.maxHp(c), c.cool = 0;
                t.step();
            }
            W2CHECK(t.pop[K_ACIDBLOB] >= 2);
            for (const Creature& c : t.cr)
                if (c.id == id && c.st[ST_BUDDING]) W2CHECK(t.maxHp(c) > base * 1.9f);
        }
    }
    { // taking roots: a rootwalker is rooted for part of every cycle, and stands still then
        World t; t.generateBlank(64, 64, 24, T_GRASS);
        calm(t);
        Creature* r = t.spawn(K_ROOTWALKER, 30.5f, 30.5f);
        W2CHECK(r);
        if (r) {
            const uint32_t id = r->id;
            int rootedTicks = 0, moved = 0;
            float px = 0, py = 0;
            for (int i = 0; i < 1800; ++i) {
                t.step();
                for (const Creature& c : t.cr)
                    if (c.id == id) {
                        if (t.rooted(c)) { ++rootedTicks; if (px && (std::fabs(c.x - px) > 0.2f || std::fabs(c.y - py) > 0.2f)) ++moved; px = c.x, py = c.y; } else px = 0;
                    }
            }
            W2CHECK(rootedTicks >= 400 && rootedTicks <= 700);
            W2CHECK(moved == 0);
        }
    }
    { // uplift: a deer turns wise and Pure (the monolith's pulse ignores it) and may join a village
        World t; t.generateBlank(96, 96, 25, T_GRASS);
        calm(t);
        Creature* d = t.spawn(K_DEER, 30.5f, 30.5f);
        W2CHECK(d);
        if (d) {
            W2CHECK(t.uplift(*d));
            W2CHECK((d->traits & TR_MADPROOF) && d->intel >= 75);
            W2CHECK(!t.uplift(*d)); // already Pure
        }
    }
    { // dream weavers: a nightmare near a Seer eases into a good dream; a possessed sleeper cannot rest
        World t; t.generateBlank(64, 64, 26, T_GRASS);
        calm(t);
        t.cr.reserve(64); // spawn() must not move the creatures we hold pointers to
        Creature* seer = t.spawn(K_HUMAN, 30.5f, 30.5f);
        Creature* sleeper = t.spawn(K_HUMAN, 32.5f, 30.5f);
        W2CHECK(seer && sleeper);
        if (seer && sleeper) {
            const uint32_t sid = sleeper->id;
            seer->calling = CL_SEER, sleeper->st[ST_NIGHTMARE] = 3000, sleeper->st[ST_SLEEP] = 3000;
            bool dreamt = false;
            for (int i = 0; i < 600 && !dreamt; ++i) {
                t.step();
                for (const Creature& c : t.cr) dreamt |= c.id == sid && c.st[ST_DREAM] > 0;
            }
            W2CHECK(dreamt);
            for (Creature& c : t.cr) if (c.id == sid) c.st[ST_POSSESSED] = 100, c.st[ST_SLEEP] = 100;
            t.step();
            for (const Creature& c : t.cr) if (c.id == sid) W2CHECK(c.st[ST_SLEEP] == 0 && c.st[ST_NIGHTMARE] > 0);
        }
    }
    return ok;
}

} // namespace dm
