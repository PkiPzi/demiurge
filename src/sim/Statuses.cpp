// More status effects from the Worldbox wiki (Status Effects page): Frozen, Starving, In love, Festive Spirit, dreams and nightmares, Confused; and what the
// new biomes do to whoever stands on them. Called once per creature per tick from the creature loop, after the old statuses count down.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::statusStep(Creature& c, float mh, int ti) {
    const bool folk = isFolk(c.kind);
    if (c.food < 0.06f && !c.st[ST_STARVE] && c.kind != K_UNDEAD && c.kind != K_SPECTRE && c.kind != K_GOLEM) c.st[ST_STARVE] = 200; // nothing left to eat
    if (c.st[ST_STARVE] && ((tick + c.id) & 31) == 0) c.hp -= mh * 0.012f;
    if (c.st[ST_CONFUSED] && ((tick + c.id) & 7) == 0) { // stumbling about
        const float x = c.x + rng.range(-3.f, 3.f), y = c.y + rng.range(-3.f, 3.f);
        if (passable(kinds[c.kind], x, y)) c.tx = x, c.ty = y;
    }
    if (c.st[ST_FESTIVE] && ((tick + c.id) & 127) == 0 && rng.chance(0.4f)) addFx(FX_SPARK, c.x, c.y, 1.3f); // fireworks
    if (folk && tick % 450 > 300 && ((tick + c.id) & 63) == 0 && !c.st[ST_DREAM] && !c.st[ST_NIGHTMARE] && !c.st[ST_SLEEP] && rng.chance(0.03f)) { // the night brings dreams
        const uint8_t a = ex.worldAge;
        const float nightmare = 0.05f * (a == AG_MOON ? 4.f : 1.f) * (a == AG_HOPE ? 0.f : 1.f), bad = 0.2f + (a == AG_DESPAIR || a == AG_CHAOS ? 0.25f : 0.f) - (a == AG_HOPE ? 0.15f : 0.f);
        const float roll = rng.uniform();
        if (roll < nightmare) c.st[ST_NIGHTMARE] = 450;
        else if (roll < nightmare + bad) c.st[ST_NIGHTMARE] = 150; // a bad dream: a shorter dark spell
        else c.st[ST_DREAM] = 450;
    }
    if (biome[ti] == 6 && ((tick + c.id) & 63) == 0 && rng.chance(0.06f) && !c.st[ST_CURSE]) { // corrupted ground curses and confuses whoever lingers
        c.st[ST_CURSE] = 400, c.st[ST_CONFUSED] = 150;
        addFx(FX_DUST, c.x, c.y, 0.8f);
    }
}

} // namespace dm
