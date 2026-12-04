// Combat actions and spells, after the wiki: soldiers dodge, block and deflect, dash at a distant foe, step back from a close one and throw bombs; casters of
// the sorcery doctrine fire fireballs, call lightning and tornadoes, shield, curse, silence, heal and blink. Realm-scale weapons (missile strikes, meteor
// storms) come from the same idea. Everything here only reads and writes saved state (statuses, hp, positions), so saves keep working.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

namespace {
enum Spell : int { CS_FIRE, CS_SHIELD, CS_CURSE, CS_HEAL, CS_LIGHTNING, CS_SILENCE, CS_TORNADO, CS_BLINK, CS_STARFALL, CS_COUNT };
const char* const kSpellNames[CS_COUNT] = {"FIREBALL", "SHIELD", "CURSE", "HEAL", "LIGHTNING", "SILENCE", "TORNADO", "BLINK", "STARFALL"};
constexpr int kCastBase = 100; // FX_CAST radius field: kCastBase + spell, so the screen can name it
} // namespace

void World::combatFlair(Creature& c, Creature& foe, float dist2, bool ranged) {
    if (c.st[ST_STUN] || c.st[ST_SLEEP] || !isFolk(c.kind)) return;
    const uint16_t mine = kingdomOf(c);
    const int doc = c.weapon ? itemDoctrine(c.weapon) : -1, wtier = c.weapon ? itemTier(c.weapon) : 0;
    const int sl = sorcLevel(c); // a line bred for sorcery casts without a staff, harder and more often
    const float power = (1.f + 0.1f * float(kingdoms[mine - 1].age) + 0.08f * float(kingdoms[mine - 1].arcana)) * (1.f + 0.12f * float(sl));
    auto enemyOf = [&](const Creature& o) { return !o.dead && (isFolk(o.kind) ? (o.st[ST_OUTLAW] || (atWar(mine, kingdomOf(o)) && (rules.angryVillagers || o.job == J_SOLDIER))) : (kinds[o.kind].prey >> c.kind & 1) != 0); };
    // --- spells: a sorcerer's staff or blade; a third of the time a spell comes before the blow ---------------------------------------------------------
    const int bredTier = sl >= 7 ? 3 : sl >= 5 ? 2 : sl >= 3 ? 1 : 0;
    if ((doc == DO_ARCANE || sl >= 1) && !c.st[ST_SILENCE] && !c.st[ST_SPELLREC] && c.mana >= 10 && rng.chance(0.33f + 0.03f * float(sl))) {
        const int tier = std::max(doc == DO_ARCANE ? itemTier(c.weapon) : 0, bredTier);
        int pool[CS_COUNT], n = 0;
        pool[n++] = CS_FIRE, pool[n++] = CS_SHIELD;
        if (tier >= 1) pool[n++] = CS_CURSE, pool[n++] = CS_HEAL;
        if (tier >= 2) pool[n++] = CS_LIGHTNING, pool[n++] = CS_SILENCE;
        if (tier >= 3) pool[n++] = CS_TORNADO, pool[n++] = CS_BLINK;
        if (tier >= 4 || (tier >= 3 && kingdoms[mine - 1].arcana >= 5)) pool[n++] = CS_STARFALL, pool[n++] = CS_STARFALL; // level 5 sorcery: worldweaving, or a worldloom staff in hand
        const int sp = pool[rng.below(n)];
        bool done = false;
        switch (sp) {
            case CS_FIRE:
                addShot(FX_FIREBALL, c.x, c.y - 0.3f, foe.x, foe.y);
                foe.hp -= 12.f * power;
                foe.st[ST_BURN] = std::max<uint16_t>(foe.st[ST_BURN], 150);
                forNear(foe.x, foe.y, 1.8f, [&](Creature& o) { if (&o != &foe && enemyOf(o)) o.hp -= 6.f * power, o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 90); });
                ignite(int(foe.x), int(foe.y));
                addFx(FX_BLAST, foe.x, foe.y, 0.9f);
                done = true;
                break;
            case CS_SHIELD:
                if (!c.st[ST_SHIELD]) c.st[ST_SHIELD] = 600, addFx(FX_WARD, c.x, c.y, 1.f), done = true;
                break;
            case CS_CURSE:
                if (!foe.st[ST_CURSE]) foe.st[ST_CURSE] = 600, addFx(FX_SIGIL, foe.x, foe.y, 1.f), done = true;
                break;
            case CS_HEAL: { // blood rain on the most wounded friend nearby, the caster included
                Creature* best = nullptr;
                float bf = 0.7f;
                forNear(c.x, c.y, 5.f, [&](Creature& o) {
                    if (o.dead || !isFolk(o.kind) || kingdomOf(o) != mine) return;
                    const float f = o.hp / maxHp(o);
                    if (f < bf) bf = f, best = &o;
                });
                if (best) best->hp = std::min(maxHp(*best), best->hp + maxHp(*best) * 0.3f), addFx(FX_MEND, best->x, best->y, 1.f), done = true;
                break;
            }
            case CS_LIGHTNING: {
                addFx(FX_BOLT, foe.x, foe.y, 0);
                foe.hp -= 18.f * power, foe.st[ST_STUN] = std::max<uint16_t>(foe.st[ST_STUN], 24);
                Creature* chain = nullptr;
                float bd = 16.f;
                forNear(foe.x, foe.y, 4.f, [&](Creature& o) { // the bolt leaps to a second enemy
                    const float d = (o.x - foe.x) * (o.x - foe.x) + (o.y - foe.y) * (o.y - foe.y);
                    if (&o != &foe && enemyOf(o) && d < bd) bd = d, chain = &o;
                });
                if (chain) chain->hp -= 10.f * power, addFx(FX_BOLT, chain->x, chain->y, 0);
                done = true;
                break;
            }
            case CS_SILENCE:
                if (isFolk(foe.kind) && !foe.st[ST_SILENCE]) foe.st[ST_SILENCE] = 600, addFx(FX_SIGIL, foe.x, foe.y, 1.f), done = true;
                break;
            case CS_TORNADO:
                if (hazards.size() < 80) hazards.push_back({H_TORNADO, foe.x, foe.y, rng.range(-0.04f, 0.04f), rng.range(-0.04f, 0.04f), 240, 2}), done = true;
                break;
            case CS_STARFALL: { // a fragment of sky drawn down on the foe
                addShot(FX_METEOR, foe.x, foe.y, foe.x, foe.y);
                forNear(foe.x, foe.y, 2.6f, [&](Creature& o) { if (enemyOf(o)) o.hp -= 26.f * power, o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 120), o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 20); });
                addFx(FX_BLAST, foe.x, foe.y, 1.6f);
                done = true;
                break;
            }
            case CS_BLINK: { // steps through the air to the far side of the foe
                const float dx = foe.x - c.x, dy = foe.y - c.y, d = std::hypot(dx, dy) + 0.01f, nx = foe.x + dx / d * 2.f, ny = foe.y + dy / d * 2.f;
                if (in(int(nx), int(ny)) && passable(kinds[c.kind], nx, ny)) {
                    addFx(FX_SPARK, c.x, c.y, 1.2f), c.x = c.tx = nx, c.y = c.ty = ny, addFx(FX_SPARK, nx, ny, 1.2f), done = true;
                }
                break;
            }
        }
        if (done) {
            c.mana = uint8_t(std::max(0, int(c.mana) - 10)); // a spell costs mana
            c.st[ST_SPELLREC] = uint16_t(150 - 8 * sl);
            addFx(FX_CAST, c.x, c.y, float(kCastBase + sp));
            return;
        }
    }
    // --- the technologists' and the fighters' moves ---------------------------------------------------------------------------------------------------
    if (c.st[ST_ACTREC]) return;
    const float reach = weaponRange(c.weapon);
    if ((doc == DO_TECH || doc == DO_ALIEN) && dist2 > 9.f && dist2 < 81.f && rng.chance(0.06f + 0.02f * float(wtier))) { // a thrown grenade bursts among the enemy
        addShot(FX_BOMB, c.x, c.y - 0.3f, foe.x, foe.y);
        const bool guided = kingdoms[mine - 1].tech >= 5; // level 5 technology: guided munitions, a wider and harder burst
        forNear(foe.x, foe.y, guided ? 3.f : 2.2f, [&](Creature& o) { if (enemyOf(o)) o.hp -= (guided ? 30.f : 22.f) * power; });
        addFx(FX_BLAST, foe.x, foe.y, guided ? 1.7f : 1.3f);
        ignite(int(foe.x), int(foe.y));
        c.st[ST_ACTREC] = 240;
        addFx(FX_HIT, c.x, c.y, -6.f); // "GRENADE"
        return;
    }
    if (reach <= 2.f && dist2 > 9.f && dist2 < 64.f && rng.chance(0.12f + float(c.warfare) / 400.f)) { // dash: a sudden rush at a foe out of reach
        const float d = std::sqrt(dist2), nx = c.x + (foe.x - c.x) / d * 3.f, ny = c.y + (foe.y - c.y) / d * 3.f;
        if (in(int(nx), int(ny)) && passable(kinds[c.kind], nx, ny)) {
            addFx(FX_DUST, c.x, c.y, 1.1f), c.x = nx, c.y = ny, c.st[ST_ACTREC] = 90, addFx(FX_DUST, nx, ny, 1.f);
        }
        return;
    }
    if (ranged && reach > 2.f && dist2 < reach * reach * 0.3f && rng.chance(0.2f)) { // backstep: a gunner or archer gives ground
        const float d = std::sqrt(dist2) + 0.01f, nx = c.x - (foe.x - c.x) / d * 2.f, ny = c.y - (foe.y - c.y) / d * 2.f;
        if (in(int(nx), int(ny)) && passable(kinds[c.kind], nx, ny)) addFx(FX_DUST, c.x, c.y, 1.f), c.x = nx, c.y = ny, c.st[ST_ACTREC] = 90;
    }
}

bool World::defend(Creature& att, Creature& def, float& dmg, bool projectile) {
    if (!isFolk(def.kind) || def.st[ST_ACTREC] || def.st[ST_STUN] || def.st[ST_SLEEP] || def.age < kinds[def.kind].adultAge) return false;
    const float chance = 0.15f + float(def.warfare) / 300.f + (def.st[ST_INSPIRED] ? 0.1f : 0.f) + 0.012f * float(intelLevel(def)); // clever fighters read the blow coming
    if (!rng.chance(chance)) return false;
    const int doc = def.weapon ? itemDoctrine(def.weapon) : -1, tier = def.weapon ? itemTier(def.weapon) : 0;
    if (projectile && (doc == DO_ALIEN || doc == DO_ARCANE) && tier >= 2) { // a deflector field or a warding charm: the shot goes back where it came from
        att.hp -= dmg * 0.6f;
        addShot(FX_ARROW, def.x, def.y, att.x, att.y);
        addFx(FX_WARD, def.x, def.y, 0.8f);
        addFx(FX_HIT, def.x, def.y, -3.f); // "DEFLECT"
        def.st[ST_ACTREC] = 60, dmg = 0;
        return true;
    }
    if (projectile && def.armor && armorGuard(def.armor, def.aq) >= 0.2f) { // a shield or plate takes the arrow
        addFx(FX_HIT, def.x, def.y, -2.f); // "BLOCK"
        def.st[ST_ACTREC] = 45, dmg = 0;
        return true;
    }
    const float sx = (rng.chance(0.5f) ? 1.f : -1.f) * 0.9f; // a sidestep
    if (in(int(def.x + sx), int(def.y)) && passable(kinds[def.kind], def.x + sx, def.y)) def.x += sx;
    addFx(FX_DUST, def.x, def.y, 0.8f);
    addFx(FX_HIT, def.x, def.y, -1.f); // "DODGE"
    def.st[ST_ACTREC] = 60, dmg = 0;
    return true;
}

void World::warMachines() {
    // --- weapons in flight land --------------------------------------------------------------------------------------------------------------------
    for (size_t i = 0; i < strikes.size();) {
        if (strikes[i].kind == 1 && !strikes[i].pad && tick >= strikes[i].land - 28) strikes[i].pad = 1, addShot(FX_METEOR, strikes[i].x, strikes[i].y, strikes[i].x, strikes[i].y); // the meteor appears in the sky as it falls
        const Strike t = strikes[i];
        if (tick < t.land) { ++i; continue; }
        strikes.erase(strikes.begin() + long(i));
        const int cx = int(t.x), cy = int(t.y);
        forNear(t.x, t.y, t.r, [&](Creature& o) {
            if (o.dead) return;
            const bool friendly = isFolk(o.kind) && (kingdomOf(o) == t.kingdom || allied(kingdomOf(o), t.kingdom));
            if (friendly) return;
            const float d = std::hypot(o.x - t.x, o.y - t.y);
            o.hp -= t.dmg * (1.f - 0.6f * d / t.r);
            o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 180);
            if (d < t.r * 0.4f) o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 30);
        });
        const int ri = int(t.r * 0.7f);
        for (int dy = -ri; dy <= ri; ++dy)
            for (int dx = -ri; dx <= ri; ++dx) {
                if (dx * dx + dy * dy > ri * ri || !in(cx + dx, cy + dy)) continue;
                const int i2 = idx(cx + dx, cy + dy);
                const uint8_t b = bld[size_t(i2)];
                if (b && b != B_HALL && b != B_MONOLITH && (razable(b) || b == B_SCAFFOLD) && rng.chance(0.55f)) bld[size_t(i2)] = b == B_FARM ? B_NONE : B_RUIN;
                if (rng.chance(0.12f)) ignite(cx + dx, cy + dy);
            }
        addFx(FX_BLAST, t.x, t.y, t.r); // a big one: the screen shakes
    }
    // --- the realms decide: a missile strike (high technology) or a meteor storm (high sorcery), aimed where the fighting is --------------------------
    if (tick % 64 != 0 || strikes.size() > 24) return;
    for (Kingdom& k : kingdoms) {
        if (!k.alive || k.wars.empty() || tick - k.warTick < YEAR / 2 || !rng.chance(0.3f)) continue;
        // the aim: the biggest battle of this realm, else the enemy village with the most soldiers
        float ax = -1, ay = -1;
        int best = 0;
        for (const Battle& b : battles)
            if ((b.ka == k.id || b.kb == k.id) && b.na + b.nb > best) best = b.na + b.nb, ax = b.x, ay = b.y;
        if (best < 6 && rng.chance(0.25f)) { // no battle to hit: only now and then a missile goes at a town instead (the fighting should be on the ground)
            best = 0;
            for (const Village& v : villages) {
                if (!v.alive || v.planned || !atWar(k.id, v.kingdom)) continue;
                const int n = v.pop + 3 * v.towers;
                if (n > best) best = n, ax = float(v.x), ay = float(v.y);
            }
        }
        if (ax < 0) continue;
        const float jx = rng.range(-2.f, 2.f), jy = rng.range(-2.f, 2.f);
        // technology: a launchpad of the realm within reach of the target
        const Village* pad = nullptr;
        int padTile = -1;
        if (k.tech >= 3)
            for (const Village& v : villages) {
                if (!v.alive || v.planned || v.kingdom != k.id) continue;
                for (int i : v.blds)
                    if (bld[size_t(i)] == B_LAUNCHPAD && std::hypot(float(i % W) - ax, float(i / W) - ay) < 160.f) { pad = &v, padTile = i; break; }
                if (pad) break;
            }
        // sorcery: a wizard tower, pylon or spire
        bool tower = false;
        if (k.arcana >= 3)
            for (const Village& v : villages) {
                if (!v.alive || v.planned || v.kingdom != k.id) continue;
                for (int i : v.blds) {
                    const uint8_t b = bld[size_t(i)];
                    tower |= b == B_WIZTOWER || b == B_PYLON || b == B_SPIRE;
                }
                if (tower) break;
            }
        const bool useMissile = pad && (!tower || rng.chance(0.5f));
        if (useMissile) {
            const float big = k.tech >= 4 ? 1.f : 0.f;
            Strike t;
            t.land = tick + 48, t.x = ax + jx, t.y = ay + jy, t.r = 5.f + 3.f * big, t.dmg = 55.f + 35.f * big, t.kingdom = k.id, t.kind = 0, t.pad = 1;
            strikes.push_back(t);
            addShot(FX_MISSILE, float(padTile % W) + 0.5f, float(padTile / W) - 0.5f, t.x, t.y);
            addLog("A missile of " + k.name + " streaked from " + pad->name + " toward the enemy lines", ax, ay);
            k.warTick = tick;
        } else if (tower) {
            for (int m = 0; m < 5 + k.arcana; ++m) { // a storm of meteors, one every few ticks
                Strike t;
                t.land = tick + 30 + 5 * m, t.x = ax + rng.range(-5.f, 5.f), t.y = ay + rng.range(-5.f, 5.f), t.r = 3.5f, t.dmg = 40.f + 10.f * float(k.arcana - 3), t.kingdom = k.id, t.kind = 1;
                if (!in(int(t.x), int(t.y))) continue;
                strikes.push_back(t);
            }
            addLog("The sorcerers of " + k.name + " called down a storm of meteors", ax, ay);
            k.warTick = tick;
        }
    }
}

} // namespace dm
