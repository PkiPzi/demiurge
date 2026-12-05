// Peoples: villages, work, growth, settling, war.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "sim/World.hpp"

namespace dm {

static const uint8_t kRealmColors[][3] = {
    {228, 70, 70},  {70, 130, 232}, {240, 200, 60}, {170, 90, 220},  {60, 200, 190}, {240, 140, 50},
    {236, 110, 180}, {150, 210, 70}, {120, 120, 240}, {200, 160, 120}, {250, 250, 250}, {130, 200, 255},
};
const char* kSyllables[K_COUNT - K_HUMAN][10] = {
    {"Al", "bren", "cor", "dun", "el", "ford", "gar", "ham", "mar", "wyn"},
    {"Ae", "lia", "syl", "thi", "wen", "nia", "lor", "ell", "ith", "ora"},
    {"Gra", "zok", "ur", "mak", "dra", "kol", "vash", "rek", "thar", "og"},
    {"Dur", "bal", "kaz", "grim", "thor", "und", "bar", "mor", "din", "hald"},
    {"Sol", "ara", "lum", "ael", "ith", "ren", "vael", "oria", "ten", "sav"},
    {"Mar", "ina", "kel", "oro", "nai", "sul", "tal", "vey", "bri", "ula"},
    {"Skar", "jor", "hild", "frost", "ulf", "bryn", "vald", "rimm", "tor", "ask"},
    {"Zah", "ira", "mal", "qas", "dun", "sar", "fey", "kal", "abu", "nir"},
    {"Ael", "thas", "lin", "vor", "ia", "sil", "ndra", "eth", "wyn", "ael"},
    {"Bor", "gin", "thrum", "dok", "ar", "moll", "gan", "brak", "helm", "ri"},
    {"Gash", "nak", "ur", "zug", "rok", "mog", "bol", "krag", "dush", "grim"},
    {"Ar", "cane", "myr", "zel", "ix", "ven", "thal", "os", "quil", "nox"},
    {"Rib", "bo", "lup", "gur", "mor", "quo", "pli", "ree", "dap", "ska"},
    {"Mir", "ra", "sha", "pur", "fel", "nya", "tis", "ke", "rrow", "zi"},
    {"Pip", "ko", "cluck", "wren", "tur", "fea", "ba", "sky", "lo", "chi"},
};

std::string World::makeName(int kind, uint16_t culture) {
    std::string n;
    const Tongue* t = culture && culture <= cultures.size() ? &cultures[culture - 1].eras.back() : nullptr; // a culture names its villages in its own (current) tongue
    for (int tries = 0; tries < 30; ++tries) { // realms are named after villages, so a repeat gives two realms one name
        n.clear();
        for (int parts = 2 + rng.below(2); parts > 0; --parts) n += t ? t->syl[rng.below(10)] : kSyllables[kind - K_HUMAN][rng.below(10)];
        for (auto& ch : n) ch = char(tolower(ch));
        n[0] = char(toupper(n[0]));
        bool taken = false;
        for (auto& v : villages) taken |= v.name == n;
        if (!taken) break;
    }
    return n;
}

const char* const kCreedNames[CREEDS] = {"Harvest Rites", "War Cult", "Tide Faith", "Scholars' Way", "Mercy"};
const char* const kCreedHelp[CREEDS] = {"Farms bring in a fifth more food.", "Fighters hit a fifth harder.", "Docks bring in half again as much fish.",
                                        "The realm learns a third faster.", "The realm is far slower to start wars."};
const char* const kPlanNames[PLANS] = {"Free-growing", "Grid", "Rows", "Rings", "Cross", "Diagonals"};
const char* const kCallingNames[CL_COUNT] = {"", "Lightweaver", "Emberist", "Wildkeeper", "Seer", "Stormcaller", "Warden"};
const char* const kCallingHelp[CL_COUNT] = {"", "Mends everyone nearby, of any people, and cures sickness.", "Burns monsters that come near with fire.",
                                            "Wakes the land: grass thickens and meadows grow into forest around them.", "Adds to the realm's learning.",
                                            "Calls lightning down on the realm's foes, in chains.", "Shields the realm's fighters and sends monsters away."};
const char* const kAgeNames[5] = {"Stone Age", "Bronze Age", "Iron Age", "Steel Age", "Gilded Age"};
static const char* kTitles[] = {"King", "Elder", "Warlord", "Thane", "Luminary", "Captain", "Jarl", "Emir", "Warden", "Forgelord", "Warchief", "Archmage", "Reedwarden", "Whisker-queen", "Brood-mother"};

void World::crown(Creature& c) {
    Kingdom* k = kingdom(kingdomOf(c));
    if (!k || !isFolk(c.kind)) return;
    bump(c, 50); // became king (+50)
    k->king = c.id, k->royal = c.fam, k->kingName = std::string(kTitles[c.kind - K_HUMAN]) + " " + nameOf(c), k->dip = c.dip;
}

Kingdom* World::secede(Village& rebel, int radius) {
    Kingdom& k = kingdoms[rebel.kingdom - 1];
    const Village* seat = nullptr;
    int count = 0;
    for (auto& v : villages)
        if (v.alive && !v.planned && v.kingdom == k.id) ++count, seat = seat ? seat : &v;
    if (count < 2) return nullptr; // a realm of one village has nobody to leave
    Kingdom nk;
    nk.id = uint16_t(kingdoms.size() + 1), nk.kind = rebel.kind, nk.founded = tick;
    nk.creed = rng.chance(0.3f) ? uint8_t(rng.below(CREEDS)) : k.creed; // a schism now and then
    nk.faith = nk.creed == k.creed ? k.faith : newReligion(nk.creed);
    nk.customs = rollCustoms(k.customs ? k.customs : uint64_t(CU_CLOSE)), nk.plan = rng.chance(0.2f) ? uint8_t(rng.below(PLANS)) : k.plan, nk.focus = k.focus, nk.tech = k.tech, nk.arcana = k.arcana, nk.alien = k.alien, nk.techPts = k.techPts * 0.5f, nk.arcPts = k.arcPts * 0.5f;
    nk.age = k.age, nk.lore = k.lore * 0.5f; // rebels keep what their old realm had learned
    const uint8_t* col = kRealmColors[kingdoms.size() % 12];
    nk.r = col[0], nk.g = col[1], nk.b = col[2];
    char buf[64];
    std::snprintf(buf, sizeof buf, kFolk[rebel.kind - K_HUMAN].realm, rebel.name.c_str());
    nk.name = buf;
    addLog(nk.name + " broke away from " + k.name, float(rebel.x), float(rebel.y));
    const uint16_t old = k.id;
    for (auto& v : villages)
        if (v.alive && v.kingdom == old && (&v == &rebel || (&v != seat && (v.x - rebel.x) * (v.x - rebel.x) + (v.y - rebel.y) * (v.y - rebel.y) < radius * radius)))
            v.kingdom = nk.id, v.faith = nk.faith ? nk.faith : v.faith; // a schism takes the rebels' villages with it
    kingdoms.push_back(nk); // deque: existing references stay valid
    for (Creature& c : cr) // the rebels are elated (+30 mood, wiki: Rebellions)
        if (!c.dead && c.village && c.village <= villages.size() && villages[c.village - 1].kingdom == kingdoms.back().id) c.joy = uint8_t(std::min(100, c.joy + 30));
    return &kingdoms.back();
}

// Settlers wear a road back to the village they came from.
void World::traceRoad(Village& v) {
    Village* p = village(v.parent);
    if (!p) return;
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (int x = v.x, y = v.y, n = 0; n < 400 && p->d(x, y) != 0xFFFF && p->d(x, y) > 0; ++n) {
        road[idx(x, y)] = 1;
        int best = p->d(x, y), bx = x, by = y;
        for (int d = 0; d < 4; ++d)
            if (p->d(x + DX[d], y + DY[d]) < best) best = p->d(x + DX[d], y + DY[d]), bx = x + DX[d], by = y + DY[d];
        x = bx, y = by;
    }
}

bool World::atWar(uint16_t a, uint16_t b) const {
    if (!a || !b || a == b) return false;
    const auto& w = kingdoms[a - 1].wars;
    return std::find(w.begin(), w.end(), b) != w.end();
}

War* World::activeWar(uint16_t a, uint16_t b) {
    for (auto& w : wars)
        if (w.end < 0 && ((w.a == a && w.b == b) || (w.a == b && w.b == a))) return &w;
    return nullptr;
}

void World::warLoss(uint16_t victimRealm, uint16_t killerRealm) {
    if (War* w = activeWar(victimRealm, killerRealm)) ++(w->a == victimRealm ? w->lossA : w->lossB);
}

const char* const kWarTypeNames[WT_COUNT] = {"Conquest", "Spite", "Rebellion", "Divine", "Betrayal"};

bool World::forcedWar(uint16_t a, uint16_t b) {
    const War* w = activeWar(a, b);
    return w && (w->type == WT_SPITE || w->type == WT_DIVINE);
}

void World::setWar(uint16_t a, uint16_t b, bool war, uint8_t type) {
    if (war && !activeWar(a, b) && wars.size() < 400) { // the war goes on the record with a name
        static const char* adj[] = {"Salt", "Ember", "Iron", "Bitter", "Long", "River", "Ash", "Grain", "Winter", "Crown", "Silent", "Red", "Border", "Harvest"};
        War w;
        w.a = a, w.b = b, w.start = tick, w.type = type;
        w.name = std::string("The ") + adj[rng.below(int(sizeof adj / sizeof adj[0]))] + " War";
        for (auto& o : wars)
            if (o.name == w.name) w.name = "The Second " + w.name.substr(4);
        wars.push_back(w);
        addLog(w.name + " began between " + kingdoms[a - 1].name + " and " + kingdoms[b - 1].name, 0, 0);
    } else if (!war) {
        if (War* w = activeWar(a, b)) w->end = tick, warEnded(*w);
        int lossA = 0, lossB = 0;
        for (const War& w : wars) if (w.end == tick && ((w.a == a && w.b == b) || (w.a == b && w.b == a))) lossA = w.a == a ? w.lossA : w.lossB, lossB = w.a == a ? w.lossB : w.lossA;
        for (Creature& c : cr) // the war is over: fireworks and feasting in both realms, joy for the victors and gloom for the beaten (+20 / -20)
            if (!c.dead && isFolk(c.kind) && c.village && (kingdomOf(c) == a || kingdomOf(c) == b)) {
                c.st[ST_FESTIVE] = 900;
                const bool mine = kingdomOf(c) == a;
                const int my = mine ? lossA : lossB, theirs = mine ? lossB : lossA;
                if (theirs >= 6 && float(theirs) > 1.5f * float(my)) bump(c, 20); else if (my >= 6 && float(my) > 1.5f * float(theirs)) bump(c, -20);
            }
    }
    for (int side = 0; side < 2; ++side, std::swap(a, b)) {
        auto& w = kingdoms[a - 1].wars;
        std::erase(w, b);
        if (war) w.push_back(b);
    }
}

bool World::allied(uint16_t a, uint16_t b) const {
    if (!a || !b || a == b) return false;
    const auto& l = kingdoms[a - 1].allies;
    return std::find(l.begin(), l.end(), b) != l.end();
}

void World::setAlly(uint16_t a, uint16_t b, bool on) {
    pactRecord(a, b, on); // W1: the pact's age is kept as a record, so its level can grow
    for (int side = 0; side < 2; ++side, std::swap(a, b)) {
        auto& l = kingdoms[a - 1].allies;
        std::erase(l, b);
        if (on) l.push_back(b);
    }
}

void World::claim(Village& v, int cx, int cy, int r) {
    for (int y = cy - r; y <= cy + r; ++y)
        for (int x = cx - r; x <= cx + r; ++x)
            if (in(x, y) && (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r && !own[idx(x, y)] && tile[idx(x, y)] != T_DEEP)
                own[idx(x, y)] = v.id;
}

void World::raiseHall(Village& v) {
    int i = idx(v.x, v.y);
    if (tile[i] == T_FOREST) tile[i] = T_GRASS;
    bld[i] = B_HALL;
    fire[i] = 0;
    v.blds.push_back(i);
    claim(v, v.x, v.y, 6);
}

// Breadth-first walking distance from the hall, limited to the window around it.
void World::buildField(Village& v) {
    const int F = Village::FIELD, ox = v.x - F / 2, oy = v.y - F / 2;
    v.dist.assign(size_t(F) * F, 0xFFFF);
    v.distTick = tick;
    std::vector<int> queue{(F / 2) * F + F / 2};
    v.dist[queue[0]] = 0;
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (size_t head = 0; head < queue.size(); ++head) {
        int lx = queue[head] % F, ly = queue[head] / F;
        for (int d = 0; d < 4; ++d) {
            int nx = lx + DX[d], ny = ly + DY[d];
            if (nx < 0 || ny < 0 || nx >= F || ny >= F || v.dist[ny * F + nx] != 0xFFFF || !in(ox + nx, oy + ny)) continue;
            Tile t = Tile(tile[idx(ox + nx, oy + ny)]);
            if ((t == T_DEEP && !v.overseas) || t == T_MOUNTAIN || t == T_LAVA || t == T_WALL || bld[idx(ox + nx, oy + ny)] == B_CWALL) continue; // settlers bound overseas sail; city walls are only crossed at the gates
            v.dist[ny * F + nx] = uint16_t(v.dist[queue[head]] + 1);
            queue.push_back(ny * F + nx);
        }
    }
}

Village* World::foundVillage(Kind kind, int x, int y, uint16_t kid, bool planned) {
    if (villages.size() >= 60000) return nullptr;
    if (!kingdom(kid)) {
        Kingdom k;
        k.id = uint16_t(kingdoms.size() + 1);
        k.kind = kind;
        const uint8_t* col = kRealmColors[kingdoms.size() % 12];
        k.r = col[0], k.g = col[1], k.b = col[2];
        k.founded = tick, k.creed = uint8_t(rng.below(CREEDS)), k.faith = newReligion(k.creed), k.customs = rollCustoms(), k.plan = uint8_t(rng.below(PLANS)), k.focus = uint8_t(rng.below(10) < 4 ? 0 : rng.below(10) < 5 ? 1 : 2);
        if (kind == K_MAGI) k.arcana = 1, k.focus = 2; // a conclave of sorcerers starts with the first arts
        kingdoms.push_back(k);
        kid = k.id;
    }
    Village v;
    v.id = uint16_t(villages.size() + 1);
    v.kingdom = kid, v.kind = kind, v.x = x, v.y = y, v.planned = planned;
    v.founded = v.lastBirth = v.lastSettle = tick;
    v.name = makeName(kind);
    villages.push_back(v);
    Village& r = villages.back();
    cultureInit(r);
    Kingdom& k = kingdoms[kid - 1];
    if (k.name.empty()) {
        char buf[64];
        std::snprintf(buf, sizeof buf, kFolk[kind - K_HUMAN].realm, r.name.c_str());
        k.name = buf;
    }
    buildField(r);
    if (!planned) raiseHall(r);
    return &r;
}

void World::destroyVillage(Village& v, const char* why) {
    if (!v.planned) addLog(v.name + " " + why, float(v.x), float(v.y));
    loseBooks(v, false);
    v.alive = false;
    for (int i : v.blds)
        if (own[i] == v.id && bld[i]) bld[i] = bld[i] == B_FARM ? B_NONE : B_RUBBLE; // a fallen village is destroyed all over: nothing here can be mended
    for (auto& o : own)
        if (o == v.id) o = 0;
    v.blds.clear();
    v.dist.clear();
    v.dist.shrink_to_fit();
}

// Does the spot (dx, dy) from the hall lie on this town plan?
static bool fitsPlan(int plan, int dx, int dy) {
    switch (plan) {
        case 1: return dx % 3 == 0 && dy % 3 == 0;                                     // a grid of blocks
        case 2: return dy % 3 == 0;                                                    // rows
        case 3: { const float r = std::hypot(float(dx), float(dy)); return std::fabs(r - 4.f * std::round(r / 4.f)) < 0.75f; } // concentric rings
        case 4: return std::abs(dx) <= 1 || std::abs(dy) <= 1;                         // streets crossing at the hall
        case 5: return (dx + dy) % 4 == 0 || (dx - dy) % 4 == 0;                       // diagonal lanes
        case 6: return (((dx % 4 + 4) % 4) / 2 + ((dy % 4 + 4) % 4) / 2) % 2 == 0;     // royal checkers: blocks of four buildings alternate with paved squares
        case 7: return (std::abs(dx) + std::abs(dy)) % 4 == 0;                         // diamond: building rings in a diamond, ring roads between
        default: return true;
    }
}

// How long a building takes to go up, in ticks (the wiki's Construction: sites first, finished work later). 0 = at once.
static int constructTime(uint8_t b) {
    switch (b) {
        case B_FARM: case B_BONFIRE: case B_DUMMY: case B_WELL: case B_STOCKPILE: case B_STATUE: return 0;
        case B_HOUSE: return 90;
        case B_MILL: case B_DOCK: case B_MARKET: case B_SAWMILL: case B_QUARRY: case B_GRANARY: case B_INN: return 120;
        case B_MINE: case B_BARRACKS: case B_TOWER: case B_RADAR: case B_WORKSHOP: return 150;
        case B_LIBRARY: case B_TEMPLE: case B_LAB: case B_POWER: case B_BATTERY: case B_SPIRE: case B_FORGE: case B_CIRCLE: case B_ARCHIVE: return 220;
        case B_WONDER: return 700;
        default: break;
    }
    if (isSky(b)) {
        switch (b) {
            case B_SKYSCRAPER: case B_LAUNCHPAD: case B_FUSION: case B_ASTRALGATE: case B_MOTHERSHIP: case B_PALACE: return 700;
            case B_CATHEDRAL: case B_KEEP: case B_COLOSSEUM: return 560;
            case B_LEYOBELISK: case B_SEEDVAULT: case B_AIRFIELD: case B_FACTORY: case B_AQUEDUCT: case B_PYLON: case B_WIZTOWER: case B_BANK: case B_THEATRE: return 380;
            default: return 260;
        }
    }
    return 0;
}

void World::startBuilding(int tile, uint8_t type) {
    const int t = rules.construction ? constructTime(type) : 0;
    if (t <= 0) return (void)(bld[size_t(tile)] = type);
    if (!blvl.empty()) blvl[size_t(tile)] = 0;
    bld[size_t(tile)] = B_SCAFFOLD;
    scaffolds.push_back({int32_t(tile), type, uint16_t(t), uint16_t(t)});
}

uint8_t World::scaffoldType(int tile) const {
    for (const Scaffold& s : scaffolds)
        if (s.tile == tile) return s.type;
    return 0;
}

namespace {
struct UpDef { uint8_t b; const char* name[4]; const char* gives[4]; int wood[4], stone[4]; };
const UpDef kUp[8] = { // index = World::Village::up slot; four upgrades take a building from level 1 to level 5
    {B_HOUSE, {"Townhouse", "Terrace", "Apartment block", "Tower flats"}, {"Room for four more people", "Room for four more again", "Room for four more again", "Room for four more again"}, {8, 12, 18, 26}, {6, 14, 24, 40}},
    {B_FARM, {"Irrigated farm", "Orchard farm", "Terraced farm", "Seed-bred farm"}, {"+0.35 food each step", "+0.35 food more", "+0.35 food more", "+0.35 food more"}, {6, 10, 15, 22}, {4, 8, 14, 22}},
    {B_MILL, {"Water mill", "Great mill", "Steam mill", "Dynamo mill"}, {"+0.4 food each step", "+0.4 food more", "+0.4 food more", "+0.4 food more"}, {8, 12, 18, 26}, {8, 14, 24, 38}},
    {B_TOWER, {"Reinforced tower", "Fortified tower", "Bastion tower", "Citadel tower"}, {"Arrows hit 30% harder", "Arrows hit 30% harder again", "Arrows hit 30% harder again", "Arrows hit 30% harder again"}, {10, 14, 20, 30}, {14, 22, 36, 56}},
    {B_LIBRARY, {"Academy", "Great library", "Grand archive", "Athenaeum"}, {"Books come faster; +0.08 sorcery research", "Books come faster still", "Books come faster still", "Books come faster still"}, {10, 16, 24, 36}, {18, 30, 48, 74}},
    {B_MARKET, {"Bazaar", "Exchange", "Merchants' hall", "Grand exchange"}, {"+0.25 food and +0.2 stone each step", "+0.25 food and +0.2 stone more", "+0.25 food and +0.2 stone more", "+0.25 food and +0.2 stone more"}, {10, 14, 22, 32}, {10, 20, 34, 52}},
    {B_TEMPLE, {"Grand temple", "Cathedral hall", "Basilica", "Great cathedral"}, {"Room for more worshippers; +0.1 loyalty each step", "Room for more again; +0.1 loyalty more", "Room for more again; +0.1 loyalty more", "Room for more again; +0.1 loyalty more"}, {8, 12, 18, 28}, {16, 28, 46, 70}},
    {B_BARRACKS, {"Drill hall", "War hall", "Garrison keep", "War academy"}, {"The armoury fills faster", "The armoury fills faster still", "The armoury fills faster still", "The armoury fills faster still"}, {10, 14, 22, 32}, {14, 22, 36, 56}},
};
const char* const kTierNames[5] = {"village", "town", "city", "metropolis", "world city"};
int upSlot(uint8_t b) {
    for (int k = 0; k < 8; ++k)
        if (kUp[k].b == b) return k;
    return -1;
}
} // namespace

World::UpgradeInfo World::upgradeInfo(int tile) const {
    UpgradeInfo u;
    const uint8_t b = bld[size_t(tile)];
    const int s = upSlot(b);
    if (s < 0) return u;
    u.exists = true, u.level = uint8_t(bldLevel(tile));
    const Village* v = own[size_t(tile)] && own[size_t(tile)] <= villages.size() ? &villages[own[size_t(tile)] - 1] : nullptr;
    const int L = std::min<int>(u.level, 3);
    if (u.level) u.cur = kUp[s].name[u.level - 1];
    u.name = kUp[s].name[L], u.gives = kUp[s].gives[L], u.wood = kUp[s].wood[L], u.stone = kUp[s].stone[L];
    if (v && v->kingdom && kingdoms[v->kingdom - 1].techs >> TC_ENGINEERING & 1) u.wood = u.wood * 3 / 4, u.stone = u.stone * 3 / 4; // engineers build cheaper
    if (v && v->kingdom && kingdoms[v->kingdom - 1].techs >> TC_ARCHITECTURE & 1) u.wood = u.wood * 5 / 6, u.stone = u.stone * 5 / 6; // and architects cheaper still
    if (u.level >= 4) u.why = "Fully upgraded (level 5)";
    else if (!v) u.why = "Belongs to no village";
    else if (v->tier < u.level + 1) u.why = std::string("Needs a ") + kTierNames[u.level + 1];
    else if (v->wood < float(u.wood) || v->stone < float(u.stone)) u.why = "Needs " + std::to_string(u.wood) + " wood and " + std::to_string(u.stone) + " stone in store";
    else u.allowed = true;
    return u;
}

bool World::upgradeBuilding(int tile) {
    const UpgradeInfo u = upgradeInfo(tile);
    if (!u.allowed) return false;
    Village& v = villages[own[size_t(tile)] - 1];
    v.wood -= float(u.wood), v.stone -= float(u.stone);
    if (blvl.empty()) blvl.assign(bld.size(), 0);
    ++blvl[size_t(tile)];
    addFx(FX_DUST, float(tile % W) + 0.5f, float(tile / W) + 0.5f, 1.5f);
    if (blvl[size_t(tile)] >= 2 || rng.chance(0.3f)) addLog(v.name + " raised a " + u.name + ".", float(tile % W), float(tile / W));
    return true;
}

void World::autoUpgrade(Village& v) { // a town that can spare the stock upgrades one building now and then
    if (v.tier < 1 || !rng.chance(0.12f)) return;
    for (int tries = 0; tries < 6 && !v.blds.empty(); ++tries) {
        const int i = v.blds[size_t(rng.below(int(v.blds.size())))];
        if (bld[size_t(i)] != B_SCAFFOLD && upgradeInfo(i).exists && upgradeInfo(i).allowed && v.wood >= upgradeInfo(i).wood + 15 && v.stone >= upgradeInfo(i).stone + 10) {
            upgradeBuilding(i);
            return;
        }
    }
}

int World::townPlan(const Village& v) const {
    if (v.tier >= 3) return v.tier >= 4 ? 7 : 6; // a metropolis redraws itself as royal checkers, a world city as a diamond (wiki: town plan traits)
    const int p = planOf(kingdoms[v.kingdom - 1]);
    return p ? p : v.tier >= 1 || v.houses >= 5 ? (v.id % 2 ? 4 : 1) : 0; // a handful of huts grows as it pleases; once it is a settled place it draws up streets, a cross at the hall or a grid of blocks
}

void World::tidyTown(Village& v) { // effort: people with hands to spare make the town core fit to look at, a tile or two at a time
    if ((v.tier < 1 && v.houses < 5) || v.pop < 12 || !rng.chance(0.6f)) return;
    const int R = 5 + 3 * v.tier + int(std::sqrt(float(v.houses)));
    int work = 2 + v.pop / 20; // the more hands, the more tiles tidied per visit
    for (int n = 0; n < 24 * work && work > 0; ++n) {
        const int dx = rng.below(2 * R + 1) - R, dy = rng.below(2 * R + 1) - R, x = v.x + dx, y = v.y + dy;
        if (!in(x, y) || std::hypot(float(dx), float(dy)) > float(R)) continue;
        const int i = idx(x, y);
        if (own[size_t(i)] != v.id || bld[size_t(i)] || fire[size_t(i)]) continue;
        const uint8_t t = tile[size_t(i)];
        const bool grove = (dx & 3) == 2 && (dy & 3) == 2; // a tree is left standing on a lattice: parks, not stumps
        if (t == T_FOREST && !grove) tile[size_t(i)] = T_GRASS, veg[size_t(i)] = 60, v.wood += 2.f;
        else if (t == T_SWAMP) tile[size_t(i)] = T_GRASS, veg[size_t(i)] = 80; // drained and sown (fungus is left to the gods' own hazards)
        else if (t == T_HILL && v.tier >= 2 && !ore[size_t(i)] && std::hypot(float(dx), float(dy)) < 3.f + 2.f * float(v.tier)) tile[size_t(i)] = T_GRASS, elev[size_t(i)] = uint8_t(kTiles[T_GRASS].elev + rng.below(8)), veg[size_t(i)] = 80, v.stone += 2.f; // levelled for building
        else continue;
        v.distTick = tick - 100000;
        addFx(FX_DUST, float(x) + 0.5f, float(y) + 0.5f, 1.2f);
        --work;
    }
}

// The streets of a plan: the lanes between the building lattice (fitsPlan), seen from the hall.
static bool onStreet(int plan, int dx, int dy) {
    auto m = [](int a, int n) { return ((a % n) + n) % n; };
    switch (plan) {
        case 1: return m(dx, 3) == 1 || m(dy, 3) == 1;
        case 2: return m(dy, 3) == 1;
        case 3: { const float r = std::hypot(float(dx), float(dy)); return std::fabs(r - (4.f * std::floor(r / 4.f) + 2.f)) < 0.5f; }
        case 4: return dx == 0 || dy == 0;
        case 5: return m(dx + dy, 4) == 2;
        case 6: return !fitsPlan(6, dx, dy);
        case 7: return (std::abs(dx) + std::abs(dy)) % 4 == 2;
        default: return false;
    }
}

void World::layStreets(Village& v) { // effort: a settled town lays dirt lanes along its plan, paves them in a town, and raises a plaza fountain and lamp posts as it grows
    if ((v.tier < 1 && v.houses < 6) || v.pop < 14) return;
    const int plan = townPlan(v);
    if (!plan) return;
    const int R = 4 + 3 * v.tier + int(std::sqrt(float(v.houses)));
    if (!v.fountains && v.tier >= 1 && v.stone >= 30.f) { // the plaza fountain, a few steps from the hall
        static const int off[8][2] = {{0, 3}, {3, 0}, {0, -3}, {-3, 0}, {2, 3}, {-2, 3}, {3, 2}, {-3, -2}};
        for (const auto& o : off) {
            const int x = v.x + o[0], y = v.y + o[1];
            if (!in(x, y)) continue;
            const int i = idx(x, y);
            if ((bld[size_t(i)] && bld[size_t(i)] != B_RUIN) || fire[size_t(i)] || own[size_t(i)] != v.id || tile[size_t(i)] <= T_WATER || tile[size_t(i)] == T_MOUNTAIN || tile[size_t(i)] == T_LAVA || tile[size_t(i)] == T_FOREST) continue;
            bld[size_t(i)] = B_FOUNTAIN, v.blds.push_back(i), v.stone -= 25.f;
            addFx(FX_DUST, float(x) + 0.5f, float(y) + 0.5f, 1.4f);
            return;
        }
    }
    int work = 3 + v.pop / 25;
    for (int n = 0; n < 40 && work > 0; ++n) {
        const int dx = rng.below(2 * R + 1) - R, dy = rng.below(2 * R + 1) - R, x = v.x + dx, y = v.y + dy;
        if (!in(x, y) || (dx == 0 && dy == 0) || std::hypot(float(dx), float(dy)) > float(R) || !onStreet(plan, dx, dy)) continue;
        const int i = idx(x, y);
        const uint8_t t = tile[size_t(i)];
        if (own[size_t(i)] != v.id || bld[size_t(i)] || fire[size_t(i)] || t <= T_WATER || t == T_MOUNTAIN || t == T_LAVA || t == T_FOREST || t == T_WALL || t == T_SWAMP) continue;
        if (road[size_t(i)] == 0 && v.wood >= 0.3f) road[size_t(i)] = kRoadDirt, v.wood -= 0.3f, --work;
        else if (road[size_t(i)] == kRoadDirt && v.tier >= 1 && v.stone >= 0.6f) road[size_t(i)] = kRoadPaved, v.stone -= 0.6f, --work;
        else if (road[size_t(i)] == kRoadPaved && v.tier >= 2 && v.stone >= 2.f && ((dx * 3 + dy * 5) & 7) == 0) { // lamp posts on the paved lanes, a few tiles apart
            bool near = false;
            for (int yy = y - 3; yy <= y + 3 && !near; ++yy)
                for (int xx = x - 3; xx <= x + 3 && !near; ++xx) near = in(xx, yy) && bld[idx(xx, yy)] == B_LAMP;
            if (!near) bld[size_t(i)] = B_LAMP, v.stone -= 1.5f, --work;
        }
    }
}

void World::clearRubble(Village& v) { // effort: a village with hands to spare clears a heap now and then, and keeps the stone and timber
    if (v.pop < 6 || !rng.chance(0.08f)) return;
    const int R = 6 + v.tier * 2 + int(std::sqrt(float(v.houses)));
    for (int n = 0; n < 24; ++n) {
        const int x = v.x + rng.below(2 * R + 1) - R, y = v.y + rng.below(2 * R + 1) - R;
        if (!in(x, y)) continue;
        const int i = idx(x, y);
        if (bld[size_t(i)] != B_RUBBLE || (own[size_t(i)] && own[size_t(i)] != v.id)) continue; // (v.d() is a cache that a load leaves empty, so it must not steer the sim)
        bld[size_t(i)] = B_NONE, v.stone += 1.5f, v.wood += 1.f, v.distTick = tick - 100000; // the cleared tile may open a path: redo the distance field
        addFx(FX_DUST, float(x) + 0.5f, float(y) + 0.5f, 1.2f);
        return;
    }
}

void World::weatherRuins() { // a light ruin left alone collapses in time (about eight years on average)
    for (size_t i = 0; i < bld.size(); ++i)
        if (bld[i] == B_RUIN && rng.chance(256.f / (8.f * YEAR))) bld[i] = B_RUBBLE;
}

void World::constructStep() {
    for (size_t k = 0; k < scaffolds.size();) {
        Scaffold& s = scaffolds[k];
        if (bld[size_t(s.tile)] != B_SCAFFOLD) { // razed while building: forget it
            scaffolds.erase(scaffolds.begin() + long(k));
            continue;
        }
        if (!rules.construction || s.left <= 8) {
            bld[size_t(s.tile)] = s.type;
            addFx(FX_DUST, float(s.tile % W) + 0.5f, float(s.tile / W) + 0.5f, 1.5f);
            scaffolds.erase(scaffolds.begin() + long(k));
            continue;
        }
        const uint16_t ownerV = own[size_t(s.tile)];
        const bool mech = ownerV && ownerV <= villages.size() && villages[ownerV - 1].kingdom && (kingdoms[villages[ownerV - 1].kingdom - 1].techs >> TC_MECHANICS & 1);
        s.left = uint16_t(s.left - (mech && s.left > 12 ? 12 : 8)); // mechanics: cranes and gears
        ++k;
    }
}

bool World::place(Village& v, Bld b) {
    const float R = (b == B_HOUSE ? 2.5f : b == B_DOCK || b == B_MINE || b == B_LIGHTHOUSE || b == B_QUARRY ? 10.f : 5.f) + std::sqrt(float(v.houses + v.farms)) * 1.6f;
    for (int n = 0; n < 40; ++n) {
        int x = v.x + int(rng.range(-R, R)), y = v.y + int(rng.range(-R, R));
        if (!in(x, y)) continue;
        int i = idx(x, y);
        Tile t = Tile(tile[i]);
        if ((bld[i] && bld[i] != B_RUIN) || fire[i] || (own[i] && own[i] != v.id) || v.d(x, y) == 0xFFFF) continue; // a light ruin is built over (repaired)
        if (n < 26 && b != B_FARM && b != B_DOCK && b != B_MINE && b != B_LIGHTHOUSE && b != B_QUARRY && !fitsPlan(townPlan(v), x - v.x, y - v.y)) continue; // the last tries ignore the plan, so a cramped town still grows
        if (b == B_FARM ? t != T_GRASS : b == B_MINE || b == B_QUARRY ? t != T_HILL : (t <= T_WATER || t == T_LAVA || t == T_MOUNTAIN || t == T_WALL)) continue;
        if (b == B_DOCK || b == B_LIGHTHOUSE) { // a dock and a lighthouse stand on the shore
            bool shore = false;
            for (int d = 0; d < 4; ++d) shore |= in(x + (d == 0) - (d == 1), y + (d == 2) - (d == 3)) && tile[idx(x + (d == 0) - (d == 1), y + (d == 2) - (d == 3))] <= T_WATER;
            if (!shore) continue;
        }
        if (t == T_FOREST && kFolk[v.kind - K_HUMAN].clearing > 0) tile[i] = T_GRASS; // Mossborn build among the trees
        const bool mend = bld[i] == B_RUIN;
        startBuilding(i, b);
        if (mend && bld[i] == B_SCAFFOLD && !scaffolds.empty()) scaffolds.back().left /= 2; // mending goes at twice the speed
        if (b == B_FARM) veg[i] = 0;
        v.blds.push_back(i);
        claim(v, x, y, b == B_HOUSE ? 5 : 2);
        return true;
    }
    return false;
}

void World::stepVillage(Village& v) {
    if (ex.vs.size() <= villages.size()) ex.vs.resize(villages.size() + 1); // a village founded this tick has no extras yet
    std::erase_if(v.blds, [&](int i) { return own[i] != v.id || bld[i] == B_NONE || bld[i] == B_RUIN; });
    v.houses = v.farms = v.mills = v.towers = v.docks = v.mines = v.libraries = 0;
    v.temples = v.barracks = v.markets = v.wells = v.dummies = v.stockpiles = v.bonfires = v.spires = v.batteries = v.statues = v.gardens = v.fountains = v.labs = v.plants = v.radars = 0; // recount all (these used to pile up every step)
    bool hall = false;
    std::fill(std::begin(v.up), std::end(v.up), 0);
    for (int i : v.blds) {
        if (const int us = upSlot(builtType(i)); us >= 0) v.up[us] += bldLevel(i);
        v.houses += builtType(i) == B_HOUSE, v.farms += builtType(i) == B_FARM, hall |= builtType(i) == B_HALL;
        v.mills += builtType(i) == B_MILL, v.towers += builtType(i) == B_TOWER, v.docks += builtType(i) == B_DOCK, v.mines += builtType(i) == B_MINE, v.libraries += builtType(i) == B_LIBRARY, v.statues += builtType(i) == B_STATUE, v.gardens += builtType(i) == B_GARDEN, v.fountains += builtType(i) == B_FOUNTAIN;
        v.temples += builtType(i) == B_TEMPLE, v.barracks += builtType(i) == B_BARRACKS, v.markets += builtType(i) == B_MARKET, v.wells += builtType(i) == B_WELL, v.dummies += builtType(i) == B_DUMMY;
        v.stockpiles += builtType(i) == B_STOCKPILE, v.bonfires += builtType(i) == B_BONFIRE, v.spires += builtType(i) == B_SPIRE, v.batteries += builtType(i) == B_BATTERY;
        v.labs += builtType(i) == B_LAB, v.plants += builtType(i) == B_POWER, v.radars += builtType(i) == B_RADAR;
    }
    if (v.planned) {
        if (tick - v.founded > 5 * YEAR) destroyVillage(v, "");
        return;
    }
    if (v.pop == 0) { // abandoned: the buildings and borders decay bit by bit over a year or two before the place is gone (wiki, Villages)
        uint8_t& decay = ex.vs[v.id].pad[1];
        if (decay == 0) addLog(v.name + " was abandoned and began to decay", float(v.x), float(v.y));
        if (++decay >= 40) return destroyVillage(v, "crumbled away");
        for (int i : v.blds)
            if (own[i] == v.id && bld[i] && bld[i] != B_RUIN && razable(bld[i]) && rng.chance(0.12f)) bld[i] = bld[i] == B_FARM ? B_NONE : B_RUIN;
        for (int k = 0; k < 6; ++k) { // the border shrinks too
            const int i = idx(std::clamp(v.x + rng.below(41) - 20, 0, W - 1), std::clamp(v.y + rng.below(41) - 20, 0, H - 1));
            if (own[i] == v.id && rng.chance(0.5f)) own[i] = 0;
        }
        return;
    }
    ex.vs[v.id].pad[1] = 0;
    cultureVillageStep(v);
    loreStep(v);
    if (tick - v.distTick > 3000) buildField(v);
    if (!hall && v.wood >= 10 && !fire[idx(v.x, v.y)] && passable(kinds[K_HUMAN], float(v.x), float(v.y))) v.wood -= 10, raiseHall(v);

    const FolkDef& f = kFolk[v.kind - K_HUMAN];
    const auto sky = skyCounts(v);
    const int houseEq = v.houses + v.up[0] + 2 * sky[B_APARTMENT - B_SKY0] + 5 * sky[B_SKYSCRAPER - B_SKY0]; // a block of flats houses as many as two houses, a skyscraper five
    const int room = 5 + houseEq * (4 + (kingdoms[v.kingdom - 1].techs >> TC_MEDICINE & 1) + (kingdoms[v.kingdom - 1].techs >> TC_ARCHITECTURE & 1) + (knows(v.kingdom, M_AUTOMATION) ? 1 : 0));
    static const int capBase[] = {8, 14, 22, 32, 44}; // houses a village, town, city, metropolis and world city can hold: about 37, 61, 93, 133 and 181 people
    const uint64_t cu = kingdoms[v.kingdom - 1].customs;
    const int capN = int(100.f * std::max(0.3f, 1.f + v.fx[MOD_HOUSE])), capD = 100; // Close Quarters x1.5, Wide Hearths x0.8, ... (Traits.hpp)
    const int civic = 2 * v.temples + v.up[6] + 3 * std::min(1, v.wells) + 3 * std::min(2, v.statues) + std::min(3, v.dummies) + std::min(4, v.gardens); // wiki: temples, wells, statues and dummies all make room for more houses
    const int cap[] = {capBase[0] * capN / capD + civic, capBase[1] * capN / capD + civic, capBase[2] * capN / capD + civic, capBase[3] * capN / capD + civic, capBase[4] * capN / capD + civic};
    static const int tierCost[] = {30, 80, 150, 260};
    const Kingdom& rk = kingdoms[v.kingdom - 1];
    if (v.tier < 4 && houseEq >= cap[v.tier] && v.stone >= tierCost[v.tier] && (v.tier < 2 || std::max(rk.tech, rk.arcana) >= v.tier - 1)) { // quarried stone turns a village into a town, and on to a world city once the realm has the learning for it
        v.stone -= tierCost[v.tier], ++v.tier;
        addLog(v.name + " grew into a " + kTierNames[v.tier], float(v.x), float(v.y));
    }
    if (v.pop >= room - 1 && v.houses < cap[v.tier] && v.wood >= 8 && place(v, B_HOUSE)) v.wood -= 8;
    if (v.farms < v.pop / 3 + 1 && v.wood >= 3 && place(v, B_FARM)) v.wood -= 3;
    // Works: a mill raises every harvest, a dock brings in fish, a mine brings up stone, towers shoot raiders.
    if (v.mills < 1 + v.tier && v.farms >= 6 * (v.mills + 1) && v.wood >= 14 && place(v, B_MILL)) v.wood -= 10;
    const bool tides = v.kind == K_TIDECALLER; // they live off the sea: docks sooner, more of them, and each worth triple
    if (v.docks < (tides ? 2 : 1) && v.pop >= (tides ? 5 : 10) && v.wood >= 16 && place(v, B_DOCK)) v.wood -= 12;
    if (v.mines < 1 + v.tier && v.pop >= 12 && v.wood >= 14 && place(v, B_MINE)) v.wood -= 10;
    if (v.tier && v.towers < v.tier * 2 + (cu & CU_TOWERS ? 2 : 0) && v.stone >= 40 && place(v, B_TOWER)) v.stone -= 15;
    Kingdom& realm = kingdoms[v.kingdom - 1];
    if (v.tier >= 1 && !v.libraries && v.stone >= 50 && place(v, B_LIBRARY)) v.stone -= 40; // towns raise a library
    // Civic works from the wiki's list: bonfire, well, temple, barracks, markets, training dummies, stockpile; and the realm's own doctrine buildings.
    if (!v.bonfires && v.houses >= 1 && v.wood >= 2 && place(v, B_BONFIRE)) v.wood -= 2;
    else if (!v.wells && v.pop >= 8 && v.wood >= 6 && place(v, B_WELL)) v.wood -= 6;
    else if (v.tier >= 1 && !v.temples && v.pop >= 20 && v.stone >= 30 && place(v, B_TEMPLE)) v.stone -= 25;
    else if (v.tier >= 1 && !v.barracks && v.pop >= 20 && v.stone >= 25 && v.wood >= 15 && place(v, B_BARRACKS)) v.stone -= 20, v.wood -= 12;
    else if (v.tier >= 1 && v.markets < 3 && v.pop >= 16 * (v.markets + 1) && v.wood >= 14 && place(v, B_MARKET)) v.wood -= 12;
    else if (v.barracks && v.dummies < 3 && v.wood >= 10 && place(v, B_DUMMY)) v.wood -= 8;
    else if (v.tier >= 1 && !v.stockpiles && v.wood >= 20 && place(v, B_STOCKPILE)) v.wood -= 15;
    else if (v.tier >= 1 && realm.arcana >= 2 && v.libraries && v.spires < (v.tier >= 2 && realm.arcana >= 3 ? 2 : 1) && v.stone >= 50 && place(v, B_SPIRE)) v.stone -= 45;
    else if (v.tier >= 1 && realm.tech >= 2 && v.batteries < (v.tier >= 2 && realm.tech >= 3 ? 2 : 1) && v.stone >= 60 && place(v, B_BATTERY)) v.stone -= 50;
    // Advanced works: a laboratory (technology 1) feeds both schools of research, radar (1, needs a lab) watches for raiders, a power plant (2) drives the workshops, batteries and laboratories.
    else if (v.tier >= 1 && realm.tech >= 1 && v.labs < (v.tier >= 2 ? 2 : 1) && v.stone >= 45 && v.wood >= 20 && place(v, B_LAB)) v.stone -= 40, v.wood -= 15;
    else if (v.tier >= 1 && realm.tech >= 1 && v.labs && !v.radars && v.stone >= 55 && place(v, B_RADAR)) v.stone -= 45;
    else if (v.tier >= 1 && realm.tech >= 2 && v.labs && v.mines && !v.plants && v.stone >= 70 && place(v, B_POWER)) v.stone -= 60;
    arcaneBuild(v, realm);
    skylineBuild(v, realm);
    skylineWork(v, realm);
    upgradeMastery(v, realm);
    const bool wars = !realm.wars.empty();
    // What they do, once a step each.
    for (int i : v.blds) {
        const int bx = i % W, by = i / W;
        if (bld[i] == B_MINE) { // a mine turns up deposits in the hills around it, and the miners carry them home
            if (rng.chance(0.02f)) {
                const int ox = bx + rng.below(15) - 7, oy = by + rng.below(15) - 7;
                if (in(ox, oy) && tile[idx(ox, oy)] == T_HILL && !bld[idx(ox, oy)] && !ore[idx(ox, oy)]) {
                    const int roll = rng.below(100);
                    ore[idx(ox, oy)] = uint8_t(roll < 55 ? 1 : roll < 85 ? 2 : roll < 97 ? 3 : 4);
                }
            }
            for (int s = 0; s < 6; ++s) {
                const int ox = bx + rng.below(15) - 7, oy = by + rng.below(15) - 7;
                if (in(ox, oy) && ore[idx(ox, oy)] >= 1 && ore[idx(ox, oy)] <= 4) {
                    const int type = ore[idx(ox, oy)];
                    ore[idx(ox, oy)] = 0, ++v.metal[type - 1], v.rare += oreValue(type, v.kind), v.money += 3.f * float(type); // ore sold for coin
                    if (cataRand(0x6E3u, uint32_t(tick), uint32_t(ox * 4099 + oy)) < 0.2f) v.mat[MT_GEM - 1] += 1.f; // and now and then a gem
                    break;
                }
            }
        }
        if (bld[i] == B_WELL) { // puts out fires around it and mends whoever drinks
            for (int y = by - 6; y <= by + 6; ++y)
                for (int x = bx - 6; x <= bx + 6; ++x)
                    if (in(x, y)) fire[idx(x, y)] = 0;
            forNear(float(bx), float(by), 5.f, [&](Creature& o) { if (!o.dead && o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + 2.f); });
        } else if (bld[i] == B_TEMPLE) { // calm and learning
            forNear(float(bx), float(by), 10.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind)) o.joy = uint8_t(std::min(100, o.joy + 3)); });
            realm.lore += 0.5f;
        } else if (bld[i] == B_BARRACKS || bld[i] == B_DUMMY) { // drill: fighters nearby sharpen up, dummies sometimes leave a lasting trait
            const float rad = bld[i] == B_BARRACKS ? 8.f : 5.f;
            forNear(float(bx), float(by), rad, [&](Creature& o) {
                if (o.dead || !isFolk(o.kind) || o.village != v.id || o.age < kinds[o.kind].adultAge) return;
                if (rng.chance(bld[i] == B_BARRACKS ? 0.05f : 0.04f)) o.warfare = uint8_t(std::min(100, o.warfare + 1));
                if (bld[i] == B_DUMMY && rng.chance(0.003f)) o.traits = addTraits(o.traits, TR_STRONG);
            });
        } else if (bld[i] == B_CIRCLE && rng.chance(0.03f * (wars ? 2.5f : 1.f))) { // a summoning circle binds a guardian for the realm, up to a cap
            int bound = 0;
            for (auto& o : cr) bound += !o.dead && o.bound == v.kingdom;
            if (bound < 2 + 2 * v.circles && bound < 10 && v.stone >= 6) {
                static const Kind kinds3[] = {K_FIREEL, K_STORMEL, K_GOLEM};
                const Kind kd = kinds3[(unsigned(v.id) + unsigned(bound)) % (realm.arcana >= 3 ? 3u : 2u)];
                if (summonBound(v.kingdom, kd, float(bx) + 0.5f, float(by) + 1.5f)) {
                    v.stone -= 6;
                    if (rng.chance(0.5f)) addLog(v.name + " bound a " + (kd == K_GOLEM ? "stone golem" : kinds[kd].name) + " to the service of " + realm.name, float(bx), float(by));
                }
            }
        } else if (bld[i] == B_SPIRE || bld[i] == B_BATTERY) { // heavy defences: bolts of sorcery, or cannon shot with splash
            const bool spire = bld[i] == B_SPIRE;
            const float reach = spire ? 14.f : 16.f;
            const float power = spire ? 10.f + 7.f * float(realm.arcana) : 14.f + 9.f * float(realm.tech);
            int shots = 2 + (v.alert ? 1 : 0) + (!spire && v.plants ? 1 : 0); // radar warning and a power plant each add a shot
            forNear(float(bx), float(by), reach, [&](Creature& o) {
                if (shots <= 0 || o.dead) return;
                if (!(isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) || o.st[ST_OUTLAW]) : isMonster(o.kind))) return;
                --shots, o.hp -= power;
                addFx(spire ? FX_BOLT : FX_BLAST, o.x, o.y, spire ? 1.f : 1.4f);
                if (spire && realm.arcana >= 3) o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 150);
                if (!spire) forNear(o.x, o.y, 2.f, [&](Creature& p) { if (&p != &o && !p.dead && (isFolk(p.kind) ? atWar(v.kingdom, kingdomOf(p)) : isMonster(p.kind))) p.hp -= power * 0.5f; });
            });
        }
    }
    for (int s = 0; s < 4; ++s) { // villagers pick fruit from bushes within a short walk of the hall; the bush regrows nearby
        const int ox = v.x + rng.below(21) - 10, oy = v.y + rng.below(21) - 10;
        if (in(ox, oy) && ore[idx(ox, oy)] == 5 && v.d(ox, oy) != 0xFFFF) {
            v.food += 4.f;
            if (rng.chance(0.5f)) ore[idx(ox, oy)] = 0;
            const int nx = ox + rng.below(5) - 2, ny = oy + rng.below(5) - 2;
            if (in(nx, ny) && !ore[idx(nx, ny)] && !bld[idx(nx, ny)] && (tile[idx(nx, ny)] == T_GRASS || tile[idx(nx, ny)] == T_FOREST) && rng.chance(0.6f)) ore[idx(nx, ny)] = 5;
            break;
        }
    }
    autoUpgrade(v);
    clearRubble(v);
    tidyTown(v);
    layStreets(v);
    if ((v.tier >= 1 || v.houses >= 5) && v.gardens < 2 * v.tier + 2 && v.houses >= 4 * (v.gardens + 1) && v.wood >= 12 && place(v, Bld(B_GARDEN))) v.wood -= 12; // a planned town lays out pleasure gardens as it grows
    techStep(v, sky[B_ACADEMY - B_SKY0]);
    v.food += 0.35f * float(v.up[1]) + 0.4f * float(v.up[2]) + 0.25f * float(v.up[5]), v.stone += 0.2f * float(v.up[5]); // upgraded farms, mills and markets
    v.loyalty = std::min(100.f, v.loyalty + 0.1f * float(v.up[6])), v.arms = std::min(60.f, v.arms + 0.05f * float(v.up[7]));
    if (v.up[4] && v.kingdom) kingdoms[v.kingdom - 1].arcPts += 0.08f * float(v.up[4]);
    v.food += 0.25f * float(v.markets) + (v.stockpiles ? 0.02f * float(v.pop) : 0.f); // traders bring goods; a stockpile wastes less
    if (v.libraries && v.pop >= 6 && rng.chance(0.02f * std::max(0.2f, 1.f + v.fx[MOD_BOOK] + 0.4f * float(v.up[4])))) writeBook(v); // a scholar finishes a book
    if (!v.libraries && v.books > 0) loseBooks(v, true); // the library is gone, and the books with it
    realm.lore += 0.04f * float(v.books); // learning accumulates
    for (int i : v.blds)
        if (bld[i] == B_WONDER) realm.lore += 12; // a wonder keeps a realm's scholars busy
    if (v.tier >= 2 && realm.age >= 2 && v.stone >= 120) { // one wonder per realm, raised by a great city in the Iron Age or later
        bool has = false;
        for (auto& u : villages)
            if (u.alive && u.kingdom == v.kingdom)
                for (int i : u.blds) has |= builtType(i) == B_WONDER;
        if (!has && place(v, B_WONDER)) v.stone -= 120, addLog(v.name + " raised a wonder for " + realm.name, float(v.x), float(v.y));
    }
    stepTech(v, realm);
    // Armoury: smiths turn spare stone and wood into arms; a village at war wears them out.
    if ((v.mines || v.tier) && v.stone > 25 && v.wood > 20) v.stone -= 0.6f, v.wood -= 0.6f, v.arms = std::min(60.f, v.arms + 0.4f * float(v.mines + v.tier));
    if (v.attack) v.arms = std::max(0.f, v.arms - 0.5f);
    const bool block = v.docks && blockaded(v); // an enemy fleet off the coast: no catch, no trade
    v.food += block ? -0.3f : (tides ? 0.75f : 0.25f) * (kingdoms[v.kingdom - 1].creed == 2 ? 1.5f : 1.f) * v.docks, v.stone += 0.15f * v.mines;
    if (block && rng.chance(0.03f)) addLog(v.name + " is blockaded by an enemy fleet", float(v.x), float(v.y));
    // Livestock: farms draw sheep and chickens to graze nearby, and the flock adds to the stores.
    int sheep = 0, hens = 0;
    for (auto& o : cr)
        if (!o.dead && (o.kind == K_SHEEP || o.kind == K_CHICKEN) && std::abs(o.x - float(v.x)) < 14 && std::abs(o.y - float(v.y)) < 14) ++(o.kind == K_SHEEP ? sheep : hens);
    v.food += 0.03f * float(sheep + hens);
    const bool wantHen = hens < 1 + v.farms / 2, wantSheep = sheep < 2 + v.farms / 2;
    if (v.farms >= 2 && (wantHen || wantSheep) && rng.chance(0.15f)) {
        int pick = rng.below(v.farms);
        for (int i : v.blds)
            if (bld[i] == B_FARM && pick-- == 0) {
                spawn(wantHen ? K_CHICKEN : K_SHEEP, float(i % W) + rng.range(-1.5f, 1.5f), float(i / W) + rng.range(-1.5f, 1.5f));
                break;
            }
    }
    if (v.kind == K_DWARF) v.stone += 0.15f * float(v.mines), v.arms = std::min(60.f, v.arms + 0.08f * float(v.mines + v.tier)); // dwarves: mines yield double and their smiths never rest
    if (v.kind == K_ELF && realm.arcana < 4) realm.arcPts += 0.03f * float(v.pop);                                                        // elves: a gift for the arcane
    if (v.kind == K_MAGI) realm.arcPts += 0.06f * float(v.pop) + 0.3f * float(v.libraries);                                              // the Magi live by study
    if (v.kind == K_PONDKIN) v.food += (ex.wx == WX_STORM ? 0.4f : 0.1f) * float(1 + v.houses / 3); // the wet is their harvest: a little always, much in a storm
    if (v.kind == K_FROSTBORN && season() > 0.6f) v.food += 0.35f * float(1 + v.houses / 3); // in winter their stores swell: preserved meat and ice cellars
    // Sorcerers: a library town may produce one (two in a city). Each practises its art on whatever is near.
    if (v.libraries && rng.chance(0.03f * (realm.focus == 2 ? 2.f : realm.focus == 1 ? 0.5f : 1.f))) {
        int have = 0;
        Creature* pick = nullptr;
        int seen = 0;
        for (auto& o : cr)
            if (!o.dead && o.village == v.id) {
                have += o.calling != CL_NONE;
                if (!o.calling && o.age >= kinds[o.kind].adultAge && o.job != J_SOLDIER && rng.below(++seen) == 0) pick = &o;
            }
        if (pick && have < 1 + v.tier + (realm.arcana >= 2 ? 1 : 0) + (v.kind == K_MAGI ? 2 + v.tier : 0)) {
            pick->calling = uint8_t(1 + rng.below(CL_COUNT - 1));
            addLog(nameOf(*pick) + " of " + v.name + " took up the way of the " + kCallingNames[pick->calling], pick->x, pick->y);
        }
    }
    if (v.kind == K_DAWNKIN) // healers: anyone near the hall, of any people, mends
        for (auto& o : cr)
            if (!o.dead && std::fabs(o.x - v.x) < 7 && std::fabs(o.y - v.y) < 7 && o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + 4.f), o.sick = std::max<int>(0, o.sick - 200);
    // Loyalty: content, fed, well-ruled villages stay; hungry, overstretched or war-weary ones drift away.
    {
        const Kingdom& kr = kingdoms[v.kingdom - 1];
        float target = 52.f + float(kr.dip) * 0.25f + 6.f * float(v.tier) - 0.7f * float(std::min(kr.villages, 20));
        if (!kr.wars.empty()) target -= 8.f + warWeariness(kr.id); // a long, losing war wears the realm out
        if (kr.tax == 2) target -= 7.f; else if (kr.tax == 0) target += 5.f; // high tax angers, low tax pleases
        if (kr.crownAt > tick) target -= 6.f;                                // an empty throne unsettles everyone
        if (kr.villages > maxVillages(kr)) target -= 4.f * float(kr.villages - maxVillages(kr)); // an overstretched realm loses its grip on every village
        if (kr.persona == 3) target += 3.f;
        if (v.pop > 0) target += (v.joySum / float(v.pop) - 55.f) * 0.5f; // content people stay
        if (kr.creed == 4) target += 6.f; // mercy keeps the peace
        target += (kr.customs & CU_STATUES ? 4.f : 2.f) * float(std::min(v.statues, 5)) + (v.bonfires ? 2.f : 0.f) + 1.5f * float(std::min(v.gardens, 6)) + 2.f * float(std::min(v.fountains, 1)); // proud of its heroes; the bonfire is home; a pretty town is a loved one
        if (isCapital(v)) target += 12.f; // the capital is the realm's heart
        if (kr.tax == 2 && !isCapital(v) && v.food > 30.f && kr.id < capitals.size() && capitals[kr.id] && capitals[kr.id] <= villages.size()) { // high tax: the capital's granary fills
            Village& cap = villages[capitals[kr.id] - 1];
            const float take = (v.food - 30.f) * 0.04f;
            v.food -= take, cap.food += take * 0.9f;
        }
        v.loyalty += (std::clamp(target, 0.f, 100.f) - v.loyalty) * 0.06f;
        if (rules.rebellions && rules.diplomacy && !isCapital(v) && v.loyalty < 24.f && (ex.vs[v.id].soldiers >= 3 || v.loyalty < 8.f) && rng.chance(0.03f) && secede(v, 30)) { // a rebellion needs fighters (wiki: Rebellions)
            for (auto& u : villages)
                if (u.alive && u.kingdom == kingdoms.size()) u.loyalty = 55.f;
            return;
        }
    }
    if (rules.terramorph) { // the land becomes the kind of land the people love
        const Tile home = kFolk[v.kind - K_HUMAN].home;
        const int R = 4 + v.tier * 2 + std::min(4, v.houses / 6);
        for (int n = 0; n < 2; ++n) {
            const int x = v.x + rng.below(2 * R + 1) - R, y = v.y + rng.below(2 * R + 1) - R;
            if (!in(x, y)) continue;
            const int i = idx(x, y);
            const Tile t = Tile(tile[i]);
            if (bld[i] || t == home || (own[i] && own[i] != v.id)) continue;
            if (t == T_GRASS || t == T_FOREST || t == T_SAND || t == T_TUNDRA || t == T_DESERT || t == T_SWAMP || t == T_HILL || t == T_ASH)
                if (rng.chance(0.3f)) tile[i] = home, veg[i] = home == T_GRASS ? 60 : 0;
        }
    }
    if (rules.migrants && v.pop > 0 && v.pop < 10 && tick - v.lastMigrant > YEAR && rng.chance(0.06f) && roomForPeople(3)) { // handsome strangers drift in toward the hall's fire
        for (int n = 0; n < 3; ++n)
            if (Creature* c = spawn(Kind(v.kind), float(v.x) + rng.range(-2.f, 2.f), float(v.y) + rng.range(-2.f, 2.f))) {
                c->village = v.id, c->traits = addTraits(c->traits, TR_STRONG | TR_SWIFT | TR_HARDY), c->dip = uint8_t(std::max<int>(c->dip, 70));
                addFx(FX_SPARK, c->x, c->y, 1.5f);
            }
        v.lastMigrant = tick;
        addLog("Unreasonably handsome migrants gathered at the bonfire in " + v.name, float(v.x), float(v.y));
    }
    if (v.towers) {
        int shots = v.towers;
        for (auto& o : cr) {
            if (shots <= 0) break;
            if (o.dead || std::fabs(o.x - v.x) > 22 || std::fabs(o.y - v.y) > 22) continue;
            if (!(isFolk(o.kind) ? atWar(v.kingdom, kingdomOf(o)) : isMonster(o.kind))) continue;
            for (int i : v.blds)
                if (bld[i] == B_TOWER && std::hypot(o.x - i % W, o.y - i / W) < 7) {
                    o.hp -= (8 + 4 * kingdoms[v.kingdom - 1].age) * (1.f + v.fx[MOD_TOWER] + 0.3f * float(bldLevel(i)) + 0.25f * float(kingdoms[v.kingdom - 1].techs >> TC_MASONRY & 1) + 0.25f * float(kingdoms[v.kingdom - 1].techs >> TC_TACTICS & 1)) * (v.kind == K_ELF ? 1.5f : 1.f), --shots;
                    addShot(FX_ARROW, float(i % W) + 0.5f, float(i / W) - 0.6f, o.x, o.y);
                    addFx(FX_HIT, o.x, o.y, 0);
                    break;
                }
        }
    }
    if (rules.civBabies && roomForPeople() && v.pop < room && v.adults >= 2 && v.food > v.pop * 1.2f + 3 &&
        tick - v.lastBirth >= int64_t(float(f.birthEvery * 2 / std::max(1, v.adults / 8)) / std::max(0.3f, 1.f + v.fx[MOD_GROW]))) {
        conceive(v); // a mother is now Pregnant; the child is born when it ends (Repro.cpp)
    }

    if (rules.settling && v.pop >= 28 && v.adults >= 14 && tick - v.lastSettle > int(float(5 * YEAR) / std::max(0.3f, 1.f + v.fx[MOD_SETTLE]))) {
        v.lastSettle = tick;
        int sx = -1, sy = -1;
        for (int n = 0; n < 60; ++n) {
            float a = rng.range(0, TAU), r = rng.range(30, 60);
            int x = v.x + int(std::cos(a) * r), y = v.y + int(std::sin(a) * r);
            if (!in(x, y) || own[idx(x, y)] || bld[idx(x, y)] || v.d(x, y) == 0xFFFF) continue;
            Tile t = Tile(tile[idx(x, y)]);
            if (t <= T_WATER || t == T_SNOW) continue;
            bool clear = true;
            for (auto& u : villages) clear &= !u.alive || (u.x - x) * (u.x - x) + (u.y - y) * (u.y - y) >= 30 * 30;
            if (!clear) continue;
            sx = x, sy = y;
            if (t == f.home) break; // otherwise keep looking for their favourite ground
        }
        bool sea = false;
        for (int n = 0; sx < 0 && n < 40; ++n) { // nowhere left to walk to: look across the water
            float a = rng.range(0, TAU), r = rng.range(40, 90);
            int x = v.x + int(std::cos(a) * r), y = v.y + int(std::sin(a) * r);
            if (!in(x, y) || own[idx(x, y)] || bld[idx(x, y)]) continue;
            Tile t = Tile(tile[idx(x, y)]);
            if (t <= T_WATER || t == T_SNOW || t == T_MOUNTAIN || t == T_LAVA || t == T_WALL) continue;
            bool clear = true;
            for (auto& u : villages) clear &= !u.alive || (u.x - x) * (u.x - x) + (u.y - y) * (u.y - y) >= 30 * 30;
            if (clear) sx = x, sy = y, sea = true;
        }
        if (sx >= 0) {
            const uint16_t from = v.id;
            Village* nv = foundVillage(Kind(v.kind), sx, sy, v.kingdom, true);
            if (nv && sea) {
                nv->overseas = true;
                buildField(*nv);
                if (nv->d(v.x, v.y) == 0xFFFF) nv->alive = false, nv = nullptr; // no sea route either
            }
            if (!nv) return;
            float pack = std::min(v.food * 0.3f, 15.f);
            nv->food = pack, v.food -= pack, nv->parent = from;
            int sent = 0;
            for (auto& c : cr)
                if (c.village == from && sent < 6 && c.age >= kinds[c.kind].adultAge && c.job != J_SOLDIER)
                    c.village = c.follow = nv->id, c.job = J_HOME, c.carry = C_NONE, c.sail = sea, ++sent;
            if (sea && sent) ferry(v, *nv); // a boat goes with them
        }
    }

    { // Occupation (wiki, War): every soldier near the hall counts one, a watch tower ten for its owners. The strongest enemy force raises the capture,
      // which stalls at 5 until every defender is gone; defenders holding the field push it back.
        uint16_t foeK = 0;
        int foeF = 0, home = v.towers * 10, defenders = 0;
        std::pair<uint16_t, int> seen[6] = {};
        forNear(float(v.x) + 0.5f, float(v.y) + 0.5f, 7.f, [&](Creature& o) {
            if (o.dead || !isFolk(o.kind) || o.job != J_SOLDIER || !o.village) return;
            const uint16_t kd = kingdomOf(o);
            if (!kd) return;
            if (kd == v.kingdom || allied(kd, v.kingdom)) { ++home, ++defenders; return; }
            if (!atWar(kd, v.kingdom)) return;
            for (auto& sl : seen) {
                if (sl.first == kd) { ++sl.second; return; }
                if (!sl.first) { sl = {kd, 1}; return; }
            }
        });
        for (const Engine& e : engines) { // engines add weight to the realm that rolled them in
            if (e.to != v.id || e.from > villages.size() || std::hypot(e.x - float(v.x), e.y - float(v.y)) > 7.f) continue;
            const uint16_t kd = villages[e.from - 1].kingdom;
            for (auto& sl : seen) {
                if (sl.first == kd) { sl.second += engineWeight(e.type); break; }
                if (!sl.first) { sl = {kd, engineWeight(e.type)}; break; }
            }
        }
        for (auto& sl : seen)
            if (sl.second > foeF) foeF = sl.second, foeK = sl.first;
        if (foeF > home) {
            if (v.captor != foeK) v.capture = std::max(0, v.capture - 4); // a new claimant starts over
            v.captor = foeK;
            if (v.towers > 0 && v.capture >= 5) { // a village cannot be taken while a watch tower stands (wiki): the attackers go for the towers first
                for (int ti2 : v.blds) {
                    if (bld[ti2] != B_TOWER || !rng.chance(0.3f)) continue;
                    bool besieged = false;
                    forNear(float(ti2 % W) + 0.5f, float(ti2 / W) + 0.5f, 3.f, [&](Creature& o) { besieged |= !o.dead && isFolk(o.kind) && o.job == J_SOLDIER && kingdomOf(o) == foeK; });
                    if (besieged) { bld[ti2] = B_RUIN, addFx(FX_BLAST, float(ti2 % W) + 0.5f, float(ti2 / W) + 0.5f, 1.2f); if (rng.chance(0.5f)) addLog("A watch tower of " + v.name + " fell", float(ti2 % W), float(ti2 / W)); break; }
                }
            } else if (defenders == 0 || v.capture < 5) v.capture += 4;
        } else
            v.capture = std::max(0, v.capture - (foeF ? 4 : 3));
    }
    if (v.capture >= 30 && kingdom(v.captor) && v.captor != v.kingdom) {
        addLog(kingdoms[v.captor - 1].name + " captured " + v.name, float(v.x), float(v.y));
        lootBooks(v, v.captor); // the soldiers carry the library away
        Kingdom& lost = kingdoms[v.kingdom - 1];
        for (Creature& o : cr) { // the garrison is disbanded, and a ruler caught in the fall flees without a realm
            if (o.dead || o.village != v.id) continue;
            bump(o, -20); // was conquered (-20), and losing the capital is worse still
            if (const uint16_t cap = lost.id < capitals.size() ? capitals[lost.id] : 0; cap == v.id) bump(o, -10);
            if (o.job == J_SOLDIER) o.job = J_HOME;
            if (o.id == lost.king) addLog(lost.kingName + " fled the fall of " + v.name, o.x, o.y), lost.king = 0;
        }
        warTaken(v.captor, v.kingdom);
        v.kingdom = v.captor, v.capture = 0, v.attack = 0;
    }
}

void World::diplomacy() {
    for (auto& k : kingdoms) k.pop = k.villages = 0;
    for (auto& v : villages)
        if (v.alive) kingdoms[v.kingdom - 1].pop += v.pop, ++kingdoms[v.kingdom - 1].villages;
    statecraftStep();
    for (auto& k : kingdoms) { // remember where each realm's heart beats; once it has fallen its dead return there for a few years
        if (k.alive && k.id < capitals.size() && capitals[k.id] && capitals[k.id] <= villages.size() && villages[capitals[k.id] - 1].alive) k.hx = int16_t(villages[capitals[k.id] - 1].x), k.hy = int16_t(villages[capitals[k.id] - 1].y);
        if (!k.alive && k.hauntUntil > tick && rng.chance(0.5f)) {
            int near = 0;
            for (const Creature& c : cr) near += !c.dead && c.kind == K_SPECTRE && std::abs(c.x - float(k.hx)) < 10.f && std::abs(c.y - float(k.hy)) < 10.f;
            if (near < 3 && spawn(K_SPECTRE, float(k.hx) + rng.range(-3.f, 3.f), float(k.hy) + rng.range(-3.f, 3.f))) addFx(FX_DUST, float(k.hx), float(k.hy), 1.2f);
        }
    }
    for (auto& k : kingdoms)
        if (k.alive && k.villages == 0) {
            k.alive = false;
            addLog(k.name + " has fallen", 0, 0);
            if (k.hx >= 0) k.hauntUntil = tick + 6 * YEAR, addLog("The dead of " + k.name + " walk its ruined halls", float(k.hx), float(k.hy)); // a ghost realm
            while (!k.wars.empty()) setWar(k.id, k.wars.back(), false);
            while (!k.allies.empty()) setAlly(k.id, k.allies.back(), false);
        }
    // Rulers: the realm's deadliest, then oldest, adult. When one dies the next is crowned.
    std::vector<const Creature*> best(kingdoms.size() + 1, nullptr);
    std::vector<bool> reigning(kingdoms.size() + 1, false);
    for (auto& c : cr) {
        uint16_t kid = isFolk(c.kind) ? kingdomOf(c) : 0;
        if (!kid || c.age < kinds[c.kind].adultAge) continue;
        if (c.id == kingdoms[kid - 1].king) reigning[kid] = true;
        if (!best[kid] || betterRuler(kingdoms[kid - 1].customs, c, *best[kid], kingdoms[kid - 1].royal)) best[kid] = &c; // by the realm's succession custom; a royal clan's adults come first
    }
    std::vector<uint16_t> fractured; // realms whose royal house died out: they fall apart after the loop
    std::vector<uint16_t> shattered; // realms whose crown left the royal house; they break after the loop (a breakaway adds a realm)
    for (auto& k : kingdoms) {
        if (!k.alive || reigning[k.id] || !best[k.id]) continue;
        if (k.king) { // the king is dead: the throne stays empty for one to four months (wiki: Kings and Leaders)
            if (!k.crownAt) k.crownAt = tick + int64_t(1 + rng.below(4)) * (YEAR / 12);
            if (tick < k.crownAt) continue;
        }
        k.crownAt = 0;
        std::string heir = std::string(kTitles[best[k.id]->kind - K_HUMAN]) + " " + nameOf(*best[k.id]);
        const uint16_t oldRoyal = k.royal;
        const bool hadKing = k.king != 0;
        if (hadKing) addLog(k.kingName + " of " + k.name + " died; " + heir + " now rules", 0, 0);
        else if (tick > 60) addLog(heir + " took the crown of " + k.name, 0, 0);
        k.king = best[k.id]->id, k.kingName = heir, k.dip = best[k.id]->dip;
        if (const uint16_t fam = best[k.id]->fam; fam && fam <= families.size() && k.royal != fam) { // a new house takes the crown
            if (k.royal) addLog("House " + families[fam - 1].name + " now holds the crown of " + k.name, 0, 0);
            k.royal = fam;
            if (hadKing && oldRoyal && rng.chance(0.35f)) shattered.push_back(k.id);
        }
        if (hadKing && oldRoyal && oldRoyal <= families.size() && families[oldRoyal - 1].members == 0 && k.villages >= 3 && rng.chance(0.45f)) fractured.push_back(k.id); // no royal house is left
    }
    for (uint16_t id : fractured) fractureRealm(kingdoms[id - 1]);
    for (uint16_t id : shattered) shatterCrown(kingdoms[id - 1]);
    auto reachable = [](const Village& from, const Village& to) { return to.d(from.x, from.y) != 0xFFFF; };
    for (size_t ki = 0, kn = kingdoms.size(); ki < kn; ++ki) { // by index: a rebellion adds a kingdom
        Kingdom& k = kingdoms[ki];
        if (!k.alive) continue;
        if (k.king != k.seenKing) { // a new ruler (or an empty throne): the old one goes into the realm's list of past rulers
            if (k.seenKing && !k.seenName.empty()) {
                k.past += (k.past.empty() ? "" : "\n") + k.seenName + ", years " + std::to_string(k.seenAt) + "-" + std::to_string(unsigned(tick / YEAR) + 1);
                for (int lines = int(std::count(k.past.begin(), k.past.end(), '\n')); lines >= 12; --lines) k.past.erase(0, k.past.find('\n') + 1);
            }
            k.seenKing = k.king, k.seenName = k.king ? k.kingName : std::string(), k.seenAt = unsigned(tick / YEAR) + 1;
        }
        for (size_t i = k.wars.size(); i-- > 0;) {
            uint16_t o = k.wars[i];
            if (o > k.id && (!rules.war || (!(rules.diplomacy && rules.plots) && !forcedWar(k.id, o) && rng.chance(0.10f * (0.6f + float(k.dip) / 100.f))))) { // with plots on, only peace talks end a war
                int la = 0, lb = 0; // this realm's losses and the other's, read before the war closes
                if (const War* w = activeWar(k.id, o)) la = w->a == k.id ? w->lossA : w->lossB, lb = w->a == k.id ? w->lossB : w->lossA;
                setWar(k.id, o, false);
                if (rules.diplomacy && !kingdoms[o - 1].overlord && !k.overlord) { // the clear loser of a bloody war pays tribute
                    Kingdom& other = kingdoms[o - 1];
                    if (la >= 8 && float(la) > 1.6f * float(lb)) k.overlord = o, addLog(k.name + " was made to pay tribute to " + other.name, 0, 0);
                    else if (lb >= 8 && float(lb) > 1.6f * float(la)) other.overlord = k.id, addLog(other.name + " was made to pay tribute to " + k.name, 0, 0);
                }
                addLog(k.name + " and " + kingdoms[o - 1].name + " made peace", 0, 0);
                Kingdom& other = kingdoms[o - 1];
                if (rules.alliances && rules.diplomacy && !allied(k.id, o) && k.allies.size() < 2 && other.allies.size() < 2 && rng.chance(0.3f)) { // peace is sealed with a marriage and an alliance
                    setAlly(k.id, o, true);
                    addLog("A royal marriage joined " + k.name + " and " + other.name, 0, 0);
                }
            }
        }
        k.lore += k.pop * 0.5f * (k.creed == 3 ? 1.35f : 1.f);
        static const float need[] = {400, 2000, 6000, 16000};
        if (k.age < 4 && k.lore >= need[k.age]) ++k.age, addLog(k.name + " entered the " + kAgeNames[k.age], 0, 0);
        for (size_t i = k.allies.size(); i-- > 0;) { // alliances end in a quarrel, or quietly
            uint16_t o = k.allies[i];
            if (atWar(k.id, o) || (o > k.id && rng.chance(0.03f))) {
                setAlly(k.id, o, false);
                addLog(k.name + " and " + kingdoms[o - 1].name + " ended their alliance", 0, 0);
            }
        }
        for (uint16_t o : k.allies) // allies share a faith: the smaller realm now and then takes up the larger one's
            if (kingdoms[o - 1].pop > k.pop && kingdoms[o - 1].creed != k.creed && rng.chance(0.08f)) {
                k.creed = kingdoms[o - 1].creed, k.faith = kingdoms[o - 1].faith;
                for (auto& v : villages) if (v.alive && v.kingdom == k.id) v.faith = k.faith;
                addLog(k.name + " adopted the " + kCreedNames[k.creed] + " of " + kingdoms[o - 1].name, 0, 0);
            }
        // The nearest village of another realm that fits, within marching distance.
        auto neighbour = [&](auto&& fits, bool sea = false) { // `sea`: villages across the water count too, when a boat route links the two docks
            const Village* found = nullptr;
            int bd = 90 * 90;
            for (auto& v : villages)
                for (auto& u : villages) {
                    int d = (v.x - u.x) * (v.x - u.x) + (v.y - u.y) * (v.y - u.y);
                    if (v.alive && u.alive && !u.planned && v.kingdom == k.id && u.kingdom != k.id && d < bd && (reachable(v, u) || (sea && fits(u.kingdom) && seaReach(v, u))) && fits(u.kingdom)) bd = d, found = &u;
                }
            return found;
        };
        if (rules.alliances && rules.diplomacy && k.id != supreme && k.allies.size() < 2 && k.pop >= 12 && rng.chance(0.05f * (0.5f + float(k.dip) / 100.f) * (k.persona == 1 ? 1.6f : 1.f))) // the supreme realm has no friends, only vassals
            if (const Village* friendV = neighbour([&](uint16_t o) { return o != supreme && !atWar(k.id, o) && !allied(k.id, o) && kingdoms[o - 1].allies.size() < 2 && opinion(k.id, o) >= 0; })) {
                if (rules.plots) startPlot(PL_ALLIANCE, k.id, friendV->kingdom);
                else {
                    setAlly(k.id, friendV->kingdom, true);
                    addLog(k.name + " and " + kingdoms[friendV->kingdom - 1].name + " swore an alliance", float(friendV->x), float(friendV->y));
                }
            }
        // (rebellions now come from falling village loyalty, in stepVillage)
        if (tick % YEAR == YEAR / 2) greatRitual(k);
        if (rules.diplomacy) {
            if (rules.rites && tick % YEAR == 0) holdRite(k);
            if (rules.noosphere && tick % YEAR == 0) noosphereDrift(k);
            if (rules.betrayal)
                for (size_t ai = k.allies.size(); ai-- > 0;) {
                    const uint16_t o = k.allies[ai];
                    if (o > k.id && rng.chance(0.03f * (1.5f - float(k.dip) / 100.f) * (k.persona == 4 ? 2.f : 1.f))) {
                        setAlly(k.id, o, false), setWar(k.id, o, true, WT_BETRAYAL);
                        addLog(k.name + " betrayed its ally " + kingdoms[o - 1].name, 0, 0);
                    }
                }
        }
        if (k.overlord) { // a vassal sends a share of its surplus to its overlord's poorest granary, and may one day rebel
            Kingdom& lord = kingdoms[k.overlord - 1];
            if (!lord.alive || atWar(k.id, lord.id)) k.overlord = 0;
            else if (k.pop > lord.pop && rng.chance(0.06f * (lord.tribute == 2 ? 2.f : lord.tribute == 0 ? 0.5f : 1.f))) {
                const uint16_t l = k.overlord;
                k.overlord = 0, setWar(k.id, l, true, WT_REBELLION);
                addLog(k.name + " threw off the yoke of " + lord.name, 0, 0);
            } else {
                Village* poor = nullptr;
                for (auto& u : villages)
                    if (u.alive && u.kingdom == lord.id && (!poor || u.food < poor->food)) poor = &u;
                for (auto& u : villages)
                    if (poor && u.alive && u.kingdom == k.id && u.food > 40) {
                        const float take = (u.food - 40) * (lord.tribute == 2 ? 0.2f : lord.tribute == 0 ? 0.03f : 0.08f); // low, normal or high tribute (wiki: kingdom traits)
                        u.food -= take, poor->food += take * 0.9f;
                    }
            }
        }
        if (!rules.war || !k.wars.empty() || k.pop < 12 || sinceWar(k.id) < 3 * YEAR || renown(k.id) < 12) continue; // a realm rests between wars and needs some standing
        if (!rng.chance(aggression[k.kind - K_HUMAN] * (k.creed == 4 ? 0.4f : 1.f) * std::max(0.05f, 1.f + k.fx[MOD_WAR]) * (1.4f - float(k.dip) / 100.f) * warLust(k) * ageWar())) continue;
        // Only a realm whose court thinks ill of the target (opinion under 20) and whose host, with its allies, is nearly a match goes to war.
        if (const Village* target = neighbour([&](uint16_t o) { return !allied(k.id, o) && k.overlord != o && kingdoms[o - 1].overlord != k.id && opinion(k.id, o) < 20 && allyStrength(k.id) * 5 >= allyStrength(o) * 4; }, true)) {
            const uint16_t foe = target->kingdom;
            if (rules.diplomacy && rules.plots) { // war is plotted first
                startPlot(PL_WAR, k.id, foe);
                continue;
            }
            setWar(k.id, foe, true);
            addLog(k.name + " declared war on " + kingdoms[foe - 1].name, float(target->x), float(target->y));
            for (int side = 0; side < 2; ++side) { // each side's allies are pulled in
                const uint16_t a = side ? foe : k.id, b = side ? k.id : foe;
                for (uint16_t ally : std::vector<uint16_t>(kingdoms[a - 1].allies))
                    if (ally != b && !allied(ally, b) && !atWar(ally, b)) {
                        setWar(ally, b, true);
                        addLog(kingdoms[ally - 1].name + " joined the war against " + kingdoms[b - 1].name, 0, 0);
                    }
            }
        }
    }
    marchingOrders();
}

// Every village at war goes for the nearest enemy village it can walk to.
void World::marchingOrders() {
    auto reachable = [](const Village& from, const Village& to) { return to.d(from.x, from.y) != 0xFFFF; };
    for (auto& v : villages) {
        v.attack = 0;
        if (!v.alive || kingdoms[v.kingdom - 1].wars.empty()) continue;
        int bd = 1 << 30;
        for (auto& u : villages) {
            int d = (v.x - u.x) * (v.x - u.x) + (v.y - u.y) * (v.y - u.y);
            if (u.alive && !u.planned && atWar(v.kingdom, u.kingdom) && d < bd && reachable(v, u)) bd = d, v.attack = u.id;
        }
    }
}

void World::stepCiv() {
    if (tick % 32 == 16) allyReliefW1(); // W1: allies march to relieve a besieged partner
    if (tick % 32 == 0) sorcerersAct(), std::erase_if(wrecks, [&](const Wreck& w) { return w.salvage <= 0 || bld[w.tile] != B_WRECK; });
    for (size_t i = 0; i < villages.size(); ++i) // by index: settling adds villages, which breaks deque iterators
        if (villages[i].alive && (tick + villages[i].id * 7) % 32 == 0) stepVillage(villages[i]);
    if (tick % (YEAR / 2) == 0) diplomacy(), plotsStep();
    if (rules.diplomacy && rules.borderTheft && tick % (YEAR / 2) == 0) stealBorders();
    if (tick % (YEAR / 4) == 0) trade();
    if (tick % YEAR == 0) yearlyRecords(), levelsYearly(), researchAll(), clanJudge(), languageStep();
    cultureStep();
    if (log.size() > 400) log.erase(log.begin(), log.begin() + 200);
}

void World::thinkFolk(Creature& c) {
    const KindDef& k = kinds[c.kind];
    auto roam = [&](float r) {
        float x = c.x + rng.range(-r, r), y = c.y + rng.range(-r, r);
        if (passable(k, x, y)) c.tx = x, c.ty = y;
    };
    Village* v = village(c.village);
    if (c.st[ST_SUSPICIOUS] && thiefFlee(c)) return; // a thief runs from the soldiers
    if (c.st[ST_OUTLAW]) { // a bandit: drifts toward the nearest hall that is not its own, eats what it can carry off, and keeps clear of the soldiers
        Village* mark = nullptr;
        float md = 45.f * 45.f;
        for (auto& u : villages) {
            const float d = (u.x - c.x) * (u.x - c.x) + (u.y - c.y) * (u.y - c.y);
            if (u.alive && !u.planned && d < md) md = d, mark = &u;
        }
        c.village = c.follow = 0, c.job = J_IDLE;
        if (mark && md < 16.f) { // at the hall: take food, then slip away
            const float take = std::min(mark->food, mark->stockpiles ? 0.8f : 2.f); // a stockpile guards the stores
            mark->food -= take, c.food = std::min(1.f, c.food + 0.4f), mark->loyalty = std::max(0.f, mark->loyalty - 0.8f);
            stealFrom(c, *mark, mark->stockpiles ? 0.5f : 2.f, 0.f); // and coin from the treasury; the outlaw turns suspicious
            if (take > 0.5f && rng.chance(0.08f)) addLog("Outlaws raided the stores of " + mark->name, c.x, c.y);
            roam(12);
        } else if (mark && rng.chance(0.7f)) c.tx = mark->x + rng.range(-2.f, 2.f), c.ty = mark->y + rng.range(-2.f, 2.f);
        else roam(8);
        return;
    }
    if (c.st[ST_CAPTIVE] && captiveThink(c)) return; // a prisoner of war, or a spy abroad (WarW5.cpp)
    if (c.st[ST_SPY] && spyThink(c)) return;
    if (!adv.pmap.empty() && adventureThink(c)) return; // on an expedition (or a wandering merchant): steered by Adventure.cpp
    if (!v) c.sail = false; // the colony it sailed for is gone
    if (!c.sail && !passable(k, c.x, c.y)) {
        c.hp -= maxHp(c) * 0.05f, c.follow = 0;
        return roam(4);
    }
    if (c.sail && c.job == J_SOLDIER && seaAboard(c)) return; // a rider on a transport (Navy.cpp)
    if (c.sail && c.job != J_SOLDIER) { // at sea: make for the new shore and nothing else
        if (v->d(int(c.x), int(c.y)) != 0xFFFF) c.follow = v->id;
        else c.follow = 0, c.tx = v->x + 0.5f, c.ty = v->y + 0.5f; // the first boat has landed and the chart is put away: steer by eye
        if (std::hypot(c.x - (v->x + 0.5f), c.y - (v->y + 0.5f)) >= 2.5f) return;
        c.sail = false, c.job = J_HOME;
    }
    if (!v) { // homeless: join kin nearby, or settle right here
        c.village = c.follow = 0, c.job = J_IDLE, c.carry = C_NONE;
        Village *join = nullptr, *kin = nullptr;
        float jd = 24 * 24, kd = 70 * 70;
        bool crowded = false;
        for (auto& u : villages) {
            if (!u.alive) continue;
            float d = (u.x - c.x) * (u.x - c.x) + (u.y - c.y) * (u.y - c.y);
            crowded |= d < 30 * 30;
            if (u.kind != c.kind) continue;
            if (d < kd) kd = d, kin = &u;
            if (!u.planned && d < jd && u.d(int(c.x), int(c.y)) != 0xFFFF) jd = d, join = &u;
        }
        int i = idx(int(c.x), int(c.y));
        if (join) c.village = c.follow = join->id, c.job = J_HOME;
        else if (!crowded && tile[i] != T_WATER && !own[i] && !bld[i]) {
            Village* nv = foundVillage(Kind(c.kind), int(c.x), int(c.y), kin ? kin->kingdom : 0, false);
            if (!nv) return;
            c.village = nv->id;
            addLog(std::string(k.name) + "s founded " + nv->name + (kin ? "" : ", seat of " + kingdoms[nv->kingdom - 1].name), c.x, c.y);
        } else
            roam(6);
        return;
    }

    const uint16_t mine = v->kingdom;
    const bool wars = !kingdoms[mine - 1].wars.empty();
    const bool adult = c.age >= k.adultAge;
    if (adult && !v->planned && ((tick + c.id) & 63) == 0) outfit(c, *v);
    Creature* foe = nullptr;
    const float sight = k.sight + (v->radars ? 4.f : 0.f) + gearMod(c, GF_SIGHT); // a radar tower extends everyone's sight
    float bd = sight * sight;
    auto consider = [&](Creature& o) {
        float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
        if (o.dead || d >= bd) return;
        if (isFolk(o.kind)) {
            if (o.st[ST_CAPTIVE] || (o.st[ST_SPY] && d > 2.25f)) return; // prisoners are not fought, and a disguised spy passes unless close
            if (o.st[ST_OUTLAW] || o.st[ST_SUSPICIOUS] || (wars && atWar(mine, kingdomOf(o)) && (rules.angryVillagers || o.job == J_SOLDIER)) || (rules.raceWars && o.kind != c.kind)) bd = d, foe = &o; // race wars: other peoples are enemies on sight
        } else if (o.bound) {
            if (wars && o.bound != mine && atWar(mine, o.bound)) bd = d, foe = &o; // an enemy realm's bound guardians and spectres
        } else if (!rules.peacefulMonsters && (kinds[o.kind].prey >> c.kind & 1) && d < (c.relic ? 45.f : 16.f)) bd = d, foe = &o; // a named hero rides out far after monsters
    };
    if (wars || rules.raceWars) forNear(c.x, c.y, sight, consider); // at war: any neighbour might be the enemy
    else if (!rules.peacefulMonsters)
        for (int i : hostile) consider(cr[i]); // at peace only the few monsters matter, so skip the crowd around the hall
    if (foe && adult && !has(c, TR_GENTLE | TR_PACIFIST)) {
        const float rangeT = weaponRange(c.weapon);
        const bool shoot = bd < std::max(2.25f, rangeT * rangeT);
        c.follow = 0;
        combatFlair(c, *foe, bd, rangeT > 2.f); // spells, grenades, dashes and backsteps
        if (shoot && rangeT > 2.f && bd < rangeT * rangeT * 0.45f) c.tx = c.x, c.ty = c.y; // gunners and casters hold their ground
        else c.tx = foe->x, c.ty = foe->y;
        if (shoot) {
            if (rangeT > 2.f) { // archers, gunners, sorcerers and plasma troopers: a visible shot in the weapon's own style
                const int wd = c.weapon ? itemDoctrine(c.weapon) : 0, wt = c.weapon ? itemTier(c.weapon) : 0;
                addShot(FX_ARROW, c.x, c.y - 0.3f, foe->x, foe->y, wd == DO_TECH ? 1.f : wd == DO_ALIEN ? (wt >= 2 ? 4.f : 2.f) : wd == DO_ARCANE ? 3.f : 0.f);
            }
            const bool alien = c.weapon && itemDoctrine(c.weapon) == DO_ALIEN;
            const float guard = (isFolk(foe->kind) ? guardOf(*foe) : 0.f) * (alien && itemTier(c.weapon) >= 3 ? (itemTier(c.weapon) == 4 ? 0.35f : 0.5f) : 1.f); // disintegrators eat through armour
            const bool crit = rng.chance(gearMod(c, GF_CRIT) + 0.01f * float(c.lvl)); // veterans land critical blows more often
            float dmg = (foe->st[ST_SHIELD] ? 0.35f : 1.f) * defMul(*foe) * dmgMul(c) * k.attack * atkMul(c) * (1.f + 0.1f * float(kingdoms[mine - 1].age)) *
                              (kingdoms[mine - 1].creed == 1 ? 1.2f : 1.f) * (1.f + 0.02f * std::min<int>(c.kills, 30)) * weaponPower(c.weapon, c.wq) * condMul(c, SL_WEAPON) * (1.f + float(c.warfare) / 200.f) * (1.f - guard) * (crit ? 2.f : 1.f) * econDmgMul(c) * (paragon(c) ? 1.25f : 1.f);
            float dealt = dmg;
            if (defend(c, *foe, dealt, rangeT > 2.f)) dmg = 0; // dodged, blocked or deflected: nothing lands
            if (mounted(c)) { // horsemen hit harder, and the opening charge on an unhurt enemy hits harder still
                dealt *= 1.3f;
                if (foe->hp >= maxHp(*foe) * 0.9f) dealt *= 1.5f, addFx(FX_DUST, foe->x, foe->y, 1.2f);
            }
            foe->hp -= dealt;
            addFx(FX_HIT, foe->x, foe->y, dealt); // r carries the damage, for the floating number
            if (rangeT <= 2.f && isFolk(foe->kind) && dealt > 0.f) { // melee between peoples: steel rings and the ground is churned
                if (rng.chance(0.3f)) addFx(FX_SPARK, (c.x + foe->x) * 0.5f, (c.y + foe->y) * 0.5f - 0.3f, 0.5f);
                if (rng.chance(0.12f)) addFx(FX_DUST, foe->x, foe->y + 0.3f, 1.f);
            }
            gainXp(c, 1);
            if (crit && dealt > 0.f) { // a critical blow throws the victim back half a tile (wiki: knockback)
                addFx(FX_SPARK, foe->x, foe->y, 0.7f);
                const float dx = foe->x - c.x, dy = foe->y - c.y, d = std::max(0.2f, std::hypot(dx, dy)), nx = foe->x + dx / d * 0.5f, ny = foe->y + dy / d * 0.5f;
                if (passable(kinds[foe->kind], nx, ny)) foe->x = nx, foe->y = ny;
            }
            onHit(c, *foe, dmg);
            if (c.rune || (isFolk(foe->kind) && foe->arune)) runeStrike(c, *foe, dmg);
            if (c.weapon && c.wq >= Q_FINE) modStrike(c, *foe); // Flame, Ice, Slowness and Stun weapons
            if (rng.chance(0.01f * (1.f + 0.15f * float(intelLevel(c))))) c.warfare = uint8_t(std::min(100, c.warfare + 1)); // practice: quick minds learn it faster
            if (c.weapon && itemDoctrine(c.weapon) == DO_ARCANE) { // spells spill onto the enemies around the target, scorching them from the second rank up
                int extra = itemTier(c.weapon) + 1;
                const int tier = itemTier(c.weapon);
                forNear(foe->x, foe->y, 2.5f, [&](Creature& o) {
                    if (&o == foe || o.dead || extra <= 0) return;
                    const bool enemy = isFolk(o.kind) ? (o.st[ST_OUTLAW] || (wars && atWar(mine, kingdomOf(o)) && (rules.angryVillagers || o.job == J_SOLDIER))) : (kinds[o.kind].prey >> c.kind & 1) != 0;
                    if (!enemy) return;
                    --extra, o.hp -= dmg * 0.5f;
                    if (tier >= 1) o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 120);
                    if (tier >= 3 && rng.chance(tier == 4 ? 0.3f : 0.2f)) o.st[ST_STUN] = 40;
                });
                addFx(FX_SPARK, foe->x, foe->y, 1.f + 0.3f * float(tier));
            }
            if (alien) { // alien weapons: plasma burns, shock stuns, beams from the pulse rifle up pierce to a second target
                const int tier = itemTier(c.weapon);
                if (tier == 0 || tier >= 3) foe->st[ST_BURN] = std::max<uint16_t>(foe->st[ST_BURN], 90);
                if (tier == 1 && rng.chance(0.25f)) foe->st[ST_STUN] = std::max<uint16_t>(foe->st[ST_STUN], 30);
                if (tier >= 2) {
                    int extra = tier - 1;
                    forNear(foe->x, foe->y, 3.f, [&](Creature& o) {
                        if (&o == foe || o.dead || extra <= 0) return;
                        const bool enemy = isFolk(o.kind) ? (o.st[ST_OUTLAW] || (wars && atWar(mine, kingdomOf(o)) && (rules.angryVillagers || o.job == J_SOLDIER))) : (kinds[o.kind].prey >> c.kind & 1) != 0;
                        if (enemy) --extra, o.hp -= dmg * 0.6f;
                    });
                }
                addFx(FX_SPARK, foe->x, foe->y, 0.8f + 0.3f * float(tier));
            }
            if (isFolk(foe->kind) && foe->armor && itemDoctrine(foe->armor) == DO_ALIEN) { // alien armour turns beams back on the shooter, and phase armour sometimes lets a blow pass through
                const int at = itemTier(foe->armor);
                if (rangeT > 2.5f) c.hp -= dmg * 0.1f * float(at + 1);
                if (at >= 3 && rng.chance(at == 4 ? 0.18f : 0.12f)) foe->hp += dmg;
            }
            if (isFolk(foe->kind) && foe->armor && itemDoctrine(foe->armor) == DO_ARCANE && rng.chance(0.08f * float(itemTier(foe->armor) + 1))) foe->st[ST_SHIELD] = 120; // wards flare
        }
        if (shoot && foe->hp <= 0 && !spareFoe(c, *foe)) { // (Join or Die and prisoners may spare him)
            foe->dead = true, ++c.kills, c.warfare = uint8_t(std::min(100, c.warfare + 2)), onKill(c, *foe);
            if (isFolk(foe->kind) && !foe->st[ST_OUTLAW] && !foe->st[ST_SUSPICIOUS]) warLoss(kingdomOf(*foe), mine);
            else if (foe->bound) warLoss(foe->bound, mine);
            if (isMonster(foe->kind) && foe->kind != K_UNDEAD) {
                addLog(nameOf(c) + " of " + v->name + (c.relic ? " fulfilled a quest and slew a " : " slew a ") + kinds[foe->kind].name, c.x, c.y);
                if (c.relic) v->loyalty = std::min(100.f, v->loyalty + 8.f), kingdoms[mine - 1].lore += 60;
            }
            else if (c.kills == ((c.traits & TR_HEROIC) ? 8u : 15u)) {
                static const char* pre[] = {"Ember", "Dawn", "Storm", "Grave", "Iron", "Silver", "Wolf", "Night", "Sun", "Frost"};
                static const char* post[] = {"fang", "blade", "brand", "bane", "spear", "edge", "song", "ward"};
                relics.push_back(std::string(pre[rng.below(10)]) + post[rng.below(8)]);
                c.relic = uint16_t(relics.size());
                addLog(nameOf(c) + " of " + v->name + " is hailed as a hero and takes up " + relics.back(), c.x, c.y);
            }
        }
        return;
    }
    const float hd = std::hypot(c.x - (v->x + 0.5f), c.y - (v->y + 0.5f));
    if (!adult) { // children stay around the hall, and little ones trail the grown-ups
        if (followElder(c, *v)) return;
        c.follow = hd > 6 ? v->id : 0;
        if (hd <= 6 && rng.chance(0.3f)) roam(3);
        return;
    }
    switch (c.job) {
        case J_SOLDIER: {
            if (c.sail) return void(marineThink(c, *v)); // landed from a sea host
            if (const Village* rt = v->id < reliefW1.size() ? village(reliefW1[v->id]) : nullptr; rt && c.id % 100 < 20u + 12u * unsigned(pactLevel(v->kingdom, rt->kingdom))) { // an ally is besieged: part of the host marches to relieve it (W1)
                c.follow = rt->id;
                if (std::hypot(c.x - rt->x, c.y - rt->y) < 5) c.follow = 0, roam(3);
                return;
            }
            Village* t = village(v->attack);
            if (!t || !atWar(mine, t->kingdom) || armyBroken(*v)) { // no war to march to, or the army has broken and fled
                c.job = J_HOME;
                return;
            }
            if (!muster(*v)) { // the host gathers at home until it has most of its strength (70% of the quota) before it marches
                c.follow = v->id;
                if (hd <= 6 && rng.chance(0.2f)) roam(3);
                return;
            }
            c.follow = t->id;
            if (std::hypot(c.x - t->x, c.y - t->y) < 3) { // at the enemy hall with nobody left to fight: the village's own step counts the occupation
                c.follow = 0;
                if (rng.chance(0.04f)) ignite(t->x + rng.below(9) - 4, t->y + rng.below(9) - 4);
                roam(2);
            }
            return;
        }
        case J_CRAFT: craftWork(c, *v); return;
        case J_HOME:
            c.follow = v->id;
            if (hd < 2.5f) {
                if (c.carry == C_FOOD) v->food += c.amount * (kingdoms[v->kingdom - 1].creed == 0 ? 1.2f : 1.f);
                if (c.carry == C_WOOD) v->wood += c.amount;
                if (c.carry == C_STONE) v->stone += c.amount;
                c.carry = C_NONE, c.job = J_IDLE, c.follow = 0;
                if (v->planned) {
                    v->planned = false;
                    const bool sailed = v->overseas;
                    v->overseas = false;
                    if (sailed) buildField(*v); // from here on its people walk
                    raiseHall(*v);
                    traceRoad(*v);
                    addLog(sailed ? "Settlers crossed the sea and founded " + v->name : "Settlers founded " + v->name, float(v->x), float(v->y));
                }
            } else if (v->d(int(c.x), int(c.y)) == 0xFFFF)
                c.village = 0; // cut off from home for good
            return;
        case J_FOOD:
        case J_WOOD:
        case J_STONE: {
            if (std::hypot(c.tx - c.x, c.ty - c.y) > 0.6f) return; // still walking (a blocked walker stops, and fails below)
            int i = idx(int(c.x), int(c.y));
            c.carry = C_NONE;
            if (c.job == J_FOOD && bld[i] == B_FARM && veg[i] >= 120) veg[i] = 0, c.carry = C_FOOD, c.amount = uint8_t(v->mills ? 4 : 3);
            else if (c.job == J_FOOD && !bld[i] && veg[i] >= 80) veg[i] -= 80, c.carry = C_FOOD, c.amount = 1;
            else if (c.job == J_WOOD && tile[i] == T_FOREST) {
                c.carry = C_WOOD, c.amount = 2;
                if (rules.barkBites && rng.chance(0.07f)) { // the tree hits back
                    c.hp -= maxHp(c) * 0.2f;
                    addFx(FX_HIT, c.x, c.y, 0);
                    if (rng.chance(0.2f)) addLog(nameOf(c) + " of " + v->name + " was lashed by a tree they were felling", c.x, c.y);
                }
                if (rng.chance(kFolk[c.kind - K_HUMAN].clearing)) tile[i] = T_GRASS, veg[i] = 60;
            } else if (c.job == J_STONE && tile[i] == T_HILL) c.carry = C_STONE, c.amount = 1;
            c.job = c.carry ? J_HOME : J_IDLE;
            return;
        }
        default: break;
    }
    // Idle at home: pick the job the village needs most.
    if (hd > 16) {
        c.job = J_HOME;
        return;
    }
    if (rules.armies && v->attack && (c.id % 100 < unsigned(armyQuota(*v)) || (c.traits & TR_FIERCE)) && !has(c, TR_GENTLE | TR_PEACEFUL | TR_PACIFIST) && v->pop >= 6 && !armyBroken(*v) && hireSoldier(*v)) {
        c.job = J_SOLDIER;
        return;
    }
    if (takeCraftJob(c, *v)) return;
    Job want = v->food < v->pop * 3 + 6 ? J_FOOD : v->wood < 30 ? J_WOOD : v->stone < 100 && rng.chance(0.4f) ? J_STONE : J_FOOD;
    if (want == J_FOOD && v->wood < 8 && rng.chance(0.4f)) want = J_WOOD;
    auto go = [&](int x, int y) { c.tx = x + 0.5f, c.ty = y + 0.5f, c.job = want, c.follow = 0; };
    if (want == J_FOOD)
        for (int n = 0; n < 4 && !v->blds.empty(); ++n) { // ripe farms first
            int i = v->blds[rng.below(int(v->blds.size()))];
            if (bld[i] == B_FARM && veg[i] >= 120) return go(i % W, i / W);
        }
    const float R = 6 + std::sqrt(float(v->pop)) * 1.5f;
    for (int n = 0; n < 12; ++n) {
        int x = v->x + int(rng.range(-R, R)), y = v->y + int(rng.range(-R, R));
        if (!in(x, y) || v->d(x, y) == 0xFFFF) continue;
        int i = idx(x, y);
        if (bld[i] || fire[i]) continue;
        if (want == J_FOOD ? veg[i] >= 80 : tile[i] == (want == J_WOOD ? T_FOREST : T_HILL)) return go(x, y);
    }
    if (rng.chance(0.3f)) roam(3);
}


// Allied realms trade: caravans carry food from the fullest granary of one to the emptiest of the other, and goods back.
void World::trade() {
    for (const Kingdom& k : kingdoms) {
        if (!k.alive) continue;
        for (uint16_t o : k.allies) {
            if (o < k.id) continue;
            for (int dir = 0; dir < 2; ++dir) {
                const uint16_t from = dir ? o : k.id, to = dir ? k.id : o;
                Village *rich = nullptr, *poor = nullptr;
                for (auto& v : villages) {
                    if (!v.alive || v.planned) continue;
                    if (v.kingdom == from && (!rich || v.food > rich->food)) rich = &v;
                    if (v.kingdom == to && (!poor || v.food < poor->food)) poor = &v;
                }
                if (!rich || !poor || rich->food < 40 || rich->food < poor->food * 1.5f) continue;
                const float mult = rich->kind == K_SANDSTRIDER || poor->kind == K_SANDSTRIDER ? 2.f : 1.f; // desert caravans carry twice as much
                const float cmul = kingdoms[from - 1].techs >> TC_CURRENCY & 1 ? 1.5f : 1.f;
                const float amount = std::min(20.f * mult * cmul, (rich->food - poor->food) * 0.3f * mult * cmul);
                bool busy = false;
                for (const Caravan& c : caravans) busy |= c.from == rich->id && c.to == poor->id;
                if (landRoute(*rich, *poor)) { // over land: a visible caravan walks the road, and raiders can take it
                    if (!busy && caravans.size() < 64) {
                        rich->food -= amount;
                        Caravan c;
                        c.id = nextCaravan++, c.from = rich->id, c.to = poor->id, c.x = float(rich->x) + 0.5f, c.y = float(rich->y) + 0.5f, c.cargo = amount, c.hp = 30.f + 10.f * float(rich->gear());
                        c.escort = uint8_t((rich->barracks ? 2 : rich->gear() ? 1 : 0) + (kingdoms[from - 1].techs >> TC_IRON & 1)); // a barracks sends two guards, an armoury one
                        for (const Creature& p : cr)
                            if (!p.dead && p.sick && p.village == rich->id && isFolk(p.kind)) { c.disease = uint8_t(diseaseOf(p.id) + 1); break; } // sickness rides the road
                        caravans.push_back(c);
                    }
                    continue;
                }
                rich->food -= amount, poor->food += amount * 0.9f, rich->stone += 3, poor->wood += 3; // across water or mountains: goods change hands unseen
                shareBooks(*rich, *poor);
                if (rng.chance(0.2f)) addLog("Caravans from " + rich->name + " reached " + poor->name, float(poor->x), float(poor->y));
            }
        }
    }
}


uint16_t World::newReligion(uint8_t creed, uint16_t parent) {
    static const char* pat[CREEDS][4] = {
        {"Rite of the ", "Golden ", "Green ", "Ripening "}, {"Cult of the ", "Red ", "Iron ", "Crowned "},
        {"Faith of the ", "Salt ", "Deep ", "Grey "}, {"Way of the ", "Open ", "Silver ", "Quiet "}, {"Vigil of the ", "Gentle ", "Pale ", "Healing "}};
    static const char* noun[CREEDS][3] = {{"Sheaf", "Field", "Furrow"}, {"Blade", "Banner", "Wolf"}, {"Tide", "Wave", "Gull"}, {"Book", "Lamp", "Mind"}, {"Hand", "Dove", "Lantern"}};
    static const uint32_t favoured[CREEDS] = {FT_HARVEST, FT_MARTYR, FT_RAIN, FT_TEXTS, FT_HEALING}; // what each creed's faiths tend to bless
    const int c = creed % CREEDS;
    Religion r;
    r.creed = uint8_t(c), r.parent = parent;
    r.name = std::string(pat[c][0]) + pat[c][1 + rng.below(3)] + noun[c][rng.below(3)];
    if (parent && parent <= religions.size()) { // a schism keeps its parent's blessings, with one swapped
        r.traits = religions[parent - 1].traits;
        const uint32_t bit = 1u << rng.below(FTRAITS);
        if (r.traits & bit && (r.traits & ~bit)) r.traits &= ~bit;
        else r.traits = uint32_t(rollTraits(TS_FAITH, 1, r.traits));
        r.name = (rng.chance(0.5f) ? "New " : "Reformed ") + r.name;
    } else {
        r.traits = rng.chance(0.6f) ? favoured[c] : uint32_t(1u << rng.below(FTRAITS));
        if (rng.chance(0.35f)) r.traits = uint32_t(rollTraits(TS_FAITH, 1, r.traits));
    }
    r.holy = uint8_t(rng.below(4));
    if (religions.size() >= 300) return uint16_t(religions.size()); // too many faiths: reuse the newest
    religions.push_back(r);
    return uint16_t(religions.size());
}

uint16_t World::newFamily(uint8_t kind) {
    if (families.size() >= 600) return uint16_t(1 + rng.below(int(families.size())));
    Family f;
    f.kind = kind, f.name = makeName(Kind(kind));
    families.push_back(f);
    return uint16_t(families.size());
}

// Once a year: count the living in every family (six make a clan worth noting) and every faith's following.
void World::yearlyRecords() {
    for (auto& f : families) f.members = 0;
    for (auto& r : religions) r.followers = 0;
    for (auto& c : cr)
        if (!c.dead && c.fam && c.fam <= families.size()) ++families[c.fam - 1].members;
    for (auto& f : families) {
        const bool was = f.clan;
        f.clan = f.members >= (was ? 6 : 10);
        if (f.clan && !was) {
            if (!f.traits) f.traits = uint32_t(rollTraits(TS_CLAN, rng.chance(0.3f) ? 2 : 1)); // a clan is known for something
            std::string known;
            for (int t = 0; t < KTRAITS; ++t)
                if (f.traits >> t & 1) known += (known.empty() ? " (" : " and ") + std::string(traitInfo(TS_CLAN, t).name);
            addLog("House " + f.name + " has grown into a clan of " + std::to_string(f.members) + (known.empty() ? "" : known + ")"), 0, 0);
        }
    }
    for (auto& k : kingdoms)
        if (k.alive && k.faith && k.faith <= religions.size()) religions[k.faith - 1].followers += k.pop;
    clanElections();
}

} // namespace dm
