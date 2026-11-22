// Map editing helpers: flood fill and the thumbnail drawn for save slots.
#include <algorithm>

#include "sim/World.hpp"

namespace dm {

void World::floodFill(int x, int y, Tile t) { // repaints the connected patch of whatever tile is at (x, y); capped so a click on the sea stays quick
    if (!in(x, y)) return;
    const uint8_t from = tile[idx(x, y)];
    if (from == t) return;
    std::vector<int> queue{idx(x, y)};
    std::vector<uint8_t> mark(tile.size(), 0);
    mark[queue[0]] = 1;
    for (size_t head = 0; head < queue.size() && queue.size() < 40000; ++head) {
        const int i = queue[head], cx = i % W, cy = i / W;
        paint(cx, cy, 0, t);
        static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
        for (int d = 0; d < 4; ++d) {
            const int nx = cx + DX[d], ny = cy + DY[d];
            if (in(nx, ny) && !mark[idx(nx, ny)] && tile[idx(nx, ny)] == from) mark[idx(nx, ny)] = 1, queue.push_back(idx(nx, ny));
        }
    }
}

std::vector<uint8_t> makeThumbnail(const World& w, int tw, int th) {
    std::vector<uint8_t> px(size_t(tw) * th * 3, 0);
    if (w.W <= 0 || w.H <= 0) return px;
    for (int y = 0; y < th; ++y)
        for (int x = 0; x < tw; ++x) {
            const int sx = std::min(w.W - 1, x * w.W / tw), sy = std::min(w.H - 1, y * w.H / th);
            const TileDef& d = kTiles[w.tile[size_t(sy) * w.W + sx]];
            const float shade = d.elev > 0 && w.tile[size_t(sy) * w.W + sx] > T_WATER ? 0.85f + float(w.elev[size_t(sy) * w.W + sx]) / 1600.f : 1.f;
            uint8_t* p = &px[(size_t(y) * tw + x) * 3];
            p[0] = uint8_t(std::min(255.f, d.r * shade)), p[1] = uint8_t(std::min(255.f, d.g * shade)), p[2] = uint8_t(std::min(255.f, d.b * shade));
        }
    for (const Village& v : w.villages) {
        if (!v.alive || v.planned) continue;
        const Kingdom& k = w.kingdoms[v.kingdom - 1];
        const int cx = v.x * tw / w.W, cy = v.y * th / w.H;
        for (int dy = 0; dy <= 1; ++dy)
            for (int dx = 0; dx <= 1; ++dx)
                if (cx + dx < tw && cy + dy < th) {
                    uint8_t* p = &px[(size_t(cy + dy) * tw + cx + dx) * 3];
                    p[0] = k.r, p[1] = k.g, p[2] = k.b;
                }
    }
    return px;
}

} // namespace dm
