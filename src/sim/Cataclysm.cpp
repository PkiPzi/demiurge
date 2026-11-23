// Cataclysms that unfold over time: meteor showers, tsunamis, volcanic eruptions with ash fall, and the cracks an earthquake leaves. The sim part is
// here; the screen draws them from (type, age, seed) alone (WorldUi.cpp), using the same hash helpers (Extras.hpp).
#include <algorithm>
#include <cmath>

#include "core/Noise.hpp"
#include "sim/World.hpp"

namespace dm {

void World::cataclysmStep() {
    for (size_t n = 0; n < ex.cata.size(); ++n) {
        Cataclysm c = ex.cata[n];
        const int tx = int(c.x), ty = int(c.y);
        switch (c.type) {
            case CA_SHOWER: // a meteor lands every 15 ticks, after 18 ticks of streaking across the sky
                if (c.age >= 18 && (c.age - 18) % 15 == 0) {
                    const int k = (c.age - 18) / 15;
                    const float a = cataRand(c.seed, uint32_t(k), 0) * TAU, d = std::sqrt(cataRand(c.seed, uint32_t(k), 1)) * float(c.r);
                    const int ix = int(c.x + std::cos(a) * d), iy = int(c.y + std::sin(a) * d);
                    if (in(ix, iy)) power(P_METEOR, ix, iy, 1 + int(cataRand(c.seed, uint32_t(k), 2) * 2.f));
                }
                break;
            case CA_WAVE: {
                const float front = float(c.age) * 0.8f, hw = float(c.r) * 2.f + 8.f;
                const float px = -c.dy, py = c.dx;
                for (float s = -hw; s <= hw; s += 1.f) {
                    const float x = c.x + c.dx * front + px * s, y = c.y + c.dy * front + py * s;
                    if (!in(int(x), int(y))) continue;
                    const int i = idx(int(x), int(y));
                    if (tile[i] <= T_WATER) continue;
                    if (elev[i] > 150 || tile[i] == T_MOUNTAIN || tile[i] == T_SNOW) continue; // high ground breaks the wave
                    if (rules.gaia != 0) {
                        if (bld[i] && bld[i] != B_MONOLITH && bld[i] != B_RUIN) bld[i] = bld[i] == B_FARM ? B_NONE : B_RUIN, road[i] = 0;
                        if (tile[i] == T_GRASS || tile[i] == T_FOREST) veg[i] = 0;
                        if (elev[i] < 76 && (tile[i] == T_GRASS || tile[i] == T_FOREST) && rng.chance(0.4f)) tile[i] = T_SAND, elev[i] = kTiles[T_SAND].elev;
                    }
                    fire[i] = 0;
                }
                if (c.age % 3 == 0) { // the creatures in its path are battered and flung inland
                    for (auto& cr_ : cr) {
                        const float rx = cr_.x - c.x, ry = cr_.y - c.y, along = rx * c.dx + ry * c.dy, across = std::fabs(rx * px + ry * py);
                        if (cr_.dead || std::fabs(along - front) > 1.6f || across > hw || kinds[cr_.kind].aquatic || kinds[cr_.kind].flying) continue;
                        cr_.hp -= 60.f;
                        cr_.x = clampf(cr_.x + c.dx * 1.f, 0, W - 0.01f), cr_.y = clampf(cr_.y + c.dy * 1.f, 0, H - 0.01f);
                    }
                    sinkBoats(c.x + c.dx * front, c.y + c.dy * front, hw * 0.5f + 2.f, "a tsunami");
                }
                break;
            }
            case CA_ERUPT:
                if (c.age % 12 == 0) { // lava bombs and ash fall around the vent
                    const float a = cataRand(c.seed, uint32_t(c.age), 0) * TAU, d = 3.f + cataRand(c.seed, uint32_t(c.age), 1) * float(c.r + 8);
                    const int ix = tx + int(std::cos(a) * d), iy = ty + int(std::sin(a) * d);
                    if (in(ix, iy) && rules.gaia != 0) {
                        const int i = idx(ix, iy);
                        if (tile[i] > T_WATER && tile[i] != T_MOUNTAIN && tile[i] != T_SNOW && tile[i] != T_WALL) {
                            if (d < float(c.r) && rng.chance(0.3f)) tile[i] = T_LAVA, veg[i] = 0, bld[i] = B_NONE;
                            else if (tile[i] == T_GRASS || tile[i] == T_FOREST || tile[i] == T_SWAMP) tile[i] = T_ASH, veg[i] = 0;
                            ignite(ix, iy);
                        }
                    }
                    for (auto& cr_ : cr)
                        if (!cr_.dead && std::hypot(cr_.x - c.x, cr_.y - c.y) < float(c.r) + 3.f && !(cr_.traits & TR_FIREPROOF)) cr_.hp -= 6.f, cr_.st[ST_BURN] = std::max<uint16_t>(cr_.st[ST_BURN], 120);
                }
                break;
            default: break;
        }
        ++ex.cata[n].age;
    }
    std::erase_if(ex.cata, [](const Cataclysm& c) { return c.age >= c.life; });
    if (ex.cata.size() > 24) ex.cata.erase(ex.cata.begin());
}

void World::worldTerrainPower(int p, int cx, int cy, int r) {
    auto setTile = [&](int x, int y, Tile t) {
        if (!in(x, y) || tile[idx(x, y)] == T_WALL) return;
        const int i = idx(x, y);
        tile[i] = t, elev[i] = uint8_t(kTiles[t].elev + rng.below(8)), veg[i] = (t == T_GRASS || t == T_FOREST || t == T_SWAMP) ? 140 : 0, fire[i] = 0, biome[i] = 0;
        if (t <= T_WATER || t == T_MOUNTAIN || t == T_SNOW || t == T_LAVA) bld[i] = B_NONE, road[i] = 0;
    };
    switch (p) {
        case PW_ISLAND: { // a random island: noise shaped, ringed with beach, wooded inside, with a hill or a peak at the heart
            const Noise2D nz(rng.next64());
            const float R = float(std::max(7, r * 3));
            for (int y = cy - int(R) - 2; y <= cy + int(R) + 2; ++y)
                for (int x = cx - int(R) - 2; x <= cx + int(R) + 2; ++x) {
                    const float d = std::hypot(float(x - cx), float(y - cy)) / R;
                    const float h = 1.05f - d * 1.15f + nz.fbm(float(x) * 0.09f, float(y) * 0.09f, 3) * 0.45f; // 0 at the shore
                    if (h < -0.05f) continue;
                    setTile(x, y, h < 0.05f ? T_WATER : h < 0.14f ? T_SAND : h < 0.55f ? (nz.simplex(float(x) * 0.2f, float(y) * 0.2f) > 0.1f ? T_FOREST : T_GRASS) : h < 0.78f ? T_HILL : h < 0.92f ? T_MOUNTAIN : T_SNOW);
                }
            addLog("An island rose from the sea", float(cx), float(cy));
            break;
        }
        case PW_RANGE: { // a mountain range: a wandering ridge of peaks with hills on its flanks
            float x = float(cx), y = float(cy), a = rng.range(0.f, TAU);
            for (int step = 0; step < 14 + r * 4; ++step) {
                for (int dy = -3; dy <= 3; ++dy)
                    for (int dx = -3; dx <= 3; ++dx) {
                        const int ix = int(x) + dx, iy = int(y) + dy;
                        const float d = std::hypot(float(dx), float(dy));
                        if (!in(ix, iy) || d > 3.2f || tile[idx(ix, iy)] == T_DEEP) continue;
                        if (d < 1.4f) setTile(ix, iy, step % 5 == 0 && d < 0.6f ? T_SNOW : T_MOUNTAIN);
                        else if (tile[idx(ix, iy)] != T_MOUNTAIN && tile[idx(ix, iy)] != T_SNOW) setTile(ix, iy, T_HILL);
                    }
                a += rng.range(-0.35f, 0.35f);
                x += std::cos(a) * 1.5f, y += std::sin(a) * 1.5f;
            }
            break;
        }
        case PW_RIVER: { // a river runs downhill from the click to the sea (or as far as it can)
            int x = cx, y = cy;
            for (int step = 0; step < 500 && in(x, y); ++step) {
                const int i = idx(x, y);
                if (tile[i] <= T_WATER && step > 2) break;
                if (tile[i] != T_WALL && tile[i] != T_DEEP) setTile(x, y, T_WATER), elev[i] = uint8_t(std::min<int>(elev[i], 70));
                int bx = x, by = y, be = 1 << 20;
                for (int d = 0; d < 8; ++d) {
                    const int nx = x + (d == 0) - (d == 1) + (d == 4) - (d == 5), ny = y + (d == 2) - (d == 3) + (d == 6) - (d == 7);
                    if (!in(nx, ny) || (nx == x && ny == y)) continue;
                    const int e = int(elev[idx(nx, ny)]) * 4 + rng.below(120) + (tile[idx(nx, ny)] <= T_WATER ? -400 : 0) + (std::abs(nx - x) + std::abs(ny - y) == 2 ? 30 : 0);
                    if (e < be) be = e, bx = nx, by = ny;
                }
                if (bx == x && by == y) break;
                x = bx, y = by;
            }
            addLog("A river cut through the land", float(cx), float(cy));
            break;
        }
        case PW_SHOWER:
            ex.cata.push_back({CA_SHOWER, 0, uint16_t(std::max(10, r * 3)), 0, 360, float(cx) + 0.5f, float(cy) + 0.5f, 0, 0, rng.next()});
            addLog("A meteor shower lit the sky", float(cx), float(cy));
            break;
        case PW_TSUNAMI: { // runs from the clicked sea toward the nearest land mass's heart (the map centre when there is none near)
            float tx = W * 0.5f, ty = H * 0.5f, bd = 1e9f;
            for (const Village& v : villages)
                if (v.alive && !v.planned) {
                    const float d = std::hypot(float(v.x - cx), float(v.y - cy));
                    if (d < bd) bd = d, tx = float(v.x), ty = float(v.y);
                }
            const float len = std::max(1.f, std::hypot(tx - float(cx), ty - float(cy)));
            ex.cata.push_back({CA_WAVE, 0, uint16_t(std::max(3, r)), 0, int(std::min(260.f, len / 0.8f + 60.f)), float(cx) + 0.5f, float(cy) + 0.5f, (tx - float(cx)) / len, (ty - float(cy)) / len, rng.next()});
            addLog("A tsunami rose from the sea", float(cx), float(cy));
            break;
        }
        case PW_ERUPT: {
            power(P_VOLCANO, cx, cy, std::max(5, r));
            for (int k = 0; k < 3; ++k) power(P_ASHCLOUD, cx + rng.below(9) - 4, cy + rng.below(9) - 4, 4);
            ex.cata.push_back({CA_ERUPT, 0, uint16_t(std::max(5, r)), 0, 720, float(cx) + 0.5f, float(cy) + 0.5f, 0, 0, rng.next()});
            break;
        }
        default: break;
    }
}

} // namespace dm
