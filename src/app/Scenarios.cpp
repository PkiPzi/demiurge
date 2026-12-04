#include "app/Scenarios.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

#include "app/Achievements.hpp"
#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"
#include "sim/Extras.hpp"
#include "app/PxDraw.hpp"

namespace dm {
namespace {

enum Scn { SC_ARENA, SC_LASTKINGDOM, SC_ISLANDHOP, SC_DRAGONAGE, SC_COLDWAR, SC_TECHRACE, SC_DUEL, SC_PLAGUEYEAR, SC_WILDERNESS, SC_BOSSRUSH, SC_CALAMITY, SC_DAILY, SC_COUNT };

std::vector<ScenDef>& defs() {
    static std::vector<ScenDef> d = [] {
        std::vector<ScenDef> v(SC_COUNT);
        v[SC_ARENA] = {"arena", "Arena", "Two realms behind a great wall",
                       "A flat, mirrored box split by a wall nothing crosses, one people each side. Let them grow, then breach the wall and watch which realm is left standing.", 1, 256, 160, false, 150, false,
                       {{GK_ONEREALM, 1, 0, "Only one realm is left standing"}}, {{LK_YEAR, 400, 0, "Nobody wins by year %d"}}};
        v[SC_LASTKINGDOM] = {"lastkingdom", "Last Kingdom", "Survive plague and invasion",
                             "One small human realm, plague in the air and monsters on the march. Keep it alive for seventy years.", 3, 256, 160, false, 350, true,
                             {{GK_YEAR, 70, 0, "Survive until year %d"}, {GK_PEOPLE, 120, 0, "At least %d people alive"}}, {{LK_REALMDEAD, 0, 0, "The realm falls"}, {LK_EXTINCT, 0, 0, "Every person is gone"}}};
        v[SC_ISLANDHOP] = {"islandhop", "Island Hop", "Settle the archipelago",
                           "A drowned world of islands. One village on one shore; boats are the only way off it. Found settlements on four separate islands.", 2, 256, 160, false, 110, false,
                           {{GK_ISLANDS, 4, 0, "Villages on %d different islands"}, {GK_PEOPLE, 250, 0, "At least %d people alive"}}, {{LK_EXTINCT, 0, 0, "Every person is gone"}, {LK_YEAR, 250, 0, "Out of time at year %d"}}};
        v[SC_DRAGONAGE] = {"dragonage", "Dragon Age", "Four dragons wake",
                           "Two young realms and four dragons nesting in the hills. Slay three of the great wyrms and still have a people to show for it.", 3, 256, 160, false, 100, false,
                           {{GK_SLAIN, 3, K_DRAGON, "Slay %d dragons"}, {GK_PEOPLE, 200, 0, "At least %d people alive"}}, {{LK_EXTINCT, 0, 0, "Every person is gone"}, {LK_YEAR, 220, 0, "Out of time at year %d"}}};
        v[SC_COLDWAR] = {"coldwar", "Cold War", "Two blocs, one peace",
                         "Two alliances of two realms each, hostile and armed. Keep every realm alive while both blocs master black powder.", 2, 256, 160, false, 140, false,
                         {{GK_BLOCTECH, 2, 0, "Every starting realm masters technology %d"}, {GK_REALMS, 4, 0, "At least %d realms alive"}}, {{LK_BLOCDEAD, 0, 0, "One of the starting realms falls"}, {LK_YEAR, 250, 0, "Out of time at year %d"}}};
        v[SC_TECHRACE] = {"techrace", "Tech Race", "First to repeating arms",
                          "Three realms, each with scholars and gears. Push any of them to mastery of technology before the clock runs out.", 2, 256, 160, false, 130, false,
                          {{GK_TECH, 3, 0, "A realm masters technology %d"}, {GK_PEOPLE, 300, 0, "At least %d people alive"}}, {{LK_YEAR, 180, 0, "Out of time at year %d"}, {LK_EXTINCT, 0, 0, "Every person is gone"}}};
        v[SC_DUEL] = {"duel", "Sorcerers' Duel", "Two schools of magic",
                      "Mossborn and Dawnkin, both drawn to the arcane. Raise sorcerers, master the high arts and see two great rituals worked.", 2, 256, 160, false, 130, false,
                      {{GK_ARCANA, 3, 0, "A realm masters sorcery %d"}, {GK_SORCERERS, 4, 0, "%d sorcerers alive at once"}, {GK_RITUALS, 1, 0, "%d great rituals worked"}}, {{LK_YEAR, 200, 0, "Out of time at year %d"}, {LK_BLOCDEAD, 0, 0, "One of the starting realms falls"}}};
        v[SC_PLAGUEYEAR] = {"plagueyear", "Plague Year", "Outlast the sickness",
                            "A thriving world, and every village already sick. Hold on for twelve years and keep at least a third of the living.", 3, 256, 160, false, 60, true,
                            {{GK_YEAR, 12, 0, "Survive until year %d"}, {GK_PCT_OF_START, 33, 0, "At least %d%% of the people alive"}}, {{LK_PCT_BELOW, 12, 0, "Under %d%% of the people left"}, {LK_EXTINCT, 0, 0, "Every person is gone"}}};
        v[SC_WILDERNESS] = {"wilderness", "Wilderness", "Gods only: no peoples",
                            "A world without peoples, and you may not drop any. Raise a thriving wild: many kinds of animal, many of each, and living biomes.", 1, 256, 160, true, 90, false,
                            {{GK_KINDS, 14, 0, "%d kinds of creature alive"}, {GK_ANIMALS, 1500, 0, "%d wild animals alive"}, {GK_YEAR, 30, 0, "Keep it going until year %d"}}, {{LK_YEAR, 150, 0, "Out of time at year %d"}}};
        v[SC_BOSSRUSH] = {"bossrush", "Boss Rush", "Five waves of horrors",
                          "One realm of Deepwrights. Every few years a boss comes for it: trolls, a giant ape, a dragon, Crabzilla, a necromancer. Slay them all.", 3, 256, 160, false, 100, false,
                          {{GK_SLAIN, 3, K_TROLL, "Slay %d trolls"}, {GK_SLAIN, 1, K_APE, "Slay the giant ape"}, {GK_SLAIN, 1, K_DRAGON, "Slay the dragon"}, {GK_SLAIN, 1, K_CRABZILLA, "Slay Crabzilla"}, {GK_SLAIN, 1, K_NECROMANCER, "Slay the necromancer"}},
                          {{LK_REALMDEAD, 0, 0, "The realm falls"}, {LK_YEAR, 150, 0, "Out of time at year %d"}}};
        v[SC_CALAMITY] = {"calamity", "Age of Calamity", "Disasters never stop",
                          "Gaia is cruel: disasters, plague and invasions all strike at once. Two realms try to live through sixty years.", 2, 256, 160, false, 400, true,
                          {{GK_YEAR, 60, 0, "Survive until year %d"}, {GK_CITIES, 1, 0, "Raise %d city"}, {GK_PEOPLE, 150, 0, "At least %d people alive"}}, {{LK_EXTINCT, 0, 0, "Every person is gone"}}};
        v[SC_DAILY] = {"daily", "Daily World", "Everyone gets the same world today",
                       "The same seed and the same goal for everyone today. Come back tomorrow for another.", 2, 256, 160, false, 100, false, {}, {{LK_YEAR, 150, 0, "Out of time at year %d"}}};
        return v;
    }();
    return d;
}

struct Best { int stars = 0, score = 0, wins = 0, plays = 0; };
Best bests[SC_COUNT];
std::string bestFile;
ScenRun run;
struct Cache { int64_t tick = -100000; int islands = 0, biomes = 0; } cache;

void saveBests() {
    if (bestFile.empty()) return;
    std::ofstream out(bestFile);
    for (int i = 0; i < SC_COUNT; ++i) out << defs()[i].id << " " << bests[i].stars << " " << bests[i].score << " " << bests[i].wins << " " << bests[i].plays << "\n";
}

int years(const World& w) { return int((w.tick - run.startTick) / YEAR); }

// Labels every land tile with the number of its land mass (4-connected); returns how many there are.
int labelLand(const World& w, std::vector<int>& land) {
    land.assign(size_t(w.W) * w.H, 0);
    int label = 0;
    std::vector<int> stack;
    auto isLand = [&](int t) { return t != T_DEEP && t != T_WATER && t != T_LAVA && t != T_WALL; };
    for (int s = 0; s < w.W * w.H; ++s) {
        if (land[s] || !isLand(w.tile[s])) continue;
        ++label, stack.push_back(s), land[s] = label;
        while (!stack.empty()) {
            const int i = stack.back();
            stack.pop_back();
            const int x = i % w.W, y = i / w.W;
            const int nb[4] = {x > 0 ? i - 1 : -1, x + 1 < w.W ? i + 1 : -1, y > 0 ? i - w.W : -1, y + 1 < w.H ? i + w.W : -1};
            for (int n : nb)
                if (n >= 0 && !land[n] && isLand(w.tile[n])) land[n] = label, stack.push_back(n);
        }
    }
    return label;
}

// The middle of the biggest land mass.
void biggestLand(const World& w, float& cx, float& cy) {
    std::vector<int> land;
    const int n = labelLand(w, land);
    std::vector<long> count(size_t(n) + 1), sx(size_t(n) + 1), sy(size_t(n) + 1);
    for (int i = 0; i < w.W * w.H; ++i)
        if (land[i]) ++count[size_t(land[i])], sx[size_t(land[i])] += i % w.W, sy[size_t(land[i])] += i / w.W;
    int best = 1;
    for (int l = 1; l <= n; ++l) if (count[size_t(l)] > count[size_t(best)]) best = l;
    if (n) cx = float(sx[size_t(best)] / count[size_t(best)]), cy = float(sy[size_t(best)] / count[size_t(best)]);
}

void heavy(const World& w) {
    if (w.tick - cache.tick < 600 && cache.tick >= 0) return;
    cache.tick = w.tick;
    std::vector<int>& land = run.land;
    labelLand(w, land);
    std::vector<int> seen;
    for (const Village& v : w.villages)
        if (v.alive && !v.planned && w.in(v.x, v.y)) {
            const int l = land[size_t(w.idx(v.x, v.y))];
            if (l && std::find(seen.begin(), seen.end(), l) == seen.end()) seen.push_back(l);
        }
    cache.islands = int(seen.size());
    uint8_t mask = 0;
    for (uint8_t b : w.biome) mask |= uint8_t(1u << (b & 7));
    cache.biomes = __builtin_popcount(mask & ~1u);
}

int folk(const World& w) { return w.totalPeople(); }

double value(const World& w, const Goal& g) {
    switch (g.kind) {
        case GK_YEAR: return years(w);
        case GK_PEOPLE: return folk(w);
        case GK_PEOPLE_KIND: return w.pop[g.b];
        case GK_VILLAGES: case GK_TOWNS: case GK_CITIES: {
            int n = 0;
            for (const Village& v : w.villages)
                if (v.alive && !v.planned && (g.kind == GK_VILLAGES || (g.kind == GK_TOWNS ? v.tier >= 1 : v.tier >= 2))) ++n;
            return n;
        }
        case GK_REALMS: { int n = 0; for (const Kingdom& k : w.kingdoms) n += k.alive; return n; }
        case GK_AGE: case GK_TECH: case GK_ARCANA: case GK_ALIEN: {
            int m = 0;
            for (const Kingdom& k : w.kingdoms)
                if (k.alive) m = std::max<int>(m, g.kind == GK_AGE ? k.age : g.kind == GK_TECH ? k.tech : g.kind == GK_ARCANA ? k.arcana : k.alien);
            return m;
        }
        case GK_WONDERS: { int n = 0; for (uint8_t b : w.bld) n += b == B_WONDER; return n; }
        case GK_SORCERERS: { int n = 0; for (const Creature& c : w.cr) n += !c.dead && isFolk(c.kind) && c.calling != 0; return n; }
        case GK_SLAIN: return double(w.deaths[g.b]);
        case GK_KINDS: { int n = 0; for (int k = 0; k < K_COUNT; ++k) n += w.pop[k] > 0 && !isFolk(k); return n; }
        case GK_ANIMALS: { int n = 0; for (int k = 0; k < K_COUNT; ++k) n += isFolk(k) || isMonster(k) ? 0 : w.pop[k]; return n; }
        case GK_ISLANDS: return cache.islands;
        case GK_BIOMES: return cache.biomes;
        case GK_BOATS: return double(w.boats.size());
        case GK_ALLIES: { int n = 0; for (const Kingdom& k : w.kingdoms) n = std::max<int>(n, k.alive ? int(k.allies.size()) : 0); return n; }
        case GK_BLOCTECH: {
            int m = 99;
            for (int i = 0; i < run.nRealms; ++i) { const Kingdom& k = w.kingdoms[run.realms[i] - 1]; m = std::min<int>(m, k.alive ? k.tech : 0); }
            return m == 99 ? 0 : m;
        }
        case GK_ONEREALM: { int n = 0; for (const Kingdom& k : w.kingdoms) n += k.alive; return run.nRealms >= 2 && n <= 1 ? 1 : 0; }
        case GK_RITUALS: return run.rituals;
        case GK_PCT_OF_START: return run.basePop > 0 ? 100.0 * folk(w) / run.basePop : 0;
    }
    return 0;
}

bool loseHit(const World& w, const Goal& g) {
    if (w.tick - run.startTick < 240) return false;
    switch (g.kind) {
        case LK_EXTINCT: return folk(w) == 0;
        case LK_REALMDEAD: return run.nRealms > 0 && !w.kingdoms[run.realms[0] - 1].alive;
        case LK_BLOCDEAD:
            for (int i = 0; i < run.nRealms; ++i)
                if (!w.kingdoms[run.realms[i] - 1].alive) return true;
            return false;
        case LK_PCT_BELOW: return run.basePop > 0 && 100.0 * folk(w) / run.basePop < g.a;
        case LK_YEAR: return years(w) >= g.a;
    }
    return false;
}

// Peoples start where there is room to farm: the greenest 11x11 patch near the wanted spot.
void greenSpot(const World& w, float& cx, float& cy) {
    int best = -1;
    float bx = cx, by = cy;
    for (int dy = -24; dy <= 24; dy += 3)
        for (int dx = -24; dx <= 24; dx += 3) {
            int n = 0;
            for (int y = -5; y <= 5; ++y)
                for (int x = -5; x <= 5; ++x) {
                    const int tx = int(cx) + dx + x, ty = int(cy) + dy + y;
                    if (w.in(tx, ty)) n += w.tile[size_t(w.idx(tx, ty))] == T_GRASS || w.tile[size_t(w.idx(tx, ty))] == T_FOREST;
                }
            if (n > best) best = n, bx = cx + float(dx), by = cy + float(dy);
        }
    cx = bx, cy = by;
}

Kind spawnPlace(World& w, Kind k, float cx, float cy, int n, float* ox = nullptr, float* oy = nullptr) {
    if (isFolk(k)) {
        greenSpot(w, cx, cy);
        for (size_t i = w.cr.size(); i-- > 0;) // no monster, ant colony or blast beetle waiting at the doorstep of a starting people
            if ((isMonster(w.cr[i].kind) || isBeast(w.cr[i].kind) || isMenagerie(w.cr[i].kind)) && std::hypot(w.cr[i].x - cx, w.cr[i].y - cy) < 40.f) --w.pop[w.cr[i].kind], w.cr.erase(w.cr.begin() + long(i));
        for (int y = std::max(0, int(cy) - 40); y < std::min(w.H, int(cy) + 40); ++y)
            for (int x = std::max(0, int(cx) - 40); x < std::min(w.W, int(cx) + 40); ++x)
                if (uint8_t& b = w.bld[size_t(w.idx(x, y))]; b >= B_MOUND1 && b <= B_NEST) b = B_NONE; // ant mounds and dragon nests too: they keep breeding
    }
    float px = cx, py = cy;
    bool first = true;
    for (int i = 0; i < n; ++i)
        for (float d = first ? 1.f : 1.5f; d < 45; d += 1.f) {
            const float x = (first ? cx : px) + w.rng.range(-d, d), y = (first ? cy : py) + w.rng.range(-d, d);
            if (w.spawn(k, x, y)) {
                if (first) px = x, py = y, first = false;
                break;
            }
        }
    if (ox) *ox = px;
    if (oy) *oy = py;
    return k;
}

void settle(World& w, int ticks) {
    for (int i = 0; i < ticks; ++i) w.step();
    w.fx.clear();
}

void collectRealms(World& w) {
    run.nRealms = 0;
    for (const Kingdom& k : w.kingdoms)
        if (k.alive && run.nRealms < 4) run.realms[run.nRealms++] = k.id;
}

void allyKinds(World& w, int a, int b) {
    for (const Kingdom& x : w.kingdoms)
        for (const Kingdom& y : w.kingdoms)
            if (x.alive && y.alive && x.id < y.id && ((x.kind == a && y.kind == b) || (x.kind == b && y.kind == a))) w.setAlly(x.id, y.id, true);
}

} // namespace

int scenarioCount() { return SC_DAILY; }
const ScenDef& scenarioDef(int i) { return defs()[size_t(std::clamp(i, 0, int(SC_COUNT) - 1))]; }
int scenarioFind(const std::string& id) {
    for (int i = 0; i < SC_COUNT; ++i)
        if (id == defs()[size_t(i)].id) return i;
    return -1;
}
ScenRun& scenarioRun() { return run; }
int scenarioBest(int def) { return def >= 0 && def < SC_COUNT ? bests[def].stars : 0; }

int dailyKey() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_r(&t, &tm);
    return (tm.tm_year + 1900) * 10000 + (tm.tm_mon + 1) * 100 + tm.tm_mday;
}
uint64_t dailySeed(int key) {
    uint64_t h = uint64_t(key) * 0x9E3779B97F4A7C15ull;
    h ^= h >> 29, h *= 0xBF58476D1CE4E5B9ull, h ^= h >> 32;
    return h % 900000 + 1;
}

void scenarioInit(const std::string& dir) {
    bestFile = dir + "scenarios.txt";
    std::ifstream in(bestFile);
    std::string id;
    Best b;
    while (in >> id >> b.stars >> b.score >> b.wins >> b.plays)
        if (const int i = scenarioFind(id); i >= 0) bests[i] = b;
    double sum = 0, kinds = 0;
    for (int i = 0; i < SC_COUNT; ++i) {
        medals().noteBest(SK_SCN + i, bests[i].stars);
        sum += bests[i].stars, kinds += bests[i].wins > 0;
    }
    medals().noteBest(SK_SCNSTARS, sum), medals().noteBest(SK_SCNKINDS, kinds);
}

void scenarioStop() { run = ScenRun{}, cache = Cache{}; }

const char* scenarioBlocks(int type, int arg) {
    if (!run.active || run.ended || run.def < 0 || !defs()[size_t(run.def)].godsOnly) return nullptr;
    if (type == 2 && isFolk(arg)) return "Gods only: this scenario has no peoples";
    return nullptr;
}

void scenarioStart(World& w, int def, uint64_t seed, const ScenParams& p) {
    const ScenDef& d = defs()[size_t(def)];
    run = ScenRun{};
    cache = Cache{};
    run.def = def, run.seed = seed, run.active = true;
    run.win = d.win, run.lose = d.lose;
    const int W = p.w > 0 ? p.w : d.w, H = p.h > 0 ? p.h : d.h;
    const float cx = W * 0.5f, cy = H * 0.5f;
    w = World();
    w.gen = GenOptions{};
    w.rules = Rules{};
    switch (def) {
        case SC_ARENA:
            w.generate(W, H, seed, false);
            w.generateBox(W, H, seed, Kind(K_HUMAN + std::clamp(p.west, 0, 14)), Kind(K_HUMAN + std::clamp(p.east, 0, 14)), p.wall);
            settle(w, 300);
            break;
        case SC_LASTKINGDOM:
            w.gen.shape = 2;
            w.generate(W, H, seed, true);
            w.rules.wildPlagues = true, w.rules.hardWinters = true;
            spawnPlace(w, K_HUMAN, cx, cy, 20);
            settle(w, 500);
            for (const Village& v : w.villages) if (v.alive && !v.planned) { w.power(Power(PW_COUGH), v.x, v.y, 4); break; }
            break;
        case SC_ISLANDHOP:
            w.gen.shape = 1, w.gen.sea = 0.2f;
            w.generate(W, H, seed, true);
            for (size_t i = w.cr.size(); i-- > 0;) // sea monsters would make the crossings a lottery
                if (w.cr[i].kind == K_LEVIATHAN || w.cr[i].kind == K_SERPENT) --w.pop[w.cr[i].kind], w.cr.erase(w.cr.begin() + long(i));
            { float bx = cx, by = cy; biggestLand(w, bx, by); spawnPlace(w, K_HUMAN, bx, by, 14); spawnPlace(w, K_TIDECALLER, bx, by, 6); }
            settle(w, 500);
            break;
        case SC_DRAGONAGE:
            w.generate(W, H, seed, true);
            spawnPlace(w, K_HUMAN, W * 0.3f, cy, 18);
            spawnPlace(w, K_DEEPWRIGHT, W * 0.7f, cy, 14);
            for (int i = 0; i < 4; ++i) spawnPlace(w, K_DRAGON, W * (0.25f + 0.17f * i), H * (i % 2 ? 0.2f : 0.8f), 1);
            for (int i = 0; i < 3; ++i) spawnPlace(w, K_DRAGONEGG, W * (0.3f + 0.15f * i), H * 0.25f, 1);
            settle(w, 500);
            break;
        case SC_COLDWAR:
            w.gen.shape = 2;
            w.generate(W, H, seed, true);
            spawnPlace(w, K_HUMAN, W * 0.22f, H * 0.35f, 14);
            spawnPlace(w, K_DEEPWRIGHT, W * 0.22f, H * 0.68f, 12);
            spawnPlace(w, K_CINDERFOLK, W * 0.78f, H * 0.35f, 14);
            spawnPlace(w, K_DAWNKIN, W * 0.78f, H * 0.68f, 12);
            settle(w, 500);
            allyKinds(w, K_HUMAN, K_DEEPWRIGHT), allyKinds(w, K_CINDERFOLK, K_DAWNKIN);
            for (Kingdom& k : w.kingdoms) k.tech = 1, k.focus = 1;
            w.rules.war = false; // a cold peace: the war law switches on at year 25 (see scenarioTick)
            break;
        case SC_TECHRACE:
            w.generate(W, H, seed, true);
            spawnPlace(w, K_HUMAN, W * 0.25f, cy, 16);
            spawnPlace(w, K_DEEPWRIGHT, W * 0.75f, H * 0.3f, 14);
            spawnPlace(w, K_CINDERFOLK, W * 0.6f, H * 0.78f, 14);
            settle(w, 500);
            for (Kingdom& k : w.kingdoms) k.focus = 1, k.tech = 1, k.techPts = std::max(k.techPts, 40.f);
            break;
        case SC_DUEL:
            w.generate(W, H, seed, true);
            spawnPlace(w, K_MOSSBORN, W * 0.27f, cy, 16);
            spawnPlace(w, K_DAWNKIN, W * 0.73f, cy, 16);
            settle(w, 500);
            for (Kingdom& k : w.kingdoms) k.focus = 2, k.arcana = 1, k.arcPts = std::max(k.arcPts, 40.f);
            break;
        case SC_PLAGUEYEAR:
            w.generate(W, H, seed, true);
            spawnPlace(w, K_HUMAN, W * 0.25f, H * 0.3f, 16);
            spawnPlace(w, K_MOSSBORN, W * 0.7f, H * 0.3f, 14);
            spawnPlace(w, K_DAWNKIN, W * 0.3f, H * 0.7f, 14);
            spawnPlace(w, K_DEEPWRIGHT, W * 0.72f, H * 0.7f, 14);
            settle(w, 2600);
            for (const Village& v : w.villages)
                if (v.alive && !v.planned) w.power(Power(PW_COUGH + int(v.id) % 4), v.x, v.y, 8);
            break;
        case SC_WILDERNESS:
            w.generate(W, H, seed, true);
            settle(w, 200);
            break;
        case SC_BOSSRUSH:
            w.generate(W, H, seed, true);
            spawnPlace(w, K_DEEPWRIGHT, cx, cy, 26);
            settle(w, 500);
            break;
        case SC_CALAMITY:
            w.generate(W, H, seed, true);
            w.rules.disasters = true, w.rules.gaia = 2, w.rules.wildPlagues = true, w.rules.storms = true;
            spawnPlace(w, K_HUMAN, W * 0.35f, cy, 18);
            spawnPlace(w, K_MOSSBORN, W * 0.65f, cy, 14);
            settle(w, 500);
            break;
        default: { // the daily world: the date picks the land and the goal
            const int key = dailyKey();
            run.dayKey = key;
            const uint64_t h = dailySeed(key * 7 + 3);
            w.gen.shape = int(h % 4), w.gen.sea = float(int(h / 4 % 5) - 2) * 0.15f, w.gen.forest = float(int(h / 20 % 5) - 2) * 0.2f, w.gen.heat = float(int(h / 100 % 5) - 2) * 0.15f;
            w.generate(W, H, seed, true);
            const int a = int(h / 7 % 8), b = int(h / 11 % 8), c = int(h / 13 % 8);
            spawnPlace(w, Kind(K_HUMAN + a), W * 0.3f, H * 0.35f, 14);
            spawnPlace(w, Kind(K_HUMAN + b), W * 0.7f, H * 0.4f, 14);
            spawnPlace(w, Kind(K_HUMAN + c), W * 0.45f, H * 0.75f, 14);
            settle(w, 500);
            run.variant = int(h / 3 % 4);
            static const Goal opts[4][2] = {{{GK_CITIES, 3, 0, "Raise %d cities"}, {GK_PEOPLE, 400, 0, "At least %d people alive"}},
                                            {{GK_PEOPLE, 1200, 0, "Grow to %d people"}, {GK_REALMS, 3, 0, "At least %d realms alive"}},
                                            {{GK_WONDERS, 1, 0, "Raise %d wonder"}, {GK_AGE, 2, 0, "A realm reaches the Iron Age"}},
                                            {{GK_ALLIES, 1, 0, "Two realms swear an alliance"}, {GK_VILLAGES, 12, 0, "Found %d villages"}}};
            run.win = {opts[run.variant][0], opts[run.variant][1]};
            break;
        }
    }
    if (def == SC_COLDWAR || def == SC_TECHRACE || def == SC_DUEL || def == SC_CALAMITY || def == SC_DRAGONAGE)
        for (float& a : w.aggression) a *= 0.3f; // the realms need time to grow before the wars start
    collectRealms(w);
    run.ritualSeen.assign(w.kingdoms.size(), 0);
    run.startTick = w.tick, run.basePop = std::max(1, folk(w)), run.peakPop = folk(w);
    run.cur.assign(run.win.size(), 0), run.done.assign(run.win.size(), 0), run.lost.assign(run.lose.size(), 0);
    run.medalBase = medals().recent().size();
    if (def >= 0 && def < SC_COUNT) ++bests[def].plays, saveBests();
    medals().noteStat(SK_SCNPLAYED, 1);
    if (def == SC_DAILY) medals().noteStat(SK_DAILY, 1);
    w.fx.clear();
}

// --- live ---------------------------------------------------------------------------------------------------------------------------------------
static void finish(World& w, bool won) {
    run.ended = true, run.won = won, run.endTick = w.tick, run.summary = true;
    const ScenDef& d = defs()[size_t(run.def)];
    const int yr = years(w), ppl = folk(w);
    if (won) {
        const int pts = d.starsByPeople ? ppl : -yr, par = d.par;
        run.stars = d.starsByPeople ? (pts >= par ? 3 : pts >= par * 6 / 10 ? 2 : 1) : (-pts <= par ? 3 : -pts <= par * 3 / 2 ? 2 : 1);
        run.score = 1000 + std::max(0, d.par * 2 - yr) * 10 + ppl;
    } else run.stars = 0, run.score = ppl + yr * 5;
    Best& b = bests[run.def];
    run.newBest = won && (run.stars > b.stars || run.score > b.score);
    if (won) {
        ++b.wins, b.stars = std::max(b.stars, run.stars), b.score = std::max(b.score, run.score);
        medals().noteStat(SK_SCNWON, 1);
        medals().noteBest(SK_SCN + run.def, b.stars);
        double sum = 0, kinds = 0;
        for (int i = 0; i < SC_COUNT; ++i) sum += bests[i].stars, kinds += bests[i].wins > 0;
        medals().noteBest(SK_SCNSTARS, sum), medals().noteBest(SK_SCNKINDS, kinds);
    }
    saveBests();
    char buf[96];
    std::snprintf(buf, sizeof buf, won ? "Victory in year %d" : "Defeat in year %d", yr);
    run.endText = buf;
}

void scenarioTick(World& w) {
    if (!run.active || run.def < 0) return;
    if (w.tick - run.lastEval < 60) return;
    run.lastEval = w.tick;
    if (run.ended && !run.keepPlaying) return;
    run.peakPop = std::max(run.peakPop, folk(w));
    const int yr = years(w);
    // scripted events
    if (!run.ended) {
        switch (run.def) {
            case SC_LASTKINGDOM:
                if (yr >= 8 + run.waves * 9 && run.waves < 8) ++run.waves, w.invade(), w.addLog("Raiders come for the last kingdom", 0, 0);
                break;
            case SC_BOSSRUSH: {
                static const int at[5] = {3, 9, 16, 25, 36};
                if (run.waves < 5 && yr >= at[run.waves]) {
                    const Village* home = nullptr;
                    for (const Village& v : w.villages) if (v.alive && !v.planned && (!home || v.pop > home->pop)) home = &v;
                    if (home) {
                        const Kind boss[5] = {K_TROLL, K_APE, K_DRAGON, K_CRABZILLA, K_NECROMANCER};
                        const int n = run.waves == 0 ? 3 : 1;
                        const float a = float(run.waves) * 1.7f, d = run.waves == 3 ? 16.f : 22.f;
                        spawnPlace(w, boss[run.waves], home->x + std::cos(a) * d, home->y + std::sin(a) * d, n);
                        w.addLog(std::string("A boss wave arrives: ") + kKinds[boss[run.waves]].name, float(home->x), float(home->y));
                    }
                    ++run.waves;
                }
                break;
            }
            case SC_COLDWAR:
                if (run.waves == 0 && yr >= 25) run.waves = 1, w.rules.war = true, w.addLog("The cold war turns hot: the blocs may now fight", 0, 0);
                break;
            case SC_CALAMITY:
                if (yr >= 5 + run.waves * 8 && run.waves < 8) {
                    ++run.waves;
                    const int cxp = int(w.rng.below(w.W)), cyp = int(w.rng.below(w.H));
                    w.power(run.waves % 2 ? P_METEOR : P_QUAKE, cxp, cyp, 5);
                    w.invade();
                }
                break;
            default: break;
        }
    }
    if (run.def == SC_ISLANDHOP || run.def == SC_WILDERNESS || run.def == SC_DAILY) heavy(w);
    for (size_t i = 0; i < w.kingdoms.size() && i < run.ritualSeen.size(); ++i)
        if (w.kingdoms[i].ritualTick > run.ritualSeen[i]) ++run.rituals, run.ritualSeen[i] = w.kingdoms[i].ritualTick;
    bool all = !run.win.empty();
    for (size_t i = 0; i < run.win.size(); ++i) {
        run.cur[i] = value(w, run.win[i]);
        run.done[i] = run.cur[i] >= run.win[i].a;
        all &= run.done[i] != 0;
    }
    for (size_t i = 0; i < run.lose.size(); ++i) run.lost[i] = loseHit(w, run.lose[i]);
    if (run.ended) return;
    bool lost = false;
    for (uint8_t l : run.lost) lost |= l != 0;
    if (lost) finish(w, false);
    else if (all) finish(w, true);
    if (run.ended) {
        medals().update(w);
        for (size_t i = run.medalBase; i < medals().recent().size(); ++i) run.medals.push_back(medals().recent()[i]);
    }
}

std::string scenarioReport(const World& w) {
    if (!run.active || run.def < 0) return "";
    std::string s = std::string("  SCENARIO ") + defs()[size_t(run.def)].name + " year " + std::to_string(years(w)) + (run.ended ? (run.won ? " WON" : " LOST") : " running");
    for (size_t i = 0; i < run.win.size(); ++i) {
        char b[160];
        std::snprintf(b, sizeof b, "\n    goal %zu: %.0f / %d %s", i + 1, run.cur[i], run.win[i].a, run.done[i] ? "(met)" : "");
        s += b;
    }
    for (size_t i = 0; i < run.lose.size(); ++i) if (run.lost[i]) s += std::string("\n    defeat: ") + run.lose[i].text;
    if (std::getenv("DM_LOG")) for (int i = 0; i < run.nRealms; ++i) s += "\n    start realm " + std::to_string(run.realms[i]) + (w.kingdoms[run.realms[i] - 1].alive ? " alive" : " DEAD");
    if (run.ended) s += "\n    " + run.endText + ", " + std::to_string(run.stars) + " stars, score " + std::to_string(run.score);
    return s;
}

// --- sidecar file ---------------------------------------------------------------------------------------------------------------------------------
bool scenarioSave(const std::string& path) {
    if (!run.active || run.def < 0) { std::remove(path.c_str()); return true; }
    std::ofstream out(path);
    out << "scn " << defs()[size_t(run.def)].id << " " << run.seed << " " << run.startTick << " " << run.basePop << " " << run.peakPop << " " << run.waves << " " << run.rituals << " " << run.variant << " " << run.dayKey << " "
        << int(run.ended) << " " << int(run.won) << " " << run.stars << " " << run.score << " " << run.nRealms;
    for (int i = 0; i < 4; ++i) out << " " << run.realms[i];
    out << "\n";
    return bool(out);
}

bool scenarioLoad(const std::string& path) {
    std::ifstream in(path);
    std::string tag, id;
    ScenRun r;
    int ended = 0, won = 0;
    if (!(in >> tag >> id) || tag != "scn") return scenarioStop(), false;
    const int def = scenarioFind(id);
    if (def < 0) return scenarioStop(), false;
    r.def = def, r.active = true;
    if (!(in >> r.seed >> r.startTick >> r.basePop >> r.peakPop >> r.waves >> r.rituals >> r.variant >> r.dayKey >> ended >> won >> r.stars >> r.score >> r.nRealms)) return scenarioStop(), false;
    for (int i = 0; i < 4; ++i) in >> r.realms[i];
    r.nRealms = std::clamp(r.nRealms, 0, 4), r.ended = ended != 0, r.won = won != 0, r.keepPlaying = r.ended;
    r.win = defs()[size_t(def)].win, r.lose = defs()[size_t(def)].lose;
    if (def == SC_DAILY) { // the same day picks the same goal
        const uint64_t h = dailySeed((r.dayKey ? r.dayKey : dailyKey()) * 7 + 3);
        static const Goal opts[4][2] = {{{GK_CITIES, 3, 0, "Raise %d cities"}, {GK_PEOPLE, 400, 0, "At least %d people alive"}}, {{GK_PEOPLE, 1200, 0, "Grow to %d people"}, {GK_REALMS, 3, 0, "At least %d realms alive"}},
                                        {{GK_WONDERS, 1, 0, "Raise %d wonder"}, {GK_AGE, 2, 0, "A realm reaches the Iron Age"}}, {{GK_ALLIES, 1, 0, "Two realms swear an alliance"}, {GK_VILLAGES, 12, 0, "Found %d villages"}}};
        r.win = {opts[h / 3 % 4][0], opts[h / 3 % 4][1]};
    }
    r.cur.assign(r.win.size(), 0), r.done.assign(r.win.size(), 0), r.lost.assign(r.lose.size(), 0);
    run = r, cache = Cache{};
    return true;
}

// --- screens ------------------------------------------------------------------------------------------------------------------------------------
static void icon(const char* name, float box, float scale) {
    const ImVec2 o = ImGui::GetCursorScreenPos();
    PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), name, {o.x + box * scale * 0.5f, o.y + box * scale * 0.5f}, box * scale);
    ImGui::Dummy({box * scale, box * scale});
}
static void goalText(char* buf, size_t n, const Goal& g) {
    std::string t = g.text;
    char num[16];
    std::snprintf(num, sizeof num, "%d", g.a);
    for (size_t p; (p = t.find("%d")) != std::string::npos;) t.replace(p, 2, num);
    for (size_t p; (p = t.find("%%")) != std::string::npos;) t.replace(p, 2, "%");
    std::snprintf(buf, n, "%s", t.c_str());
}

void drawGoals(const World& w, float scale) {
    if (!run.active || run.def < 0 || (run.ended && !run.keepPlaying)) return;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    const ScenDef& d = defs()[size_t(run.def)];
    ImGui::SetNextWindowPos({disp.x * 0.5f, 58 * scale}, 0, {0.5f, 0});
    ImGui::SetNextWindowSize({330 * scale, 0});
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(16, 20, 32, 220));
    ImGui::Begin("##goals", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::PopStyleColor();
    icon("i_goal", 16, scale * 1.f);
    ImGui::SameLine();
    ImGui::TextColored({1.f, 0.85f, 0.4f, 1}, "%s", d.name);
    ImGui::SameLine();
    int limit = 0;
    for (const Goal& g : run.lose) if (g.kind == LK_YEAR) limit = g.a;
    char yr[48];
    if (limit) std::snprintf(yr, sizeof yr, "year %d of %d", years(w), limit);
    else std::snprintf(yr, sizeof yr, "year %d", years(w));
    ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowWidth() - ImGui::CalcTextSize(yr).x - 12 * scale));
    ImGui::TextDisabled("%s", yr);
    for (size_t i = 0; i < run.win.size(); ++i) {
        char t[128];
        goalText(t, sizeof t, run.win[i]);
        const bool done = i < run.done.size() && run.done[i];
        ImGui::TextColored(done ? ImVec4(0.5f, 0.95f, 0.55f, 1) : ImVec4(0.86f, 0.88f, 0.94f, 1), "%s  %s", done ? ICON_CHECK : ICON_BULLSEYE, t);
        if (i < run.cur.size()) {
            char o[40];
            std::snprintf(o, sizeof o, "%.0f / %d", std::min<double>(run.cur[i], run.win[i].a), run.win[i].a);
            ImGui::ProgressBar(float(std::min(1.0, run.cur[i] / std::max(1, run.win[i].a))), {-FLT_MIN, 12 * scale}, o);
        }
    }
    for (size_t i = 0; i < run.lose.size(); ++i) {
        if (run.lose[i].kind == LK_YEAR) continue;
        char t[128];
        goalText(t, sizeof t, run.lose[i]);
        ImGui::TextColored({0.9f, 0.5f, 0.45f, 1}, ICON_WARNING "  Defeat if: %s", t);
    }
    ImGui::End();
}

ScenAction drawSummary(const World& w, float scale) {
    ScenAction act;
    if (!run.active || !run.ended || !run.summary) return act;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    const ScenDef& d = defs()[size_t(run.def)];
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.45f}, ImGuiCond_Always, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({470 * scale, 0});
    ImGui::Begin("##scnsummary", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize);
    const ImVec2 o = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled({o.x - 8 * scale, o.y - 8 * scale}, {o.x + 462 * scale, o.y + 30 * scale}, run.won ? IM_COL32(60, 110, 60, 255) : IM_COL32(120, 46, 44, 255));
    ImGui::SetWindowFontScale(1.6f);
    ImGui::TextColored({1, 1, 1, 1}, "%s  %s", run.won ? ICON_TROPHY : ICON_SKULL, run.won ? "VICTORY" : "DEFEAT");
    ImGui::SetWindowFontScale(1.f);
    ImGui::Dummy({0, 6 * scale});
    PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), std::string("i_scn_") + d.id, {o.x + 48 * scale, o.y + 70 * scale}, 96 * scale);
    ImGui::SetCursorScreenPos({o.x + 110 * scale, o.y + 38 * scale});
    ImGui::BeginGroup();
    ImGui::Text("%s", d.name);
    ImGui::TextDisabled("%s", run.endText.c_str());
    if (run.won) {
        for (int s = 0; s < 3; ++s) {
            const ImVec2 q = ImGui::GetCursorScreenPos();
            PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), s < run.stars ? "i_star_on" : "i_star_off", {q.x + 14 * scale + float(s) * 30 * scale, q.y + 14 * scale}, 27 * scale);
        }
        ImGui::Dummy({0, 30 * scale});
        ImGui::Text("Score %d%s", run.score, run.newBest ? "   NEW BEST" : "");
    } else ImGui::Text("Score %d", run.score);
    ImGui::EndGroup();
    ImGui::SetCursorScreenPos({o.x, o.y + 112 * scale});
    ImGui::Separator();
    for (size_t i = 0; i < run.win.size(); ++i) {
        char t[128];
        goalText(t, sizeof t, run.win[i]);
        const bool done = run.done[i] != 0;
        ImGui::TextColored(done ? ImVec4(0.5f, 0.95f, 0.55f, 1) : ImVec4(0.9f, 0.55f, 0.5f, 1), "%s  %s   (%.0f / %d)", done ? ICON_CHECK : ICON_TIMES, t, std::min<double>(run.cur[i], 1e9), run.win[i].a);
    }
    ImGui::Separator();
    int dead = 0, monsters = 0;
    for (int k = 0; k < K_COUNT; ++k) (isFolk(k) ? dead : monsters) += int(w.deaths[k]);
    int realms = 0, cities = 0;
    for (const Kingdom& k : w.kingdoms) realms += k.alive;
    for (const Village& v : w.villages) cities += v.alive && !v.planned && v.tier >= 2;
    ImGui::Text("Years %d     People %d (peak %d)", years(w), folk(w), run.peakPop);
    ImGui::Text("Realms %d     Cities %d     Wars %zu", realms, cities, w.wars.size());
    ImGui::Text("People lost %d     Monsters killed %d", dead, monsters);
    if (!run.medals.empty()) {
        ImGui::Separator();
        ImGui::TextDisabled("Medals earned");
        for (const std::string& id : run.medals) {
            const int mi = Medals::find(id);
            if (mi < 0) continue;
            const ImVec2 q = ImGui::GetCursorScreenPos();
            medals().drawMedal(ImGui::GetWindowDrawList(), kAch[mi], {q.x + 16 * scale, q.y + 18 * scale}, 34 * scale, false);
            ImGui::Dummy({34 * scale, 36 * scale});
            ImGui::SameLine();
            ImGui::Text("%s", kAch[mi].name);
        }
    }
    ImGui::Separator();
    if (ImGui::Button("Keep playing", {110 * scale, 30 * scale})) act.keep = true;
    ImGui::SameLine();
    if (ImGui::Button("Try again", {110 * scale, 30 * scale})) act.retry = true;
    ImGui::SameLine();
    if (ImGui::Button("Scenarios", {110 * scale, 30 * scale})) act.scenarios = true;
    ImGui::SameLine();
    if (ImGui::Button("Menu", {-FLT_MIN, 30 * scale})) act.menu = true;
    ImGui::End();
    return act;
}

int drawScenarioPage(float scale, float panelW, ScenParams& p, bool& back) {
    int pick = -1;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::Text("Scenarios");
    ImGui::SameLine();
    ImGui::TextDisabled("  preset worlds with goals, win and lose conditions");
    ImGui::BeginChild("##scnlist", {0, std::max(240.f * scale, disp.y * 0.58f)}, 0, ImGuiWindowFlags_HorizontalScrollbar);
    const float cw = (panelW - 28 * scale) * 0.5f, chh = 188 * scale;
    for (int i = 0; i <= SC_COUNT - 1; ++i) {
        const ScenDef& d = defs()[size_t(i)];
        if (i % 2) ImGui::SameLine();
        ImGui::PushID(i);
        ImGui::BeginChild("##card", {cw, chh}, ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
        const ImVec2 o = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        PixelBuildings::instance().drawIcon(dl, std::string("i_scn_") + d.id, {o.x + 50 * scale, o.y + 32 * scale}, 96 * scale);
        ImGui::SetCursorScreenPos({o.x + 106 * scale, o.y});
        ImGui::BeginGroup();
        ImGui::TextColored({1.f, 0.85f, 0.4f, 1}, "%s", d.name);
        for (int s = 0; s < 3; ++s) {
            if (s) ImGui::SameLine(0, 0);
            const ImVec2 q = ImGui::GetCursorScreenPos(); // after SameLine, or every star after the first is read from the next row
            PixelBuildings::instance().drawIcon(dl, s < d.difficulty ? "i_star_on" : "i_star_off", {q.x + 8 * scale, q.y + 8 * scale}, 13 * scale);
            ImGui::Dummy({14 * scale, 14 * scale});
        }
        ImGui::SameLine(), ImGui::TextDisabled("Difficulty");
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + cw - 118 * scale);
        ImGui::TextColored({0.75f, 0.8f, 0.9f, 1}, "%s", d.tagline);
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        ImGui::SetCursorScreenPos({o.x, o.y + 78 * scale});
        if (i == SC_ARENA) {
            static const char* peoples[] = {"Humans", "Mossborn", "Cinderfolk", "Deepwrights", "Dawnkin", "Tidecallers", "Frostborn", "Sandstriders", "Elves", "Dwarves", "Orcs", "Magi", "Pondkin", "Whiskerkin", "Plumefolk"};
            ImGui::SetNextItemWidth(cw * 0.33f);
            ImGui::Combo("##west", &p.west, peoples, 15);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(cw * 0.33f);
            ImGui::Combo("##east", &p.east, peoples, 15);
            ImGui::SameLine(), ImGui::TextDisabled("vs");
            ImGui::SetNextItemWidth(cw * 0.5f);
            ImGui::SliderInt("Wall", &p.wall, 2, 14);
        } else if (i == SC_DAILY) {
            const int k = dailyKey();
            ImGui::TextDisabled("Today: %04d-%02d-%02d (seed %llu)", k / 10000, k / 100 % 100, k % 100, (unsigned long long)dailySeed(k));
        } else {
            ImGui::TextDisabled("%d x %d tiles, year limit shown in play", d.w, d.h);
        }
        const Best& b = bests[i];
        if (b.wins) ImGui::TextColored({0.5f, 0.95f, 0.55f, 1}, "Won %d time%s   best %d star%s, score %d", b.wins, b.wins == 1 ? "" : "s", b.stars, b.stars == 1 ? "" : "s", b.score);
        else ImGui::TextDisabled(b.plays ? "Played %d time%s, not won yet" : "Not played yet", b.plays, b.plays == 1 ? "" : "s");
        ImGui::SetCursorScreenPos({o.x + cw - 84 * scale, o.y + chh - 38 * scale});
        if (ImGui::Button(ICON_PLAY "  Play", {70 * scale, 26 * scale})) pick = i;
        ImGui::EndChild();
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
            ImGui::PushTextWrapPos(380 * scale);
            ImGui::TextWrapped("%s", d.blurb);
            ImGui::PopTextWrapPos();
            ImGui::Separator();
            for (const Goal& g : d.win) { char t[128]; goalText(t, sizeof t, g); ImGui::TextColored({0.6f, 0.95f, 0.6f, 1}, ICON_CHECK "  %s", t); }
            for (const Goal& g : d.lose) { char t[128]; goalText(t, sizeof t, g); ImGui::TextColored({0.95f, 0.55f, 0.5f, 1}, ICON_TIMES "  %s", t); }
            if (i == SC_DAILY) ImGui::TextDisabled("The goal changes with the date.");
            ImGui::EndTooltip();
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::SetNextItemWidth(panelW * 0.25f);
    ImGui::InputInt("Seed (0 = random)", &p.seed, 0);
    ImGui::SameLine();
    if (ImGui::Button("Back", {-FLT_MIN, 30 * scale}) || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) back = true;
    return pick;
}

} // namespace dm
