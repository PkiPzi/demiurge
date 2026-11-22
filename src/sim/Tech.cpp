// Advanced technology: laboratories, power plants, radar stations, and the wrecks of crashed UFOs that villages strip for alien technology.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

constexpr float kWreckSalvage = 240.f; // alien research points in one wreck: about three wrecks master everything

// A UFO comes down. The wreck lands on the nearest free land tile (it sinks if there is none), ready to be salvaged.
void World::crashUfo(float fx, float fy) {
    int bi = -1;
    float bd = 1e9f;
    for (int oy = -4; oy <= 4; ++oy)
        for (int ox = -4; ox <= 4; ++ox) {
            const int x = int(fx) + ox, y = int(fy) + oy;
            if (!in(x, y)) continue;
            const int i = idx(x, y);
            const float d = float(ox * ox + oy * oy);
            if (tile[i] > T_WATER && tile[i] != T_LAVA && tile[i] != T_WALL && !bld[i] && !ore[i] && d < bd) bd = d, bi = i;
        }
    addFx(FX_BLAST, fx, fy, 2.2f);
    if (bi < 0 || wrecks.size() >= 40) {
        addLog("A UFO crashed and was lost", fx, fy);
        return;
    }
    bld[bi] = B_WRECK, fire[bi] = 0, veg[bi] = 0;
    wrecks.push_back({bi, kWreckSalvage});
    addLog("A UFO crashed at " + std::to_string(bi % W) + "," + std::to_string(bi / W), float(bi % W), float(bi / W));
}

// Once per village step: salvage nearby wrecks, run the radar, and let the power plant drive the workshops.
void World::stepTech(Village& v, Kingdom& realm) {
    v.alert = std::max(0, v.alert - 32);
    if (v.plants) v.arms = std::min(60.f, v.arms + 0.3f); // electric tools: more arms from the same stone
    if (v.pop >= 4)
        for (auto& wr : wrecks) { // each step the village strips one wreck within a short walk; a laboratory and power make it faster
            if (wr.salvage <= 0 || bld[wr.tile] != B_WRECK) continue;
            const int wx = wr.tile % W, wy = wr.tile / W;
            if (std::abs(wx - v.x) > 24 || std::abs(wy - v.y) > 24 || v.d(wx, wy) == 0xFFFF) continue;
            if (wr.salvage >= kWreckSalvage) addLog(v.name + " began salvaging a crashed UFO", float(wx), float(wy));
            const float got = std::min(wr.salvage, 2.f * (1.f + float(std::min(1, v.labs))) * (v.plants ? 1.25f : 1.f));
            wr.salvage -= got, realm.alienPts += got, realm.lore += got * 0.5f;
            if (wr.salvage <= 0) {
                bld[wr.tile] = B_NONE, addFx(FX_DUST, float(wx), float(wy), 1.5f);
                addLog(v.name + " stripped the wreck bare", float(wx), float(wy));
            }
            break;
        }
    if (v.radars) { // radar: spot raiders and monsters from far off and put the village on alert
        int foes = 0;
        forNear(float(v.x), float(v.y), 28.f, [&](Creature& o) {
            if (!o.dead && (isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) || o.st[ST_OUTLAW]) : isMonster(o.kind) && o.kind != K_UFO)) ++foes;
        });
        if (foes) {
            if (!v.alert && rng.chance(0.3f)) addLog("The radar of " + v.name + " picked out " + std::to_string(foes) + " raider" + (foes == 1 ? "" : "s") + " approaching", float(v.x), float(v.y));
            v.alert = 300;
        }
    }
    if (v.alert) // the warning gets everyone on their feet: fighters near the hall move faster
        forNear(float(v.x), float(v.y), 14.f, [&](Creature& o) {
            if (!o.dead && isFolk(o.kind) && o.village == v.id) o.st[ST_INSPIRED] = std::max<uint16_t>(o.st[ST_INSPIRED], 150);
        });
}

} // namespace dm
