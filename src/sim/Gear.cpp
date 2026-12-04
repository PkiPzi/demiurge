// Items, crafting and equipment slots (see Gear.hpp): the item tables for helm, boots, ring and amulet, their effects, workshops and craftsmen,
// loot piles, caravans, heirlooms and the written history of great items.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

#include "sim/World.hpp"

namespace dm {

const char* const kSlotNames[SL_COUNT] = {"Weapon", "Armour", "Helmet", "Boots", "Ring", "Amulet"};
const char* const kGearFxNames[GF_COUNT] = {"Guard", "Speed", "Sight", "Regeneration", "Critical hits", "Burn resistance", "Poison resistance", "Luck", "Charisma", "Intellect"};
const char* const kGearPowerNames[GP_COUNT] = {"lootdrop", "relicrain", "fullkit"};

namespace {
const char* const kNames[EXTRA_SLOTS][NITEMS] = {
    {"leather cap", "bronze helm", "iron helm", "steel greathelm", "starsteel warhelm", "goggled cap", "optical visor", "targeting visor", "tactical helm", "command visor", "scholar's cap", "rune circlet", "sage's diadem", "crown of insight", "diadem of the weave", "filter mask", "sensor crown", "neural halo", "mind-lens"},
    {"hide boots", "bronze greaves", "iron sabatons", "steel striders", "windrunner greaves", "sprung boots", "piston boots", "servo boots", "jump boots", "rocket boots", "charmed sandals", "ember treads", "stormwalkers", "boots of the gale", "boots of the horizon", "grip soles", "mag boots", "gravity boots", "phase boots"},
    {"copper band", "signet ring", "gem ring", "champion's ring", "ring of kings", "lens ring", "scope ring", "sensor ring", "targeter ring", "guidance ring", "luck charm ring", "moonstone ring", "star ring", "ring of fortune", "ring of destiny", "bio ring", "mending ring", "nano ring", "phase ring"},
    {"tooth necklace", "bronze torque", "silver torque", "royal torque", "dragon torque", "filter pendant", "stim pendant", "medic pendant", "bio-lock pendant", "life-support core", "healing charm", "warding amulet", "life amulet", "phoenix amulet", "world-heart amulet", "insight bead", "neural bead", "mind bead", "oracle core", "event-horizon core"}};
// [slot - 2][doctrine] -> primary effect, secondary effect (at half strength)
const uint8_t kFx[EXTRA_SLOTS][DO_COUNT][2] = {
    {{GF_GUARD, GF_COUNT}, {GF_SIGHT, GF_GUARD}, {GF_INTEL, GF_LUCK}, {GF_CRIT, GF_SIGHT}},
    {{GF_SPEED, GF_COUNT}, {GF_SPEED, GF_GUARD}, {GF_RESBURN, GF_SPEED}, {GF_SPEED, GF_RESPOIS}},
    {{GF_CRIT, GF_COUNT}, {GF_SIGHT, GF_CRIT}, {GF_LUCK, GF_INTEL}, {GF_REGEN, GF_CRIT}},
    {{GF_CHARM, GF_COUNT}, {GF_RESPOIS, GF_REGEN}, {GF_REGEN, GF_RESBURN}, {GF_INTEL, GF_CHARM}}};
const float kBase[GF_COUNT][ITIERS] = {{.04f, .07f, .10f, .14f, .18f}, {.06f, .10f, .15f, .20f, .26f}, {1.f, 1.5f, 2.5f, 3.5f, 5.f}, {.004f, .007f, .011f, .016f, .022f}, {.05f, .08f, .12f, .17f, .23f},
                                  {.25f, .45f, .65f, .85f, .95f}, {.25f, .45f, .65f, .85f, .95f}, {.05f, .08f, .12f, .17f, .23f}, {4.f, 7.f, 11.f, 16.f, 22.f}, {4.f, 8.f, 13.f, 20.f, 28.f}};
const float kQ[Q_COUNT] = {1.f, 1.15f, 1.35f, 1.6f, 2.0f};
const char* const kPre[12] = {"Ember", "Dawn", "Storm", "Grave", "Iron", "Silver", "Wolf", "Night", "Sun", "Frost", "Oath", "Gale"};
const char* const kPost[EXTRA_SLOTS][5] = {{"crown", "helm", "gaze", "visage", "brow"}, {"stride", "treads", "step", "wing", "tread"}, {"band", "loop", "seal", "eye", "coil"}, {"heart", "charm", "star", "tear", "locket"}};

uint8_t rollQ(Rng& rng, float lk) {
    const float roll = rng.range(0.f, 1.f);
    return roll < 0.0006f * lk ? Q_LEGEND : roll < 0.006f * lk ? Q_EPIC : roll < 0.04f * lk ? Q_RARE : roll < 0.18f * lk ? Q_FINE : Q_COMMON;
}
bool itemOk(int slot, int item) { return slot >= 0 && slot < SL_COUNT && item >= 1 && item <= NITEMS; }
int availTier(const Kingdom& k, int doc) { return std::min(ITIERS - 1, doc == DO_MARTIAL ? int(k.age) : doc == DO_TECH ? k.tech - 1 : doc == DO_ARCANE ? k.arcana - 1 : k.alien - 1); }

struct Cost { float wood, stone, rare; };
Cost craftCost(int slot, int item) {
    static const float w[SL_COUNT] = {1.f, 1.2f, .6f, .5f, .3f, .3f};
    const int d = itemDoctrine(item), t = itemTier(item);
    Cost c{};
    switch (d) {
        case DO_MARTIAL: c = {2.f + float(t), 3.f + 3.f * float(t), t >= 2 ? 0.5f * float(t - 1) : 0.f}; break;
        case DO_TECH: c = {2.f, 4.f + 4.f * float(t), 0.5f * float(t)}; break;
        case DO_ARCANE: c = {3.f + float(t), 2.f + 2.f * float(t), 1.f * float(t)}; break;
        default: c = {1.f, 3.f + 3.f * float(t), 1.f + float(t)}; break;
    }
    c.wood *= w[slot], c.stone *= w[slot];
    if (slot >= SL_RING && t >= 1) c.rare += 0.3f * float(t); // gems and fine metal
    return c;
}
float workOf(int slot, int item) { static const float w[SL_COUNT] = {1.f, 1.2f, .6f, .5f, .3f, .3f}; return (30.f + 25.f * float(itemTier(item))) * (0.4f + 0.6f * w[slot]); }

bool fighterFx(int f) { return f == GF_GUARD || f == GF_SPEED || f == GF_CRIT || f == GF_REGEN || f == GF_RESBURN || f == GF_RESPOIS; }
// What an item is worth to this wearer: its rough worth, with a nudge toward the sort of effect they would use.
float fit(const Creature& c, int slot, int item, int q) {
    if (!item) return 0.f;
    float s = gearScore(slot, item, q);
    if (slot >= SL_HELM) s *= (c.warfare >= c.intel) == fighterFx(kFx[slot - 2][itemDoctrine(item)][0]) ? 1.15f : 1.f;
    return s;
}
std::string year(const World& w) { return "year " + std::to_string(w.tick / YEAR); }
} // namespace

// ---- item facts ---------------------------------------------------------------------------------------------------------------------------

const char* gearBaseName(int slot, int item) {
    if (!itemOk(slot, item)) return "nothing";
    return slot >= SL_HELM ? kNames[slot - 2][item - 1] : "";
}

std::string gearLabel(int slot, int item, int q, uint16_t seed, int rune) {
    if (!itemOk(slot, item)) return "nothing";
    if (slot < SL_HELM) return itemLabel(item, q, seed, slot == SL_ARMOR, rune);
    const std::string base = kNames[slot - 2][item - 1];
    if (q >= Q_LEGEND) {
        const uint32_t h = uint32_t(seed) * 2654435761u + uint32_t(slot) * 977u;
        return std::string(kPre[(h >> 6) % 12]) + kPost[slot - 2][(h >> 14) % 5] + " (" + base + ")" + itemTags(slot, q, seed);
    }
    static const char* qn[] = {"", "fine ", "rare ", "epic "};
    return std::string(qn[std::clamp(q, 0, 3)]) + base + itemTags(slot, q, seed);
}

float gearMag(int slot, int item, int q, int fx) {
    if (slot < SL_HELM || slot >= SL_COUNT || item < 1 || item > NITEMS || fx < 0 || fx >= GF_COUNT) return 0.f;
    const uint8_t* e = kFx[slot - 2][itemDoctrine(item)];
    const float base = kBase[fx][itemTier(item)] * kQ[std::clamp(q, 0, Q_COUNT - 1)];
    return e[0] == fx ? base : e[1] == fx ? base * 0.5f : 0.f;
}

float gearScore(int slot, int item, int q) {
    if (!itemOk(slot, item)) return 0.f;
    const int qq = std::clamp(q, 0, Q_COUNT - 1);
    if (slot == SL_WEAPON) return weaponPower(item, qq);
    if (slot == SL_ARMOR) return armorGuard(item, qq) * 4.f;
    return (1.f + float(itemTier(item))) * kQ[qq];
}

std::string gearFxText(int fx, float v) {
    char b[80];
    switch (fx) {
        case GF_GUARD: std::snprintf(b, sizeof b, "%.0f%% guard", double(v) * 100); break;
        case GF_SPEED: std::snprintf(b, sizeof b, "+%.0f%% speed", double(v) * 100); break;
        case GF_SIGHT: std::snprintf(b, sizeof b, "+%.1f sight", double(v)); break;
        case GF_REGEN: std::snprintf(b, sizeof b, "mends %.1f%% health a second", double(v) * 100 * 30 / 32); break;
        case GF_CRIT: std::snprintf(b, sizeof b, "%.0f%% crit chance", double(v) * 100); break;
        case GF_RESBURN: std::snprintf(b, sizeof b, "%.0f%% burn resist", double(v) * 100); break;
        case GF_RESPOIS: std::snprintf(b, sizeof b, "%.0f%% poison resist", double(v) * 100); break;
        case GF_LUCK: std::snprintf(b, sizeof b, "%.0f%% luck", double(v) * 100); break;
        case GF_CHARM: std::snprintf(b, sizeof b, "+%.0f diplomacy", double(v)); break;
        default: std::snprintf(b, sizeof b, "+%.0f intellect", double(v)); break;
    }
    return b;
}

std::string gearEffectText(int slot, int item, int q) {
    std::string s;
    for (int f = 0; f < GF_COUNT; ++f)
        if (const float m = gearMag(slot, item, q, f); m > 0.f) s += (s.empty() ? "" : ", ") + gearFxText(f, m);
    return s;
}

// ---- effects on a wearer -----------------------------------------------------------------------------------------------------------------

float World::gearMod(const Creature& c, int fx) const {
    uint32_t any;
    std::memcpy(&any, c.gear, 4);
    if ((!any && !c.armor) || !isFolk(c.kind)) return 0.f;
    float m = 0.f;
    if (any)
        for (int s = 0; s < EXTRA_SLOTS; ++s)
            if (c.gear[s]) m += gearMag(s + 2, c.gear[s], c.gq[s], fx) * condMul(c, s + 2) * (s + 2 == SL_RING && itemMat(c.gseed[s]) == MT_GEM ? 1.25f : 1.f); // gem rings
    if (c.armor) { // dragon-scale armour shrugs off fire, leather is light on the feet
        const int mt = itemMat(c.aseed);
        if (mt == MT_SCALES && fx == GF_RESBURN) m += 0.5f * condMul(c, SL_ARMOR);
        if (mt == MT_LEATHER && fx == GF_SPEED) m += 0.04f;
    }
    return m;
}

float World::guardOf(const Creature& c) const {
    const int mt = c.armor ? itemMat(c.aseed) : 0;
    return std::min(0.85f, (armorGuard(c.armor, c.aq) + (mt == MT_SCALES ? 0.10f : mt == MT_LEATHER ? 0.04f : 0.f)) * condMul(c, SL_ARMOR) + gearMod(c, GF_GUARD));
}

void World::wearItem(Creature& c, int slot, int amount) {
    if (!itemOf(c, slot) || qualOf(c, slot) >= Q_LEGEND || itemModOf(slot, qualOf(c, slot), seedOf(c, slot)) == IM_ETERNAL) return; // legendary items (and Eternal ones) never wear (wiki: Eternal)
    uint8_t& w = c.wear[slot];
    w = uint8_t(std::min(100, int(w) + amount));
    if (w < 100) return;
    const int item = itemOf(c, slot), q = qualOf(c, slot);
    if (q >= Q_RARE) addLog(nameOf(c) + "'s " + gearLabel(slot, item, q, seedOf(c, slot), 0) + " broke", c.x, c.y);
    if (q >= Q_EPIC) noteEvent(slot, item, q, seedOf(c, slot), "Broke in the hands of " + nameOf(c), 3, c.id);
    itemRef(c, slot) = 0, qualRef(c, slot) = 0, seedRef(c, slot) = 0, w = 0;
    if (slot == SL_WEAPON) c.rune = 0;
    if (slot == SL_ARMOR) c.arune = 0;
    ++gs.broken;
}

void World::gearHeal(Creature& c) {
    if (const float h = gearMod(c, GF_REGEN); h > 0.f) {
        const float mh = maxHp(c);
        if (c.hp < mh) c.hp = std::min(mh, c.hp + h * mh);
    }
}

bool World::canUse(const Creature& c, int item) const {
    const int d = itemDoctrine(item);
    return d == DO_ARCANE ? (c.calling || c.intel >= 55) : d == DO_ALIEN ? c.intel >= 40 : true;
}

// ---- histories of great items --------------------------------------------------------------------------------------------------------------

void World::noteEvent(int slot, int item, int q, uint16_t seed, const std::string& line, int state, uint32_t holder) {
    if (q < Q_EPIC || !itemOk(slot, item)) return;
    Notable* n = nullptr;
    for (auto& e : gs.notables)
        if (e.slot == slot && e.item == item && e.q == q && e.seed == seed) { n = &e; break; }
    if (!n) {
        if (gs.notables.size() >= 240) { // forget the oldest lost one, else the oldest
            auto it = std::find_if(gs.notables.begin(), gs.notables.end(), [](const Notable& e) { return e.state == 3; });
            gs.notables.erase(it == gs.notables.end() ? gs.notables.begin() : it);
        }
        gs.notables.emplace_back();
        n = &gs.notables.back();
        n->slot = uint8_t(slot), n->item = uint8_t(item), n->q = uint8_t(q), n->seed = seed, n->made = tick;
    }
    if (n->notes.size() >= 10) n->notes.erase(n->notes.begin() + 1); // keep the origin
    n->notes.push_back(line + ", " + year(*this));
    n->state = uint8_t(state), n->holder = holder;
}

void World::noteMake(int slot, int item, int q, uint16_t seed, uint32_t maker, uint16_t village, const std::string& how) {
    noteEvent(slot, item, q, seed, how, 2, 0);
    for (auto& e : gs.notables)
        if (e.slot == slot && e.item == item && e.q == q && e.seed == seed) { e.maker = maker, e.village = village; break; }
}

void World::equip(Creature& c, int slot, int item, int q, uint16_t seed, const char* how) {
    itemRef(c, slot) = uint8_t(item), qualRef(c, slot) = uint8_t(q), seedRef(c, slot) = seed, c.wear[slot] = 0;
    if (slot == SL_WEAPON) c.rune = 0;
    if (slot == SL_ARMOR) c.arune = 0;
    if (q >= Q_EPIC) noteEvent(slot, item, q, seed, std::string(how) + " " + nameOf(c), 0, c.id);
}

// ---- loot ----------------------------------------------------------------------------------------------------------------------------------

void World::dropLoot(float x, float y, int slot, int item, int q, uint16_t seed) {
    if (!itemOk(slot, item)) return;
    if (gs.loot.size() >= 300) gs.loot.erase(gs.loot.begin());
    Loot l;
    l.x = std::clamp(x, 0.f, float(W) - 0.01f), l.y = std::clamp(y, 0.f, float(H) - 0.01f);
    l.slot = uint8_t(slot), l.item = uint8_t(item), l.q = uint8_t(q), l.seed = seed, l.dropped = tick;
    gs.loot.push_back(l);
    ++gs.dropped;
}

// The fallen leave their kit. Great weapons and armour already become heirlooms (World::step); here the rest, and great trinkets, are handled.
void World::gearOnDeath(Creature& c) {
    for (int s = 0; s < SL_COUNT; ++s) {
        const int item = itemOf(c, s), q = qualOf(c, s);
        if (!item) continue;
        const uint16_t seed = seedOf(c, s);
        if (itemCursed(seed)) { // a curse cannot be dropped: it goes to the grave with its bearer
            noteEvent(s, item, q, seed, "Lost with " + nameOf(c) + ", curse and all", 3, 0);
            continue;
        }
        const bool great = q >= Q_EPIC && c.village;
        if (s >= SL_HELM && great && heirlooms.size() < 80) {
            heirlooms.push_back({c.village, uint8_t(item), uint8_t(q), uint8_t(s), seed});
            noteEvent(s, item, q, seed, "Fell with " + nameOf(c) + ", kept for an heir", 2, 0);
            continue;
        }
        if (s < SL_HELM && great) {
            noteEvent(s, item, q, seed, "Fell with " + nameOf(c) + ", kept for an heir", 2, 0);
            continue;
        }
        if (q >= Q_EPIC || rng.chance(0.65f)) {
            dropLoot(c.x + rng.range(-0.6f, 0.6f), c.y + rng.range(-0.6f, 0.6f), s, item, q, seed);
            noteEvent(s, item, q, seed, "Fell with " + nameOf(c) + " and lay where it dropped", 1, 0);
        } else
            noteEvent(s, item, q, seed, "Lost with " + nameOf(c), 3, 0);
    }
}

// ---- crafting ------------------------------------------------------------------------------------------------------------------------------

bool World::takeCraftJob(Creature& c, Village& v) {
    if (v.id >= gs.vg.size()) return false;
    VGear& g = gs.vg[v.id];
    if (g.shop < 0 || g.queue.empty() || g.crafters >= 2 * g.shops) return false;
    if (c.steward + c.intel < 70 && !rng.chance(0.3f)) return false;
    ++g.crafters;
    c.job = J_CRAFT, c.amount = 0, c.carry = C_NONE, c.follow = 0;
    c.tx = float(g.shop % W) + 0.5f, c.ty = float(g.shop / W) + 0.5f;
    return true;
}

void World::craftWork(Creature& c, Village& v) {
    VGear& g = gs.vg[v.id];
    const float sx = float(g.shop % W) + 0.5f, sy = float(g.shop / W) + 0.5f;
    auto done = [&] { c.job = J_IDLE, c.amount = 0, c.follow = 0; };
    if (g.shop < 0 || bld[g.shop] != B_WORKSHOP || g.queue.empty()) return done();
    if (c.amount < 100) { // walking there
        if (std::hypot(c.x - sx, c.y - sy) > 1.6f) {
            c.tx = sx, c.ty = sy;
            if (++c.amount >= 60 || v.d(int(c.x), int(c.y)) == 0xFFFF) done(); // cannot get there
            return;
        }
        c.amount = 112; // arrived: a dozen working steps
    }
    if (--c.amount <= 100) return done();
    const Order o = g.queue.front();
    if (!g.started) { // pay for the materials when the work begins
        const Cost k = craftCost(o.slot, o.item);
        const float wood = std::min(v.wood, k.wood), stone = k.stone + 1.5f * (k.wood - wood); // a village short of timber pays the rest in stone
        const float coin = 1.5f + 1.5f * float(itemTier(o.item)); // the smith is paid in coin
        const float need = o.mat == MT_SCALES || o.mat == MT_GEM ? 1.f : 2.f;
        if (o.mat && v.mat[o.mat - 1] < need) g.queue.front().mat = 0; // the material ran out: make it plain
        if (v.stone < stone + 15.f || v.rare < k.rare || v.money < coin) { // cannot afford it now: put it back
            g.queue.erase(g.queue.begin());
            return done();
        }
        if (g.queue.front().mat) v.mat[o.mat - 1] -= need;
        v.stone -= stone, v.wood -= wood, v.rare -= k.rare, v.money -= coin, g.started = 1, g.progress = 0;
    }
    g.progress += 1.5f + float(c.steward) / 100.f;
    if (rng.chance(0.25f)) addFx(FX_SPARK, sx, sy, 0.6f);
    if (rng.chance(0.002f)) c.steward = uint8_t(std::min(100, c.steward + 1));
    if (g.progress < workOf(o.slot, o.item)) return;
    float lk = 1.f + float(g.shops) + float(c.steward) / 100.f + std::min(3.f, v.rare / 15.f);
    if (v.kind == K_DWARF) lk *= 1.8f; // dwarves craft with skill 3 (wiki: Crafting)
    if (v.culture && v.culture <= cultures.size()) lk += (cultures[v.culture - 1].traits >> (o.slot == SL_WEAPON ? CI_WEAPONSMITH : CI_ARMORSMITH) & 1) ? 1.5f : 0.f; // Weaponsmith and Armorsmith Mastery: more tries
    Stock s{};
    s.slot = o.slot, s.item = o.item, s.q = rollQ(rng, lk), s.seed = itemSeed(s.q);
    s.seed = seedWith(s.seed, g.queue.front().mat, itemCursed(s.seed));
    if (g.stock.size() >= 14) g.stock.erase(g.stock.begin());
    g.stock.push_back(s);
    ++g.crafted, ++gs.crafted;
    if (s.q >= Q_EPIC) {
        const std::string label = gearLabel(s.slot, s.item, s.q, s.seed);
        noteMake(s.slot, s.item, s.q, s.seed, c.id, v.id, "Forged by " + nameOf(c) + " of " + v.name);
        addLog(nameOf(c) + " of " + v.name + " forged " + label, c.x, c.y);
    }
    g.queue.erase(g.queue.begin());
    g.started = 0, g.progress = 0;
    done();
}

// ---- the village pass ----------------------------------------------------------------------------------------------------------------------

namespace {
struct Pass {
    std::vector<std::vector<Creature*>> adults;
};
} // namespace

static void villageGear(World& w, Pass& pass) {
    std::vector<VGear>& vg = w.gs.vg;
    for (auto& g : vg) g.crafters = 0;
    pass.adults.assign(w.villages.size() + 1, {});
    for (auto& c : w.cr) {
        if (c.dead || !isFolk(c.kind) || !c.village || c.village > w.villages.size() || c.age < w.kinds[c.kind].adultAge) continue;
        pass.adults[c.village].push_back(&c);
        if (c.job == J_CRAFT) ++vg[c.village].crafters;
    }
    for (auto& v : w.villages) {
        if (!v.alive || v.planned || v.pop < 4) continue;
        Kingdom& k = w.kingdoms[v.kingdom - 1];
        VGear& g = vg[v.id];
        g.shops = 0, g.shop = -1;
        for (int i : v.blds)
            g.shops += w.builtType(i) == B_WORKSHOP;
        for (int i : v.blds)
            if (w.bld[i] == B_WORKSHOP && g.shop < 0) g.shop = i;
        if (g.shops < (v.tier >= 2 ? 2 : 1) && (v.tier >= 1 || v.pop >= 14) && k.age >= 1 && v.stone >= 45 && v.wood >= 12 && w.placeShop(v)) {
            v.stone -= 30, v.wood -= 8;
            w.addLog(v.name + " raised a workshop", float(v.x), float(v.y));
        }
        auto& people = pass.adults[v.id];
        // who could use what
        int usable[DO_COUNT] = {};
        int need[SL_COUNT] = {};
        for (Creature* c : people) {
            bool can[DO_COUNT];
            for (int d = 0; d < DO_COUNT; ++d) can[d] = availTier(k, d) >= 0 && w.canUse(*c, 1 + d * ITIERS), usable[d] += can[d];
            for (int s = 0; s < SL_COUNT; ++s) {
                const float have = fit(*c, s, itemOf(*c, s), qualOf(*c, s));
                float best = 0.f;
                for (int d = 0; d < DO_COUNT; ++d)
                    if (can[d]) best = std::max(best, fit(*c, s, 1 + d * ITIERS + availTier(k, d), Q_COMMON));
                need[s] += !have ? (best > 0.f ? 2 : 0) : best > have * 1.25f; // a bare slot matters more than a better one
            }
        }
        // 1. hand out the stock
        for (size_t si = 0; si < g.stock.size();) {
            const Stock st = g.stock[si];
            Creature* pick = nullptr;
            float gain = 0.f;
            for (Creature* c : people) {
                if (!w.canUse(*c, st.item) || (itemOf(*c, st.slot) && itemCursed(seedOf(*c, st.slot)))) continue;
                const float have = fit(*c, st.slot, itemOf(*c, st.slot), qualOf(*c, st.slot)), now = fit(*c, st.slot, st.item, st.q);
                const float g2 = (now - have) * (c->job == J_SOLDIER ? 1.4f : 1.f); // soldiers, new ones above all, are kitted first
                if (now > have * 1.1f && g2 > gain) gain = g2, pick = c;
            }
            if (!pick) { ++si; continue; }
            const int oldItem = itemOf(*pick, st.slot), oldQ = qualOf(*pick, st.slot);
            const uint16_t oldSeed = seedOf(*pick, st.slot);
            g.stock.erase(g.stock.begin() + long(si));
            if (oldItem && (oldQ >= Q_RARE || itemTier(oldItem) >= 2)) g.stock.push_back({uint8_t(st.slot), uint8_t(oldItem), uint8_t(oldQ), 0, oldSeed, 0}); // a good old piece goes back to the store
            else if (oldItem) ++w.gs.scrapped;
            w.equip(*pick, st.slot, st.item, st.q, st.seed, "Issued from the stores of the workshop to");
            si = 0; // the stock changed: look again
            if (g.stock.size() > 14) break;
        }
        // 1b. the workshop mends worn kit (a little stone each), and sells off surplus stock
        if (g.shops) {
            for (Creature* c : people)
                for (int s = 0; s < SL_COUNT; ++s)
                    if (c->wear[s] && itemOf(*c, s) && v.money >= 0.5f && w.rng.chance(0.3f * float(g.shops))) c->wear[s] = uint8_t(std::max(0, int(c->wear[s]) - 8)), v.money -= 0.25f, ++w.gs.mended; // repairs are paid in coin
            const int cap = 3 + 3 * int(v.books >= 8 || v.arms >= 40); // storage: three of each kind, six with a library's learning or a full armoury
            for (int s = 0; s < SL_COUNT; ++s)
                for (;;) { // too many of one kind on the shelf: the plainest is sold for coin
                    int n = 0;
                    size_t worst = g.stock.size();
                    for (size_t si = 0; si < g.stock.size(); ++si)
                        if (g.stock[si].slot == s && ++n && (worst == g.stock.size() || gearScore(s, g.stock[si].item, g.stock[si].q) < gearScore(s, g.stock[worst].item, g.stock[worst].q))) worst = si;
                    if (n <= cap) break;
                    v.money += 2.f + 2.5f * float(g.stock[worst].q) + 1.5f * float(itemTier(g.stock[worst].item));
                    g.stock.erase(g.stock.begin() + long(worst));
                    ++w.gs.sold;
                }
        }
        // 2. heirlooms of fallen trinket-bearers
        for (size_t hi = 0; hi < w.heirlooms.size(); ++hi) {
            const Heirloom h = w.heirlooms[hi];
            if (h.village != v.id || h.armor < SL_HELM || h.armor >= SL_COUNT || !w.rng.chance(0.3f)) continue;
            for (Creature* c : people)
                if ((c->warfare >= 50 || c->intel >= 60) && w.canUse(*c, h.item) && fit(*c, h.armor, h.item, h.q) > fit(*c, h.armor, itemOf(*c, h.armor), qualOf(*c, h.armor)) * 1.1f) {
                    w.equip(*c, h.armor, h.item, h.q, h.seed, "Passed on to");
                    w.addLog(w.nameOf(*c) + " of " + v.name + " took up " + gearLabel(h.armor, h.item, h.q, h.seed), c->x, c->y);
                    w.heirlooms.erase(w.heirlooms.begin() + long(hi--));
                    break;
                }
        }
        // 3. the foreman fills the queue
        if (g.shop < 0 || g.queue.size() >= 3) continue;
        int slot = -1, most = 0;
        for (int s = 0; s < SL_COUNT; ++s) {
            int queued = 0, stocked = 0;
            for (const Order& o : g.queue) queued += o.slot == s;
            for (const Stock& t : g.stock) stocked += t.slot == s;
            if (need[s] - queued - stocked > most) most = need[s] - queued - stocked, slot = s;
        }
        if (slot < 0) continue;
        float wt[DO_COUNT], tot = 0.f;
        for (int d = 0; d < DO_COUNT; ++d) {
            const int t = availTier(k, d);
            wt[d] = d == DO_MARTIAL ? 1.f : t >= 0 && usable[d] > 0 ? 1.5f * float(t + 1) * (d == DO_TECH && k.focus == 1 ? 1.5f : d == DO_ARCANE && k.focus == 2 ? 1.5f : 1.f) : 0.f;
            tot += wt[d];
        }
        float r = w.rng.range(0.f, tot);
        int doc = 0;
        while (doc < DO_COUNT - 1 && (wt[doc] <= 0.f || r >= wt[doc])) r -= wt[doc], ++doc;
        if (wt[doc] <= 0.f) doc = DO_MARTIAL;
        for (int t = std::max(0, availTier(k, doc)); t >= 0; --t) { // the best tier whose rare metal the village can spare
            const int item = 1 + doc * ITIERS + t;
            if (craftCost(slot, item).rare <= v.rare || t == 0) {
                const uint8_t mat = slot == SL_WEAPON && v.mat[MT_BONE - 1] >= 2.f ? MT_BONE : slot == SL_ARMOR ? (v.mat[MT_SCALES - 1] >= 1.f ? MT_SCALES : v.mat[MT_LEATHER - 1] >= 2.f ? MT_LEATHER : MT_NONE)
                                  : slot == SL_RING && v.mat[MT_GEM - 1] >= 1.f ? MT_GEM : MT_NONE; // bone blades, scale and leather armour, gem rings
                g.queue.push_back({uint8_t(slot), uint8_t(item), mat, 0});
                break;
            }
        }
        if (g.queue.size() == 1) g.started = 0, g.progress = 0;
    }
}

static void lootPickups(World& w) {
    std::unordered_map<int, std::vector<int>> grid; // piles by 4x4 cell
    const int cw = (w.W + 3) / 4;
    for (size_t i = 0; i < w.gs.loot.size(); ++i) grid[(int(w.gs.loot[i].y) / 4) * cw + int(w.gs.loot[i].x) / 4].push_back(int(i));
    for (auto& c : w.cr) {
        if (c.dead || !isFolk(c.kind) || c.age < w.kinds[c.kind].adultAge || c.st[ST_SLEEP] || c.st[ST_STUN]) continue;
        const int cx = int(c.x) / 4, cy = int(c.y) / 4;
        for (int oy = -1; oy <= 1; ++oy)
            for (int ox = -1; ox <= 1; ++ox) {
                auto it = grid.find((cy + oy) * cw + cx + ox);
                if (cx + ox < 0 || cx + ox >= cw || it == grid.end()) continue;
                for (int pi : it->second) {
                    Loot& l = w.gs.loot[size_t(pi)];
                    if (!l.item || (c.x - l.x) * (c.x - l.x) + (c.y - l.y) * (c.y - l.y) > 2.25f || !w.canUse(c, l.item)) continue;
                    const int s = l.slot, oi = itemOf(c, s), oq = qualOf(c, s);
                    const uint16_t os = seedOf(c, s);
                    if ((oi && itemCursed(os)) || fit(c, s, l.item, l.q) <= fit(c, s, oi, oq) * 1.1f) continue;
                    w.equip(c, s, l.item, l.q, l.seed, "Picked up by");
                    ++w.gs.looted;
                    if (l.q >= Q_EPIC) w.addLog(w.nameOf(c) + " picked up " + gearLabel(s, l.item, l.q, l.seed), c.x, c.y);
                    if (oi && (oq >= Q_RARE || itemTier(oi) >= 2)) l.item = uint8_t(oi), l.q = uint8_t(oq), l.seed = os, l.dropped = w.tick; // the old piece is left behind
                    else l.item = 0, oi ? ++w.gs.scrapped : 0;
                }
            }
    }
    std::erase_if(w.gs.loot, [](const Loot& l) { return !l.item; });
}

static void yearlyGear(World& w) {
    // charisma: a ruler's rings and amulets add to the realm's diplomacy
    std::unordered_map<uint32_t, uint16_t> kings;
    for (auto& k : w.kingdoms)
        if (k.alive && k.king) kings[k.king] = k.id;
    for (auto& c : w.cr)
        if (!c.dead && isFolk(c.kind)) {
            auto it = kings.find(c.id);
            if (it != kings.end()) w.kingdoms[it->second - 1].dip = uint8_t(std::clamp(float(c.dip) + w.gearMod(c, GF_CHARM), 0.f, 100.f));
        }
    // piles left alone for six years rust away
    for (auto& l : w.gs.loot)
        if (w.tick - l.dropped > 6 * YEAR) {
            w.noteEvent(l.slot, l.item, l.q, l.seed, "Crumbled to rust where it lay", 3, 0);
            l.item = 0;
        }
    std::erase_if(w.gs.loot, [](const Loot& l) { return !l.item; });
    // caravans: a village with three or more spare items sends one to a friendly village that has none of that sort; a market on either end is needed
    for (auto& a : w.villages) {
        if (!a.alive || a.planned || a.id >= w.gs.vg.size() || w.gs.vg[a.id].stock.size() < 3) continue;
        for (int tries = 0; tries < 6; ++tries) {
            Village& b = w.villages[size_t(w.rng.below(int(w.villages.size())))];
            if (&b == &a || !b.alive || b.planned || b.id >= w.gs.vg.size() || (a.kingdom != b.kingdom && !w.allied(a.kingdom, b.kingdom))) continue;
            if (std::abs(a.x - b.x) + std::abs(a.y - b.y) > 90 || a.d(b.x, b.y) == 0xFFFF) continue;
            int markets = 0;
            for (int i : a.blds) markets += w.bld[i] == B_MARKET;
            for (int i : b.blds) markets += w.bld[i] == B_MARKET;
            auto& from = w.gs.vg[a.id].stock;
            auto& to = w.gs.vg[b.id].stock;
            if (!markets || to.size() >= 6) continue;
            for (size_t i = 0; i < from.size(); ++i) {
                bool has = false;
                for (const Stock& t : to) has |= t.slot == from[i].slot;
                if (has) continue;
                const Stock moved = from[i];
                from.erase(from.begin() + long(i)), to.push_back(moved), ++w.gs.traded;
                const float price = std::min(b.money, 2.f + 1.5f * float(itemTier(moved.item)) + float(moved.q)); // the buyer pays in coin
                a.money += price, b.money -= price;
                if (moved.q >= Q_RARE || w.rng.chance(0.2f)) w.addLog("Caravans from " + a.name + " carried " + gearLabel(moved.slot, moved.item, moved.q, moved.seed) + " to " + b.name, float(b.x), float(b.y));
                if (moved.q >= Q_EPIC) w.noteEvent(moved.slot, moved.item, moved.q, moved.seed, "Carried by caravan from " + a.name + " to " + b.name, 2, 0);
                break;
            }
            break;
        }
    }
}

void World::gearStep() {
    if (gs.vg.size() != villages.size() + 1) gs.vg.resize(villages.size() + 1);
    if (tick % 16 == 11 && !gs.loot.empty()) lootPickups(*this);
    if (tick % 128 == 37) {
        Pass pass;
        villageGear(*this, pass);
    }
    if (tick % YEAR == 5) yearlyGear(*this), econYear();
}

// ---- powers and kit -------------------------------------------------------------------------------------------------------------------------

void World::giveRandomKit(Creature& c) { // loot rain: every slot, any doctrine, mostly ordinary but sometimes epic
    for (int s = 0; s < SL_COUNT; ++s) {
        const int item = 1 + rng.below(DO_COUNT) * ITIERS + rng.below(ITIERS);
        const float roll = rng.range(0.f, 1.f);
        const int q = roll < 0.01f ? Q_LEGEND : roll < 0.07f ? Q_EPIC : roll < 0.2f ? Q_RARE : roll < 0.45f ? Q_FINE : Q_COMMON;
        const uint16_t seed = itemSeed(q);
        if (s == SL_WEAPON) c.rune = 0;
        if (s == SL_ARMOR) c.arune = 0;
        itemRef(c, s) = uint8_t(item), qualRef(c, s) = uint8_t(q), seedRef(c, s) = seed;
        if (q >= Q_EPIC) noteMake(s, item, q, seed, 0, c.village, "Fell from the sky into the hands of " + nameOf(c));
    }
}

void World::gearPower(int p, int cx, int cy, int r) {
    r = std::max(1, r);
    switch (p) {
        case GP_LOOTDROP: // piles of ordinary and fine kit scattered on the ground
            for (int n = 0, tries = 0; n < std::max(4, r * 2) && tries < 400; ++tries) {
                const float x = float(cx) + rng.range(-float(r), float(r)), y = float(cy) + rng.range(-float(r), float(r));
                if (!in(int(x), int(y)) || !passable(kinds[K_HUMAN], x, y)) continue;
                const float roll = rng.range(0.f, 1.f);
                const int q = roll < 0.02f ? Q_EPIC : roll < 0.12f ? Q_RARE : roll < 0.4f ? Q_FINE : Q_COMMON;
                const int s = rng.below(SL_COUNT), item = 1 + rng.below(DO_COUNT) * ITIERS + rng.below(ITIERS);
                const uint16_t seed = itemSeed(q);
                dropLoot(x, y, s, item, q, seed);
                noteEvent(s, item, q, seed, "Fell from the sky", 1, 0);
                ++n;
            }
            addFx(FX_SPARK, float(cx), float(cy), float(r) + 1.f);
            break;
        case GP_RELICRAIN: // a few epic and legendary pieces fall
            for (int n = 0, tries = 0; n < std::max(1, r / 2) && tries < 400; ++tries) {
                const float x = float(cx) + rng.range(-float(r), float(r)), y = float(cy) + rng.range(-float(r), float(r));
                if (!in(int(x), int(y)) || !passable(kinds[K_HUMAN], x, y)) continue;
                const int q = rng.chance(0.3f) ? Q_LEGEND : Q_EPIC, s = rng.below(SL_COUNT), item = 1 + rng.below(DO_COUNT) * ITIERS + 2 + rng.below(3);
                const uint16_t seed = itemSeed(q);
                dropLoot(x, y, s, item, q, seed);
                noteMake(s, item, q, seed, 0, 0, "Fell from the heavens");
                addLog("A relic fell from the sky: " + gearLabel(s, item, q, seed), x, y);
                addFx(FX_SPARK, x, y, 2.f);
                ++n;
            }
            break;
        case GP_FULLKIT: // everyone adult under the brush is kitted out in all six slots, in the best the realm can make
            for (auto& c : cr) {
                if (c.dead || !isFolk(c.kind) || c.age < kinds[c.kind].adultAge || std::hypot(c.x - float(cx), c.y - float(cy)) > float(r)) continue;
                const Kingdom* k = c.village && c.village <= villages.size() ? kingdom(villages[c.village - 1].kingdom) : nullptr;
                int doc = DO_MARTIAL, tier = k ? std::min<int>(ITIERS - 1, k->age) : 1;
                for (int d = DO_COUNT - 1; d > 0 && k; --d)
                    if (availTier(*k, d) >= 0 && canUse(c, 1 + d * ITIERS)) { doc = d, tier = availTier(*k, d); break; }
                for (int s = 0; s < SL_COUNT; ++s) {
                    const int q = rng.chance(0.15f) ? Q_EPIC : rng.chance(0.5f) ? Q_RARE : Q_FINE, item = 1 + doc * ITIERS + tier;
                    const uint16_t seed = itemSeed(q);
                    equip(c, s, item, q, seed, "Issued to");
                }
                addFx(FX_SPARK, c.x, c.y, 0.8f);
            }
            break;
        default: break;
    }
}

bool World::gearValid() const {
    bool ok = gs.vg.size() <= villages.size() + 1;
    const float fw = float(W), fh = float(H);
    for (const Loot& l : gs.loot) ok &= l.slot < SL_COUNT && l.item >= 1 && l.item <= NITEMS && l.q < Q_COUNT && l.x >= 0 && l.y >= 0 && l.x < fw && l.y < fh;
    for (const VGear& g : gs.vg) {
        ok &= g.progress == g.progress && g.started <= 1 && g.queue.size() <= 8 && g.stock.size() <= 40;
        for (const Order& o : g.queue) ok &= o.slot < SL_COUNT && o.item >= 1 && o.item <= NITEMS;
        for (const Stock& s : g.stock) ok &= s.slot < SL_COUNT && s.item >= 1 && s.item <= NITEMS && s.q < Q_COUNT;
    }
    for (const Notable& n : gs.notables) ok &= n.slot < SL_COUNT && n.item >= 1 && n.item <= NITEMS && n.q < Q_COUNT && n.state <= 3 && n.village <= villages.size();
    for (const Heirloom& h : heirlooms) ok &= h.armor < SL_COUNT;
    for (const Creature& c : cr)
        for (int s = 0; s < EXTRA_SLOTS; ++s) ok &= c.gear[s] <= NITEMS && c.gq[s] < Q_COUNT;
    return ok;
}

} // namespace dm

namespace dm {

// Gifts (wiki, Equipment): in a village that reveres its elders the young hand their best weapon to the oldest person when it beats the elder's own.
void World::giftStep() {
    std::vector<Creature*> elder(villages.size() + 1, nullptr), young(villages.size() + 1, nullptr);
    for (Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || !c.village || c.village > villages.size() || c.age < kinds[c.kind].adultAge) continue;
        Creature*& e = elder[c.village];
        if (!e || c.age > e->age) e = &c;
        Creature*& y = young[c.village];
        if (c.weapon && (!y || c.wq > y->wq)) y = &c;
    }
    for (const Village& v : villages) {
        if (!v.alive || v.planned) continue;
        Creature *e = elder[v.id], *y = young[v.id];
        if (!e || !y || e == y || y->age >= e->age || y->wq <= e->wq || (e->weapon && itemCursed(e->wseed)) || itemCursed(y->wseed)) continue; // a curse cannot be gifted
        const bool reveres = v.culture && v.culture <= cultures.size() && (cultures[v.culture - 1].traits >> CI_ELDERREV & 1);
        if (!rng.chance(reveres ? 0.7f : 0.12f)) continue;
        std::swap(e->weapon, y->weapon), std::swap(e->wq, y->wq), std::swap(e->wseed, y->wseed), std::swap(e->rune, y->rune), std::swap(e->wear[SL_WEAPON], y->wear[SL_WEAPON]);
        if (e->wq >= Q_RARE) addLog(nameOf(*y) + " gave " + nameOf(*e) + " " + gearLabel(SL_WEAPON, e->weapon, e->wq, e->wseed, 0) + " out of respect for their years", e->x, e->y);
    }
}

} // namespace dm
