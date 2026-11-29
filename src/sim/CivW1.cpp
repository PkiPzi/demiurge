// W1: civilisation and diplomacy. Village plots (rebellion, new culture, cultural divide, new language, new book), alliance depth (a pact's level grows with its years and
// shares an army and trade bonus; allies march to relieve a besieged partner), realm mottos, how a culture picks its chiefs and rulers (with an attribute dice roll),
// and the war outcome summaries. Everything here is derived from saved state (plots double as alliance records), so nothing new is saved.
#include <algorithm>
#include <cmath>

#include "sim/Extras.hpp"
#include "sim/World.hpp"

namespace dm {

// ---- realm mottos -------------------------------------------------------------------------------------------------------------------------------

const LoreDef kRealmMottos[REALM_MOTTOS] = {
    {"Steel Before Crown", "A realm that arms first: more people march and its rulers lean toward war.", TH_WAR, {{MOD_ARMY, 0.05f}, {MOD_WAR, 0.08f}}},
    {"No Border Unguarded", "Watch towers and shields on every road.", TH_WAR, {{MOD_DEF, 0.03f}, {MOD_TOWER, 0.1f}}},
    {"Many Roads, One Table", "Open trade: a little more food and more settlers.", TH_TRADE, {{MOD_FOOD, 0.1f}, {MOD_SETTLE, 0.05f}}},
    {"Gold Binds the Peace", "Rich and content: loyal, cheerful villages.", TH_TRADE, {{MOD_LOYAL, 0.04f}, {MOD_JOY, 0.3f}}},
    {"Under One Light", "A shared faith: loyal people and gentle healing.", TH_FAITH, {{MOD_LOYAL, 0.05f}, {MOD_HEAL, 0.1f}}},
    {"The Flame Remembers", "Hearth and ritual: healing and happiness.", TH_FAITH, {{MOD_HEAL, 0.12f}, {MOD_JOY, 0.3f}}},
    {"Stone Outlasts Kings", "Masons first: stone from the mines and room for more houses.", TH_CRAFT, {{MOD_STONE, 0.3f}, {MOD_HOUSE, 0.04f}}},
    {"Hands Make Realms", "Every village has a forge and a builder: arms and houses.", TH_CRAFT, {{MOD_ARMS, 0.02f}, {MOD_HOUSE, 0.03f}}},
    {"Let Nothing Be Forgotten", "Scribes in every hall: more books and learning.", TH_LORE, {{MOD_LORE, 0.3f}, {MOD_BOOK, 0.15f}}},
    {"Know the Stars", "Charts and spell-readers: technology and sorcery research.", TH_LORE, {{MOD_TECH, 0.3f}, {MOD_ARC, 0.2f}}},
    {"Tide and Horizon", "The sea feeds and sends them: fish and settlers.", TH_SEA, {{MOD_FISH, 0.3f}, {MOD_SETTLE, 0.05f}}},
    {"Green Roots, Wide Sky", "Living with the land: food and many children.", TH_SEA, {{MOD_FOOD, 0.1f}, {MOD_GROW, 0.03f}}},
};

int World::realmMotto(const Kingdom& k) const {
    static const uint8_t creedTheme[CREEDS] = {TH_TRADE, TH_WAR, TH_SEA, TH_LORE, TH_FAITH}; // Harvest, War Cult, Tide, Scholars, Mercy
    uint32_t h = uint32_t(k.id) * 2654435761u ^ uint32_t(k.founded) * 40503u;
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    const int theme = (h >> 3) % 10 < 7 ? creedTheme[k.creed % CREEDS] : int((h >> 11) % TH_COUNT);
    return theme * 2 + int((h >> 7) & 1);
}

// ---- alliance records and depth -----------------------------------------------------------------------------------------------------------------

void World::pactRecord(uint16_t a, uint16_t b, bool on) {
    if (a > b) std::swap(a, b);
    auto it = std::find_if(plots.begin(), plots.end(), [&](const Plot& p) { return p.type == PL_PACT && p.kingdom == a && p.target == b; });
    if (!on) {
        if (it != plots.end()) plots.erase(it);
    } else if (it == plots.end()) {
        Plot p;
        p.type = PL_PACT, p.kingdom = a, p.target = b, p.start = tick, p.progress = 1.f; // progress = the level already announced
        plots.push_back(p);
    }
}

int World::pactYears(uint16_t a, uint16_t b) const {
    if (a > b) std::swap(a, b);
    for (const Plot& p : plots)
        if (p.type == PL_PACT && p.kingdom == a && p.target == b) return int((tick - p.start) / YEAR);
    return 0;
}

int World::pactLevel(uint16_t a, uint16_t b) const {
    if (!allied(a, b)) return 0;
    const int y = pactYears(a, b);
    return 1 + (y >= 5) + (y >= 12) + (y >= 25);
}

Mods World::realmExtraMods(const Kingdom& k) const {
    Mods m;
    for (const ModEff& e : kRealmMottos[realmMotto(k)].eff) m[e.ch] += e.v;
    for (uint16_t o : k.allies) {
        const int lv = pactLevel(k.id, o);
        m[MOD_ARMY] += 0.015f * float(lv), m[MOD_FOOD] += 0.025f * float(lv); // a deeper bond shares soldiers and trade
    }
    return m;
}

void World::syncPactsW1() { // records follow the alliance lists (an old world has none, a broken pact must leave none)
    plots.erase(std::remove_if(plots.begin(), plots.end(), [&](const Plot& p) { return p.type == PL_PACT && (p.kingdom > kingdoms.size() || p.target > kingdoms.size() || !allied(p.kingdom, p.target)); }), plots.end());
    for (const Kingdom& k : kingdoms)
        for (uint16_t o : k.allies)
            if (o > k.id) pactRecord(k.id, o, true);
}

// ---- how a culture picks its leaders ------------------------------------------------------------------------------------------------------------

const char* const kCultureRuleNames[6] = {"Renown (the deadliest)", "The eldest", "The youngest (ultimogeniture)", "The best talker", "The best warrior", "The wisest"};

int World::cultureRule(uint16_t cid) const {
    for (int depth = 0; cid && cid <= cultures.size() && depth < 8; ++depth) {
        uint32_t h = uint32_t(cid) * 2654435761u + 977u;
        h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
        const uint16_t parent = cultures[cid - 1].parent;
        if (!parent || h % 4 == 0) return int((h >> 5) % 6); // a daughter culture usually keeps its parent's custom
        cid = parent;
    }
    return 0;
}

float World::leaderScore(const Creature& c, int rule) const {
    const float luck = cataRand(uint32_t(seed), c.id, uint32_t(tick / (10 * YEAR)) + 77u); // the attribute dice: fixed for a decade, so rulers do not flicker
    switch (rule) {
        case 1: return c.age + luck * 6.f;
        case 2: return -c.age + luck * 6.f;
        case 3: return float(c.dip) + luck * 10.f;
        case 4: return float(c.warfare) + luck * 10.f;
        case 5: return float(c.intel) + luck * 10.f;
        default: return float(c.kills) + c.age * 0.1f + luck * 3.f;
    }
}

// ---- wars: how they ended ---------------------------------------------------------------------------------------------------------------------

std::string World::warOutcome(const War& w) const {
    if (w.end < 0) return "still raging";
    if (w.outcome == WO_ATTACKERS) return "attackers prevailed"; // fixed by warEnded (score incl. villages taken and prisoners)
    if (w.outcome == WO_DEFENDERS) return "defenders held";
    if (w.outcome == WO_PEACE) return "ended in peace";
    if (w.lossB >= 6 && float(w.lossB) > 1.5f * float(w.lossA)) return "attackers prevailed";
    if (w.lossA >= 6 && float(w.lossA) > 1.5f * float(w.lossB)) return "defenders held";
    return "ended in peace";
}

// ---- allies relieve a besieged partner -----------------------------------------------------------------------------------------------------------

void World::allyReliefW1(bool quiet) {
    const std::vector<uint16_t> old = reliefW1;
    reliefW1.assign(villages.size() + 1, 0);
    if (!rules.alliances || !rules.war) return;
    for (const Village& t : villages) {
        if (!t.alive || t.planned || t.capture < 6 || !t.captor || t.captor == t.kingdom) continue;
        for (uint16_t a : kingdoms[t.kingdom - 1].allies) {
            if (a > kingdoms.size() || !kingdoms[a - 1].alive || !atWar(a, t.captor)) continue;
            const int reach = 30 + 12 * pactLevel(t.kingdom, a);
            for (const Village& u : villages) {
                if (!u.alive || u.planned || u.kingdom != a || u.pop < 6 || reliefW1[u.id]) continue;
                if ((u.x - t.x) * (u.x - t.x) + (u.y - t.y) * (u.y - t.y) > reach * reach || t.d(u.x, u.y) == 0xFFFF) continue;
                reliefW1[u.id] = t.id;
                if (!quiet && u.id < old.size() && old[u.id] != t.id) addLog("The host of " + u.name + " marches to relieve " + t.name + " for " + kingdoms[a - 1].name + ", bound to " + kingdoms[t.kingdom - 1].name + " by " + pactName(a, t.kingdom), float(t.x), float(t.y));
            }
        }
    }
}

// ---- village plots ----------------------------------------------------------------------------------------------------------------------------

namespace {
struct PlotDef { const char* name; const char* verb; float food, wood; };
const PlotDef kVPlots[5] = {{"Rebellion", "plots to break away from its realm", 8, 6}, {"New culture", "plots to found a culture of its own", 8, 4}, {"Cultural divide", "plots to split its culture", 5, 3},
                            {"New language", "plots a new language for its people", 5, 5}, {"New book", "sets out to write a book", 4, 6}};
constexpr int V0 = PL_REBEL;
const PlotDef& vdef(int type) { return kVPlots[type - V0]; }
} // namespace

const char* plotNameW1(int type) { return type >= V0 && type < V0 + 5 ? kVPlots[type - V0].name : ""; }

Creature* World::plotterOf(const Plot& p) {
    for (Creature& c : cr)
        if (c.id == p.plotter) return c.dead ? nullptr : &c;
    return nullptr;
}

// Does the leader meet the plot's stat gates in this village? (The god's Sow Plot skips them.)
static bool plotGate(World& w, int type, const Village& v, const Creature& c) {
    switch (type) {
        case PL_REBEL: {
            if (!w.rules.rebellions || w.isCapital(v) || v.kingdom > w.kingdoms.size()) return false;
            float sum = 0;
            int n = 0;
            for (const Village& u : w.villages)
                if (u.alive && !u.planned && u.kingdom == v.kingdom) sum += u.loyalty, ++n;
            return n >= 3 && v.loyalty < sum / float(n) - 4.f && v.loyalty < 65.f && c.warfare >= 30 && c.dip >= 25 && w.ex.vs[v.id].soldiers >= 2;
        }
        case PL_CULTURE: return c.intel >= 40 && v.pop >= 8 && w.cultures.size() < 300;
        case PL_DIVIDE: {
            if (!v.culture || c.intel < 35 || c.dip < 35) return false;
            int n = 0;
            for (const Village& u : w.villages) n += u.alive && !u.planned && u.kingdom == v.kingdom && u.culture == v.culture;
            return n >= 3 && w.cultures.size() < 300;
        }
        case PL_LANG: return v.culture && c.intel >= 50;
        default: return w.buildingsOf(v, B_LIBRARY) > 0 && c.intel >= 55;
    }
}

bool World::startVillagePlot(PlotType type, Village& v, Creature& leader, bool force) {
    if (type < V0 || type >= V0 + 5 || v.kingdom == 0 || v.kingdom > kingdoms.size()) return false;
    const PlotDef& d = vdef(type);
    if (!force && !plotGate(*this, type, v, leader)) return false;
    if (force && ((type == PL_REBEL && isCapital(v)) || (type != PL_REBEL && type != PL_BOOK && !v.culture) || (type == PL_BOOK && !buildingsOf(v, B_LIBRARY)))) return false;
    if (v.food < d.food + 4.f || v.wood < d.wood) return false;
    for (const Plot& p : plots)
        if (p.type != PL_PACT && p.type >= V0 && (p.plotter == leader.id || (p.type == type && plotterOf(p) && plotterOf(p)->village == v.id))) return false;
    v.food -= d.food, v.wood -= d.wood; // the cost: the village's stores go into the scheme
    Plot p;
    p.type = type, p.kingdom = p.target = v.kingdom, p.plotter = leader.id, p.start = tick;
    plots.push_back(p);
    leader.st[ST_SCHEMING] = 1000;
    addLog(nameOf(leader) + " of " + v.name + " " + d.verb, float(v.x), float(v.y));
    return true;
}

void World::villagePlotsW1() { // every half-year, with the plots and diplomacy laws on
    int open = 0;
    for (const Plot& p : plots) open += p.type >= V0 && p.type < V0 + 5;
    if (open >= 24) return;
    std::vector<Creature*> fighter(villages.size() + 1, nullptr), scholar(villages.size() + 1, nullptr); // the village's best talker-warrior and its best mind
    bool ready = false;
    for (Village& v : villages) {
        if (!v.alive || v.planned || v.pop < 6 || cataRand(uint32_t(seed), uint32_t(tick), v.id * 17u + 3u) > 0.035f) continue;
        if (!ready) {
            ready = true;
            for (Creature& c : cr) {
                if (c.dead || !isFolk(c.kind) || !c.village || c.village > villages.size() || c.age < kinds[c.kind].adultAge) continue;
                Creature*& f = fighter[c.village];
                Creature*& s = scholar[c.village];
                if (!f || c.warfare + c.dip > f->warfare + f->dip) f = &c;
                if (!s || c.intel > s->intel) s = &c;
            }
        }
        int types[5], n = 0;
        for (int t = V0; t < V0 + 5; ++t) {
            Creature* c = t == PL_REBEL ? fighter[v.id] : scholar[v.id];
            if (c && plotGate(*this, t, v, *c)) types[n++] = t;
        }
        if (!n) continue;
        const int t = types[int(cataRand(uint32_t(seed), uint32_t(tick), v.id * 17u + 4u) * float(n)) % n];
        startVillagePlot(PlotType(t), v, *(t == PL_REBEL ? fighter[v.id] : scholar[v.id]));
    }
}

bool World::plotW1(Plot& p) {
    Kingdom& k = kingdoms[p.kingdom - 1];
    if (p.type == PL_PACT) { // an alliance's record: announce each deeper level
        Kingdom& o = kingdoms[p.target - 1];
        if (!k.alive || !o.alive || !allied(k.id, o.id)) return true;
        const int lv = pactLevel(k.id, o.id);
        if (float(lv) > p.progress) p.progress = float(lv), addLog(k.name + " and " + o.name + " grew closer: " + pactName(k.id, o.id) + " is now level " + std::to_string(lv), 0, 0);
        return false;
    }
    Creature* c = plotterOf(p);
    Village* v = c ? village(c->village) : nullptr;
    if (!k.alive || !v || v->planned || v->kingdom != p.kingdom || c->st[ST_RALLIED]) return true; // a raised banner ends the scheme
    const int type = p.type;
    if ((type == PL_REBEL && (isCapital(*v) || !rules.rebellions || !rules.diplomacy)) || (type != PL_REBEL && type != PL_BOOK && !v->culture) || (type == PL_BOOK && !buildingsOf(*v, B_LIBRARY))) return true;
    if (type == PL_REBEL) {
        float sum = 0;
        int n = 0;
        for (const Village& u : villages)
            if (u.alive && !u.planned && u.kingdom == v->kingdom) sum += u.loyalty, ++n;
        if (n < 3 || v->loyalty > sum / float(n) + 8.f) return true; // content again: the plot dies
    }
    c->st[ST_SCHEMING] = 1000;
    p.progress += 6.f + float(c->intel + c->warfare + c->dip) / 60.f; // a sharp, strong, silver-tongued plotter works faster
    if (p.progress < 60.f) return false;
    const std::string who = nameOf(*c), vn = v->name;
    switch (type) {
        case PL_REBEL: {
            const uint16_t old = v->kingdom;
            if (Kingdom* nk = secede(*v, 25)) {
                for (Village& u : villages)
                    if (u.alive && u.kingdom == nk->id) u.loyalty = 55.f;
                setWar(old, nk->id, true, WT_REBELLION), marchingOrders();
                addLog(who + " led " + vn + " out of " + kingdoms[old - 1].name + ", as plotted", float(v->x), float(v->y));
            }
            break;
        }
        case PL_CULTURE: {
            const uint16_t nc = newCulture(v->kind, 0);
            if (nc != v->culture) v->culture = nc, addLog(who + " founded a new culture in " + vn + ": the " + cultures[nc - 1].name, float(v->x), float(v->y));
            break;
        }
        case PL_DIVIDE: {
            const uint16_t old = v->culture, nc = newCulture(v->kind, old);
            if (nc == old) break;
            int moved = 0;
            for (Village& u : villages)
                if (u.alive && !u.planned && u.kingdom == v->kingdom && u.culture == old && ((u.x - v->x) * (u.x - v->x) + (u.y - v->y) * (u.y - v->y) <= 30 * 30)) u.culture = nc, ++moved;
            addLog(who + " split the " + cultures[old - 1].name + ": " + std::to_string(moved) + " village" + (moved == 1 ? "" : "s") + " now follow the " + cultures[nc - 1].name, float(v->x), float(v->y));
            break;
        }
        case PL_LANG: {
            Culture& cu = cultures[v->culture - 1];
            const uint8_t was = cu.lang;
            cu.lang = uint8_t(1 + (was + c->id) % 8); // never the same one twice in a row; deterministic
            if (cu.lang == was) cu.lang = uint8_t(1 + was % 8);
            addLog(who + " gave the " + cu.name + " a new language: " + langName(cu.lang), float(v->x), float(v->y));
            break;
        }
        default: {
            const size_t before = books.size();
            writeBook(*v, int(cataRand(uint32_t(seed), c->id, uint32_t(tick / YEAR)) * float(BKT_COUNT)) % BKT_COUNT);
            if (books.size() > before || !books.empty()) books.back().author = c->id;
            addLog(who + " finished the book \"" + books.back().title + "\" in " + vn, float(v->x), float(v->y));
            break;
        }
    }
    c->st[ST_SCHEMING] = 0;
    return true;
}

} // namespace dm
