// Sorcery doctrine: runes, sorcerers' spells, bound guardians, arcane buildings and the realm-wide great rituals.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kRuneNames[RU_COUNT] = {"", "Flame", "Frost", "Vampiric", "Ward"};
const char* const kRuneWeaponHelp[RU_COUNT] = {"", "Sets whoever it strikes alight, now and then.", "Chills what it strikes (slower, weaker), and sometimes freezes it still.",
                                               "Drinks life: the wielder heals a quarter of the damage dealt.", "Now and then a blow raises a shield around the wielder."};
const char* const kRuneArmorHelp[RU_COUNT] = {"", "Whoever strikes the wearer may catch fire.", "Whoever strikes the wearer may be chilled.",
                                              "The wearer drinks back part of every blow taken.", "Blows often raise a shield around the wearer."};
const uint8_t kRuneColor[RU_COUNT][3] = {{200, 200, 200}, {255, 130, 50}, {120, 210, 255}, {220, 60, 90}, {250, 220, 100}};

const SpellDef kSpells[SP_COUNT] = {
    {"Mend", "Heals the most wounded friend nearby (or the caster) and cures poison, burning and sickness.", 3, 0},
    {"Sunburst", "A burst of light that scorches monsters and enemy soldiers; the undead are destroyed.", 8, 1},
    {"Sanctuary", "Shields everyone near the caster for several seconds when foes are close.", 14, 3},
    {"Fire bolt", "Hurls a bolt of fire at the nearest foe.", 2, 0},
    {"Fire nova", "A ring of fire that burns a crowd of foes.", 10, 2},
    {"Root", "Roots hold foes in place for a few seconds.", 5, 0},
    {"Bloom", "Grass and forest burst up around the caster, mending friends and putting out fires.", 5, 1},
    {"Hex", "Curses the nearest foe: slower and weaker.", 7, 0},
    {"Insight", "Inspires friends nearby and adds to the realm's learning.", 9, 1},
    {"Chain lightning", "Lightning leaps from the nearest foe to up to three more.", 3, 0},
    {"Gale", "A wind that hurls the foes around the caster away.", 9, 2},
    {"Stormcall", "Calls a rain cloud over the village, or rains bolts on foes in battle.", 24, 2},
    {"Ward", "Shields the caster and friends nearby when foes are close.", 6, 0},
    {"Dispel", "Strips curses, poison, burning and stuns from friends nearby.", 4, 1},
    {"Banish", "Sends a monster far away (the undead are simply destroyed).", 22, 2},
};
static const int8_t kCallSpells[CL_COUNT][3] = {
    {-1, -1, -1}, {SP_MEND, SP_SUNBURST, SP_SANCTUARY}, {SP_FIREBOLT, SP_FIRENOVA, -1}, {SP_ROOT, SP_BLOOM, -1},
    {SP_HEX, SP_INSIGHT, -1}, {SP_CHAIN, SP_GALE, SP_STORMCALL}, {SP_WARD, SP_DISPEL, SP_BANISH},
};
int callingSpell(int calling, int slot) { return calling > 0 && calling < CL_COUNT && slot >= 0 && slot < 3 ? kCallSpells[calling][slot] : -1; }
const char* const kRitualNames[RT_COUNT] = {"Blessing of the Harvest", "Great Enchantment", "Storm of Judgement", "Spectral Host", "Veil of the Realm"};

// ---- runes ------------------------------------------------------------------------------------------------------------------

void World::runeStrike(Creature& att, Creature& def, float dmg) {
    if (att.rune && isFolk(att.kind)) {
        switch (att.rune) {
            case RU_FLAME: if (rng.chance(0.4f)) def.st[ST_BURN] = std::max<uint16_t>(def.st[ST_BURN], 60), addFx(FX_BLAST, def.x, def.y, 0.5f); break;
            case RU_FROST:
                if (rng.chance(0.5f)) def.st[ST_CURSE] = std::max<uint16_t>(def.st[ST_CURSE], 150), addFx(FX_FROST, def.x, def.y, 0.8f);
                if (rng.chance(0.1f)) def.st[ST_STUN] = std::max<uint16_t>(def.st[ST_STUN], 24);
                if (rng.chance(0.2f)) def.st[ST_FROZEN] = std::max<uint16_t>(def.st[ST_FROZEN], 90); // ice freezes (wiki: Ice weapons)
                break;
            case RU_VAMP: att.hp = std::min(maxHp(att), att.hp + dmg * 0.25f); break;
            case RU_WARD: if (rng.chance(0.12f)) att.st[ST_SHIELD] = std::max<uint16_t>(att.st[ST_SHIELD], 90); break;
            default: break;
        }
    }
    if (def.arune && isFolk(def.kind)) {
        switch (def.arune) {
            case RU_FLAME: if (rng.chance(0.3f)) att.st[ST_BURN] = std::max<uint16_t>(att.st[ST_BURN], 60); break;
            case RU_FROST: if (rng.chance(0.35f)) att.st[ST_CURSE] = std::max<uint16_t>(att.st[ST_CURSE], 120), addFx(FX_FROST, att.x, att.y, 0.8f); break;
            case RU_VAMP: def.hp = std::min(maxHp(def), def.hp + dmg * 0.08f); break;
            case RU_WARD: if (rng.chance(0.15f)) def.st[ST_SHIELD] = std::max<uint16_t>(def.st[ST_SHIELD], 120); break;
            default: break;
        }
    }
}

// ---- bound guardians -------------------------------------------------------------------------------------------------------

Creature* World::summonBound(uint16_t realm, Kind kind, float x, float y) {
    Creature* c = nullptr;
    for (float d = 0.f; d < 4.f && !c; d += 1.f) c = spawn(kind, x + (d ? rng.range(-d, d) : 0.f), y + (d ? rng.range(-d, d) : 0.f));
    if (!c) return nullptr;
    c->bound = realm, c->age = kinds[kind].adultAge;
    addFx(FX_SIGIL, c->x, c->y, 2.f);
    return c;
}

// Bound creatures fight their realm's enemies (and any monster); free ones (raised by a god) only monsters. Spectres march on the enemy; the rest guard home.
void World::thinkBound(Creature& c) {
    const KindDef& k = kinds[c.kind];
    const Kingdom* realm = c.bound ? kingdom(c.bound) : nullptr;
    if (c.bound && !realm) c.hp -= maxHp(c) * 0.05f; // its realm has fallen: the binding frays
    Creature* foe = nullptr;
    float bd = k.sight * k.sight;
    forNear(c.x, c.y, k.sight, [&](Creature& o) {
        if (o.dead || &o == &c) return;
        const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
        if (d >= bd) return;
        bool enemy;
        if (isFolk(o.kind)) enemy = realm && (o.st[ST_OUTLAW] || atWar(c.bound, kingdomOf(o)));
        else if (o.bound) enemy = realm && o.bound != c.bound && atWar(c.bound, o.bound);
        else enemy = isMonster(o.kind) && !rules.peacefulMonsters;
        if (enemy) bd = d, foe = &o;
    });
    c.follow = 0;
    const float reach = c.kind == K_STORMEL ? 5.f : 1.8f;
    if (foe) {
        c.tx = foe->x, c.ty = foe->y;
        if (bd > reach * reach) return;
        if (c.kind == K_STORMEL) c.tx = c.x, c.ty = c.y; // it strikes from a distance
        const float pw = (1.f + 0.2f * float(realm ? realm->arcana : 2));
        float dmg = pw * (c.kind == K_FIREEL ? 16.f : c.kind == K_STORMEL ? 14.f : c.kind == K_SPECTRE ? 11.f : 22.f) * dmgMul(c);
        if (isFolk(foe->kind)) dmg *= 1.f - guardOf(*foe);
        hurt(*foe, dmg);
        switch (c.kind) {
            case K_FIREEL: foe->st[ST_BURN] = std::max<uint16_t>(foe->st[ST_BURN], 60), addFx(FX_BLAST, foe->x, foe->y, 0.8f); break;
            case K_STORMEL: {
                addFx(FX_BOLT, foe->x, foe->y, 1);
                int jumps = 2;
                forNear(foe->x, foe->y, 3.f, [&](Creature& o) {
                    if (jumps <= 0 || o.dead || &o == foe || o.bound == c.bound || (isFolk(o.kind) ? !(realm && atWar(c.bound, kingdomOf(o))) : !isMonster(o.kind))) return;
                    --jumps, o.hp -= dmg * 0.5f, addFx(FX_BOLT, o.x, o.y, 1);
                });
                if (rng.chance(0.2f)) foe->st[ST_STUN] = std::max<uint16_t>(foe->st[ST_STUN], 30);
                break;
            }
            case K_SPECTRE: foe->st[ST_CURSE] = std::max<uint16_t>(foe->st[ST_CURSE], 120), addFx(FX_FROST, foe->x, foe->y, 0.8f); break;
            default: if (rng.chance(0.3f)) foe->st[ST_STUN] = std::max<uint16_t>(foe->st[ST_STUN], 40), addFx(FX_DUST, foe->x, foe->y, 1.4f); break;
        }
        if (foe->hp <= 0) {
            foe->dead = true, ++c.kills;
            if (isFolk(foe->kind) && !foe->st[ST_OUTLAW]) warLoss(kingdomOf(*foe), c.bound);
            else if (foe->bound) warLoss(foe->bound, c.bound);
            else if (isMonster(foe->kind) && foe->kind != K_UNDEAD && rng.chance(0.5f))
                addLog(std::string("A ") + (realm ? kinds[c.kind].name : "free guardian ") + (realm ? " of " + realm->name : std::string()) + " destroyed a " + kinds[foe->kind].name, c.x, c.y);
        }
        return;
    }
    // no foe in sight: spectres march on the enemy village, everything else stays by the nearest village of its realm
    const Village* home = nullptr;
    float hd = 1e9f;
    if (realm)
        for (auto& v : villages) {
            const float d = (v.x - c.x) * (v.x - c.x) + (v.y - c.y) * (v.y - c.y);
            if (v.alive && !v.planned && v.kingdom == c.bound && d < hd) hd = d, home = &v;
        }
    if (c.kind == K_SPECTRE && home && home->attack) {
        if (const Village* t = village(home->attack)) {
            c.tx = float(t->x) + 0.5f, c.ty = float(t->y) + 0.5f;
            return;
        }
    }
    if (rng.chance(0.3f)) {
        const float bx = home ? float(home->x) : c.x, by = home ? float(home->y) : c.y, r = home ? 7.f : 6.f;
        const float x = bx + rng.range(-r, r), y = by + rng.range(-r, r);
        if (passable(k, x, y)) c.tx = x, c.ty = y;
    }
}

// ---- sorcerers' spells -----------------------------------------------------------------------------------------------------

// Once per 32 ticks every sorcerer works its passive art, then casts the first spell off cooldown whose moment has come.
void World::sorcerersAct() {
    for (size_t mi = 0; mi < cr.size(); ++mi) {
        Creature& m = cr[mi];
        if (m.dead || !m.calling || m.st[ST_SLEEP] || m.st[ST_STUN]) continue;
        Village* mv = village(m.village);
        if (!mv) continue;
        Kingdom& realm = kingdoms[mv->kingdom - 1];
        const uint16_t mk = mv->kingdom;
        const float mx = m.x, my = m.y;
        for (uint8_t& d : m.cd) d = uint8_t(d > 0 ? d - 1 : 0);
        // passive arts
        if (m.calling == CL_SEER) realm.lore += 4.f;
        else if (m.calling == CL_WILD) {
            const int x = int(mx + rng.range(-8.f, 8.f)), y = int(my + rng.range(-8.f, 8.f));
            if (in(x, y) && !bld[idx(x, y)]) {
                veg[idx(x, y)] = uint8_t(std::min(255, veg[idx(x, y)] + 80));
                if (tile[idx(x, y)] == T_GRASS && rng.chance(0.08f)) paint(x, y, 0, T_FOREST);
            }
        } else if (m.calling == CL_LIGHT || m.calling == CL_EMBER) {
            const int calling = m.calling;
            forNear(mx, my, 9.f, [&](Creature& o) {
                if (o.dead) return;
                if (calling == CL_LIGHT && std::fabs(o.x - mx) < 6 && std::fabs(o.y - my) < 6 && o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + 6.f), o.sick = std::max<int>(0, o.sick - 300);
                if (calling == CL_EMBER && isMonster(o.kind)) o.hp -= 14.f, addFx(FX_BLAST, o.x, o.y, 0.6f);
            });
        }
        // what is around: the nearest foe, the most wounded friend, how many foes crowd in
        auto isFoe = [&](const Creature& o) {
            if (o.dead) return false;
            if (isFolk(o.kind)) return o.st[ST_OUTLAW] != 0 || atWar(mk, kingdomOf(o));
            if (o.bound) return o.bound != mk && atWar(mk, o.bound);
            return isMonster(o.kind) && !rules.peacefulMonsters;
        };
        auto isFriend = [&](const Creature& o) {
            if (o.dead || !isFolk(o.kind) || o.st[ST_OUTLAW]) return false;
            const uint16_t ok = kingdomOf(o);
            return ok == mk || (ok && !atWar(mk, ok));
        };
        Creature* foe = nullptr;
        Creature* hurtFriend = nullptr;
        float fd = 144.f, worst = 0.7f;
        int foes = 0, friends = 0;
        forNear(mx, my, 12.f, [&](Creature& o) {
            const float d = (o.x - mx) * (o.x - mx) + (o.y - my) * (o.y - my);
            if (d >= 144.f) return;
            if (isFoe(o)) {
                ++foes;
                if (d < fd) fd = d, foe = &o;
            } else if (d < 81.f && isFriend(o)) {
                ++friends;
                const float f = o.hp / maxHp(o);
                if (f < worst) worst = f, hurtFriend = &o;
            }
        });
        const float pw = (1.f + 0.25f * float(realm.arcana)) * (0.8f + float(m.intel) / 250.f);
        const bool battle = foe != nullptr;
        auto strike = [&](Creature& o, float dmg) { // spell damage, with kill credit
            hurt(o, dmg);
            if (o.hp <= 0 && !o.dead) {
                o.dead = true, ++m.kills;
                if (isFolk(o.kind) && !o.st[ST_OUTLAW]) warLoss(kingdomOf(o), mk);
                else if (o.bound) warLoss(o.bound, mk);
            }
        };
        const float cdMul = 1.f - 0.25f * float(std::min(2, mv->archives)); // archives speed a sorcerer's casting
        for (int slot = 0; slot < 3; ++slot) {
            const int sp = callingSpell(m.calling, slot);
            if (sp < 0 || m.cd[slot] || realm.arcana < kSpells[sp].arcana) continue;
            bool cast = false;
            switch (sp) {
                case SP_MEND:
                    if (hurtFriend) hurtFriend->hp = std::min(maxHp(*hurtFriend), hurtFriend->hp + 30.f * pw), hurtFriend->sick = 0, hurtFriend->st[ST_POISON] = hurtFriend->st[ST_BURN] = 0, addFx(FX_MEND, hurtFriend->x, hurtFriend->y, 1.f), cast = true;
                    break;
                case SP_SUNBURST:
                    if (foe && fd < 81.f) {
                        const float fx = foe->x, fy = foe->y;
                        forNear(fx, fy, 3.5f, [&](Creature& o) { if (isFoe(o)) strike(o, (o.kind == K_UNDEAD ? 60.f : 18.f) * pw); });
                        addFx(FX_SPARK, fx, fy, 3.f), addFx(FX_BLAST, fx, fy, 1.5f), cast = true;
                    }
                    break;
                case SP_SANCTUARY:
                    if (battle && friends >= 1) {
                        forNear(mx, my, 6.f, [&](Creature& o) { if (isFriend(o)) o.st[ST_SHIELD] = std::max<uint16_t>(o.st[ST_SHIELD], 150); });
                        m.st[ST_SHIELD] = 150, addFx(FX_WARD, mx, my, 6.f), cast = true;
                    }
                    break;
                case SP_FIREBOLT:
                    if (foe) strike(*foe, 22.f * pw), foe->st[ST_BURN] = std::max<uint16_t>(foe->st[ST_BURN], 50), addFx(FX_BLAST, foe->x, foe->y, 0.9f), cast = true;
                    break;
                case SP_FIRENOVA:
                    if (foe && foes >= 2) {
                        const float fx = foe->x, fy = foe->y;
                        forNear(fx, fy, 3.f, [&](Creature& o) { if (isFoe(o)) strike(o, 16.f * pw), o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 70); });
                        addFx(FX_BLAST, fx, fy, 3.f), cast = true;
                    }
                    break;
                case SP_ROOT:
                    if (foe && fd < 100.f) {
                        const float fx = foe->x, fy = foe->y;
                        forNear(fx, fy, 2.5f, [&](Creature& o) { if (isFoe(o)) strike(o, 4.f * pw), o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 90); });
                        addFx(FX_DUST, fx, fy, 2.5f), cast = true;
                    }
                    break;
                case SP_BLOOM:
                    if (hurtFriend || !battle) {
                        for (int n = 0; n < 8; ++n) {
                            const int x = int(mx + rng.range(-5.f, 5.f)), y = int(my + rng.range(-5.f, 5.f));
                            if (!in(x, y) || bld[idx(x, y)]) continue;
                            fire[idx(x, y)] = 0, veg[idx(x, y)] = 255;
                            if (tile[idx(x, y)] == T_GRASS && rng.chance(0.3f)) paint(x, y, 0, T_FOREST);
                        }
                        forNear(mx, my, 5.f, [&](Creature& o) { if (isFriend(o)) o.hp = std::min(maxHp(o), o.hp + 8.f * pw); });
                        addFx(FX_MEND, mx, my, 4.f), cast = true;
                    }
                    break;
                case SP_HEX:
                    if (foe && !foe->st[ST_CURSE]) foe->st[ST_CURSE] = 600, addFx(FX_DUST, foe->x, foe->y, 1.4f), cast = true;
                    break;
                case SP_INSIGHT:
                    if (battle) forNear(mx, my, 7.f, [&](Creature& o) { if (isFriend(o)) o.st[ST_INSPIRED] = std::max<uint16_t>(o.st[ST_INSPIRED], 300); });
                    m.st[ST_INSPIRED] = 300, realm.lore += 20.f * pw, addFx(FX_SPARK, mx, my, 2.f), cast = true;
                    break;
                case SP_CHAIN:
                    if (foe) {
                        Creature* t = foe;
                        float dmg = 20.f * pw;
                        std::vector<const Creature*> hit;
                        for (int jump = 0; jump < 4 && t; ++jump) {
                            strike(*t, dmg), addFx(FX_BOLT, t->x, t->y, 1);
                            if (rng.chance(0.15f)) t->st[ST_STUN] = std::max<uint16_t>(t->st[ST_STUN], 12);
                            hit.push_back(t);
                            Creature* next = nullptr;
                            float nd = 12.f;
                            forNear(t->x, t->y, 3.5f, [&](Creature& o) {
                                const float d = (o.x - t->x) * (o.x - t->x) + (o.y - t->y) * (o.y - t->y);
                                if (d < nd && isFoe(o) && std::find(hit.begin(), hit.end(), &o) == hit.end()) nd = d, next = &o;
                            });
                            t = next, dmg *= 0.7f;
                        }
                        cast = true;
                    }
                    break;
                case SP_GALE:
                    if (foe && fd < 36.f) {
                        forNear(mx, my, 4.f, [&](Creature& o) {
                            if (!isFoe(o)) return;
                            const float dx = o.x - mx, dy = o.y - my, d = std::sqrt(dx * dx + dy * dy) + 0.01f;
                            const float nx = o.x + dx / d * 5.f, ny = o.y + dy / d * 5.f;
                            if (passable(kinds[o.kind], nx, ny)) o.x = o.tx = nx, o.y = o.ty = ny;
                            o.follow = 0, o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 15);
                        });
                        addFx(FX_DUST, mx, my, 4.f), cast = true;
                    }
                    break;
                case SP_STORMCALL:
                    if (foe) {
                        int bolts = 3;
                        forNear(mx, my, 12.f, [&](Creature& o) { if (bolts > 0 && isFoe(o)) --bolts, strike(o, 35.f * pw), addFx(FX_BOLT, o.x, o.y, 1); });
                        cast = true;
                    } else if (!battle) {
                        bool wet = false;
                        for (auto& h : hazards) wet |= h.type == H_RAIN && std::fabs(h.x - float(mv->x)) < 14 && std::fabs(h.y - float(mv->y)) < 14;
                        if (!wet) hazards.push_back({H_RAIN, float(mv->x), float(mv->y), rng.range(-0.04f, 0.04f), rng.range(-0.04f, 0.04f), 900, 8}), addFx(FX_RAIN, float(mv->x), float(mv->y), 8.f), cast = true;
                    }
                    break;
                case SP_WARD:
                    if (battle) {
                        int n = 4;
                        forNear(mx, my, 5.f, [&](Creature& o) { if (n > 0 && isFriend(o)) --n, o.st[ST_SHIELD] = std::max<uint16_t>(o.st[ST_SHIELD], 150); });
                        m.st[ST_SHIELD] = 150, addFx(FX_WARD, mx, my, 3.f), cast = true;
                    }
                    break;
                case SP_DISPEL: {
                    Creature* pick = nullptr;
                    forNear(mx, my, 9.f, [&](Creature& o) { if (!pick && isFriend(o) && (o.st[ST_CURSE] || o.st[ST_POISON] || o.st[ST_BURN] || o.st[ST_STUN] || o.sick || o.mad)) pick = &o; });
                    if (pick) pick->st[ST_CURSE] = pick->st[ST_POISON] = pick->st[ST_BURN] = pick->st[ST_STUN] = 0, pick->sick = pick->mad = 0, addFx(FX_MEND, pick->x, pick->y, 1.f), cast = true;
                    break;
                }
                case SP_BANISH:
                    if (foe && isMonster(foe->kind) && fd < 100.f) {
                        const std::string what = kinds[foe->kind].name;
                        const float fx = foe->x, fy = foe->y;
                        if (foe->kind == K_UNDEAD) foe->hp = 0;
                        else
                            for (int tries = 0; tries < 40; ++tries) {
                                const float nx = rng.range(2.f, float(W) - 2.f), ny = rng.range(2.f, float(H) - 2.f);
                                if (std::hypot(nx - fx, ny - fy) < 35.f || !passable(kinds[foe->kind], nx, ny)) continue;
                                foe->x = foe->tx = nx, foe->y = foe->ty = ny, foe->follow = 0;
                                break;
                            }
                        addFx(FX_SPARK, fx, fy, 2.f), addFx(FX_SIGIL, fx, fy, 2.5f);
                        if (rng.chance(0.5f)) addLog(nameOf(m) + " of " + mv->name + " banished a " + what, fx, fy);
                        cast = true;
                    }
                    break;
                default: break;
            }
            if (cast) {
                m.cd[slot] = uint8_t(std::max(1.f, float(kSpells[sp].cool) * cdMul));
                break; // one spell per casting
            }
        }
    }
}

// ---- arcane buildings ------------------------------------------------------------------------------------------------------

// A town with a library and some mastery raises an enchanting forge (it tempers kit and graves runes), a summoning circle and an arcane archive.
void World::arcaneBuild(Village& v, Kingdom& realm) {
    v.forges = v.circles = v.archives = 0;
    for (int i : v.blds) v.forges += builtType(i) == B_FORGE, v.circles += builtType(i) == B_CIRCLE, v.archives += builtType(i) == B_ARCHIVE;
    if (v.planned || v.tier < 1 || !v.libraries) return;
    if (!v.forges && realm.arcana >= 1 && v.stone >= 45 && place(v, B_FORGE)) v.stone -= 35;
    else if (v.circles < (v.tier >= 2 && realm.arcana >= 3 ? 2 : 1) && realm.arcana >= 2 && v.stone >= 60 && place(v, B_CIRCLE)) v.stone -= 50;
    else if (!v.archives && realm.arcana >= 2 && v.stone >= 70 && place(v, B_ARCHIVE)) v.stone -= 60;
    for (int n = 0; n < v.archives; ++n) realm.lore += 1.5f, realm.arcPts += 1.f; // the archive keeps the realm's sorcerers studying
    if (!v.forges) return;
    v.arms = std::min(60.f, v.arms + 0.15f * float(v.forges)); // the forge feeds the armoury
    if (!rng.chance(0.12f * float(v.forges))) return;
    Creature* pick = nullptr;
    int seen = 0;
    for (auto& o : cr)
        if (!o.dead && o.village == v.id && isFolk(o.kind) && o.age >= kinds[o.kind].adultAge && (o.weapon || o.armor) && rng.below(++seen) == 0) pick = &o;
    if (!pick || v.stone < 5) return;
    const int slot = pick->weapon && (!pick->armor || rng.chance(0.5f)) ? 0 : 1;
    uint8_t& item = slot ? pick->armor : pick->weapon;
    uint8_t& q = slot ? pick->aq : pick->wq;
    uint8_t& rune = slot ? pick->arune : pick->rune;
    const uint16_t seed = slot ? pick->aseed : pick->wseed;
    if (!item) return;
    v.stone -= 5;
    if (q < (realm.arcana >= 4 ? Q_LEGEND : Q_EPIC) && v.arms >= 2.f && rng.chance(0.5f + 0.1f * float(realm.arcana) - (q >= Q_RARE ? 0.2f : 0.f))) { // temper: one step up in quality
        v.arms -= 2.f, ++q;
        addFx(FX_SPARK, pick->x, pick->y, 1.2f);
        if (q >= Q_EPIC) addLog("The runesmiths of " + v.name + " raised " + nameOf(*pick) + "'s " + itemLabel(item, q, seed, slot, rune) + " to " + kQualityNames[q], pick->x, pick->y);
    } else if (!rune && q >= Q_FINE && realm.arcana >= 2 && rng.chance(0.5f)) { // or grave a rune
        rune = uint8_t(1 + rng.below(RU_COUNT - 1));
        addFx(FX_SIGIL, pick->x, pick->y, 1.5f);
        if (q >= Q_RARE) addLog("The runesmiths of " + v.name + " graved the " + kRuneNames[rune] + " rune on " + nameOf(*pick) + "'s " + itemLabel(item, q, seed, slot, rune), pick->x, pick->y);
    }
}

// ---- great rituals ---------------------------------------------------------------------------------------------------------

void World::greatRitual(Kingdom& k) {
    if (!k.alive || k.arcana < 2 || tick - k.ritualTick < 4 * YEAR) return;
    int mages = 0, fighters = 0;
    for (auto& c : cr)
        if (!c.dead && isFolk(c.kind) && kingdomOf(c) == k.id) mages += c.calling != 0, fighters += c.weapon != 0 && c.rune == 0;
    if (mages < (k.arcana >= 4 ? 1 : 2) || !rng.chance(0.25f + 0.1f * float(k.arcana))) return;
    const Village* seat = nullptr;
    for (auto& v : villages)
        if (v.alive && !v.planned && v.kingdom == k.id && (!seat || v.tier > seat->tier)) seat = &v;
    if (!seat) return;
    const Village* mark = nullptr; // the enemy village nearest the seat
    const Village* front = nullptr; // our village that is marching on someone
    float best = 1e9f;
    for (auto& u : villages) {
        if (u.alive && !u.planned && atWar(k.id, u.kingdom)) {
            const float d = float((u.x - seat->x) * (u.x - seat->x) + (u.y - seat->y) * (u.y - seat->y));
            if (d < best) best = d, mark = &u;
        }
        if (u.alive && !u.planned && u.kingdom == k.id && u.attack && !front) front = &u;
    }
    int w[RT_COUNT] = {mark ? 1 : 3, fighters >= 2 ? 2 : 0, mark && k.arcana >= 3 ? 4 : 0, mark && k.arcana >= 3 ? 4 : 0, k.arcana >= 4 ? 2 : 0};
    int total = 0;
    for (int x : w) total += x;
    if (!total) return;
    int pick = 0;
    for (int r = rng.below(total); r >= w[pick]; r -= w[pick++]) {}
    k.ritualTick = tick;
    const float sx = float(seat->x), sy = float(seat->y);
    addFx(FX_SIGIL, sx, sy, 6.f);
    switch (pick) {
        case RT_HARVEST:
            for (auto& v : villages)
                if (v.alive && !v.planned && v.kingdom == k.id) {
                    v.food += 2.5f * float(v.pop) + 10.f;
                    for (int i : v.blds)
                        if (bld[i] == B_FARM) veg[i] = 255;
                }
            for (auto& c : cr)
                if (!c.dead && isFolk(c.kind) && kingdomOf(c) == k.id) c.joy = uint8_t(std::min(100, c.joy + 10));
            addFx(FX_RAIN, sx, sy, 8.f), addFx(FX_SPARK, sx, sy, 6.f);
            addLog("The mages of " + k.name + " worked the " + kRitualNames[RT_HARVEST] + ": every granary filled", sx, sy);
            break;
        case RT_RUNES: {
            int n = 0;
            for (auto& c : cr)
                if (n < 10 && !c.dead && isFolk(c.kind) && kingdomOf(c) == k.id && c.weapon && !c.rune && rng.chance(0.6f)) {
                    c.rune = uint8_t(1 + rng.below(RU_COUNT - 1));
                    if (c.armor && !c.arune && rng.chance(0.5f)) c.arune = uint8_t(1 + rng.below(RU_COUNT - 1));
                    addFx(FX_SIGIL, c.x, c.y, 1.5f), ++n;
                }
            addLog("The mages of " + k.name + " worked the " + kRitualNames[RT_RUNES] + ": " + std::to_string(n) + " blades and mails took runes", sx, sy);
            break;
        }
        case RT_STORM: {
            const float mx = float(mark->x), my = float(mark->y);
            int bolts = 5 + k.arcana, hit = 0;
            for (auto& c : cr) {
                if (bolts <= 0) break;
                if (c.dead || std::fabs(c.x - mx) > 12 || std::fabs(c.y - my) > 12 || !(isFolk(c.kind) ? atWar(k.id, kingdomOf(c)) : (c.bound && atWar(k.id, c.bound)))) continue;
                --bolts, ++hit, c.hp -= 55.f, addFx(FX_BOLT, c.x, c.y, 1), addFx(FX_BLAST, c.x, c.y, 1.f);
            }
            hazards.push_back({H_RAIN, mx, my, rng.range(-0.04f, 0.04f), rng.range(-0.04f, 0.04f), 700, 9});
            addFx(FX_SIGIL, mx, my, 7.f);
            addLog("The mages of " + k.name + " called a Storm of Judgement upon " + mark->name + (hit ? ": " + std::to_string(hit) + " struck down" : std::string()), mx, my);
            break;
        }
        case RT_HOST: {
            const Village* at = front ? front : seat;
            int have = 0;
            for (auto& c : cr) have += !c.dead && c.kind == K_SPECTRE && c.bound == k.id;
            const int want = std::min(14 - have, 3 + 2 * (k.arcana - 2) + std::min(4, mages));
            int made = 0;
            for (int n = 0; n < want; ++n)
                if (summonBound(k.id, K_SPECTRE, float(at->x) + rng.range(-3.f, 3.f), float(at->y) + rng.range(-3.f, 3.f))) ++made;
            addFx(FX_SIGIL, float(at->x), float(at->y), 6.f);
            addLog("The mages of " + k.name + " raised a Spectral Host of " + std::to_string(made) + " at " + at->name, float(at->x), float(at->y));
            break;
        }
        default: // the veil
            for (auto& c : cr)
                if (!c.dead && isFolk(c.kind) && kingdomOf(c) == k.id) c.st[ST_SHIELD] = 1500, c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.3f), c.sick = 0;
            for (auto& v : villages)
                if (v.alive && !v.planned && v.kingdom == k.id) addFx(FX_WARD, float(v.x), float(v.y), 7.f);
            addLog("The mages of " + k.name + " drew the " + kRitualNames[RT_VEIL] + " over every hearth", sx, sy);
            break;
    }
}

// ---- god powers ------------------------------------------------------------------------------------------------------------

// Rune storm: everyone under the brush has runes graved on weapon and armour (the unarmed are handed a runed staff); monsters are scorched and cursed.
void World::runeStorm(int cx, int cy, int r) {
    addFx(FX_SIGIL, float(cx), float(cy), float(r) + 1.f);
    for (auto& c : cr) {
        if (c.dead || (c.x - cx) * (c.x - cx) + (c.y - cy) * (c.y - cy) > float(r * r)) continue;
        if (isFolk(c.kind)) {
            if (!c.weapon) c.weapon = 9, c.wq = Q_COMMON, c.wseed = uint16_t(rng.below(4096)); // hedge staff
            c.rune = uint8_t(1 + rng.below(RU_COUNT - 1));
            if (c.armor) c.arune = uint8_t(1 + rng.below(RU_COUNT - 1));
            addFx(FX_SPARK, c.x, c.y, 1.f);
        } else if (isMonster(c.kind)) {
            c.hp -= 30.f, c.st[ST_CURSE] = 300, addFx(FX_BOLT, c.x, c.y, 1);
        }
    }
}

// Summon circle: a circle of standing runes. In a village it joins the realm's works and binds a guardian at once; in the wild it raises a free guardian.
void World::raiseCircle(int cx, int cy) {
    const int i = idx(cx, cy);
    if ((bld[i] && !derelict(i)) || fire[i] || tile[i] <= T_WATER || tile[i] == T_LAVA || tile[i] == T_MOUNTAIN || tile[i] == T_WALL) return;
    static const Kind kinds3[] = {K_FIREEL, K_STORMEL, K_GOLEM};
    const Kind kd = kinds3[rng.below(3)];
    bld[i] = B_CIRCLE;
    addFx(FX_SIGIL, float(cx), float(cy), 3.f);
    if (own[i]) {
        Village& v = villages[own[i] - 1];
        v.blds.push_back(i);
        summonBound(v.kingdom, kd, float(cx) + 0.5f, float(cy) + 1.5f);
        addLog("A summoning circle was raised in " + v.name, float(cx), float(cy));
    } else
        summonBound(0, kd, float(cx) + 0.5f, float(cy) + 1.5f);
}

} // namespace dm
