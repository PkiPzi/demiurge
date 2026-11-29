// World ages (adapted from the Worldbox wiki's Ages page): the whole world passes through eras. Hope is the calm default; Sun, Chaos, Despair, Tears,
// Ash, Wonders and Moon each turn the heat, the weather, the harvests and the creatures that rise from the earth for a few years.
#include <algorithm>
#include <cmath>

#include "sim/W4.hpp"

namespace dm {

const char* const kWorldAgeNames[AG_COUNT] = {"Age of Hope", "Age of Sun", "Age of Chaos", "Age of Despair", "Age of Tears", "Age of Ash", "Age of Wonders", "Age of the Moon", "Age of Ice", "Age of Dark", "Age of Plenty"};
const char* const kWorldAgeHelp[AG_COUNT] = {
    "A gentle time. People are happier and wounds mend faster.",
    "Blazing heat. Drought kills trees, snowmen melt, and fire elementals may rise from the flames.",
    "Blood and anarchy. Realms go to war far more often, anger spreads, and tornadoes roam.",
    "Endless winter. Plants and trees die of frost, crops barely grow, snow clouds and snowmen come.",
    "Long rains. Fires are put out and the land stays wet.",
    "Ash falls from the sky in grey clouds and the world is dim and cold.",
    "Marvels appear: ruins and dungeons rise from the earth, clouds of life drift, and people are inspired.",
    "A pale moon wakes the dead: skeleton hordes walk the night, and magic runs strong.",
    "A hard, lasting frost. Land turns to tundra and snow that stays after the age ends, ice creatures walk, and snow clouds roll in often.",
    "A dim world. The nights are longer, crops grow slowly, nightmares and the undead stir.",
    "Fat harvests. Crops and plants grow twice as fast, villages fill their stores, animals thrive and people are bountiful."};

float World::ageTemp() const {
    if (!rules.ages) return 0.f;
    switch (ex.worldAge) {
        case AG_SUN: return 0.14f;
        case AG_DESPAIR: return -0.22f;
        case AG_TEARS: return -0.02f;
        case AG_ASH: return -0.06f;
        case AG_ICE: return -0.32f;
        case AG_DARK: return -0.05f;
        case AG_PLENTY: return 0.02f;
        default: return 0.f;
    }
}

float World::ageWar() const { return rules.ages && ex.worldAge == AG_CHAOS ? 2.2f : rules.ages && ex.worldAge == AG_HOPE ? 0.8f : 1.f; }

// How long each age lasts, in years: {least, extra}. The rare ones (Ice, Dark) are short, Plenty and Hope long. The chance of each age coming up is kAgeOdds.
static const int kAgeLen[AG_COUNT][2] = {{6, 7}, {3, 4}, {3, 4}, {3, 4}, {3, 4}, {3, 4}, {3, 4}, {3, 4}, {1, 2}, {1, 2}, {4, 3}};
static const int kAgeOdds[AG_COUNT] = {0, 3, 2, 3, 3, 2, 2, 2, 1, 1, 3};

void World::setAge(uint8_t age, int years) {
    ex.worldAge = age;
    ex.ageEnd = tick + int64_t(years > 0 ? years : kAgeLen[age][0] + rng.below(kAgeLen[age][1])) * YEAR;
    ++ex.agesSeen;
    addLog(std::string("The ") + kWorldAgeNames[age] + " began: " + kWorldAgeHelp[age], W * 0.5f, H * 0.5f);
    if (age == AG_ICE) { // the first ice tower rises from the frost
        for (int t = 0; t < 40; ++t)
            if (raiseSpawner(B_SP_ICE - B_SP0, rng.below(W), rng.below(H))) break;
    }
}

void World::agesStep() {
    if (!rules.ages) return;
    if (ex.ageEnd == 0) { setAge(AG_HOPE, 8); return; } // every world begins in hope
    if (tick >= ex.ageEnd) { // the next age: always Hope after a hard one, otherwise a weighted roll
        const bool hard = ex.worldAge != AG_HOPE;
        if (hard) return setAge(AG_HOPE);
        int total = 0;
        for (int a = 1; a < AG_COUNT; ++a) total += kAgeOdds[a];
        int r = rng.below(total), pick = 1;
        for (; pick < AG_COUNT - 1 && r >= kAgeOdds[pick]; ++pick) r -= kAgeOdds[pick];
        return setAge(uint8_t(pick));
    }
    if (tick % 64 != 0) return;
    const uint8_t a = ex.worldAge;
    auto randLand = [&](int& ox, int& oy) { // a random land tile, a few tries
        for (int t = 0; t < 30; ++t) {
            const int x = rng.below(W), y = rng.below(H), i = idx(x, y);
            if (tile[i] > T_WATER && tile[i] != T_LAVA && tile[i] != T_MOUNTAIN && tile[i] != T_SNOW) return ox = x, oy = y, true;
        }
        return false;
    };
    auto killTrees = [&](int n, bool plants) { // five random trees (or plants) die each pulse; farms and glowing groves are spared
        for (int t = 0; t < n * 20 && n > 0; ++t) {
            const int i = idx(rng.below(W), rng.below(H));
            if (bld[i] == B_FARM || tile[i] == T_GLOW || biome[i] == 3) continue;
            if (tile[i] == T_FOREST) tile[i] = T_GRASS, veg[i] = 30, --n;
            else if (plants && tile[i] == T_GRASS && veg[i] > 60 && !bld[i]) veg[i] = 0, --n;
        }
    };
    int x = 0, y = 0;
    switch (a) {
        case AG_HOPE:
            if (tick % 128 == 0)
                for (Creature& c : cr)
                    if (!c.dead && isFolk(c.kind)) c.joy = uint8_t(std::min(100, c.joy + 2)), c.hp = std::min(maxHp(c), c.hp + 2.f);
            break;
        case AG_SUN:
            killTrees(5, false);
            for (Creature& c : cr)
                if (!c.dead && c.kind == K_SNOWMAN) c.hp -= 100.f;
            if (!burning.empty() && rng.chance(0.2f)) { // a fire elemental rises from the flames (never more than a dozen)
                int n = 0;
                for (const Creature& c : cr) n += !c.dead && c.kind == K_FIREEL;
                const int i = burning[size_t(rng.below(int(burning.size())))];
                if (n < 12 && spawn(K_FIREEL, float(i % W) + 0.5f, float(i / W) + 0.5f)) addFx(FX_BLAST, float(i % W) + 0.5f, float(i / W) + 0.5f, 1.f);
            }
            break;
        case AG_CHAOS:
            for (int k = 0; k < 8 && !cr.empty(); ++k) { // anger spreads through the peoples
                Creature& c = cr[size_t(rng.below(int(cr.size())))];
                if (!c.dead && isFolk(c.kind) && rng.chance(0.25f)) c.st[ST_RAGE] = std::max<uint16_t>(c.st[ST_RAGE], 600);
            }
            if (tick % 256 == 0 && rng.chance(0.3f) && randLand(x, y)) hazards.push_back({H_TORNADO, float(x), float(y), rng.range(-0.2f, 0.2f), rng.range(-0.2f, 0.2f), 700, 3});
            break;
        case AG_DESPAIR:
            killTrees(5, true);
            if (tick % 512 == 0) {
                if (rng.chance(0.5f) && randLand(x, y)) hazards.push_back({H_SNOWC, float(x), float(y), rng.range(-0.06f, 0.06f), rng.range(-0.06f, 0.06f), 2400, 8});
                if (rng.chance(0.15f) && randLand(x, y))
                    for (int k = 0, n = 4 + rng.below(5); k < n; ++k) spawn(K_SNOWMAN, float(x) + rng.range(-3.f, 3.f), float(y) + rng.range(-3.f, 3.f)); // a sudden snowman
            }
            break;
        case AG_TEARS:
            for (int i : burning)
                if (rng.chance(0.9f)) fire[size_t(i)] = 0; // the stale entry is cleared by stepTiles
            for (Creature& c : cr)
                if (!c.dead && c.st[ST_BURN] && rng.chance(0.9f)) c.st[ST_BURN] = 0;
            if (tick % 256 == 0 && rng.chance(0.4f) && randLand(x, y)) hazards.push_back({H_RAIN, float(x), float(y), rng.range(-0.08f, 0.08f), rng.range(-0.08f, 0.08f), 1800, 8});
            break;
        case AG_ASH:
            if (tick % 384 == 0 && rng.chance(0.5f) && randLand(x, y)) hazards.push_back({H_ASHC, float(x), float(y), rng.range(-0.06f, 0.06f), rng.range(-0.06f, 0.06f), 2400, 8});
            break;
        case AG_WONDERS:
            if (tick % 512 == 0 && randLand(x, y)) {
                if (rng.chance(0.4f)) power(P_RAISERUIN, x, y, 3), w4PaintBiome(*this, x, y, 3, BIO_ENCHANTED, 0.7f);
                else if (rng.chance(0.5f)) hazards.push_back({H_LIFEC, float(x), float(y), rng.range(-0.06f, 0.06f), rng.range(-0.06f, 0.06f), 2400, 8});
            }
            if (tick % 128 == 0)
                for (Creature& c : cr)
                    if (!c.dead && isFolk(c.kind) && rng.chance(0.05f)) c.st[ST_INSPIRED] = std::max<uint16_t>(c.st[ST_INSPIRED], 600);
            break;
        case AG_ICE: // permanent frost: the ground turns to tundra and snow and stays that way
            for (int k = 0; k < 14; ++k) {
                const int i = idx(rng.below(W), rng.below(H));
                if (bld[i] || tile[i] == T_DEEP) continue;
                if ((tile[i] == T_GRASS || tile[i] == T_FOREST || tile[i] == T_SAND || tile[i] == T_SWAMP || tile[i] == T_DESERT) && rng.chance(0.4f)) tile[i] = T_TUNDRA, veg[i] = 0;
                else if (tile[i] == T_TUNDRA && rng.chance(0.08f)) tile[i] = T_SNOW;
            }
            for (int i : burning)
                if (rng.chance(0.5f)) fire[size_t(i)] = 0; // the stale entry is cleared by stepTiles
            if (tick % 256 == 0) {
                if (rng.chance(0.6f) && randLand(x, y)) hazards.push_back({H_SNOWC, float(x), float(y), rng.range(-0.06f, 0.06f), rng.range(-0.06f, 0.06f), 2400, 8});
                if (rng.chance(0.3f) && randLand(x, y)) {
                    int n = 0;
                    for (const Creature& c : cr) n += !c.dead && (c.kind == K_SNOWMAN || c.kind == K_FROSTWYRM);
                    for (int k = 0; k < 4 && n < 60; ++k, ++n) spawn(k == 3 && rng.chance(0.4f) ? K_FROSTWYRM : K_SNOWMAN, float(x) + rng.range(-3.f, 3.f), float(y) + rng.range(-3.f, 3.f));
                }
            }
            break;
        case AG_DARK: // the undead stir in the long night
            if (tick % 512 == 0 && rng.chance(0.3f) && randLand(x, y)) {
                addLog("The dark brought the dead out near " + std::to_string(x) + "," + std::to_string(y), float(x), float(y));
                for (int k = 0, n = 2 + rng.below(3); k < n; ++k) spawn(K_UNDEAD, float(x) + rng.range(-2.f, 2.f), float(y) + rng.range(-2.f, 2.f));
            }
            break;
        case AG_PLENTY: // the stores fill, the fields and the herds flourish
            for (Village& v : villages)
                if (v.alive && !v.planned) v.food += float(v.pop) * 0.25f + float(v.farms) * 0.5f;
            if (tick % 256 == 0) {
                for (Creature& c : cr)
                    if (!c.dead && isFolk(c.kind) && c.village && rng.chance(0.3f)) c.st[ST_BOUNTY] = std::max<uint16_t>(c.st[ST_BOUNTY], 900), c.joy = uint8_t(std::min(100, c.joy + 3));
                if (randLand(x, y)) spawn(rng.chance(0.5f) ? K_SHEEP : K_DEER, float(x) + 0.5f, float(y) + 0.5f);
                for (int k = 0; k < 30; ++k) {
                    const int i = idx(rng.below(W), rng.below(H));
                    if (tile[i] == T_GRASS && !bld[i]) veg[i] = 255;
                }
            }
            break;
        case AG_MOON:
            if (tick % 512 == 0 && rng.chance(0.4f) && randLand(x, y)) {
                addLog("The moon woke the dead near " + std::to_string(x) + "," + std::to_string(y), float(x), float(y));
                for (int k = 0, n = 3 + rng.below(4); k < n; ++k) spawn(K_UNDEAD, float(x) + rng.range(-2.f, 2.f), float(y) + rng.range(-2.f, 2.f));
            }
            break;
        default: break;
    }
}

} // namespace dm
