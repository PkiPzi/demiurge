// Worker 4: disasters with size and age gates, creep ground and enchanted ground, village borders that grow, puddles and bolts in storms.
// Everything here rolls with cataRand(seed, tick, id) so it never shifts the world's random stream for unrelated events.
#include <cstdlib>
#include <algorithm>
#include <cmath>

#include "sim/W4.hpp"

namespace dm {

const char* const kW4DisasterNames[WD_COUNT] = {"heatwave", "tornado season", "earthquake", "hurricane", "locust swarm", "wildfire season", "tumor"};

static float roll(const World& w, uint32_t a, uint32_t b = 0) { return cataRand(uint32_t(w.seed), uint32_t(w.tick), a * 977u + b); }
static int pickN(const World& w, uint32_t a, uint32_t b, int n) { return std::min(n - 1, int(roll(w, a, b) * float(n))); }
static bool openLand(const World& w, int x, int y) {
    if (!w.in(x, y)) return false;
    const Tile t = Tile(w.tile[w.idx(x, y)]);
    return t > T_WATER && t != T_LAVA && t != T_MOUNTAIN && t != T_SNOW && t != T_WALL;
}

void w4PaintBiome(World& w, int cx, int cy, int r, uint8_t b, float chance) {
    for (int y = cy - r; y <= cy + r; ++y)
        for (int x = cx - r; x <= cx + r; ++x)
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r && openLand(w, x, y) && (!w.biome[w.idx(x, y)] || w.biome[w.idx(x, y)] == b) && roll(w, 31, uint32_t(x * 7919 + y)) < chance) w.biome[w.idx(x, y)] = b;
}

bool w4RaiseTumor(World& w, int x, int y) {
    if (!w.in(x, y)) return false;
    const int i = w.idx(x, y);
    const Tile t = Tile(w.tile[i]);
    if (t <= T_WATER || t == T_LAVA || t == T_MOUNTAIN || t == T_SNOW || t == T_WALL || (w.bld[i] && w.bld[i] != B_RUIN)) return false;
    w.bld[i] = B_TUMOR, w.own[i] = 0, w.fire[i] = 0;
    w.addFx(FX_BLAST, float(x) + 0.5f, float(y) + 0.5f, 1.6f);
    w4PaintBiome(w, x, y, 2, BIO_CREEP, 1.f);
    return true;
}

void w4Hurricane(World& w, float x, float y, float tx, float ty) {
    const float dx = tx - x, dy = ty - y, d = std::max(1.f, std::sqrt(dx * dx + dy * dy)), sp = 0.07f;
    if (w.hazards.size() > 70) return;
    w.hazards.push_back({H_RAIN, x, y, dx / d * sp, dy / d * sp, 1600, 14});
    for (int k = 0; k < 3; ++k) w.hazards.push_back({H_TORNADO, x + float(k * 5 - 5), y + float(k % 2 * 6 - 3), dx / d * sp, dy / d * sp, 1000, 2});
    w.addFx(FX_RAIN, x, y, 14.f);
}

// ---- storms: a bolt looks for the tallest thing near it ----
void w4Bolt(World& w, int x, int y) {
    int bx = x, by = y;
    float best = 49.f; // within seven tiles
    for (int yy = y - 7; yy <= y + 7; ++yy)
        for (int xx = x - 7; xx <= x + 7; ++xx) {
            if (!w.in(xx, yy)) continue;
            const uint8_t b = w.bld[w.idx(xx, yy)];
            if (b != B_TOWER && b != B_SPIRE && b != B_WONDER && b != B_RADAR && b != B_MONOLITH && b != B_TUMOR) continue;
            const float d = float((xx - x) * (xx - x) + (yy - y) * (yy - y));
            if (d < best) best = d, bx = xx, by = yy;
        }
    if (bx != x || by != y) w.addLog("A bolt of lightning struck the tallest thing it could find", float(bx), float(by));
    w.power(P_LIGHTNING, bx, by, 1);
}

// ---- disasters ----
static float weightOf(const World& w, int kind) {
    const uint8_t a = w.rules.ages ? w.ex.worldAge : uint8_t(AG_HOPE);
    const bool summer = w.season() > 0.1f && w.season() < 0.45f;
    switch (kind) {
        case WD_HEATWAVE: return a == AG_SUN ? 5.f : summer ? 1.f : 0.f;
        case WD_TORNADOES: return a == AG_TEARS || a == AG_CHAOS || a == AG_WONDERS ? 4.f : 0.5f;
        case WD_QUAKE: return a == AG_CHAOS ? 2.f : 1.f;
        case WD_HURRICANE: return a == AG_TEARS ? 3.f : 0.6f;
        case WD_LOCUSTS: return a == AG_PLENTY ? 3.f : a == AG_SUN ? 2.f : 1.f;
        case WD_WILDFIRE: return a == AG_SUN ? 5.f : 0.f;
        case WD_TUMOR: return a == AG_CHAOS || a == AG_DARK || a == AG_DESPAIR ? 0.6f : 0.f;
        default: return 0.f;
    }
}

bool w4Disaster(World& w, int kind, bool force) {
    int people = 0, towns = 0, cities = 0;
    std::vector<const Village*> homes;
    for (const Village& v : w.villages)
        if (v.alive && !v.planned) people += v.pop, ++towns, cities += v.tier >= 1, homes.push_back(&v);
    if (homes.empty()) return false;
    const float s = std::clamp(float(w.W) * float(w.H) / 65536.f, 0.3f, 4.f); // the gates were tuned on a 256x256 map
    const int needPeople[WD_COUNT] = {40, 80, 150, 120, 80, 40, 60}, needTowns[WD_COUNT] = {1, 2, 2, 2, 1, 1, 2};
    auto allowed = [&](int k) { return force || (people >= std::max(12, int(float(needPeople[k]) * s)) && towns >= std::max(1, int(float(needTowns[k]) * std::sqrt(s) + 0.5f)) && (k != WD_QUAKE || cities >= 1)); };
    if (kind < 0) { // weighted pick among the disasters this age and size allow
        float total = 0.f;
        for (int k = 0; k < WD_COUNT; ++k) total += allowed(k) ? weightOf(w, k) : 0.f;
        if (total <= 0.f) return false;
        float r = roll(w, 902) * total;
        for (int k = 0; k < WD_COUNT; ++k) {
            const float wt = allowed(k) ? weightOf(w, k) : 0.f;
            if (r < wt) { kind = k; break; }
            r -= wt;
        }
        if (kind < 0) return false;
    } else if (!allowed(kind)) return false;
    const Village& v = *homes[size_t(pickN(w, 903, 0, int(homes.size())))];
    const float vx = float(v.x), vy = float(v.y);
    const float ang = roll(w, 904) * 6.2831853f;
    auto spot = [&](float dmin, float dmax, float a, float& ox, float& oy) { // a land tile in a ring round the village, along angle a, a few tries
        for (int t = 0; t < 12; ++t) {
            const float aa = a + float(t) * 0.5f, d = dmin + (dmax - dmin) * roll(w, 905, uint32_t(t));
            ox = vx + std::cos(aa) * d, oy = vy + std::sin(aa) * d;
            if (openLand(w, int(ox), int(oy))) return true;
        }
        return false;
    };
    float x = 0, y = 0;
    switch (kind) {
        case WD_HEATWAVE:
            if (w.ex.wx != WX_CLEAR) return false;
            w.startWeather(WX_HEAT, YEAR / 3);
            w.addLog("A scorching heatwave rolled over the land: crops wither and the grass is tinder", vx, vy);
            break;
        case WD_TORNADOES: {
            int n = 0;
            for (int k = 0; k < 3 && w.hazards.size() < 70; ++k)
                if (spot(6.f, 16.f, ang + float(k) * 2.1f, x, y)) w.hazards.push_back({H_TORNADO, x, y, (roll(w, 906, uint32_t(k)) - 0.5f) * 0.4f, (roll(w, 907, uint32_t(k)) - 0.5f) * 0.4f, 800, 3}), ++n;
            if (!n) return false;
            w.addLog("Tornado season: " + std::to_string(n) + " twisters touched down around " + v.name, vx, vy);
            break;
        }
        case WD_QUAKE:
            w.power(P_QUAKE, v.x + pickN(w, 908, 0, 9) - 4, v.y + pickN(w, 908, 1, 9) - 4, 4);
            break;
        case WD_HURRICANE: { // it needs a sea within reach to come from
            bool found = false;
            for (int t = 0; t < 16 && !found; ++t) {
                const float aa = ang + float(t) * 0.39f;
                for (float d = 8.f; d <= 40.f && !found; d += 4.f) {
                    x = vx + std::cos(aa) * d, y = vy + std::sin(aa) * d;
                    found = w.in(int(x), int(y)) && w.tile[w.idx(int(x), int(y))] <= T_WATER;
                }
            }
            if (!found) return false;
            w4Hurricane(w, x, y, vx, vy);
            w.addLog("A hurricane roared in from the sea toward " + v.name, x, y);
            break;
        }
        case WD_LOCUSTS:
            if (!force && v.farms < 1) return false;
            if (!spot(3.f, 9.f, ang, x, y)) return false;
            w.hazards.push_back({H_LOCUST, x, y, (roll(w, 909) - 0.5f) * 0.2f, (roll(w, 910) - 0.5f) * 0.2f, 1400, 6});
            w.addLog("A locust swarm darkened the sky above the fields of " + v.name, x, y);
            break;
        case WD_WILDFIRE: {
            int lit = 0;
            for (int t = 0; t < 80 && lit < 5; ++t) {
                const int fx = pickN(w, 911, uint32_t(t), w.W), fy = pickN(w, 912, uint32_t(t), w.H), i = w.idx(fx, fy);
                if ((w.tile[i] == T_FOREST || w.tile[i] == T_GRASS) && !w.bld[i] && !w.fire[i]) w.ignite(fx, fy), ++lit, x = float(fx), y = float(fy);
            }
            if (!lit) return false;
            w.addLog("Wildfire season: the sun-dried forests caught fire in " + std::to_string(lit) + " places", x, y);
            break;
        }
        case WD_TUMOR: {
            { int have = 0; for (int i = 0; i < w.W * w.H; ++i) have += w.bld[i] == B_TUMOR; if (have >= 2) return false; } // at most two wild tumors at a time
            for (int t = 0; t < 40; ++t) {
                const int tx = pickN(w, 913, uint32_t(t), w.W), ty = pickN(w, 914, uint32_t(t), w.H);
                bool far = true;
                for (const Village* h : homes) far &= std::hypot(float(h->x - tx), float(h->y - ty)) > 22.f;
                if (far && w4RaiseTumor(w, tx, ty)) { w.addLog("A tumor burst from the ground in the wilds", float(tx), float(ty)); return true; }
            }
            return false;
        }
        default: return false;
    }
    return true;
}

// ---- the periodic passes ----
static void creepPulse(World& w) { // every 64 ticks: tumors breed, creep sources paint ground, sourceless creep fades (unless Forever creep)
    std::vector<int> src;
    for (int i = 0; i < w.W * w.H; ++i)
        if (w.bld[i] == B_TUMOR || w.bld[i] == B_SP_BIOMASS || w.bld[i] == B_SP_PUMPKIN) src.push_back(i);
    for (int i : src) {
        const int x = i % w.W, y = i / w.W;
        if (w.bld[i] == B_TUMOR && (w.tick / 64 + i) % 8 == 0) {
            int n = 0;
            w.forNear(float(x), float(y), 14.f, [&](Creature& o) { n += !o.dead && o.kind == K_MUTANT; });
            if (n < 2) w.spawn(K_MUTANT, float(x) + 0.5f, float(y) + 1.5f);
        }
        if (w.bld[i] == B_TUMOR && !w.rules.foreverCreep && roll(w, 925, uint32_t(i)) < 0.02f) { w.bld[i] = 0; continue; } // a tumor withers in a few years (Forever creep keeps it)
        for (int t = 0; t < 6; ++t) {
            const int px = x + pickN(w, 920, uint32_t(i * 8 + t), 9) - 4, py = y + pickN(w, 921, uint32_t(i * 8 + t), 9) - 4;
            if ((px - x) * (px - x) + (py - y) * (py - y) <= 16 && openLand(w, px, py) && (!w.biome[w.idx(px, py)] || w.biome[w.idx(px, py)] == BIO_CREEP)) w.biome[w.idx(px, py)] = BIO_CREEP;
        }
    }
    if (w.rules.foreverCreep) return;
    for (int n = w.W * w.H / 10; n > 0; --n) { // creep with no source within eight tiles withers
        const int x = pickN(w, 922, uint32_t(n), w.W), y = pickN(w, 923, uint32_t(n), w.H), i = w.idx(x, y);
        if (w.biome[i] != BIO_CREEP) continue;
        bool fed = false;
        for (int s : src) fed |= (s % w.W - x) * (s % w.W - x) + (s / w.W - y) * (s / w.W - y) <= 64;
        if (!fed && roll(w, 924, uint32_t(n)) < 0.8f) w.biome[i] = 0;
    }
}

static void growBorders(World& w) { // stewardship: a village pushes its border out a tile at a time, three times as hard when its realm follows the Expansionists custom
    for (Village& v : w.villages) {
        if (!v.alive || v.planned || !v.id) continue;
        const bool expand = v.kingdom && (w.kingdoms[v.kingdom - 1].customs & CU_EXPAND); // the Expansionists custom of its realm
        const int reach = 6 + std::min(12, v.pop / 6) + (v.tier ? 2 : 0), tries = (expand ? 9 : 3) * (1 + v.tier);
        for (int t = 0; t < tries; ++t) {
            const int x = v.x + pickN(w, 930, uint32_t(v.id * 64 + t), 2 * reach + 1) - reach, y = v.y + pickN(w, 931, uint32_t(v.id * 64 + t), 2 * reach + 1) - reach;
            if (!w.in(x, y) || (x - v.x) * (x - v.x) + (y - v.y) * (y - v.y) > reach * reach) continue;
            const int i = w.idx(x, y);
            if (w.own[i] || w.tile[i] == T_DEEP || w.tile[i] == T_WALL) continue;
            bool edge = false; // it must touch land the village already holds
            for (int d = 0; d < 4 && !edge; ++d) { const int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3); edge = w.in(nx, ny) && w.own[w.idx(nx, ny)] == v.id; }
            if (edge) w.own[i] = v.id;
        }
    }
}

static void rainPuddles(World& w) { // rain fills a lake's rim, a puddle at a time
    int seen = 0;
    for (const Hazard& h : w.hazards) {
        if (h.type != H_RAIN || ++seen > 12) continue;
        for (int t = 0; t < 3; ++t) {
            const int x = int(h.x) + pickN(w, 940, uint32_t(seen * 8 + t), 2 * h.r + 1) - h.r, y = int(h.y) + pickN(w, 941, uint32_t(seen * 8 + t), 2 * h.r + 1) - h.r;
            if (!w.in(x, y)) continue;
            const int i = w.idx(x, y);
            if (w.bld[i] || w.own[i] || !(w.tile[i] == T_GRASS || w.tile[i] == T_SAND || w.tile[i] == T_SWAMP || w.tile[i] == T_TUNDRA) || w.elev[i] > 140) continue;
            int lake = 0;
            for (int d = 0; d < 4; ++d) { const int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3); lake += w.in(nx, ny) && w.tile[w.idx(nx, ny)] == T_WATER; }
            if (lake >= 2 && roll(w, 942, uint32_t(seen * 8 + t)) < 0.15f) w.tile[i] = T_WATER, w.veg[i] = 0, w.elev[i] = uint8_t(kTiles[T_WATER].elev);
        }
    }
}

static void enchantGround(World& w) { // magic clouds leave enchanted ground behind
    int seen = 0;
    for (const Hazard& h : w.hazards)
        if (h.type == H_MAGICC && ++seen <= 8)
            for (int t = 0; t < 3; ++t) {
                const int x = int(h.x) + pickN(w, 950, uint32_t(seen * 8 + t), 2 * h.r + 1) - h.r, y = int(h.y) + pickN(w, 951, uint32_t(seen * 8 + t), 2 * h.r + 1) - h.r;
                if (openLand(w, x, y) && !w.biome[w.idx(x, y)]) w.biome[w.idx(x, y)] = BIO_ENCHANTED;
            }
}

void w4Step(World& w) {
    if (w.tick % 64 == 0) creepPulse(w), enchantGround(w);
    if (w.tick % 32 == 16) rainPuddles(w);
    if (w.tick % 128 == 96) growBorders(w);
    if (w.rules.events && w.tick % 128 == 32 && roll(w, 901) < 0.012f) w4Disaster(w, -1);
}

} // namespace dm
