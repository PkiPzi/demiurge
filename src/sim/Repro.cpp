// How living things are made and changed (wiki: Reproduction, Subspecies Traits, Status Effects, Creature Traits). Peoples have real two-phase births (a mother is Pregnant,
// the child comes when it ends, then an Afterglow keeps her from another for a while). Animals follow the per-kind table kRepro: two parents (default), parthenogenesis,
// egg-laying (a K_DRAGONEGG that carries its species in `kills`), budding, fission, spores and vegetative budding. Rootwalkers take root and uproot as a pose,
// Seers weave the dreams of sleepers, old animals die into new forms, and monoliths may uplift an animal into a wise, Pure one that joins a village.
#include <algorithm>
#include <array>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kReproNames[RM_COUNT] = {"Two parents", "Parthenogenesis", "Egg-laying", "Budding", "Fission", "Spores", "Vegetative budding"};
const char* const kReproHelp[RM_COUNT] = {
    "Two of its kind close together have young.",
    "A lone one can breed without a partner.",
    "Lays an egg that hatches into its own kind a year later (a nest is not needed).",
    "At 90% health a copy of itself grows off it; both have doubled stats while Budding.",
    "Splits in two, each half keeping half its health.",
    "When well fed (Just ate) a mature one sends a spore far away that takes root as a new growth.",
    "Once old, and while rooted, it grows a bud that breaks away.",
};

// The table: what each kind does besides (or instead of) finding a partner. Everything not listed breeds with a partner.
ReproMode reproModeOf(int kind) {
    static const std::array<uint8_t, K_COUNT> t = [] {
        std::array<uint8_t, K_COUNT> a{};
        for (int k : {K_CRAB, K_SNAKE, K_FROG, K_ANT}) a[size_t(k)] = RM_PARTHENO;
        for (int k : {K_CHICKEN, K_PENGUIN, K_TURTLE, K_CROC, K_OSTRICH}) a[size_t(k)] = RM_EGG;
        a[K_ACIDBLOB] = RM_BUD;
        a[K_NIMBUS] = a[K_LEECH] = RM_FISSION;
        a[K_BROODMASS] = RM_SPORE;
        a[K_ROOTWALKER] = RM_VEGE;
        return a;
    }();
    return ReproMode(t[size_t(std::clamp(kind, 0, int(K_COUNT) - 1))]);
}

namespace {
constexpr int ROOT_CYCLE = 1800, ROOT_HELD = 540; // a rootwalker stands rooted for the first 540 ticks of every 1800 (staggered by id)
constexpr int GESTATION = 180, AFTERGLOW_TICKS = 300, BUD_TICKS = 300;
bool landOk(int t) { return t != T_DEEP && t != T_WATER && t != T_LAVA && t != T_MOUNTAIN && t != T_SNOW && t != T_WALL; }
} // namespace

bool World::rooted(const Creature& c) const { return c.kind == K_ROOTWALKER && !c.dead && int((tick + int64_t(c.id) * 131) % ROOT_CYCLE) < ROOT_HELD; }

// A copy of c (traits and strain) near it. budding > 0 gives both the Budding status for that long; young copies start as babies, otherwise they keep the age.
void World::spawnCopy(Creature& c, float spread, int budding, float hpFrac, bool young) {
    const float x = c.x + rng.range(-spread, spread), y = c.y + rng.range(-spread, spread);
    if (!passable(kinds[c.kind], x, y)) return;
    Creature* b = later(Kind(c.kind), x, y);
    b->traits = c.traits, b->sub = c.sub, b->age = young ? 0.f : c.age, b->cool = c.cool;
    maybeBranch(*b, c); // a clone may still mutate
    if (budding) c.st[ST_BUDDING] = b->st[ST_BUDDING] = uint16_t(budding), c.hp = std::min(maxHp(c), c.hp * 2.f);
    b->hp = std::min(maxHp(*b), maxHp(*b) * hpFrac);
    addFx(FX_SPARK, b->x, b->y, 0.9f);
}

// ---- peoples: two-phase births -----------------------------------------------------------------------------------------------------------------------------------
void World::conceive(Village& v) {
    Creature* m = nullptr;
    int seen = 0;
    for (Creature& o : cr) {
        if (o.dead || o.village != v.id || !isFolk(o.kind) || o.age < kinds[o.kind].adultAge || o.age > kinds[o.kind].maxAge * 0.7f) continue;
        if (o.st[ST_PREGNANT] || o.st[ST_AFTERGLOW] || o.st[ST_STARVE] || o.food < 0.2f) continue; // she needs to be fed and rested
        if (rng.below(++seen) == 0) m = &o;
    }
    if (!m) return;
    m->st[ST_PREGNANT] = GESTATION, v.lastBirth = tick, v.food -= 1.f; // the village's stores feed the new life: one now, two when it comes
}

void World::giveBirth(Creature& m) {
    m.st[ST_PREGNANT] = 0;
    Village* v = village(m.village);
    if (!v || !roomForPeople()) return;
    Creature kid{};
    kid.id = nextId++;
    kid.kind = uint8_t(v->kind);
    kid.x = kid.tx = m.x + rng.range(-0.4f, 0.4f), kid.y = kid.ty = m.y + rng.range(-0.4f, 0.4f);
    if (!passable(kinds[kid.kind], kid.x, kid.y)) kid.x = kid.tx = m.x, kid.y = kid.ty = m.y; // the baby is born at home, beside its mother
    kid.village = v->id, kid.cult = v->culture, kid.food = 0.7f, kid.dip = uint8_t(20 + rng.below(61)), kid.joy = 100; // born into the world (+50)
    rollStats(kid);
    const Creature* p2 = nullptr; // the other parent: her partner if she has one, else a villager
    for (Couple& cp : ex.couples)
        if (cp.village == v->id && (cp.a == m.id || cp.b == m.id)) {
            const uint32_t pid = cp.a == m.id ? cp.b : cp.a;
            for (const Creature& o : cr)
                if (o.id == pid && !o.dead) { p2 = &o, ++cp.kids; break; }
            break;
        }
    if (!p2) {
        int seen = 0;
        for (const Creature& o : cr)
            if (!o.dead && o.village == v->id && o.id != m.id && isFolk(o.kind) && o.age >= kinds[o.kind].adultAge && rng.below(++seen) == 0) p2 = &o;
    }
    auto mix = [&](uint8_t Creature::*f) { // skills: the parents' average, pulled a little toward the middle, with some variation
        const float a = p2 ? (float(m.*f) + float(p2->*f)) * 0.5f : float(m.*f);
        return uint8_t(std::clamp(a * 0.85f + 7.5f + rng.range(-12.f, 12.f), 5.f, 100.f));
    };
    kid.intel = mix(&Creature::intel), kid.warfare = mix(&Creature::warfare), kid.steward = mix(&Creature::steward);
    kid.traits = addTraits(inherit(m.traits, p2 ? p2->traits : m.traits), kindTraits[kid.kind]);
    kid.hp = maxHp(kid);
    if (const Creature* sp = m.sub ? &m : p2 && p2->sub ? p2 : nullptr; sp && sp->sub <= subspecies.size()) { // a child of a strain belongs to it and takes its traits
        kid.sub = sp->sub;
        selectionGain(kid);
        kid.traits = addTraits(kid.traits, subspecies[sp->sub - 1].traits), kid.hp = maxHp(kid);
    }
    kid.fam = m.fam ? m.fam : p2 ? p2->fam : newFamily(kid.kind);
    clanBirth(kid);
    lineage.push_back({kid.id, m.id, p2 ? p2->id : 0, v->culture});
    born_.push_back(kid);
    ++births[v->kind];
    v->food = std::max(0.f, v->food - 2.f);
    bump(m, 30), m.st[ST_AFTERGLOW] = AFTERGLOW_TICKS; // a child: +30 mood, then a rest before the next
    if (p2) bump(const_cast<Creature&>(*p2), 30);
}

// ---- dream weavers -------------------------------------------------------------------------------------------------------------------------------------------------
// Sleepers and dreamers near a Seer: nightmares ease into good dreams, the dreamer may take up the weaver's culture, a village may wake in the weaver's faith (Faith.cpp
// carries a faith between villages by seers too), and a Possessed or Follower dreamer is freed. Possessed ones cannot rest; followers wake to follow.
void World::dreamStep(Creature& c) {
    if (c.st[ST_POSSESSED] && c.st[ST_SLEEP]) c.st[ST_SLEEP] = 0, c.st[ST_NIGHTMARE] = std::max<uint16_t>(c.st[ST_NIGHTMARE], 120);
    if (c.st[ST_FOLLOWER] && c.st[ST_SLEEP]) c.st[ST_SLEEP] = 0;
    if (((tick + c.id) & 31) != 0 || !(c.st[ST_SLEEP] || c.st[ST_DREAM] || c.st[ST_NIGHTMARE])) return;
    const Creature* weaver = nullptr;
    float bd = 7.f * 7.f;
    forNear(c.x, c.y, 7.f, [&](Creature& o) {
        const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
        if (&o != &c && !o.dead && o.calling == CL_SEER && !o.st[ST_SLEEP] && d < bd) bd = d, weaver = &o;
    });
    if (!weaver) return;
    if (c.st[ST_NIGHTMARE]) {
        if (rng.chance(0.3f)) c.st[ST_NIGHTMARE] = 0, c.st[ST_DREAM] = 300; // the seer turns a bad dream good
    } else if (!c.st[ST_DREAM]) c.st[ST_DREAM] = 300;
    addFx(FX_SPARK, c.x, c.y - 0.4f, 0.5f);
    if ((c.st[ST_POSSESSED] || c.st[ST_FOLLOWER]) && rng.chance(0.25f)) {
        addLog(nameOf(c) + " was freed in a dream woven by a seer", c.x, c.y);
        c.st[ST_POSSESSED] = c.st[ST_FOLLOWER] = 0;
    }
    if (weaver->cult && c.cult != weaver->cult && rng.chance(0.05f)) c.cult = weaver->cult; // the dreamer wakes speaking the weaver's tongue
    if (c.village && weaver->village && c.village != weaver->village && rng.chance(0.01f)) {
        Village* tv = village(c.village);
        const Village* wv = village(weaver->village);
        if (tv && wv && wv->faith && wv->faith <= religions.size() && tv->faith != wv->faith) {
            tv->faith = wv->faith;
            addLog("Sleepers in " + tv->name + " dreamed of a seer from " + wv->name + " and woke in the " + religions[wv->faith - 1].name, float(tv->x), float(tv->y));
        }
    }
}

// ---- awakening -------------------------------------------------------------------------------------------------------------------------------------------------
// A frog, cat or fowl that a monolith (or the Uplift power) reaches may wake with its whole flock: up to six grown animals of its kind nearby become a people, and
// found their own village as any homeless folk do. The new people keep what they were: their hit points, age and place.
bool World::awaken(Creature& c) {
    const Kind to = c.kind == K_FROG ? K_PONDKIN : c.kind == K_CAT ? K_WHISKERKIN : c.kind == K_CHICKEN || c.kind == K_OSTRICH ? K_PLUMEFOLK : K_COUNT;
    if (to == K_COUNT || c.dead || c.bound || c.age < kinds[c.kind].adultAge) return false;
    int n = 0;
    const Kind from = Kind(c.kind);
    const float cx = c.x, cy = c.y;
    for (Creature& o : cr) { // a plain scan: this is rare, and it needs no spatial hash
        if (n >= 6 || o.dead || o.kind != from || o.bound || o.age < kinds[from].adultAge || std::hypot(o.x - cx, o.y - cy) > 8.f) continue;
        o.kind = to, o.sub = 0, o.traits = 0, o.job = J_IDLE, o.village = o.follow = 0, o.intel = uint8_t(30 + rng.below(30)), o.joy = 80;
        o.age = std::max(o.age, kinds[to].adultAge), o.hp = maxHp(o), o.food = 0.8f, o.tx = o.x, o.ty = o.y;
        addFx(FX_SPARK, o.x, o.y, 1.6f);
        ++n;
    }
    if (n) addLog(std::to_string(n) + " " + kinds[from].name + (n > 1 ? "s" : "") + " woke to a mind: the first " + kinds[to].name, cx, cy);
    return n > 0;
}

// ---- uplift --------------------------------------------------------------------------------------------------------------------------------------------------------
// The monolith's April pulse can raise a wild animal's mind: wise, gentle and Pure (the monolith's pulse no longer touches it), and it may join the nearest village.
bool World::uplift(Creature& c) {
    if (rng.chance(0.5f) && awaken(c)) return true; // a flock of frogs, cats or fowl wakes as a people; anything else gains a sage's mind
    if (c.dead || isFolk(c.kind) || isMonster(c.kind) || isMenagerie(c.kind) || kinds[c.kind].aquatic || kinds[c.kind].flying || c.kind == K_UNDEAD || c.kind == K_GOLEM || c.kind == K_UFO ||
        c.kind == K_DRAGONEGG || (c.kind >= K_FIREEL && c.kind <= K_SPECTRE) || c.bound || c.age < kinds[c.kind].adultAge || (c.traits & TR_MADPROOF)) return false;
    int made = 0;
    for (const Creature& o : cr) made += !o.dead && !isFolk(o.kind) && (o.traits & TR_MADPROOF) && o.intel >= 75;
    if (made >= 8) return false;
    c.traits = addTraits(c.traits, TR_WISE | TR_MADPROOF | TR_GENTLE);
    c.intel = uint8_t(75 + rng.below(20)), c.steward = 50, c.dip = 70, c.joy = 100, c.hp = maxHp(c), c.mad = 0;
    Village* home = nullptr;
    float bd = 40.f * 40.f;
    for (Village& v : villages) {
        const float d = float((v.x - int(c.x)) * (v.x - int(c.x)) + (v.y - int(c.y)) * (v.y - int(c.y)));
        if (v.alive && !v.planned && d < bd) bd = d, home = &v;
    }
    addFx(FX_SPARK, c.x, c.y, 2.f);
    if (home && rng.chance(0.6f)) {
        c.village = home->id, c.lvl = knows(home->kingdom, M_ANCESTRAL) ? std::max<uint8_t>(c.lvl, 2) : c.lvl, c.cult = home->culture, c.follow = 0, c.tx = float(home->x) + rng.range(-3.f, 3.f), c.ty = float(home->y) + rng.range(-3.f, 3.f);
        addLog(std::string("A monolith uplifted a ") + kinds[c.kind].name + ": wise and Pure, it came to live in " + home->name, c.x, c.y);
    } else
        addLog(std::string("A monolith uplifted a ") + kinds[c.kind].name + ": wise and Pure, it wanders on", c.x, c.y);
    return true;
}

// ---- death into something new ----------------------------------------------------------------------------------------------------------------------------------------
// An animal that dies of old age standing on the right ground may be reborn as another kind (the metamorphosis law; see metamorphose() for the old-age changes).
int World::deathMorph(Creature& c) {
    struct Morph { Kind from, to; Tile tile; float chance; int cap; const char* what; };
    static const Morph kMorph[] = {
        {K_DEER, K_ROOTWALKER, T_FOREST, 0.30f, 14, "An old deer lay down in the forest and rose again as a rootwalker"},
        {K_FROG, K_CROC, T_SWAMP, 0.25f, 8, "An old frog swelled into a crocodile in the swamp"},
        {K_CHICKEN, K_BUTTERFLY, T_GRASS, 0.30f, 40, "An old hen dissolved into butterflies"},
        {K_SHEEP, K_NIMBUS, T_HILL, 0.10f, 6, "An old sheep drifted off the hills as a cloud spirit"},
        {K_SNAKE, K_DUNEWYRM, T_DESERT, 0.03f, 3, "An old desert snake grew into a dune wyrm"},
        {K_WOLF, K_FROSTWYRM, T_TUNDRA, 0.02f, 2, "An old wolf froze into a frost wyrm on the tundra"},
        {K_CRAB, K_CRABZILLA, T_SAND, 0.01f, 1, "An old crab on the beach swelled into Crabzilla"},
    };
    const Tile here = Tile(tile[idx(std::clamp(int(c.x), 0, W - 1), std::clamp(int(c.y), 0, H - 1))]);
    for (const Morph& m : kMorph) {
        if (c.kind != m.from || here != m.tile || pop[m.to] >= m.cap || !rng.chance(m.chance)) continue;
        if (!passable(kinds[m.to], c.x, c.y)) return 0;
        --pop[m.from], ++pop[m.to];
        c.kind = m.to, c.sub = 0, c.kills = 0, c.age = kinds[m.to].adultAge, c.hp = maxHp(c), c.food = 0.7f, c.sick = 0;
        addFx(FX_SPARK, c.x, c.y, 2.f);
        addLog(m.what, c.x, c.y);
        return 1;
    }
    return 0;
}

// ---- hatching ----------------------------------------------------------------------------------------------------------------------------------------------------
// A dragon egg becomes a drake; an egg laid by an animal (kills = its kind + 1) becomes a baby of that kind, with its strain and traits.
void World::hatchEgg(Creature& c) {
    if (c.kind != K_DRAGONEGG) return;
    if (c.kills) {
        const Kind to = Kind(std::min<int>(c.kills - 1, K_COUNT - 1));
        c.kind = to, c.kills = 0, c.age = 0, c.food = 0.7f;
        c.hp = maxHp(c) * 0.5f;
        addFx(FX_SPARK, c.x, c.y, 0.9f);
        if (rng.chance(0.2f)) addLog(std::string("A ") + kinds[to].name + " hatched from its egg", c.x, c.y);
        return;
    }
    c.kind = K_DRAKE, c.age = 0, c.hp = maxHp(c), c.food = 0.8f, ++births[K_DRAKE];
    addFx(FX_SPARK, c.x, c.y, 1.4f);
    if (rng.chance(0.4f)) addLog("A dragon egg hatched into a drake", c.x, c.y);
}

// ---- the per-creature step (called every tick from statusStep) -----------------------------------------------------------------------------------------------------------
void World::reproStep(Creature& c) {
    if (c.st[ST_PREGNANT]) {
        if (c.st[ST_PREGNANT] == 1 && isFolk(c.kind)) giveBirth(c);
        else if (c.st[ST_STARVE] && ((tick + c.id) & 31) == 0 && rng.chance(0.1f)) c.st[ST_PREGNANT] = 0; // a starving mother loses the child
    }
    if (isFolk(c.kind)) return dreamStep(c);
    const ReproMode mode = reproModeOf(c.kind);
    const bool beat = ((tick + c.id) & 31) == 0;
    if (c.kind == K_ROOTWALKER) { // Taking Roots: still, healing and budding for a season, then it uproots and walks on
        const int ph = int((tick + int64_t(c.id) * 131) % ROOT_CYCLE);
        if (ph < ROOT_HELD) {
            c.tx = c.x, c.ty = c.y;
            if (ph == 0) addFx(FX_DUST, c.x, c.y, 1.f);
            if (((tick + c.id) & 15) == 0) c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.012f);
        } else if (ph == ROOT_HELD) addFx(FX_DUST, c.x, c.y, 1.4f), addFx(FX_SPARK, c.x, c.y, 0.8f); // uprooting
    }
    if (!beat || mode < RM_BUD || c.st[ST_BUDDING] || c.age < kinds[c.kind].adultAge) return;
    const float mh = maxHp(c);
    auto crowded = [&](float r, int cap) {
        int n = 0;
        forNear(c.x, c.y, r, [&](Creature& o) { n += !o.dead && o.kind == c.kind; });
        return n >= cap;
    };
    switch (mode) {
        case RM_BUD: // needs 90% health; a copy grows off it, and both stand with doubled stats while Budding
            if (c.cool > 0 || c.hp < mh * 0.9f || pop[c.kind] >= 12 || !rng.chance(0.15f) || crowded(8.f, 3)) break;
            spawnCopy(c, 1.5f, BUD_TICKS, 1.f, true), c.cool = 1200;
            break;
        case RM_FISSION: // it splits in two, each half with half the health
            if (c.cool > 0 || c.hp < mh * 0.7f || pop[c.kind] >= 12 || !rng.chance(0.05f) || crowded(8.f, 3)) break;
            c.hp *= 0.5f, c.cool = 2400;
            spawnCopy(c, 1.2f, 0, 0.5f, false);
            break;
        case RM_SPORE: // "Just ate": food is full. An old, healthy mass sends a spore far off that takes root (up to five masses at once)
            if (c.age < 8.f || c.hp < mh * 0.9f || c.food < 0.9f || pop[c.kind] >= 5 || !rng.chance(0.03f)) break;
            sporeFrom(c);
            break;
        case RM_VEGE: // old, and held in its roots: a bud breaks away
            if (!rooted(c) || c.age < kinds[c.kind].adultAge * 1.5f || (((tick + c.id) & 63) != 0) || !rng.chance(0.13f) || crowded(8.f, 6)) break;
            spawnCopy(c, 1.5f, 0, 0.6f, true);
            break;
        default: break;
    }
}

// A brood mass (or the Seed spores power) lets go of a spore that lands 7..12 tiles away.
void World::sporeFrom(Creature& c) {
    const float a = rng.range(0.f, 6.2831853f), d = rng.range(7.f, 12.f), x = c.x + std::cos(a) * d, y = c.y + std::sin(a) * d;
    addFx(FX_DUST, c.x, c.y, 1.2f);
    if (!passable(kinds[c.kind], x, y) || !landOk(tile[idx(std::clamp(int(x), 0, W - 1), std::clamp(int(y), 0, H - 1))])) return;
    later(Kind(c.kind), x, y);
    c.age = 2.f;
    addLog("A brood mass sent a spore that took root", x, y);
}

} // namespace dm
