// More status effects from the Worldbox wiki (Status Effects page): Frozen, Starving, In love, Festive Spirit, dreams and nightmares, Confused; and what the
// new biomes do to whoever stands on them. Called once per creature per tick from the creature loop, after the old statuses count down.
#include <algorithm>
#include <cmath>

#include "sim/W4.hpp"

namespace dm {

void World::statusStep(Creature& c, float mh, int ti) {
    const bool folk = isFolk(c.kind);
    const bool dark = rules.ages && ex.worldAge == AG_DARK;
    const int dusk = dark ? 200 : 300; // the Age of Dark has long nights: the evening starts early
    if (c.food < 0.06f && !c.st[ST_STARVE] && !isMenagerie(c.kind) && c.kind != K_UNDEAD && c.kind != K_SPECTRE && c.kind != K_GOLEM) c.st[ST_STARVE] = 200; // nothing left to eat
    if (c.st[ST_STARVE] && ((tick + c.id) & 31) == 0) c.hp -= mh * 0.012f;
    if (c.st[ST_CONFUSED] && ((tick + c.id) & 7) == 0) { // stumbling about
        const float x = c.x + rng.range(-3.f, 3.f), y = c.y + rng.range(-3.f, 3.f);
        if (passable(kinds[c.kind], x, y)) c.tx = x, c.ty = y;
    }
    if (c.st[ST_FESTIVE] && ((tick + c.id) & 127) == 0 && rng.chance(0.4f)) addFx(FX_SPARK, c.x, c.y, 1.3f); // fireworks
    if (folk && tick % 450 > dusk && ((tick + c.id) & 63) == 0 && !c.st[ST_DREAM] && !c.st[ST_NIGHTMARE] && !c.st[ST_SLEEP] && rng.chance(0.03f)) { // the night brings dreams
        const uint8_t a = ex.worldAge;
        const float nightmare = 0.01f * (a == AG_MOON ? 5.f : a == AG_DARK ? 4.f : 1.f) * (a == AG_HOPE ? 0.f : 1.f), bad = 0.1f + (a == AG_DESPAIR || a == AG_CHAOS || a == AG_DARK ? 0.15f : 0.f) - (a == AG_HOPE ? 0.08f : 0.f);
        const float roll = rng.uniform();
        if (roll < nightmare) c.st[ST_NIGHTMARE] = 300;
        else if (roll < nightmare + bad) c.st[ST_NIGHTMARE] = 100; // a bad dream: a shorter dark spell
        else c.st[ST_DREAM] = 450;
    }
    if (c.traits & TR_MADPROOF) c.st[ST_CONFUSED] = c.st[ST_POSSESSED] = c.st[ST_FOLLOWER] = c.st[ST_TANTRUM] = c.st[ST_SURPRISED] = 0; // strong minded (wiki): nothing clouds the thinking
    if (folk && c.job != J_SOLDIER && !c.st[ST_ONGUARD] && !c.st[ST_SURPRISED] && ((tick + c.id) & 15) == 0 && !(c.traits & TR_MADPROOF) && c.age >= kinds[c.kind].adultAge) { // a monster close by startles a villager (wiki: Surprised)
        bool scare = false;
        forNear(c.x, c.y, 5.f, [&](Creature& o) { scare |= !o.dead && isMonster(o.kind) && o.kind != K_UNDEAD && std::hypot(o.x - c.x, o.y - c.y) < 5.f; });
        if (scare) c.st[ST_SURPRISED] = 36, c.st[ST_ONGUARD] = 600, bump(c, -10), addFx(FX_HIT, c.x, c.y - 0.5f, 0);
    }
    // mana comes back slowly: faster with a well in the village, and on arcane desert (wiki: mana and stamina)
    if (((tick + c.id) & 7) == 0 && c.mana < 100) {
        const Village* hv = c.village && c.village <= villages.size() ? &villages[c.village - 1] : nullptr;
        c.mana = uint8_t(std::min(100, c.mana + 1 + (biome[ti] == 11 ? 3 : 0) + (hv && hv->wells ? 1 : 0)));
    }
    if (c.stam < 100 && ((tick + c.id) & 7) == 0) c.stam = uint8_t(std::min(100, c.stam + (c.st[ST_SLEEP] ? 4 : 1) + (biome[ti] == 10 ? 3 : 0))); // wind comes back; sleep and lemon groves speed it
    if (biome[ti] == 8 && rng.chance(0.002f)) c.age += 1.f; // paradox: time runs wild
    if (biome[ti] == 9 && rng.chance(0.012f)) { // singularity swamp: a step lands you on another singularity tile
        for (int t = 0; t < 40; ++t) {
            const int j = rng.below(W * H);
            if (biome[j] == 9 && j != ti && passable(kinds[c.kind], float(j % W) + 0.5f, float(j / W) + 0.5f)) { addFx(FX_SPARK, c.x, c.y, 1.f); c.x = c.tx = float(j % W) + 0.5f, c.y = c.ty = float(j / W) + 0.5f; addFx(FX_SPARK, c.x, c.y, 1.f); break; }
        }
    }
    if (biome[ti] == 10 && ((tick + c.id) & 31) == 0) c.hp = std::min(mh, c.hp + mh * 0.03f), c.mana = uint8_t(std::min(100, c.mana + 4)); // lemon groves restore stamina
    if (biome[ti] == 12 && ((tick + c.id) & 15) == 0) c.hp -= 3.f; // grey goo eats
    if (biome[ti] == BIO_CREEP && !isMonster(c.kind) && ((tick + c.id) & 15) == 0) c.st[ST_CREEPED] = 90; // creep clings and slowly gnaws (the slowdown is in World::move)
    if (c.st[ST_CREEPED] && ((tick + c.id) & 15) == 0) c.hp -= mh * 0.006f;
    if (biome[ti] == BIO_ENCHANTED && ((tick + c.id) & 15) == 0) c.st[ST_ENCHANT] = std::max<uint16_t>(c.st[ST_ENCHANT], 150), c.mana = uint8_t(std::min(100, c.mana + 6)); // enchanted ground restores mana
    if (c.st[ST_BOUNTY] && ((tick + c.id) & 31) == 0) c.hp = std::min(mh, c.hp + mh * 0.015f);
    if (biome[ti] == 13 && !c.st[ST_SOUL] && folk && rng.chance(0.01f)) c.st[ST_SOUL] = 900; // MUSH spores take hold
    // --- tantrums, soul harvest, possession, caffeine ---
    if (folk && c.joy < 10 && !c.st[ST_TANTRUM] && ((tick + c.id) & 63) == 0 && rng.chance(0.05f)) c.st[ST_TANTRUM] = 300;
    if (c.st[ST_TANTRUM]) {
        if (((tick + c.id) & 31) == 0) {
            Creature* near = nullptr;
            float bd = 2.2f * 2.2f;
            forNear(c.x, c.y, 2.2f, [&](Creature& o) { const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y); if (&o != &c && !o.dead && d < bd) bd = d, near = &o; });
            if (near && near->hp > 4.f) near->hp -= 2.f, addFx(FX_HIT, near->x, near->y, 0);
        }
        if (c.st[ST_TANTRUM] == 1) c.joy = uint8_t(std::min(100, c.joy + 25));
    }
    if (c.kind == K_NECROMANCER && ((tick + c.id) & 63) == 0) { // the necromancer harvests a soul from whoever stands close
        Creature* near = nullptr;
        float bd = 3.f * 3.f;
        forNear(c.x, c.y, 3.f, [&](Creature& o) { const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y); if (&o != &c && !o.dead && isFolk(o.kind) && !o.st[ST_SOUL] && d < bd) bd = d, near = &o; });
        if (near && rng.chance(0.08f)) near->st[ST_SOUL] = 1200;
    }
    if (c.st[ST_SOUL] == 1 && c.kind != K_UNDEAD) { // the harvest ends: it joins the undead
        addLog(folk ? nameOf(c) + " rose as one of the undead, its soul harvested" : std::string("A soul was harvested"), c.x, c.y);
        c.kind = K_UNDEAD, c.age = 1.f, c.hp = maxHp(c), c.village = 0, c.follow = 0, c.job = J_IDLE, c.food = 0.8f;
    }
    if (c.st[ST_FOLLOWER] && ((tick + c.id) & 15) == 0) { // followers walk to the possessed one
        const Creature* lead = nullptr;
        float bd = 18.f * 18.f;
        forNear(c.x, c.y, 18.f, [&](Creature& o) { const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y); if (!o.dead && o.st[ST_POSSESSED] && d < bd) bd = d, lead = &o; });
        if (lead) c.tx = lead->x + rng.range(-1.5f, 1.5f), c.ty = lead->y + rng.range(-1.5f, 1.5f), c.follow = 0;
    }
    if (c.st[ST_POSSESSED] == 1) { // the sacrifice: the possessed one dies, and a spectre rises
        addLog(nameOf(c) + " was sacrificed by those who followed", c.x, c.y);
        if (ghosts.size() < 16) ghosts.push_back({c.x, c.y});
        c.hp = -1, c.dead = true;
        forNear(c.x, c.y, 14.f, [&](Creature& o) { if (!o.dead && o.st[ST_FOLLOWER]) o.joy = uint8_t(std::min(100, o.joy + 20)), o.st[ST_FOLLOWER] = 0; });
    }
    if (folk && tick % 450 > dusk && ((tick + c.id) & 63) == 0 && !c.st[ST_SING] && c.village && rng.chance(0.05f)) c.st[ST_SING] = 240; // an evening song in the village (it must not read counts that are recomputed, not saved)
    if (c.st[ST_SING] && ((tick + c.id) & 31) == 0) {
        addFx(FX_SPARK, c.x, c.y - 0.4f, 0.5f);
        forNear(c.x, c.y, 5.f, [&](Creature& o) { if (&o != &c && !o.dead && isFolk(o.kind) && o.village == c.village) o.joy = uint8_t(std::min(100, o.joy + 2)); });
    }
    reproStep(c);
    if (biome[ti] == 6 && ((tick + c.id) & 63) == 0 && rng.chance(0.06f) && !c.st[ST_CURSE]) { // corrupted ground curses and confuses whoever lingers
        c.st[ST_CURSE] = 400, c.st[ST_CONFUSED] = 150;
        addFx(FX_DUST, c.x, c.y, 0.8f);
    }
}

} // namespace dm
