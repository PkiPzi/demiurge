// Temperature, seasons and weather. Every tile has a temperature (latitude, height, season, weather events and the heat or cold a god pours on it).
// God-made heat and cold reshape the biomes; weather events (heat wave, cold snap, storm front, aurora) and hard winters bite the living and the villages.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kWeatherNames[WX_COUNT] = {"Clear", "Heat wave", "Cold snap", "Storm front", "Aurora"};
const char* const kWeatherHelp[WX_COUNT] = {"Fair weather.", "Scorching days: crops wither, grass catches fire, anyone caught in the open without shelter suffers.",
                                            "A bitter freeze: villages burn their wood for warmth, the unsheltered take cold, plants stop growing.",
                                            "Thunderclouds drift in, watering the land and throwing lightning.", "Lights dance in the night sky: people are merrier and scholars learn faster."};

float World::tempAt(int i) const {
    const int y = i / W;
    const float lat = 1.f - std::fabs(2.f * (float(y) + 0.5f) / float(H) - 1.f); // 1 along the middle row, 0 at the poles
    float t = 0.1f + 0.62f * lat + gen.heat * 0.12f;
    if (tile[i] <= T_WATER) t = t * 0.8f + 0.1f; // the sea moderates
    else t -= std::max(0.f, float(elev[i]) / 255.f - 0.42f) * 0.9f;
    t += std::sin(season() * TAU) * (0.08f + 0.1f * (1.f - lat)) + ex.wxTemp + ageTemp(); // summer is hottest at .25, winter coldest at .75
    if (!ex.heat.empty()) t += float(ex.heat[i]) * 0.005f;
    if (biome[i] == 7) t = std::min(t, -0.05f); // permafrost stays frozen
    return t;
}

uint8_t* World::tempPicture() {
    if (ex.tempBuf.size() != tile.size()) ex.tempBuf.assign(tile.size(), 0);
    for (size_t i = 0; i < tile.size(); ++i) ex.tempBuf[i] = uint8_t(std::clamp((tempAt(int(i)) + 0.35f) / 1.5f, 0.f, 1.f) * 255.f);
    return ex.tempBuf.data();
}

void World::startWeather(Weather t, int ticks) {
    ex.wx = t, ex.wxLeft = ex.wxLen = std::max(1, ticks);
    ex.wxGoal = t == WX_HEAT ? 0.3f : t == WX_COLD ? -0.32f : 0.f;
}

void World::weatherStep() {
    Extras& x = ex;
    const size_t n = tile.size();
    if (x.heat.size() != n) x.heat.assign(n, 0);
    // events begin at the turn of a season
    if (rules.weather && tick % (YEAR / 4) == 0 && x.wx == WX_CLEAR) {
        const int q = int(season() * 4.f) & 3;
        const float roll = rng.uniform();
        if (q == 1 && roll < 0.4f) startWeather(WX_HEAT, YEAR / 4), addLog("A heat wave settled over the land", W * 0.5f, H * 0.5f);
        else if (q == 3 && roll < 0.4f) startWeather(WX_COLD, YEAR / 4), addLog("A bitter cold snap gripped the land", W * 0.5f, H * 0.5f);
        else if ((q == 0 || q == 2) && rules.storms && roll < 0.35f) startWeather(WX_STORM, YEAR / 4), addLog("A storm front rolled in", W * 0.5f, H * 0.5f);
        else if ((q == 2 || q == 3) && roll > 0.8f) startWeather(WX_AURORA, YEAR / 4), addLog("Lights of an aurora shimmered across the sky", W * 0.5f, H * 0.5f);
    }
    if (x.wx != WX_CLEAR && --x.wxLeft <= 0) x.wx = WX_CLEAR, x.wxGoal = 0;
    x.wxTemp += (x.wxGoal - x.wxTemp) * 0.02f;
    if (std::fabs(x.wxTemp) < 0.002f && x.wxGoal == 0) x.wxTemp = 0;

    // god-made heat fades; rebuild the list of tiles still holding any
    if (tick % 48 == 0) {
        x.active.clear();
        for (size_t i = 0; i < n; ++i)
            if (x.heat[i]) {
                x.heat[i] = int8_t(x.heat[i] + (x.heat[i] > 0 ? -1 : 1));
                if (std::abs(x.heat[i]) >= 40) x.active.push_back(int(i));
            }
    }
    // biome shifts under strong heat or cold
    for (int k = 0; k < 40 && !x.active.empty(); ++k) {
        const int i = x.active[size_t(rng.below(int(x.active.size())))];
        const int h = x.heat[i];
        if (!rng.chance(0.05f) || h == 0 || biome[i] == 7 || tile[i] == T_WALL || tile[i] == T_LAVA || tile[i] == T_DEEP) continue;
        Tile to = Tile(tile[i]);
        if (h >= 40) {
            switch (tile[i]) {
                case T_GRASS: if (h >= 70 || veg[i] < 90) to = T_DESERT; break;
                case T_FOREST: case T_SWAMP: case T_TUNDRA: case T_FUNGUS: case T_GLOW: to = T_GRASS; break;
                case T_SNOW: to = T_MOUNTAIN; break;
                case T_WATER: if (h >= 90 && elev[i] < 80) to = T_SAND; break;
                default: break;
            }
            if (h >= 60 && (tile[i] == T_GRASS || tile[i] == T_FOREST) && rules.fireSpread && rules.gaia != 0 && rng.chance(0.15f)) ignite(i % W, i / W);
        } else if (h <= -40) {
            switch (tile[i]) {
                case T_GRASS: case T_FOREST: case T_SWAMP: case T_GLOW: to = T_TUNDRA; break;
                case T_DESERT: case T_SAND: if (h <= -60) to = T_TUNDRA; break;
                case T_TUNDRA: if (h <= -80) to = T_SNOW; break;
                default: break;
            }
        }
        if (to != tile[i] && !bld[i]) tile[i] = to, veg[i] = 0, elev[i] = uint8_t(std::max<int>(kTiles[to].elev, to == T_MOUNTAIN || to == T_SNOW ? elev[i] : 0) + rng.below(6));
    }
    // events and the seasons' bite
    if (x.wx == WX_STORM && tick % 70 == 0 && x.wxLeft > YEAR / 8) {
        for (int tries = 0; tries < 20; ++tries) {
            const int px = rng.below(W), py = rng.below(H);
            if (tile[idx(px, py)] > T_WATER) { power(P_STORM, px, py, 6); break; }
        }
    }
    if (x.wx == WX_HEAT && tick % 16 == 0 && rules.fireSpread && rules.gaia != 0)
        for (int k = 0; k < 6; ++k) {
            const int i = rng.below(int(n));
            if (tile[i] == T_GRASS || tile[i] == T_FOREST) {
                veg[i] = uint8_t(std::max(0, int(veg[i]) - 40));
                if (!bld[i] && rng.chance(0.015f)) ignite(i % W, i / W);
            }
        }
    if (x.wx == WX_COLD && tick % 16 == 0)
        for (int k = 0; k < 6; ++k) {
            const int i = rng.below(int(n));
            if (tile[i] == T_GRASS) veg[i] = uint8_t(std::max(0, int(veg[i]) - 25));
        }
    if (tick % 32 != 0) return;
    const float s = season();
    const bool winter = s > 0.7f;
    for (Village& v : villages) {
        if (!v.alive || v.planned) continue;
        if (rules.hardWinters && v.kind != K_FROSTBORN && (winter || x.wx == WX_COLD)) { // heating: wood burns by the stack, and a village without any shivers
            const float cost = float(v.pop) * (x.wx == WX_COLD ? 0.02f : 0.01f);
            if (v.wood >= cost) v.wood -= cost;
            else v.wood = 0, v.loyalty = std::max(0.f, v.loyalty - 0.5f);
        }
        if (rules.weather && s > 0.5f && s < 0.72f) v.food += float(v.farms) * 0.12f; // the autumn harvest
        if (x.wx == WX_AURORA) kingdoms[v.kingdom - 1].lore += 0.3f;
        if (x.wx == WX_HEAT && v.farms) v.food = std::max(0.f, v.food - float(v.farms) * 0.06f); // scorched fields
    }
    // the open air: heat and cold hurt anyone without shelter
    for (auto& c : cr) {
        if (c.dead || kinds[c.kind].aquatic || kinds[c.kind].flying || isMonster(c.kind) || c.frozen) continue;
        const int i = idx(int(c.x), int(c.y));
        float dev = x.wxTemp + float(x.heat[i]) * 0.005f;
        if (rules.hardWinters && isFolk(c.kind) && c.kind != K_FROSTBORN && tempAt(i) < 0.0f) dev = std::min(dev, tempAt(i) * 0.5f - 0.1f);
        const bool hot = dev > 0.22f, cold = dev < -0.22f;
        if (!hot && !cold) continue;
        if (hot ? (c.traits & TR_FIREPROOF) || c.kind == K_CINDERFOLK || c.kind == K_SANDSTRIDER : (c.traits & TR_HARDY) || c.kind == K_FROSTBORN || c.kind == K_PENGUIN || c.kind == K_SEAL || c.kind == K_SNOWMAN || c.kind == K_GOLEM) continue;
        float dmg = maxHp(c) * 0.012f * std::min(3.f, std::fabs(dev) * 4.f);
        if (const Village* v = village(c.village); v && std::hypot(c.x - v->x, c.y - v->y) < 8.f) dmg *= v->houses ? (cold && v->bonfires ? 0.2f : 0.45f) : 1.f;
        c.hp -= dmg;
        if (cold && isFolk(c.kind) && !c.sick && !c.immune && rng.chance(0.01f)) infect(c, 1);
    }
    if (x.wx == WX_AURORA)
        for (auto& c : cr)
            if (!c.dead && isFolk(c.kind) && c.joy < 100) c.joy = uint8_t(std::min(100, c.joy + 2));
}

} // namespace dm
