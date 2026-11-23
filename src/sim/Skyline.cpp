// Skyline buildings: when a village raises each one, and what it does once a village step (every 32 ticks).
#include <algorithm>
#include <array>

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
};

std::array<int, SKY_COUNT> World::skyCounts(const Village& v) const {
    std::array<int, SKY_COUNT> c{};
    for (int i : v.blds)
        if (isSky(bld[i])) ++c[bld[i] - B_SKY0];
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
    const bool city = tier == 2;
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
            default: break; // apartment blocks only make room (see stepVillage)
        }
    }
}

} // namespace dm
