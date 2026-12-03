// Skyline buildings: when a village raises each one, and what it does once a village step (every 32 ticks).
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <string>

#include "sim/World.hpp"

namespace dm {

const SkyDef kSky[SKY_COUNT] = {
    {"Apartment block", "apartment", false, "Technology 1, a town. Flats for many families: room for more houses."},
    {"Skyscraper", "skyscraper", true, "Technology 2, a city with an apartment block. Houses a crowd and feeds the realm's research. Lit at night."},
    {"Factory", "factory", true, "Technology 2, a power plant. Turns out stone, timber and arms."},
    {"Academy", "academy", false, "A town with a library. Lore for the realm and sharper young minds."},
    {"Observatory", "observatory", false, "Technology or sorcery 1, a laboratory or library. Research in both schools and a watch on the horizon."},
    {"Greenhouse", "greenhouse", false, "Technology or sorcery 1. Food, whatever the season."},
    {"Bank", "bank", false, "A city with two markets. Gathers coin as stone and keeps the people loyal."},
    {"Airfield", "airfield", false, "Technology 3, a city with a factory. Fast trade brings rare goods and food, and the sky is watched."},
    {"Launch pad", "launchpad", true, "Technology 4 or alien 3, a city with a laboratory and a power plant. Years of research in one rocket."},
    {"Wizards' tower", "wiztower", true, "Sorcery 2, a spire. Research, and the people near it are enchanted now and then."},
    {"Alchemist", "alchemist", false, "Sorcery 1. Brews that mend the hurt, and a little stone turned to treasure."},
    {"Crystal pylon", "pylon", true, "Sorcery 3, a city with a summoning circle. A great store of research and a field that mends and enchants."},
    {"Cathedral", "cathedral", false, "A city with a temple. Joy, loyalty, learning and festivals."},
    {"Monastery", "monastery", false, "A town with a temple. Healing, quiet scholarship and copied books."},
    {"Keep", "keep", false, "A city with barracks and towers. A strong garrison that shoots at the realm's enemies."},
    {"Colosseum", "colosseum", false, "A big city with barracks. Games: joy, festivals and fighters who drill."},
    {"Prison", "prison", false, "A town with barracks. Outlaws nearby are brought to heel."},
    {"Lighthouse", "lighthouse", true, "A town with a dock, on the shore. Fishers fill the nets and raiders are seen."},
    {"Inn", "inn", false, "A growing town. Songs, ale and good company."},
    {"Theatre", "theatre", false, "A city with a market and a library. Plays: joy, lore and festivals."},
    {"Granary", "granary", false, "A town with six farms. Less spoilage, more food."},
    {"Sawmill", "sawmill", false, "A busy village. Planks and beams."},
    {"Quarry", "quarry", false, "A village by the hills. Cut stone."},
    {"Aqueduct", "aqueduct", false, "A city with twelve farms. Water for fields, a cure for the sick and a hand against fires."},
    {"Fusion reactor", "fusion", true, "Technology 5, a city with a laboratory and a power plant. Clean power for the whole town: research, arms, stone, and the labs run faster."},
    {"Ley obelisk", "leyobelisk", true, "Sorcery 4, a city with a crystal pylon. Draws on the ley lines: research, and bolts of raw magic on enemies."},
    {"Astral gate", "astralgate", true, "Sorcery 5, a city with a crystal pylon and a summoning circle. A ring that opens on the stars: great research and guardians that step through."},
    {"Mothership dock", "mothership", true, "Alien 5, a city with a laboratory. A saucer from the stars rides at the dock: research, rare finds and a beam on raiders."},
    {"Seed vault", "seedvault", false, "Farming: Seed breeding, a town with four farms. Keeps the seed stock: no famine, richer harvests."},
    {"Palace", "palace", false, "A metropolis (village tier 4) with a cathedral or a bank. The seat of the realm: loyalty, lore and tribute from every village."},
};

std::array<int, SKY_COUNT> World::skyCounts(const Village& v) const {
    std::array<int, SKY_COUNT> c{};
    for (int i : v.blds)
        if (const uint8_t b = builtType(i); isSky(b)) ++c[b - B_SKY0];
    return c;
}

// One building per village step at most, cheapest civic works first so a young town fills out before it reaches for the skyline.
void World::skylineBuild(Village& v, Kingdom& realm) {
    if (v.planned || v.tier < 1) return;
    const auto c = skyCounts(v);
    auto n = [&](int b) { return c[size_t(b - B_SKY0)]; };
    const int T = realm.tech, A = realm.arcana, tier = v.tier;
    auto go = [&](int b, float stone, float wood) {
        if (v.stone < stone || v.wood < wood || !place(v, Bld(b))) return false;
        v.stone -= 0.85f * stone, v.wood -= 0.8f * wood;
        return true;
    };
    const bool city = tier >= 2; // city, metropolis and world city
    if (n(B_INN) < 1 && v.pop >= 24 && go(B_INN, 10, 25)) return;
    if (!n(B_GRANARY) && v.farms >= 6 && go(B_GRANARY, 15, 30)) return;
    if (n(B_SAWMILL) < 1 + (tier >= 2) && v.pop >= 14 && go(B_SAWMILL, 5, 20)) return;
    if (n(B_QUARRY) < 1 && v.pop >= 14 && go(B_QUARRY, 5, 20)) return;
    if (n(B_ALCHEMIST) < 1 && A >= 1 && go(B_ALCHEMIST, 35, 20)) return;
    if (n(B_GREENHOUSE) < 1 && (T >= 1 || A >= 1) && go(B_GREENHOUSE, 25, 30)) return;
    if (n(B_ACADEMY) < 1 && v.libraries && go(B_ACADEMY, 60, 25)) return;
    if (n(B_MONASTERY) < 1 && v.temples && go(B_MONASTERY, 50, 20)) return;
    if (n(B_PRISON) < 1 && v.barracks && go(B_PRISON, 60, 10)) return;
    if (n(B_LIGHTHOUSE) < 1 && v.docks && go(B_LIGHTHOUSE, 50, 15)) return;
    if (n(B_APARTMENT) < 2 * tier && T >= 1 && v.houses >= 10 && go(B_APARTMENT, 60, 25)) return;
    if (n(B_OBSERVATORY) < 1 && (T >= 1 || A >= 1) && (v.labs || v.libraries) && go(B_OBSERVATORY, 70, 20)) return;
    if (n(B_WIZTOWER) < tier && A >= 2 && v.spires && go(B_WIZTOWER, 90, 25)) return;
    if (n(B_SEEDVAULT) < 1 && v.farms >= 4 && (realm.techs & (1u << TC_SEEDBREEDING)) && go(B_SEEDVAULT, 110, 40)) return;
    if (!city) return;
    if (n(B_CATHEDRAL) < 1 && v.temples && go(B_CATHEDRAL, 120, 30)) return;
    if (n(B_BANK) < 1 && v.markets >= 2 && go(B_BANK, 100, 25)) return;
    if (n(B_THEATRE) < 1 && v.markets && v.libraries && go(B_THEATRE, 80, 40)) return;
    if (n(B_KEEP) < 1 && v.barracks && v.towers >= 2 && go(B_KEEP, 150, 40)) return;
    if (n(B_COLOSSEUM) < 1 && v.barracks && v.pop >= 60 && go(B_COLOSSEUM, 130, 40)) return;
    if (n(B_AQUEDUCT) < 1 && v.farms >= 12 && go(B_AQUEDUCT, 90, 20)) return;
    if (n(B_FACTORY) < 1 + (T >= 3) && T >= 2 && v.plants && go(B_FACTORY, 80, 30)) return;
    if (n(B_SKYSCRAPER) < (T >= 4 ? 3 : T >= 3 ? 2 : 1) && T >= 2 && n(B_APARTMENT) && go(B_SKYSCRAPER, 140, 40)) return;
    if (n(B_PYLON) < 1 && A >= 3 && v.circles && go(B_PYLON, 130, 20)) return;
    if (n(B_AIRFIELD) < 1 && T >= 3 && n(B_FACTORY) && go(B_AIRFIELD, 160, 60)) return;
    if (n(B_LAUNCHPAD) < 1 && (T >= 4 || realm.alien >= 3) && v.labs && v.plants && go(B_LAUNCHPAD, 220, 80)) return;
    // the level-four and level-five works
    if (n(B_LEYOBELISK) < 1 && A >= 4 && n(B_PYLON) && go(B_LEYOBELISK, 240, 60)) return;
    if (n(B_FUSION) < 1 && T >= 5 && v.labs && v.plants && go(B_FUSION, 320, 80)) return;
    if (n(B_ASTRALGATE) < 1 && A >= 5 && n(B_PYLON) && v.circles && go(B_ASTRALGATE, 340, 80)) return;
    if (n(B_MOTHERSHIP) < 1 && realm.alien >= 5 && v.labs && go(B_MOTHERSHIP, 320, 100)) return;
    if (n(B_PALACE) < 1 && tier >= 3 && (n(B_CATHEDRAL) || n(B_BANK)) && go(B_PALACE, 400, 120)) return;
}

// What each does, once a village step.
void World::skylineWork(Village& v, Kingdom& realm) {
    if (v.planned) return;
    auto keen = [&](float add) { v.loyalty = std::min(100.f, v.loyalty + add); };
    for (int i : v.blds) {
        const uint8_t b = bld[i];
        if (!isSky(b)) continue;
        const float bx = float(i % W) + 0.5f, by = float(i / W) + 0.5f;
        auto folk = [&](float r, auto fn) { // this village's own people near the building
            forNear(bx, by, r, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && o.village == v.id) fn(o); });
        };
        auto cheer = [&](float r, int joy) { folk(r, [&](Creature& o) { o.joy = uint8_t(std::min(100, o.joy + joy)); }); };
        auto mend = [&](float r, float hp) { folk(r, [&](Creature& o) { if (o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + hp); }); };
        auto enchant = [&](float r, float p) { folk(r, [&](Creature& o) { if (rng.chance(p)) o.st[ST_ENCHANT] = std::max<uint16_t>(o.st[ST_ENCHANT], 300); }); };
        auto party = [&](float p) { if (!v.festival && rng.chance(p)) v.festival = 300; };
        switch (b) {
            case B_SKYSCRAPER: realm.techPts += 0.5f; keen(0.1f); break;
            case B_FACTORY:
                if (v.plants) {
                    v.stone += 4, v.wood += 3, v.rare += 0.1f, v.arms = std::min(60.f, v.arms + 0.3f);
                    if (rng.chance(0.25f)) addFx(FX_DUST, bx, by - 1.5f, 1.2f);
                }
                break;
            case B_ACADEMY:
                realm.lore += 1.f;
                folk(8, [&](Creature& o) { if (rng.chance(0.1f)) o.intel = uint8_t(std::min(100, o.intel + 1)); });
                break;
            case B_OBSERVATORY:
                if (realm.tech) realm.techPts += 0.4f;
                if (realm.arcana) realm.arcPts += 0.4f;
                v.alert = std::max(v.alert, 30);
                break;
            case B_GREENHOUSE: v.food += 3.f; break;
            case B_BANK: v.stone += 1.5f * float(v.markets); keen(0.1f); break;
            case B_AIRFIELD: v.rare += 0.3f, v.food += 1.f, v.alert = std::max(v.alert, 30); break;
            case B_LAUNCHPAD:
                realm.techPts += 0.8f;
                if (realm.alien) realm.alienPts += 0.3f;
                if (rng.chance(0.015f)) {
                    addFx(FX_SPARK, bx, by - 3.f, 3.f);
                    addFx(FX_BLAST, bx, by, 2.f);
                    realm.lore += 30.f;
                    addLog("A rocket rose from " + v.name + " for " + realm.name, bx, by);
                }
                break;
            case B_WIZTOWER: realm.arcPts += 0.6f; enchant(9, 0.08f); break;
            case B_ALCHEMIST:
                mend(6, 3.f);
                if (v.stone >= 20 && rng.chance(0.15f)) v.stone -= 4, v.rare += 0.5f;
                break;
            case B_PYLON: realm.arcPts += 1.f; mend(12, 2.f); enchant(12, 0.1f); break;
            case B_CATHEDRAL: cheer(14, 4); realm.lore += 1.f; keen(0.4f); party(0.01f); break;
            case B_MONASTERY:
                mend(7, 3.f), realm.lore += 0.5f, keen(0.2f);
                if (v.libraries && rng.chance(0.05f)) writeBook(v);
                break;
            case B_KEEP: { // a heavy garrison: three shots a step at anything hostile within reach
                int shots = 3 + (v.alert ? 1 : 0);
                const float power = 18.f + 4.f * float(realm.age);
                forNear(bx, by, 13.f, [&](Creature& o) {
                    if (shots <= 0 || o.dead) return;
                    if (!(isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) || o.st[ST_OUTLAW]) : isMonster(o.kind))) return;
                    --shots, o.hp -= power;
                    addFx(FX_HIT, o.x, o.y, 1.f);
                });
                break;
            }
            case B_COLOSSEUM:
                cheer(12, 3), party(0.01f);
                folk(12, [&](Creature& o) { if (o.age >= kinds[o.kind].adultAge && rng.chance(0.06f)) o.warfare = uint8_t(std::min(100, o.warfare + 1)); });
                break;
            case B_PRISON:
                forNear(bx, by, 10.f, [&](Creature& o) { if (!o.dead && o.st[ST_OUTLAW] && rng.chance(0.2f)) o.st[ST_OUTLAW] = 0; });
                keen(0.3f);
                break;
            case B_LIGHTHOUSE: v.food += 1.5f, v.alert = std::max(v.alert, 30); break;
            case B_INN: cheer(9, 3), keen(0.2f); break;
            case B_THEATRE: cheer(12, 4), realm.lore += 0.8f, party(0.008f); break;
            case B_GRANARY: v.food += 0.5f + 0.05f * float(v.farms); break;
            case B_SAWMILL: v.wood += 2.f; break;
            case B_QUARRY: v.stone += 3.f; break;
            case B_AQUEDUCT:
                v.food += 2.f;
                for (int y = int(by) - 8; y <= int(by) + 8; ++y)
                    for (int x = int(bx) - 8; x <= int(bx) + 8; ++x)
                        if (in(x, y)) fire[idx(x, y)] = 0;
                folk(10, [&](Creature& o) { if (o.sick && rng.chance(0.2f)) o.sick = 0; });
                break;
            case B_FUSION: // a star in a bottle: the whole town runs on it
                realm.techPts += 1.2f, v.stone += 3.f, v.wood += 1.f, v.rare += 0.15f, v.arms = std::min(60.f, v.arms + 0.5f), keen(0.15f);
                if (rng.chance(0.2f)) addFx(FX_SPARK, bx, by - 1.f, 1.6f);
                break;
            case B_LEYOBELISK: { // raw magic from the ley lines: research, and a bolt on an enemy now and then
                realm.arcPts += 1.f;
                if (rng.chance(0.35f)) {
                    int shots = 2;
                    forNear(bx, by, 14.f, [&](Creature& o) {
                        if (shots <= 0 || o.dead) return;
                        if (!(isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) || o.st[ST_OUTLAW]) : isMonster(o.kind))) return;
                        --shots, o.hp -= 30.f + 5.f * float(realm.arcana);
                        addFx(FX_BOLT, o.x, o.y, 1.4f);
                    });
                }
                break;
            }
            case B_ASTRALGATE: // a ring on the stars: a guardian steps through now and then while the realm has fewer than a dozen
                realm.arcPts += 1.5f; keen(0.1f);
                if (rng.chance(0.012f)) {
                    int bound = 0;
                    for (const Creature& o : cr) bound += !o.dead && o.bound == v.kingdom;
                    if (bound < 12) {
                        static const Kind guards[] = {K_FIREEL, K_STORMEL, K_GOLEM, K_SPECTRE};
                        if (summonBound(v.kingdom, guards[rng.below(4)], bx + 0.5f, by + 1.5f)) addLog("A guardian stepped through the astral gate of " + v.name, bx, by);
                    }
                }
                break;
            case B_MOTHERSHIP: { // the saucer harvests: research, rare finds and a beam on raiders
                realm.alienPts += 1.f; realm.techPts += 0.4f, v.rare += 0.2f;
                int shots = 2;
                forNear(bx, by, 16.f, [&](Creature& o) {
                    if (shots <= 0 || o.dead || !rng.chance(0.4f)) return;
                    if (!(isFolk(o.kind) ? (atWar(v.kingdom, kingdomOf(o)) || o.st[ST_OUTLAW]) : isMonster(o.kind))) return;
                    --shots, o.hp -= 40.f, o.st[ST_STUN] = std::max<uint16_t>(o.st[ST_STUN], 30);
                    addFx(FX_BOLT, o.x, o.y, 1.6f);
                });
                break;
            }
            case B_SEEDVAULT: // the seed stock: harvests are richer and no village starves while it stands
                v.food += 1.5f + 0.1f * float(v.farms);
                if (v.food < 15.f) v.food += 8.f;
                break;
            case B_PALACE: // the seat of the realm: it pulls tribute from every village and keeps them loyal
                realm.lore += 1.f; v.stone += 3.f; keen(0.5f); cheer(12, 3);
                for (Village& o : villages)
                    if (o.alive && !o.planned && o.kingdom == v.kingdom && o.id != v.id) o.loyalty = std::min(100.f, o.loyalty + 0.05f);
                break;
            default: break; // apartment blocks only make room (see stepVillage)
        }
    }
}


// ---- the Build tab ---------------------------------------------------------------------------------------------------------------------------------

const std::vector<Placeable>& placeables() {
    static const std::vector<Placeable> list = [] {
        static std::deque<std::string> keep; // c_str() of these must outlive the tools
        std::vector<Placeable> v = {
            {B_HOUSE, "House", "b_house_human", "A house for the village nearest the click."},
            {B_MILL, "Mill", "b_mill", "A windmill: every harvest of the village is bigger."},
            {B_TOWER, "Watch tower", "b_tower", "A tower that shoots at raiders."},
            {B_DOCK, "Dock", "b_dock", "A dock on the shore: fish for the village."},
            {B_MINE, "Mine", "b_mine", "A mine in the hills: stone and ore."},
            {B_LIBRARY, "Library", "b_library", "Books and lore."},
            {B_TEMPLE, "Temple", "b_temple", "Calm and learning; room for more houses."},
            {B_BARRACKS, "Barracks", "b_barracks", "Soldiers drill here."},
            {B_MARKET, "Market", "b_market", "Traders bring food."},
            {B_WELL, "Well", "b_well", "Puts out fires and mends the thirsty."},
            {B_STATUE, "Statue", "b_statue", "A monument that makes people prouder and more loyal."},
            {B_STOCKPILE, "Stockpile", "b_stockpile", "Wastes less food."},
            {B_FORGE, "Enchanted forge", "b_forge", "Tempers kit and graves runes."},
            {B_CIRCLE, "Summoning circle", "b_circle", "Binds guardians to the realm."},
            {B_ARCHIVE, "Arcane archive", "b_archive", "Sorcerers study here."},
            {B_SPIRE, "Spire", "b_spire", "Bolts of sorcery against enemies."},
            {B_BATTERY, "Battery", "b_battery", "Cannon fire with splash."},
            {B_LAB, "Laboratory", "b_lab", "Research for both schools."},
            {B_POWER, "Power plant", "b_power", "Drives the workshops, batteries and laboratories."},
            {B_RADAR, "Radar", "b_radar", "Warns of raiders."},
            {B_WORKSHOP, "Workshop", "b_workshop", "Craftsmen make kit here."},
            {B_WONDER, "Wonder", "b_wonder", "A great work that keeps scholars busy."},
        };
        for (int k = 0; k < SKY_COUNT; ++k) {
            keep.push_back(std::string("b_sky_") + kSky[k].sprite);
            v.push_back({uint8_t(B_SKY0 + k), kSky[k].name, keep.back().c_str(), kSky[k].blurb});
        }
        return v;
    }();
    return list;
}

// Raises placeables()[idx] on the free ground under the click, for the nearest village of the realm that owns the ground (or within 24 tiles).
void World::raiseBuilding(int idx_, int cx, int cy) {
    const auto& list = placeables();
    if (idx_ < 0 || idx_ >= int(list.size())) return;
    const uint8_t b = list[size_t(idx_)].bld;
    const int i = idx(cx, cy);
    const Tile t = Tile(tile[i]);
    if ((bld[i] && !derelict(i)) || fire[i] || t <= T_WATER || t == T_LAVA || t == T_MOUNTAIN || t == T_WALL) return; // a god may raise one over ruins
    if (b == B_DOCK) {
        bool shore = false;
        for (int d = 0; d < 4; ++d) shore |= in(cx + (d == 0) - (d == 1), cy + (d == 2) - (d == 3)) && tile[idx(cx + (d == 0) - (d == 1), cy + (d == 2) - (d == 3))] <= T_WATER;
        if (!shore) return;
    }
    Village* home = own[i] ? &villages[own[i] - 1] : nullptr;
    if (!home || !home->alive || home->planned) {
        home = nullptr;
        float best = 24.f * 24.f;
        for (auto& v : villages) {
            const float d = float((v.x - cx) * (v.x - cx) + (v.y - cy) * (v.y - cy));
            if (v.alive && !v.planned && d < best) best = d, home = &v;
        }
    }
    if (!home) return addLog("No village is near enough to raise a " + std::string(list[size_t(idx_)].name), float(cx), float(cy));
    if (t == T_FOREST) tile[i] = T_GRASS;
    bld[i] = b, veg[i] = 0;
    home->blds.push_back(i);
    claim(*home, cx, cy, 2);
    addFx(FX_DUST, float(cx) + 0.5f, float(cy) + 0.5f, 2.f);
    addFx(FX_SPARK, float(cx) + 0.5f, float(cy) + 0.5f, 1.4f);
}

} // namespace dm
