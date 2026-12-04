// The adventure layer: sites (ruins and dungeons with guardians, traps and treasure), hero parties and their quest boards, the Hall of Heroes,
// mystery events and four god powers. The world step calls adventureStep() right after the spatial hash is built, so creature pointers and
// forNear() are valid for the whole call; anything that spawns happens last.
#include <algorithm>
#include <cmath>
#include <unordered_set>

#include "sim/World.hpp"

namespace dm {

const char* const kSiteNames[AS_COUNT] = {"crumbling temple", "barrow mound", "sunken vault", "wizard tower ruin", "cursed shrine", "fallen star"};
const char* const kTrapNames[TP_COUNT] = {"none", "spike pit", "curse glyph", "fire rune", "collapsing roof"};
const char* const kQuestNames[QT_COUNT] = {"Clear a lair", "Slay a beast", "Escort a caravan", "Explore a ruin", "Retrieve a relic"};
const char* const kRankNames[5] = {"Wayfarer", "Delver", "Questor", "Champion", "Legend"};
const char* const kMysteryNames[MY_COUNT] = {"Strange lights", "Fallen star", "Wandering merchant", "Haunted hill", "Buried dungeon"};
const char* mysteryKeyword(int t) {
    static const char* k[MY_COUNT] = {"Strange lights", "star fell", "wandering merchant", "haunted", "buried"};
    return k[std::clamp(t, 0, int(MY_COUNT) - 1)];
}

namespace {
constexpr Kind NONE = K_COUNT;
// Guardians by site type and danger (1-4); only kinds that hunt people, so a ruin is a real fight.
const Kind kGuards[AS_COUNT][5][3] = {
    {{NONE, NONE, NONE}, {K_UNDEAD, K_UNDEAD, NONE}, {K_UNDEAD, K_UNDEAD, K_NECROMANCER}, {K_TROLL, K_UNDEAD, K_UNDEAD}, {K_TROLL, K_TROLL, K_NECROMANCER}},
    {{NONE, NONE, NONE}, {K_UNDEAD, K_UNDEAD, K_UNDEAD}, {K_UNDEAD, K_UNDEAD, K_NECROMANCER}, {K_UNDEAD, K_NECROMANCER, K_TROLL}, {K_DRAKE, K_UNDEAD, K_NECROMANCER}},
    {{NONE, NONE, NONE}, {K_MIMIC, NONE, NONE}, {K_MIMIC, K_MIMIC, NONE}, {K_MIMIC, K_APE, NONE}, {K_MIMIC, K_APE, K_APE}},
    {{NONE, NONE, NONE}, {K_EVILMAGE, NONE, NONE}, {K_EVILMAGE, K_UNDEAD, NONE}, {K_EVILMAGE, K_EVILMAGE, K_NECROMANCER}, {K_EVILMAGE, K_EVILMAGE, K_TROLL}},
    {{NONE, NONE, NONE}, {K_NECROMANCER, K_UNDEAD, NONE}, {K_NECROMANCER, K_UNDEAD, K_UNDEAD}, {K_EVILMAGE, K_NECROMANCER, K_UNDEAD}, {K_EVILMAGE, K_NECROMANCER, K_TROLL}},
    {{NONE, NONE, NONE}, {NONE, NONE, NONE}, {K_BLASTBEETLE, K_BLASTBEETLE, NONE}, {K_BLASTBEETLE, K_BLASTBEETLE, K_BLASTBEETLE}, {K_APE, K_BLASTBEETLE, NONE}},
};
const char* const kClearLore[AS_COUNT] = {"the temple's last keepers lay still", "the barrow's sleepers were laid to rest", "the vault's wardens fell silent",
                                          "the tower's spells went dark", "the shrine's whispering stopped", "the crater's glow faded"};
const char* const kLootLore[AS_COUNT] = {"carried a golden censer from the shattered altar room", "dug a crown from the barrow's deepest chamber", "forced the drowned doors and found the vault dry within",
                                         "pulled a humming tome from the tower's cellar", "broke the shrine's seal and felt a curse settle", "cut a shard of star-iron from the crater"};
const float kNeed[5] = {0.8f, 1.6f, 2.6f, 3.8f, 5.0f}; // party strength a quest of each rank asks for

float sq(float a, float b, float c, float d) { return (a - c) * (a - c) + (b - d) * (b - d); }
bool landOk(int t) { return t != T_DEEP && t != T_WATER && t != T_LAVA && t != T_MOUNTAIN && t != T_SNOW && t != T_WALL && t != T_BLIGHT && t != T_FUNGUS; }

float strength(const Creature& c) { return float(c.warfare) / 100.f + (c.relic ? 0.6f : 0.f) + weaponPower(c.weapon, c.wq) * 0.3f + (c.traits & TR_STRONG ? 0.2f : 0.f); }
} // namespace

std::string siteTitle(const Site& s) {
    static const char* adj[8] = {"Hollow", "Weeping", "Forgotten", "Drowned", "Ashen", "Whispering", "Gilded", "Silent"};
    static const char* noun[AS_COUNT][3] = {{"Temple", "Sanctum", "Chapel"}, {"Barrow", "Mound", "Cairn"}, {"Vault", "Treasury", "Cellar"}, {"Spire", "Tower", "Observatory"}, {"Shrine", "Altar", "Chantry"}, {"Star", "Crater", "Meteorite"}};
    return std::string(adj[s.seed % 8]) + " " + noun[std::min<int>(s.type, AS_COUNT - 1)][(s.seed >> 4) % 3];
}

Site* World::siteAt(int tile) {
    for (Site& s : adv.sites)
        if (s.tile == tile) return &s;
    return nullptr;
}

static Village* nearestVillage(World& w, float x, float y, float maxD = 1e9f) {
    Village* best = nullptr;
    float bd = maxD * maxD;
    for (Village& v : w.villages)
        if (v.alive && !v.planned && sq(float(v.x), float(v.y), x, y) < bd) bd = sq(float(v.x), float(v.y), x, y), best = &v;
    return best;
}

std::string questText(World& w, const Quest& q) {
    std::string where;
    if (q.type == QT_ESCORT) {
        const Village* a = w.village(q.village);
        const Village* b = w.village(q.dest);
        return std::string("Escort a caravan from ") + (a ? a->name : "home") + " to " + (b ? b->name : "a far town");
    }
    if (q.type == QT_SLAY) {
        const Village* n = nearestVillage(w, q.tx, q.ty, 200.f);
        return std::string("Slay the beast near ") + (n ? n->name : "the wilds");
    }
    if (const Site* s = w.siteAt(q.site)) {
        const Village* n = nearestVillage(w, float(s->tile % w.W), float(s->tile / w.W), 200.f);
        static const char* verb[QT_COUNT] = {"Clear the ", "Slay", "Escort", "Explore the ", "Retrieve the relic of the "};
        return std::string(verb[q.type]) + siteTitle(*s) + (n ? " near " + n->name : "");
    }
    return "A site that is no more";
}

// --- sites -----------------------------------------------------------------------------------------------------------------------------------

static int spawnGuards(World& w, Site& s) {
    const int cx = s.tile % w.W, cy = s.tile / w.W;
    int slot = 0, made = 0;
    for (int g = 0; g < 3; ++g) {
        const Kind k = kGuards[s.type][std::min<int>(s.danger, 4)][g];
        if (k == NONE) continue;
        for (int t = 0; t < 30; ++t) {
            Creature* c = w.spawn(k, float(cx) + 0.5f + w.rng.range(-2.5f, 2.5f), float(cy) + 0.5f + w.rng.range(-2.5f, 2.5f));
            if (!c) continue;
            c->traits &= uint16_t(~TR_GENTLE), c->food = 1.f, c->tx = float(cx) + 0.5f, c->ty = float(cy) + 0.5f;
            if (slot < 3) s.guard[slot++] = c->id;
            ++made;
            break;
        }
    }
    if (made) s.state = SS_GUARDED;
    return made;
}

int World::makeSite(int type, int tile, int danger, int flags) {
    if (adv.sites.size() >= 120 || !in(tile % W, tile / W) || bld[tile] || siteAt(tile)) return -1;
    Site s;
    s.tile = tile, s.type = uint8_t(type), s.danger = uint8_t(std::clamp(danger, 0, 4)), s.flags = uint8_t(flags), s.seed = uint16_t(rng.below(65536)), s.born = tick, s.state = SS_CLEARED;
    s.trap = s.danger > 0 && type != AS_STAR ? uint8_t(type == AS_CURSED ? TP_CURSE : type == AS_WIZARD ? TP_FIRE : 1 + rng.below(TP_COUNT - 1)) : 0;
    const int d = s.danger;
    s.metalN = uint8_t(2 + 2 * d);
    switch (type) {
        case AS_TEMPLE: s.loot = LT_METAL | LT_BOOK | (d >= 2 && rng.chance(0.4f) ? LT_RELIC : 0), s.metalKind = uint8_t(1 + rng.below(2)); break;
        case AS_BARROW: s.loot = LT_METAL | (rng.chance(0.25f * float(d)) ? LT_ARMS : 0) | (rng.chance(0.3f) ? LT_STORES : 0), s.metalKind = uint8_t(rng.chance(0.5f) ? 1 : 2); break;
        case AS_VAULT: s.loot = LT_METAL | LT_STORES | (rng.chance(0.5f) ? LT_BOOK : 0) | (d >= 3 ? LT_ARMS : 0), s.metalKind = uint8_t(d >= 2 ? 3 : 1); break;
        case AS_WIZARD: s.loot = LT_BOOK | LT_METAL | (d >= 2 && rng.chance(0.5f) ? LT_RELIC : 0), s.metalKind = 3; break;
        case AS_CURSED: s.loot = LT_RELIC | LT_METAL, s.metalKind = 4; break;
        default: s.loot = LT_METAL | (d >= 1 ? LT_RELIC : 0), s.metalKind = 4; break; // the star's shard
    }
    if (d == 0) s.loot &= uint8_t(LT_METAL | LT_BOOK | LT_STORES), s.metalN = 2;
    bld[tile] = uint8_t(B_ADV0 + type), veg[tile] = 0, fire[tile] = 0;
    spawnGuards(*this, s);
    adv.sites.push_back(s);
    return int(adv.sites.size()) - 1;
}

static const char* relicName(World& w, bool cursed) {
    static const char* pre[] = {"Ember", "Dawn", "Storm", "Grave", "Iron", "Silver", "Wolf", "Night", "Sun", "Frost"};
    static const char* post[] = {"fang", "blade", "brand", "bane", "spear", "edge", "song", "ward"};
    static const char* cpre[] = {"Gloom", "Wail", "Hollow", "Dusk", "Rot", "Sorrow"};
    static std::string n;
    n = std::string(cursed ? cpre[w.rng.below(6)] : pre[w.rng.below(10)]) + post[w.rng.below(8)];
    return n.c_str();
}

// A legendary weapon of the highest tier the person's realm can make (martial by age, technology, sorcery).
static void legendKit(World& w, Creature& c, bool armor) {
    const Kingdom* k = w.kingdom(w.kingdomOf(c));
    int doc = DO_MARTIAL, tier = k ? std::min<int>(ITIERS - 1, k->age) : 0;
    if (k && k->arcana && w.rng.chance(0.4f)) doc = DO_ARCANE, tier = std::min(ITIERS - 1, k->arcana - 1);
    else if (k && k->tech && w.rng.chance(0.5f)) doc = DO_TECH, tier = std::min(ITIERS - 1, k->tech - 1);
    (armor ? c.armor : c.weapon) = uint8_t(1 + doc * ITIERS + tier), (armor ? c.aq : c.wq) = Q_LEGEND, (armor ? c.aseed : c.wseed) = uint16_t(w.rng.below(4096));
}

static Hero& heroOf(World& w, const Creature& c) { // the Hall's entry for a person, made if new
    Adventure& A = w.adv;
    if (A.hmap.size() != A.heroes.size()) {
        A.hmap.clear();
        for (size_t i = 0; i < A.heroes.size(); ++i) A.hmap[A.heroes[i].id] = int(i);
    }
    if (auto it = A.hmap.find(c.id); it != A.hmap.end()) return A.heroes[size_t(it->second)];
    if (A.heroes.size() >= 240) { // the Hall is full: the least famous of the fallen make room
        auto worst = A.heroes.end();
        for (auto it = A.heroes.begin(); it != A.heroes.end(); ++it)
            if (it->fallen && (worst == A.heroes.end() || it->fame < worst->fame)) worst = it;
        A.heroes.erase(worst == A.heroes.end() ? A.heroes.begin() : worst);
        A.hmap.clear();
        for (size_t i = 0; i < A.heroes.size(); ++i) A.hmap[A.heroes[i].id] = int(i);
    }
    Hero h;
    h.id = c.id, h.cult = c.cult, h.village = c.village, h.kingdom = w.kingdomOf(c), h.kind = c.kind, h.since = w.tick, h.kills0 = c.kills, h.fame = c.relic ? 15 : 5;
    A.heroes.push_back(h);
    A.hmap[h.id] = int(A.heroes.size()) - 1;
    return A.heroes.back();
}

// The treasure of a cleared site goes to the village of whoever takes it.
static void claimSite(World& w, Site& s, Creature& c) {
    Village* v = w.village(c.village);
    if (!v) v = nearestVillage(w, c.x, c.y, 60.f);
    if (!v) return;
    const float x = float(s.tile % w.W), y = float(s.tile / w.W);
    const std::string who = w.nameOf(c) + " of " + v->name;
    std::string got;
    auto add = [&](const std::string& t) { got += (got.empty() ? "" : ", ") + t; };
    if (s.loot & LT_METAL) {
        static const char* mn[] = {"", "gold", "silver", "mythril", "adamantine"};
        const int mk = std::clamp<int>(s.metalKind, 1, 4);
        v->metal[mk - 1] = uint16_t(std::min(60000, v->metal[mk - 1] + s.metalN)), v->rare += World::oreValue(mk, v->kind) * float(s.metalN);
        add(std::to_string(s.metalN) + " " + mn[mk]);
    }
    if (s.loot & LT_STORES) v->food += 15.f + 10.f * float(s.danger), v->stone += 20.f, v->wood += 10.f, add("stores of grain and stone");
    if (s.loot & LT_BOOK) {
        w.writeBook(*v, s.type == AS_WIZARD ? BKT_ARCANE : s.type == AS_TEMPLE ? BKT_FAITH : BKT_HISTORY);
        if (!w.books.empty()) w.books.back().title = "Codex of the " + siteTitle(s);
        add("a book");
    }
    if (s.loot & LT_RELIC) {
        w.relics.push_back(relicName(w, s.type == AS_CURSED || (s.flags & SF_CURSED)));
        const std::string rn = w.relics.back();
        if (!c.relic) c.relic = uint16_t(w.relics.size());
        else v->loyalty = std::min(100.f, v->loyalty + 5.f);
        add("the relic " + rn);
    }
    if (s.loot & LT_ARMS) {
        legendKit(w, c, w.rng.chance(0.4f));
        add(itemLabel(c.weapon, c.wq, c.wseed, false));
    }
    if ((s.flags & SF_CURSED) || s.type == AS_CURSED) c.st[ST_CURSE] = 1800, add("a curse that followed them home");
    s.state = SS_LOOTED, s.claimer = c.id, s.claimVillage = v->id, s.closed = w.tick, s.loot = 0;
    if (Kingdom* k = w.kingdom(v->kingdom)) k->lore += 30.f * float(s.danger + 1);
    v->loyalty = std::min(100.f, v->loyalty + 2.f);
    w.addFx(FX_SPARK, x + 0.5f, y + 0.5f, 2.f);
    w.addLog(who + " " + kLootLore[s.type] + " (" + siteTitle(s) + ")" + (got.empty() ? "" : ": " + got), x, y);
    if (c.relic || c.warfare >= 65) {
        Hero& h = heroOf(w, c);
        h.fame = uint16_t(std::min(60000, h.fame + 10 * (s.danger + 1)));
    }
}

static void springTrap(World& w, Site& s, Creature& c) {
    s.flags |= SF_SPRUNG;
    const float x = float(s.tile % w.W) + 0.5f, y = float(s.tile / w.W) + 0.5f;
    if (w.rng.below(100) < unsigned(c.intel) * 6 / 10) {
        w.addLog(w.nameOf(c) + " disarmed a " + kTrapNames[s.trap] + " in the " + siteTitle(s), x, y);
        return;
    }
    const float mh = w.maxHp(c);
    switch (s.trap) {
        case TP_SPIKES: w.hurt(c, mh * 0.3f); break;
        case TP_CURSE: c.st[ST_CURSE] = 900; w.hurt(c, mh * 0.1f); break;
        case TP_FIRE: c.st[ST_BURN] = 240; w.hurt(c, mh * 0.15f); w.ignite(int(x), int(y)); break;
        default: c.st[ST_STUN] = 90; w.hurt(c, mh * 0.2f); w.addFx(FX_DUST, x, y, 2.f); break;
    }
    w.addFx(FX_HIT, c.x, c.y, 0);
    if (w.rng.chance(0.6f)) w.addLog(w.nameOf(c) + " sprang a " + kTrapNames[s.trap] + " in the " + siteTitle(s), x, y);
}

// --- hero parties and quests ---------------------------------------------------------------------------------------------------------------

namespace {
Quest* questById(Adventure& a, uint32_t id) {
    for (Quest& q : a.quests)
        if (q.id == id) return &q;
    return nullptr;
}
bool eligible(World& w, const Creature& c) {
    if (c.dead || !isFolk(c.kind) || !c.village || c.age < w.kinds[c.kind].adultAge || c.frozen || c.st[ST_OUTLAW] || c.sail || c.hp < w.maxHp(c) * 0.6f) return false;
    if (!(c.relic || c.warfare >= 65) || w.adv.pmap.count(c.id)) return false;
    const Village* v = w.village(c.village);
    return v && !v->planned && !v->attack;
}
bool walkable(const Village& v, int x, int y) { // can people of this village walk there? (its distance field stops at walls, water and mountains)
    for (int d = 0; d < 5; ++d)
        if (v.d(x + (d == 1) - (d == 2), y + (d == 3) - (d == 4)) != 0xFFFF) return true;
    return false;
}
bool targeted(const Adventure& a, int site, uint32_t target) {
    for (const Quest& q : a.quests)
        if (q.state <= QS_ACTIVE && ((site >= 0 && q.site == site) || (target && q.target == target))) return true;
    return false;
}
} // namespace

static void closeQuest(World& w, Quest& q, uint8_t state) {
    q.state = state, q.closed = w.tick;
    if (state == QS_FAILED) ++w.adv.failed;
}

static void endParty(World& w, Party& p) {
    w.adv.fields.erase(p.id);
    for (uint32_t id : p.member) w.adv.pmap.erase(id);
    p.state = PS_ENDED;
}

static void reward(World& w, Party& p, Quest& q, std::unordered_map<uint32_t, Creature*>& L) {
    Village* hv = w.village(p.village);
    Kingdom* k = w.kingdom(p.kingdom);
    const int r = q.rank;
    if (k) k->lore += 40.f * float(r + 1);
    if (hv) hv->food += 6.f * float(r + 1), hv->stone += 5.f * float(r + 1), hv->loyalty = std::min(100.f, hv->loyalty + 2.f + 2.f * float(r)), hv->rare += 0.5f * float(r + (q.type == QT_RELIC));
    int n = 0;
    Creature* lead = nullptr;
    for (uint32_t id : p.member) {
        auto it = L.find(id);
        if (!id || it == L.end()) continue;
        Creature& c = *it->second;
        Hero& h = heroOf(w, c);
        h.fame = uint16_t(std::min(60000, h.fame + 25 * (r + 1))), ++h.quests;
        c.warfare = uint8_t(std::min(100, c.warfare + 2)), c.joy = 100;
        if (!lead) lead = &c;
        ++n;
    }
    ++w.adv.done;
    if (lead) w.addLog(w.nameOf(*lead) + (n > 1 ? " and " + std::to_string(n - 1) + (n > 2 ? " companions" : " companion") : std::string()) + " of " + (hv ? hv->name : std::string("home")) + " fulfilled the expedition: " + questText(w, q), q.tx, q.ty);
}

static void leaderFailed(World& w, Party& p, Quest& q, const std::string& why) {
    w.addLog("The expedition from " + (w.village(p.village) ? w.village(p.village)->name : std::string("home")) + " failed (" + questText(w, q) + "): " + why, q.tx, q.ty);
    closeQuest(w, q, QS_FAILED);
}

// Every 16 ticks: heroes' fame, guardians kept to their posts and the fallen noticed, parties advance, merchants arrive.
static void trackStep(World& w) {
    Adventure& A = w.adv;
    std::unordered_set<uint32_t> want;
    for (const Hero& h : A.heroes) if (!h.fallen) want.insert(h.id);
    for (const Site& s : A.sites) for (uint32_t g : s.guard) if (g) want.insert(g);
    for (const Party& p : A.parties) for (uint32_t m : p.member) if (m) want.insert(m);
    for (const Wanderer& m : A.wanderers) want.insert(m.id);
    for (const Quest& q : A.quests) if (q.state == QS_ACTIVE && q.type == QT_SLAY) want.insert(q.target);
    std::unordered_map<uint32_t, Creature*> L;
    if (!want.empty())
        for (Creature& c : w.cr) if (!c.dead && want.count(c.id)) L[c.id] = &c;

    // heroes: fame from kills, rank-ups, and the fallen
    for (Hero& h : A.heroes) {
        if (h.fallen) continue;
        auto it = L.find(h.id);
        if (it == L.end()) {
            h.fallen = 1, h.died = w.tick, ++A.fallen;
            const Village* hv = w.village(h.village);
            if (h.fame >= 40 || h.cause) w.addLog(w.nameFor(h.id, h.kind, h.cult) + " of " + (hv ? hv->name : std::string("far lands")) + ", " + kRankNames[h.rank] + ", " + (h.cause ? std::string("fell on an expedition (") + kQuestNames[h.cause - 1] + ")" : std::string("died")) + "; the Hall of Heroes keeps the name", float(hv ? hv->x : 0), float(hv ? hv->y : 0));
            continue;
        }
        Creature& c = *it->second;
        h.village = c.village ? c.village : h.village, h.kingdom = w.kingdomOf(c) ? w.kingdomOf(c) : h.kingdom;
        const uint16_t sl = uint16_t(c.kills - h.kills0);
        if (sl > h.slain) h.fame = uint16_t(std::min(60000, h.fame + 3 * (sl - h.slain))), h.slain = sl;
        const uint8_t rk = uint8_t(rankForFame(h.fame));
        if (rk > h.rank) {
            h.rank = rk;
            w.addLog(w.nameOf(c) + " of " + (w.village(c.village) ? w.village(c.village)->name : std::string("the wilds")) + " rose to the rank of " + kRankNames[rk], c.x, c.y);
        }
    }
    // guardians: kept to their post, and the site is cleared when the last one falls
    for (Site& s : A.sites) {
        if (s.state != SS_GUARDED) continue;
        const float cx = float(s.tile % w.W) + 0.5f, cy = float(s.tile / w.W) + 0.5f;
        int alive = 0;
        for (uint32_t& g : s.guard) {
            if (!g) continue;
            auto it = L.find(g);
            if (it == L.end()) { g = 0; continue; }
            ++alive;
            Creature& c = *it->second;
            c.food = 1.f; // keepers do not starve
            if (sq(c.x, c.y, cx, cy) > 49.f && !c.bound) c.tx = cx + w.rng.range(-1.5f, 1.5f), c.ty = cy + w.rng.range(-1.5f, 1.5f), c.follow = 0;
        }
        if (!alive) {
            s.state = SS_CLEARED;
            w.addLog(std::string("The guardians of the ") + siteTitle(s) + " fell: " + kClearLore[s.type], cx, cy);
        }
    }
    // parties
    for (Party& p : A.parties) {
        if (p.state == PS_ENDED) continue;
        Quest* q = questById(A, p.quest);
        if (!q) { endParty(w, p); continue; }
        int alive = 0;
        Creature* lead = nullptr;
        for (uint32_t& m : p.member) {
            if (!m) continue;
            auto it = L.find(m);
            if (it == L.end()) { // fell: the Hall records it
                if (auto hi = A.hmap.find(m); hi != A.hmap.end()) A.heroes[size_t(hi->second)].cause = uint8_t(1 + q->type);
                A.pmap.erase(m), m = 0;
                continue;
            }
            ++alive;
            if (!lead) lead = it->second;
        }
        const Village* hv = w.village(p.village);
        if (!alive) {
            if (q->state == QS_ACTIVE) leaderFailed(w, p, *q, "none came back");
            endParty(w, p);
            continue;
        }
        if (q->state == QS_ACTIVE && p.state != PS_RETURN) {
            if (p.state == PS_GATHER) {
                bool all = hv != nullptr;
                for (uint32_t m : p.member)
                    if (m && all) all = sq(L[m]->x, L[m]->y, float(hv->x), float(hv->y)) < 49.f;
                if (all || w.tick - p.since > 400) {
                    p.state = PS_MARCH, p.since = w.tick, p.lastX = lead->x, p.lastY = lead->y;
                    w.addLog(w.nameOf(*lead) + (alive > 1 ? " and " + std::to_string(alive - 1) + (alive > 2 ? " companions" : " companion") : std::string(" alone")) + " set out from " + (hv ? hv->name : std::string("home")) + ": " + questText(w, *q), lead->x, lead->y);
                }
            }
            if (p.state == PS_MARCH) {
                bool done = false, voided = false;
                std::string why;
                if (q->type == QT_SLAY) {
                    auto it = L.find(q->target);
                    if (it != L.end()) q->tx = it->second->x, q->ty = it->second->y;
                    else if (sq(lead->x, lead->y, q->tx, q->ty) < 625.f) done = true;
                    else voided = true, why = "another hand slew it";
                } else if (q->type == QT_ESCORT) {
                    const Village* d = w.village(q->dest);
                    if (!d) voided = true, why = "the destination was lost";
                    else if (sq(lead->x, lead->y, float(d->x), float(d->y)) < 16.f) {
                        done = true;
                        Village* dv = w.village(q->dest);
                        if (hv) w.village(p.village)->food -= 4.f, w.village(p.village)->rare += 1.f;
                        dv->food += 12.f, dv->rare += 1.f, dv->loyalty = std::min(100.f, dv->loyalty + 2.f);
                    }
                } else if (Site* s = w.siteAt(q->site)) {
                    if (q->type == QT_CLEAR) done = s->state != SS_GUARDED && sq(lead->x, lead->y, float(s->tile % w.W), float(s->tile / w.W)) < 900.f;
                    else if (s->state == SS_LOOTED) { done = s->claimVillage == p.village; voided = !done, why = "others reached the treasure first"; }
                } else voided = true, why = "the place was swallowed by the land";
                if (done) reward(w, p, *q, L), closeQuest(w, *q, QS_DONE), p.state = PS_RETURN, p.since = w.tick;
                else if (voided) leaderFailed(w, p, *q, why), p.state = PS_RETURN, p.since = w.tick;
                else if (w.tick - p.formed > 6 * YEAR) leaderFailed(w, p, *q, "the years ran out"), p.state = PS_RETURN, p.since = w.tick;
                else {
                    p.tx = q->tx, p.ty = q->ty;
                    if (w.tick - p.since >= 160 && w.tick % 160 < 16) { // is the leader getting anywhere?
                        if (sq(lead->x, lead->y, p.lastX, p.lastY) < 0.5f) {
                            if (++p.detours > 10) leaderFailed(w, p, *q, "they lost their way in the wilds"), p.state = PS_RETURN, p.since = w.tick;
                            else {
                                const float a = std::atan2(p.ty - lead->y, p.tx - lead->x) + (w.rng.chance(0.5f) ? 1.f : -1.f) * w.rng.range(1.0f, 2.2f);
                                p.wx = std::clamp(lead->x + std::cos(a) * 10.f, 1.f, float(w.W) - 2.f), p.wy = std::clamp(lead->y + std::sin(a) * 10.f, 1.f, float(w.H) - 2.f), p.detourUntil = w.tick + 240;
                            }
                        }
                        p.lastX = lead->x, p.lastY = lead->y;
                    }
                }
            }
        } else if (p.state == PS_MARCH || p.state == PS_GATHER) p.state = PS_RETURN, p.since = w.tick; // the quest was closed from outside
        if (p.state == PS_RETURN) {
            const bool home = !hv || sq(lead->x, lead->y, float(hv->x), float(hv->y)) < 36.f;
            if (home || w.tick - p.since > 3 * YEAR) endParty(w, p);
        }
    }
    // wandering merchants
    for (size_t i = 0; i < A.wanderers.size();) {
        Wanderer& m = A.wanderers[i];
        auto it = L.find(m.id);
        Village* dv = w.village(m.dest);
        bool gone = false;
        if (it == L.end()) {
            if (w.rng.chance(0.6f)) w.addLog("The wandering merchant never reached " + (dv ? dv->name : std::string("the town")), 0, 0);
            gone = true;
        } else if (!dv || w.tick > m.until) {
            gone = true;
            A.pmap.erase(m.id);
        } else if (sq(it->second->x, it->second->y, float(dv->x), float(dv->y)) < 12.f) {
            Creature& c = *it->second;
            dv->rare += 3.f, dv->arms = std::min(60.f, dv->arms + 8.f), dv->food += 10.f, dv->loyalty = std::min(100.f, dv->loyalty + 3.f);
            w.writeBook(*dv, BKT_SEA);
            w.addLog("The wandering merchant " + w.nameOf(c) + " sold rare goods and a book in " + dv->name, c.x, c.y);
            c.village = dv->id, c.job = J_HOME, A.pmap.erase(m.id);
            gone = true;
        }
        if (gone) A.wanderers.erase(A.wanderers.begin() + long(i));
        else ++i;
    }
    std::erase_if(A.parties, [](const Party& p) { return p.state == PS_ENDED; });
}

// Traps spring and treasure is taken by whoever walks up to a cleared site.
static void siteContacts(World& w) {
    for (Site& s : w.adv.sites) {
        if (s.state == SS_LOOTED) continue;
        if (!w.in(s.tile % w.W, s.tile / w.W)) continue;
        const float x = float(s.tile % w.W) + 0.5f, y = float(s.tile / w.W) + 0.5f;
        Creature* who = nullptr;
        w.forNear(x, y, 2.6f, [&](Creature& c) {
            if (c.dead || !isFolk(c.kind) || c.st[ST_OUTLAW] || c.age < w.kinds[c.kind].adultAge || sq(c.x, c.y, x, y) > 6.76f) return;
            if (!who || strength(c) > strength(*who)) who = &c;
        });
        if (!who) continue;
        if (s.trap && !(s.flags & SF_SPRUNG) && sq(who->x, who->y, x, y) < 2.4f) springTrap(w, s, *who);
        if (s.state == SS_CLEARED && who->hp > 0) claimSite(w, s, *who);
    }
}

// Every 128 ticks: each realm with heroes posts quests to its board, and idle heroes band together to take them.
static void questPass(World& w) {
    Adventure& A = w.adv;
    while (A.quests.size() > 160) { // the board keeps the recent past
        auto it = std::find_if(A.quests.begin(), A.quests.end(), [](const Quest& q) { return q.state >= QS_DONE; });
        if (it == A.quests.end()) break;
        A.quests.erase(it);
    }
    std::vector<std::vector<Creature*>> by(w.kingdoms.size() + 1);
    for (Creature& c : w.cr)
        if (eligible(w, c)) by[w.kingdomOf(c)].push_back(&c);
    for (Quest& q : A.quests) // an unclaimed notice fades after six years
        if (q.state == QS_OPEN && w.tick - q.posted > 6 * YEAR) closeQuest(w, q, QS_FAILED), --A.failed;
    for (Kingdom& k : w.kingdoms) {
        auto& heroes = by[k.id];
        if (!k.alive || heroes.empty()) continue;
        { // strength is computed once per hero: a comparator that recomputes floats can disagree with itself (FMA contraction) and make std::sort run off the array
            std::vector<std::pair<float, Creature*>> ranked;
            for (Creature* c : heroes) ranked.push_back({strength(*c), c});
            std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first > b.first || (a.first == b.first && a.second->id < b.second->id); });
            for (size_t i = 0; i < heroes.size(); ++i) heroes[i] = ranked[i].second;
        }
        float top = 0;
        for (size_t i = 0; i < heroes.size() && i < 4; ++i) top += strength(*heroes[i]);
        int maxRank = 0;
        while (maxRank < 4 && top >= kNeed[maxRank + 1]) ++maxRank;
        int open = 0;
        for (const Quest& q : A.quests) open += q.kingdom == k.id && q.state == QS_OPEN;
        if (open < 3 && cataRand(uint32_t(w.seed), uint32_t(w.tick), k.id) < 0.55f) { // post one (the roll does not touch the world's random stream: a world with no heroes plays as before)
            const Village* base = w.village(heroes[0]->village);
            Quest q;
            q.id = A.nextQuest, q.kingdom = k.id, q.village = base ? base->id : 0, q.posted = w.tick, q.site = -1;
            const float bx = float(base ? base->x : 0), by_ = float(base ? base->y : 0);
            // a site within reach, nearest first
            const Site* bs = nullptr;
            float bd = 90.f * 90.f;
            for (const Site& s : A.sites) {
                if (s.state == SS_LOOTED || s.danger > maxRank || targeted(A, s.tile, 0) || !base || !walkable(*base, s.tile % w.W, s.tile / w.W)) continue;
                const float d = sq(float(s.tile % w.W), float(s.tile / w.W), bx, by_);
                if (d < bd) bd = d, bs = &s;
            }
            // a beast to slay
            Creature* beast = nullptr;
            float hd = 80.f * 80.f;
            for (Creature& c : w.cr) {
                static const uint64_t bosses = (1ull << K_TROLL) | (1ull << K_DRAGON) | (1ull << K_APE) | (1ull << K_BANDITLORD) | (1ull << K_FROSTWYRM) | (1ull << K_DUNEWYRM) | (1ull << K_DRAKE) | (1ull << K_NECROMANCER) | (1ull << K_EVILMAGE) | (1ull << K_LEECH);
                if (c.dead || !(c.kind < 64 && (bosses >> c.kind & 1)) || c.bound || targeted(A, -1, c.id)) continue;
                const float d = sq(c.x, c.y, bx, by_);
                if (d < hd && base && walkable(*base, int(c.x), int(c.y))) hd = d, beast = &c;
            }
            const int roll = w.rng.below(10);
            if (bs && (roll < 5 || !beast)) {
                q.site = bs->tile, q.rank = bs->danger, q.tx = float(bs->tile % w.W) + 0.5f, q.ty = float(bs->tile / w.W) + 0.5f;
                q.type = (bs->loot & LT_RELIC) ? QT_RELIC : bs->state == SS_GUARDED ? QT_CLEAR : QT_EXPLORE;
            } else if (beast) {
                const float pw = w.kinds[beast->kind].maxHp * w.kinds[beast->kind].attack;
                q.type = QT_SLAY, q.target = beast->id, q.tx = beast->x, q.ty = beast->y, q.rank = uint8_t(std::clamp(int(std::log2(std::max(1.f, pw / 60.f))), 1, 4));
                if (q.rank > maxRank) q.type = 255;
            } else if (base && roll >= 8) { // a caravan to see safely to a friendly town
                const Village* dest = nullptr;
                float dd = 0;
                for (const Village& v : w.villages) {
                    if (!v.alive || v.planned || v.id == base->id || !(v.kingdom == k.id || w.allied(k.id, v.kingdom))) continue;
                    const float d = std::sqrt(sq(float(v.x), float(v.y), bx, by_));
                    if (d >= 20.f && d <= 85.f && base->d(v.x, v.y) != 0xFFFF && d > dd) dd = d, dest = &v;
                }
                if (dest) q.type = QT_ESCORT, q.dest = dest->id, q.tx = float(dest->x), q.ty = float(dest->y), q.rank = dd > 55.f ? 2 : 1;
                else q.type = 255;
            } else q.type = 255;
            if (q.type != 255) A.quests.push_back(q), ++A.nextQuest;
        }
        // form parties for open quests
        for (Quest& q : A.quests) {
            if (q.kingdom != k.id || q.state != QS_OPEN) continue;
            const Village* hv = w.village(q.village);
            if (!hv) { closeQuest(w, q, QS_FAILED), --A.failed; continue; }
            std::vector<Creature*> pool;
            for (Creature* c : heroes)
                if (!A.pmap.count(c->id) && !c->dead && (c->village == hv->id || sq(c->x, c->y, float(hv->x), float(hv->y)) < 1600.f)) pool.push_back(c);
            if (pool.empty() || A.parties.size() >= 60) continue;
            float pw = 0;
            std::vector<Creature*> team;
            for (Creature* c : pool) if (team.size() < 4) team.push_back(c), pw += strength(*c);
            if (pw < kNeed[q.rank]) continue;
            Party p;
            p.id = A.nextParty++, p.kingdom = k.id, p.village = hv->id, p.quest = q.id, p.n = uint8_t(team.size()), p.state = PS_GATHER, p.formed = p.since = w.tick, p.tx = q.tx, p.ty = q.ty;
            for (size_t i = 0; i < team.size(); ++i) {
                p.member[i] = team[i]->id, A.pmap[team[i]->id] = p.id;
                heroOf(w, *team[i]);
            }
            q.state = QS_ACTIVE, q.party = p.id;
            A.parties.push_back(p);
        }
    }
}

// --- mysteries --------------------------------------------------------------------------------------------------------------------------------

static int wildSpot(World& w, float minD, float maxD, int wantTile = -1) {
    for (int t = 0; t < 300; ++t) {
        const int x = 3 + w.rng.below(std::max(1, w.W - 6)), y = 3 + w.rng.below(std::max(1, w.H - 6)), i = w.idx(x, y);
        if (!landOk(w.tile[i]) || w.bld[i] || w.own[i] || w.ore[i] || w.road[i] || (wantTile >= 0 && w.tile[i] != wantTile && t < 250)) continue;
        bool ok = true;
        for (const Site& s : w.adv.sites) ok &= sq(float(s.tile % w.W), float(s.tile / w.W), float(x), float(y)) > 100.f;
        if (!ok) continue;
        if (const Village* v = nearestVillage(w, float(x), float(y))) {
            const float d = std::sqrt(sq(float(v->x), float(v->y), float(x), float(y)));
            if (d < minD || d > maxD) continue;
        }
        return i;
    }
    return -1;
}

void World::mystery(int which, float fx, float fy) {
    which = std::clamp(which, 0, int(MY_COUNT) - 1);
    int spot = fx >= 0 && in(int(fx), int(fy)) ? idx(int(fx), int(fy)) : which == MY_HAUNT ? wildSpot(*this, 20.f, 75.f, T_HILL) : wildSpot(*this, 18.f, 70.f);
    if (spot < 0) return;
    if (bld[spot] || siteAt(spot)) { // a given spot is taken: use the free tile beside it
        spot = -1;
        for (int d = 1; d < 4 && spot < 0; ++d)
            for (int oy = -d; oy <= d && spot < 0; ++oy)
                for (int ox = -d; ox <= d; ++ox) {
                    const int x = int(fx) + ox, y = int(fy) + oy;
                    if (in(x, y) && !bld[idx(x, y)] && landOk(tile[idx(x, y)]) && !own[idx(x, y)]) { spot = idx(x, y); break; }
                }
        if (spot < 0) return;
    }
    const float x = float(spot % W) + 0.5f, y = float(spot / W) + 0.5f;
    Village* near = nearestVillage(*this, x, y);
    const std::string where = near ? " near " + near->name : std::string(" in the wilds");
    MysteryRec rec;
    rec.tick = tick, rec.x = x, rec.y = y, rec.type = uint8_t(which);
    switch (which) {
        case MY_LIGHTS: {
            const int type = rng.chance(0.5f) ? AS_TEMPLE : AS_WIZARD;
            if (makeSite(type, spot, rng.below(2)) < 0) return;
            forNear(x, y, 14.f, [&](Creature& c) { if (!c.dead && isFolk(c.kind)) c.st[ST_INSPIRED] = std::max<uint16_t>(c.st[ST_INSPIRED], 600); });
            addLog("Strange lights hung over the land" + where + ": beneath them lay a " + kSiteNames[type], x, y);
            break;
        }
        case MY_STAR: {
            if (makeSite(AS_STAR, spot, rng.below(3)) < 0) return;
            for (int n = 0; n < 4; ++n) {
                const int ox = int(x) + rng.below(5) - 2, oy = int(y) + rng.below(5) - 2;
                if (in(ox, oy) && landOk(tile[idx(ox, oy)]) && !bld[idx(ox, oy)] && !own[idx(ox, oy)]) ore[idx(ox, oy)] = uint8_t(rng.chance(0.5f) ? 4 : 3);
            }
            addFx(FX_BLAST, x, y, 3.f);
            addLog("A star fell" + where + ": its crater glitters with a strange metal", x, y);
            break;
        }
        case MY_MERCHANT: {
            if (!near) return;
            Creature* c = spawn(Kind(near->kind), x, y);
            if (!c) return;
            c->village = 0, c->follow = 0, c->weapon = c->armor = 0, c->tx = float(near->x), c->ty = float(near->y);
            adv.wanderers.push_back({c->id, near->id, 0, 0, tick + 3 * YEAR});
            adv.pmap[c->id] = kMerchantTag;
            addLog("A wandering merchant, " + nameOf(*c) + ", was seen on the road to " + near->name, x, y);
            break;
        }
        case MY_HAUNT: {
            if (makeSite(AS_BARROW, spot, 2, SF_HAUNTED) < 0) return;
            for (int oy = -2; oy <= 2; ++oy)
                for (int ox = -2; ox <= 2; ++ox) {
                    const int px = int(x) + ox, py = int(y) + oy;
                    if (in(px, py) && ox * ox + oy * oy <= 5 && (ox || oy) && !bld[idx(px, py)] && !own[idx(px, py)] && landOk(tile[idx(px, py)]) && rng.chance(0.6f)) tile[idx(px, py)] = T_BLIGHT, veg[idx(px, py)] = 0;
                }
            addLog("The dead walk on the haunted hill" + where + ": a barrow mound stands in the mist", x, y);
            break;
        }
        default: {
            const int type = rng.chance(0.5f) ? AS_VAULT : rng.chance(0.5f) ? AS_TEMPLE : AS_WIZARD;
            if (makeSite(type, spot, 2 + rng.below(2)) < 0) return;
            addFx(FX_DUST, x, y, 3.f);
            addLog(std::string("The ground split") + where + " and a buried " + kSiteNames[type] + " lay open", x, y);
            break;
        }
    }
    adv.mysteries.push_back(rec);
    if (adv.mysteries.size() > 40) adv.mysteries.erase(adv.mysteries.begin());
    adv.lastMystery = tick;
}

// --- driver ---------------------------------------------------------------------------------------------------------------------------------

void World::adventureStep() {
    if (!adv.known) {
        adv.known = true, adv.pmap.clear(), adv.hmap.clear();
        for (const Party& p : adv.parties) for (uint32_t m : p.member) if (m) adv.pmap[m] = p.id;
        for (const Wanderer& m : adv.wanderers) adv.pmap[m.id] = kMerchantTag;
        for (size_t i = 0; i < adv.heroes.size(); ++i) adv.hmap[adv.heroes[i].id] = int(i);
    }
    // a site whose building was swept away (painted over, cratered, ruined) is forgotten
    if (tick % 64 == 7) {
        std::erase_if(adv.sites, [&](const Site& s) { return bld[s.tile] < B_ADV0 || bld[s.tile] >= B_ADV_END; });
        for (Site& s : adv.sites) // a looted site slowly crumbles
            if (s.state == SS_LOOTED && tick - s.closed > 12 * YEAR) bld[s.tile] = B_RUIN;
        std::erase_if(adv.sites, [&](const Site& s) { return bld[s.tile] == B_RUIN; });
    }
    if (tick % 64 == 33) // anyone who took up a relic belongs in the Hall
        for (const Creature& c : cr)
            if (!c.dead && c.relic && isFolk(c.kind) && !adv.hmap.count(c.id)) heroOf(*this, c);
    if (tick % 16 == 5) trackStep(*this);
    if (tick % 16 == 9) siteContacts(*this);
    if (tick % 128 == 41) questPass(*this);
    // mysteries come now and then, never in the first years
    if (rules.mysteries && tick % (YEAR / 2) == 100 && tick > 6 * YEAR && tick - adv.lastMystery > YEAR && cataRand(uint32_t(seed), uint32_t(tick), 7u) < 0.25f) mystery(int(rng.below(MY_COUNT)));
}

// A walking-distance field around a party's goal, rebuilt when the goal moves (a beast on the run) and at most twice a minute.
static const PathField* fieldFor(World& w, Party& p, float gx, float gy) {
    PathField& f = w.adv.fields[p.id];
    const int cx = int(gx), cy = int(gy);
    if (!f.d.empty() && std::abs(f.cx - cx) <= 6 && std::abs(f.cy - cy) <= 6) return &f;
    if (!f.d.empty() && w.tick - f.tick < 120) return &f;
    constexpr int F = 193;
    f.cx = cx, f.cy = cy, f.tick = w.tick, f.d.assign(size_t(F) * F, 0xFFFF);
    const int ox = cx - F / 2, oy = cy - F / 2;
    std::vector<int> queue{(F / 2) * F + F / 2};
    f.d[size_t(queue[0])] = 0;
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (size_t head = 0; head < queue.size(); ++head) {
        const int lx = queue[head] % F, ly = queue[head] / F;
        for (int d = 0; d < 4; ++d) {
            const int nx = lx + DX[d], ny = ly + DY[d];
            if (nx < 0 || ny < 0 || nx >= F || ny >= F || f.d[size_t(ny * F + nx)] != 0xFFFF || !w.in(ox + nx, oy + ny)) continue;
            const int ti = w.idx(ox + nx, oy + ny);
            if (!w.passable(w.kinds[K_HUMAN], float(ox + nx) + 0.5f, float(oy + ny) + 0.5f) || w.bld[ti] == B_CWALL) continue;
            f.d[size_t(ny * F + nx)] = uint16_t(f.d[size_t(queue[head])] + 1);
            queue.push_back(ny * F + nx);
        }
    }
    return &f;
}

// Merchants and party members steer here, from thinkFolk. Returns false when the normal behaviour (fighting a nearby monster, the usual jobs) should run.
bool World::adventureThink(Creature& c) {
    auto it = adv.pmap.find(c.id);
    if (it == adv.pmap.end()) return false;
    if (it->second == kMerchantTag) {
        for (const Wanderer& m : adv.wanderers)
            if (m.id == c.id) {
                if (const Village* d = village(m.dest)) {
                    c.follow = d->d(int(c.x), int(c.y)) != 0xFFFF ? d->id : 0;
                    c.tx = float(d->x) + 0.5f, c.ty = float(d->y) + 0.5f, c.job = J_IDLE;
                }
                return true;
            }
        adv.pmap.erase(it);
        return false;
    }
    Party* p = nullptr;
    for (Party& q : adv.parties) if (q.id == it->second) p = &q;
    if (!p || p->state == PS_ENDED) { adv.pmap.erase(it); return false; }
    const float lim = c.relic ? 45.f : 16.f;
    if (tick >= p->detourUntil) // (a party that got stuck gives the nearest monster a miss for a while)
    for (int i : hostile) { // a monster in reach: fight it the usual way
        const Creature& o = cr[size_t(i)];
        if (!o.dead && !o.bound && (kinds[o.kind].prey >> c.kind & 1) && sq(o.x, o.y, c.x, c.y) < lim * lim) return false;
    }
    const Village* hv = village(p->village);
    float gx = c.x, gy = c.y;
    c.follow = 0, c.job = J_IDLE, c.carry = C_NONE;
    if (p->state != PS_MARCH) {
        if (!hv) return false;
        gx = float(hv->x) + 0.5f, gy = float(hv->y) + 0.5f, c.follow = hv->d(int(c.x), int(c.y)) != 0xFFFF ? hv->id : 0;
    } else {
        gx = p->tx, gy = p->ty;
        const Quest* q = questById(adv, p->quest);
        if (q && q->type == QT_ESCORT)
            if (const Village* d = village(q->dest); d && d->d(int(c.x), int(c.y)) != 0xFFFF) c.follow = d->id; // the destination's own field walks them there
        if (!c.follow) {
            if (const PathField* f = fieldFor(*this, *p, gx, gy)) { // walk down the distance field: round lakes and mountains
                const int F = 193, ox = f->cx - F / 2, oy = f->cy - F / 2;
                int x = int(c.x), y = int(c.y);
                auto at = [&](int px, int py) -> int { const int lx = px - ox, ly = py - oy; return lx < 0 || ly < 0 || lx >= F || ly >= F ? 0xFFFF : f->d[size_t(ly * F + lx)]; };
                if (at(x, y) != 0xFFFF) {
                    for (int step = 0; step < 3 && at(x, y) > 0; ++step) {
                        static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
                        int best = at(x, y), bx = x, by = y;
                        for (int d = 0; d < 4; ++d)
                            if (at(x + DX[d], y + DY[d]) < best) best = at(x + DX[d], y + DY[d]), bx = x + DX[d], by = y + DY[d];
                        x = bx, y = by;
                    }
                    gx = float(x) + 0.5f, gy = float(y) + 0.5f;
                } else if (tick < p->detourUntil && (p->wx || p->wy)) gx = p->wx, gy = p->wy;
            } else if (tick < p->detourUntil && (p->wx || p->wy)) gx = p->wx, gy = p->wy;
        }
    }
    c.tx = std::clamp(gx + float(int(c.id % 5) - 2) * 0.35f, 0.5f, float(W) - 1.5f), c.ty = std::clamp(gy + float(int((c.id >> 3) % 5) - 2) * 0.35f, 0.5f, float(H) - 1.5f);
    return true;
}

// New worlds start with a handful of ruins and dungeons, each in the ground that suits it.
void World::seedAdventure() {
    const int want = std::clamp(W * H / 6000, 3, 40);
    for (int n = 0; n < want; ++n) {
        const int i = wildSpot(*this, 0.f, 1e9f);
        if (i < 0) continue;
        const int t = tile[i];
        bool water = false;
        for (int oy = -3; oy <= 3; ++oy)
            for (int ox = -3; ox <= 3; ++ox) water |= in(i % W + ox, i / W + oy) && tile[idx(i % W + ox, i / W + oy)] <= T_WATER;
        int type;
        if (water || t == T_SWAMP) type = rng.chance(0.7f) ? AS_VAULT : AS_TEMPLE;
        else if (t == T_HILL) type = rng.chance(0.5f) ? AS_BARROW : AS_WIZARD;
        else if (t == T_FOREST || t == T_GLOW) type = rng.chance(0.5f) ? AS_TEMPLE : AS_CURSED;
        else if (t == T_TUNDRA) type = rng.chance(0.6f) ? AS_BARROW : AS_WIZARD;
        else type = int(rng.below(AS_STAR));
        const int r = rng.below(100);
        makeSite(type, i, r < 8 ? 0 : r < 45 ? 1 : r < 78 ? 2 : r < 95 ? 3 : 4);
    }
}

void World::adventurePower(Power p, int cx, int cy, int r) {
    const float fx = float(cx) + 0.5f, fy = float(cy) + 0.5f;
    Site* near = nullptr;
    float bd = float((r + 6) * (r + 6));
    for (Site& s : adv.sites) {
        const float d = sq(float(s.tile % W) + 0.5f, float(s.tile / W) + 0.5f, fx, fy);
        if (d <= bd) bd = d, near = &s;
    }
    switch (p) {
        case P_RAISERUIN: {
            int spot = -1;
            for (int d = 0; d < 6 && spot < 0; ++d)
                for (int oy = -d; oy <= d && spot < 0; ++oy)
                    for (int ox = -d; ox <= d; ++ox) {
                        const int x = cx + ox, y = cy + oy;
                        if (in(x, y) && landOk(tile[idx(x, y)]) && !bld[idx(x, y)] && !own[idx(x, y)] && !ore[idx(x, y)]) { spot = idx(x, y); break; }
                    }
            if (spot < 0) break;
            const int t = tile[spot], type = t == T_SWAMP || t == T_SAND ? AS_VAULT : t == T_HILL ? (rng.chance(0.5f) ? AS_BARROW : AS_WIZARD) : t == T_FOREST || t == T_GLOW ? (rng.chance(0.5f) ? AS_TEMPLE : AS_CURSED) : int(rng.below(AS_STAR));
            const int danger = r <= 2 ? 1 : r <= 4 ? 2 : r <= 7 ? 3 : 4;
            if (const int k = makeSite(type, spot, danger); k >= 0) {
                addFx(FX_DUST, float(spot % W) + 0.5f, float(spot / W) + 0.5f, 3.f);
                addLog(std::string("A ").append(kSiteNames[type]).append(" rose out of the earth by the will of the gods"), fx, fy);
            }
            break;
        }
        case P_PLANTTREASURE:
            if (near) {
                near->loot = uint8_t(near->loot | LT_METAL | LT_BOOK | LT_STORES), near->metalN = uint8_t(std::min(250, near->metalN + 4)), near->metalKind = uint8_t(std::max<int>(near->metalKind, 3)), near->flags |= SF_PLANTED;
                if (near->state == SS_LOOTED) near->state = SS_CLEARED;
                addFx(FX_SPARK, float(near->tile % W) + 0.5f, float(near->tile / W) + 0.5f, 2.f);
                addLog("Treasure was hidden in the " + siteTitle(*near), fx, fy);
            } else if (in(cx, cy) && landOk(tile[idx(cx, cy)]) && !bld[idx(cx, cy)] && !own[idx(cx, cy)]) {
                if (const int k = makeSite(AS_BARROW, idx(cx, cy), 0); k >= 0) {
                    Site& s = adv.sites[size_t(k)];
                    s.loot = LT_METAL | LT_BOOK | LT_STORES, s.metalN = 8, s.metalKind = 3, s.flags |= SF_PLANTED;
                    addFx(FX_SPARK, fx, fy, 2.f);
                    addLog("A hoard was buried under a new mound", fx, fy);
                }
            }
            break;
        case P_WANDERHERO: {
            Village* v = nearestVillage(*this, fx, fy, 90.f);
            if (!v) break;
            Creature* c = nullptr;
            for (float d = 0.f; d < 8.f && !c; d += 1.f) c = spawn(Kind(v->kind), fx + rng.range(-d, d), fy + rng.range(-d, d));
            if (!c) break;
            c->village = v->id, c->job = J_HOME, c->kills = 15, c->warfare = uint8_t(85 + rng.below(16)), c->intel = uint8_t(50 + rng.below(40)), c->traits = addTraits(c->traits, TR_STRONG);
            legendKit(*this, *c, false), legendKit(*this, *c, true);
            relics.push_back(relicName(*this, false)), c->relic = uint16_t(relics.size());
            Hero& h = heroOf(*this, *c);
            h.fame = 120, h.rank = 2;
            addFx(FX_SPARK, c->x, c->y, 2.5f);
            addLog("A wandering hero, " + nameOf(*c) + ", bearing " + relics.back() + ", came to " + v->name, c->x, c->y);
            break;
        }
        case P_CURSESITE:
            if (near) {
                const float sx = float(near->tile % W) + 0.5f, sy = float(near->tile / W) + 0.5f;
                near->flags |= SF_CURSED, near->danger = uint8_t(std::min(4, near->danger + 1)), near->trap = TP_CURSE, near->flags &= uint8_t(~SF_SPRUNG), near->loot = uint8_t(near->loot | LT_RELIC);
                if (near->state == SS_LOOTED) near->state = SS_CLEARED;
                for (int oy = -2; oy <= 2; ++oy)
                    for (int ox = -2; ox <= 2; ++ox) {
                        const int x = int(sx) + ox, y = int(sy) + oy;
                        if (in(x, y) && ox * ox + oy * oy <= 5 && (ox || oy) && !bld[idx(x, y)] && !own[idx(x, y)] && landOk(tile[idx(x, y)]) && rng.chance(0.5f)) tile[idx(x, y)] = T_BLIGHT, veg[idx(x, y)] = 0;
                    }
                const Kind g = near->danger >= 3 ? K_EVILMAGE : K_NECROMANCER;
                if (Creature* c = spawn(g, sx + rng.range(-2.f, 2.f), sy + rng.range(-2.f, 2.f)); c) {
                    for (uint32_t& slot : near->guard)
                        if (!slot) { slot = c->id; break; }
                    near->state = SS_GUARDED;
                }
                addFx(FX_SIGIL, sx, sy, 3.f);
                addLog("A curse settled over the " + siteTitle(*near), sx, sy);
            } else addFx(FX_SIGIL, fx, fy, 2.f);
            break;
        default: break;
    }
}

bool World::advValid() const {
    const size_t n = tile.size();
    bool ok = adv.sites.size() <= 400 && adv.quests.size() <= 4000 && adv.parties.size() <= 400 && adv.heroes.size() <= 2000 && adv.wanderers.size() <= 400 && adv.mysteries.size() <= 400;
    for (const Site& s : adv.sites) ok &= s.tile >= 0 && size_t(s.tile) < n && s.type < AS_COUNT && s.state <= SS_LOOTED && s.trap < TP_COUNT && s.danger <= 4 && s.metalKind <= 4;
    for (const Quest& q : adv.quests) ok &= q.kingdom >= 1 && q.kingdom <= kingdoms.size() && q.village <= villages.size() && q.dest <= villages.size() && q.type < QT_COUNT && q.state <= QS_FAILED && q.rank <= 4 && q.site >= -1 && q.site < int(n) && q.tx == q.tx && q.ty == q.ty;
    for (const Party& p : adv.parties) ok &= p.kingdom >= 1 && p.kingdom <= kingdoms.size() && p.village <= villages.size() && p.n <= 4 && p.state <= PS_ENDED && p.tx == p.tx && p.ty == p.ty && p.wx == p.wx && p.wy == p.wy;
    for (const Hero& h : adv.heroes) ok &= h.kind < K_COUNT && h.rank <= 4 && h.village <= villages.size() && h.kingdom <= kingdoms.size() && h.cult <= cultures.size() && h.cause <= QT_COUNT;
    for (const Wanderer& m : adv.wanderers) ok &= m.dest <= villages.size();
    for (const MysteryRec& m : adv.mysteries) ok &= m.type < MY_COUNT && m.x == m.x && m.y == m.y;
    return ok;
}

} // namespace dm
