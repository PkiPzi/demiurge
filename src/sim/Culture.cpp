// Cultures, languages, faiths, festivals and books.
//  - A culture is a people's ways, separate from any realm: a tongue that names its villages and the folk born into it (and drifts), 2-4 traits, a festival.
//    It spreads between neighbouring villages; two cultures under one crown chafe.
//  - A faith grants its followers blessings (traits), spreads from temples and shrines, casts them on its holy day, and splits in schisms.
//  - Books are written in libraries with a topic; shelved they give bonuses, caravans carry copies, fire and war lose them.
#include <algorithm>
#include <cmath>
#include <cstring>

#include "sim/World.hpp"

namespace dm {

const char* const kCultureTraitNames[CTRAITS] = {"Hearth-keepers", "Seafarers", "Lorekeepers", "Spear-proud", "Stone-singers", "Pilgrims", "Hospitable", "Feast-lovers", "Herb-wise", "Proud"};
const char* const kCultureTraitHelp[CTRAITS] = {"Villages are a little more loyal; the bonfire is the heart of the home.", "Docks bring in more fish.", "Libraries write books faster and the realm learns.",
                                                "Smiths forge better arms and the young take to the spear.", "Mines bring up more stone.", "Their temples and bonfires carry the faith and the culture further.",
                                                "Strangers settle in easily: friction in a mixed realm is halved and newcomers assimilate quickly.", "Festivals are nearly twice as rich.",
                                                "Healers among them cure sickness around the village.", "Slow to take up other ways, and a little more loyal for it."};
const char* const kFaithTraitNames[FTRAITS] = {"Blessing of the Harvest", "Rain Prayer", "Martyrdom", "Healing Hands", "Sacred Texts", "Holy Ward"};
const char* const kFaithTraitHelp[FTRAITS] = {"On the holy day fields yield a feast; farms give a little more all year.", "On the holy day a rain cloud is called over every village of the faith.",
                                              "Followers fight without fear: war-weariness fades, and on the holy day the soldiers rage.", "Temples and shrines mend those who live near them; the holy day heals everyone.",
                                              "The faith's scholars write faster and the realm learns; the holy day brings a revelation.", "Monsters near its temples and shrines are burned; the holy day shields the faithful."};
const char* const kSeasonNames[4] = {"spring", "summer", "autumn", "winter"};
const char* const kFestivalNames[4] = {"Seedtide", "Summer Games", "Harvest Home", "Lantern Night"};
const char* const kBookTopicNames[BK_COUNT] = {"Husbandry", "Warcraft", "Medicine", "Seafaring", "Mechanics", "Sorcery", "History", "Theology"};
const char* const kBookTopicHelp[BK_COUNT] = {"Its village's fields give more food.", "Its village forges better arms.", "Cures the sick of its village.", "Docks of its village bring in more fish.",
                                              "Adds to the realm's technology research each year.", "Adds to the realm's sorcery research each year.", "Adds to the realm's lore each year.", "Makes its village's faith spread further."};

// ---- tongues ---------------------------------------------------------------------------------------------------------------------------------------

static void shiftOne(Tongue& t, Rng& rng, int slot) { // one sound change in one syllable (slot < 0: in every syllable, a regional accent)
    static const char pairs[][2] = {{'a', 'o'}, {'o', 'u'}, {'e', 'i'}, {'i', 'e'}, {'u', 'a'}, {'a', 'e'}, {'e', 'a'}, {'k', 'g'}, {'g', 'k'}, {'d', 't'}, {'t', 'd'}, {'b', 'v'},
                                    {'v', 'b'}, {'s', 'z'}, {'z', 's'}, {'r', 'l'}, {'l', 'r'}, {'m', 'n'}, {'n', 'm'}, {'f', 'p'}, {'p', 'f'}, {'h', 'k'}, {'o', 'a'}, {'u', 'o'}};
    const auto& p = pairs[rng.below(int(sizeof pairs / sizeof pairs[0]))];
    for (int i = 0; i < 10; ++i)
        if (slot < 0 || slot == i)
            for (char* c = t.syl[i]; *c; ++c)
                if (*c == p[0]) *c = p[1];
}

static std::string cap(std::string s) {
    if (!s.empty()) s[0] = char(toupper(static_cast<unsigned char>(s[0])));
    return s;
}

uint16_t World::newCulture(uint8_t kind, uint16_t parent) {
    if (cultures.size() >= 400) return uint16_t(cultures.size()); // too many: reuse the newest
    Culture c;
    c.kind = kind, c.parent = parent, c.founded = tick, c.festSeason = uint8_t(rng.below(4));
    Tongue t{};
    if (parent && parent <= cultures.size()) { // a daughter culture speaks an accented version of its parent's tongue and keeps most of its ways
        const Culture& pc = cultures[parent - 1];
        t = pc.eras.back();
        shiftOne(t, rng, -1);
        c.traits = pc.traits;
        const uint16_t bit = uint16_t(1u << rng.below(CTRAITS));
        c.traits = uint16_t(c.traits & bit && __builtin_popcount(c.traits) > 2 ? c.traits & ~bit : __builtin_popcount(c.traits) < 4 ? c.traits | bit : c.traits);
        c.festSeason = rng.chance(0.5f) ? pc.festSeason : c.festSeason;
    } else {
        for (int i = 0; i < 10; ++i) {
            std::strncpy(t.syl[i], kSyllables[kind - K_HUMAN][i], 5);
            for (char* ch = t.syl[i]; *ch; ++ch) *ch = char(tolower(static_cast<unsigned char>(*ch)));
        }
        shiftOne(t, rng, -1), shiftOne(t, rng, -1);
        for (int n = 2 + rng.below(3); n > 0 && __builtin_popcount(c.traits) < n;) c.traits |= uint16_t(1u << rng.below(CTRAITS));
    }
    c.eras.push_back(t), c.eraFrom.push_back(0);
    static const char* suffix[] = {"ish", "ic", "an", "ene", "ar", "ite"};
    for (int tries = 0; tries < 12; ++tries) {
        c.name = cap(std::string(t.syl[rng.below(10)]) + t.syl[rng.below(10)]) + suffix[rng.below(6)];
        bool taken = false;
        for (auto& o : cultures) taken |= o.name == c.name;
        if (!taken) break;
    }
    cultures.push_back(c);
    return uint16_t(cultures.size());
}

std::string World::nameFor(uint32_t id, int kind, uint16_t cult) const {
    if (!isFolk(kind)) return kKinds[kind].name;
    if (!cult)
        if (const Lineage* l = parentsOf(id)) cult = l->cult;
    const uint32_t h = id * 2654435761u;
    std::string n;
    if (cult && cult <= cultures.size() && !cultures[cult - 1].eras.empty()) { // a person's name uses the tongue as it was when they were born
        const Culture& c = cultures[cult - 1];
        size_t e = size_t(std::upper_bound(c.eraFrom.begin(), c.eraFrom.end(), id) - c.eraFrom.begin());
        const Tongue& t = c.eras[std::min(c.eras.size() - 1, e ? e - 1 : 0)];
        n = std::string(t.syl[(h >> 4) % 10]) + t.syl[(h >> 12) % 10];
    } else
        n = std::string(kSyllables[kind - K_HUMAN][(h >> 4) % 10]) + kSyllables[kind - K_HUMAN][(h >> 12) % 10];
    for (auto& ch : n) ch = char(tolower(static_cast<unsigned char>(ch)));
    return cap(n);
}

// ---- villages: culture and faith ----------------------------------------------------------------------------------------------------------------------

int World::buildingsOf(const Village& v, Bld b) const {
    int n = 0;
    for (int i : v.blds) n += bld[i] == b;
    return n;
}

uint16_t World::realmCulture(uint16_t kid) const {
    std::pair<uint16_t, int> sum[8]; // a realm rarely holds more than a few cultures; the rest are ignored
    int n = 0;
    for (const Village& v : villages) {
        if (!v.alive || v.planned || v.kingdom != kid || !v.culture) continue;
        int i = 0;
        while (i < n && sum[i].first != v.culture) ++i;
        if (i == n && n < 8) sum[n++] = {v.culture, 0};
        if (i < n) sum[i].second += v.pop + 1;
    }
    uint16_t best = 0;
    int bp = 0;
    for (int i = 0; i < n; ++i)
        if (sum[i].second > bp) bp = sum[i].second, best = sum[i].first;
    return best;
}

void World::cultureInit(Village& v) {
    const Kingdom& k = kingdoms[v.kingdom - 1];
    const Village* near = nullptr;
    int bd = 1 << 30;
    for (const Village& u : villages) {
        const int d = (u.x - v.x) * (u.x - v.x) + (u.y - v.y) * (u.y - v.y);
        if (&u != &v && u.alive && u.kingdom == v.kingdom && u.kind == v.kind && u.culture && d < bd) bd = d, near = &u;
    }
    if (near) {
        v.culture = near->culture, v.faith = near->faith ? near->faith : k.faith;
        if (bd > 45 * 45 && rng.chance(0.12f)) { // far-off settlers drift into a way of their own
            v.culture = newCulture(v.kind, near->culture);
            addLog("Settlers far from " + near->name + " are forging a new way of speaking: the " + cultures[v.culture - 1].name, float(v.x), float(v.y));
        }
    } else
        v.culture = newCulture(v.kind, 0), v.faith = k.faith;
    v.name = makeName(v.kind, v.culture);
}

// ---- books ------------------------------------------------------------------------------------------------------------------------------------

void World::writeBook(Village& v, int topic) {
    if (books.size() >= 480) { // the shelves of the world are full: the oldest lost or burned volume makes way
        auto it = std::find_if(books.begin(), books.end(), [](const Book& b) { return b.state != BS_SHELVED; });
        books.erase(it == books.end() ? books.begin() : it); // else the oldest volume crumbles with age
    }
    Kingdom& realm = kingdoms[v.kingdom - 1];
    const Religion* fa = v.faith && v.faith <= religions.size() ? &religions[v.faith - 1] : nullptr;
    if (topic < 0) {
        float w[BK_COUNT] = {1.f + (v.farms >= 4), 1.f + 2.f * !realm.wars.empty(), 1, 1.f + float(v.docks), 1.f + 2.f * (realm.focus == 1), 1.f + 2.f * (realm.focus == 2), 1.5f, 1.f + (fa && (fa->traits & FT_TEXTS) ? 1.f : 0.f)};
        float sum = 0;
        for (float x : w) sum += x;
        float roll = rng.range(0.f, sum);
        topic = 0;
        while (topic < BK_COUNT - 1 && roll >= w[topic]) roll -= w[topic], ++topic;
    }
    static const char* form[BK_COUNT][2] = {{"Lessons of the ", "The Art of the "}, {"The Book of ", "A Treatise on "}, {"The Healer's ", "Remedies of the "}, {"Charts of the ", "The Sailor's "},
                                            {"Designs of the ", "The Wright's "}, {"Secrets of the ", "The Hidden "}, {"A History of the ", "Songs of the "}, {"The Sacred ", "Hymns of the "}};
    static const char* noun[BK_COUNT][4] = {{"Furrow", "Sheaf", "Seasons", "Granary"}, {"Spear", "Shield", "Banner", "Siege"}, {"Herb", "Fever", "Bone", "Salve"}, {"Tide", "Gull", "Reef", "Wind"},
                                            {"Lever", "Gear", "Forge", "Spring"}, {"Star", "Flame", "Veil", "Rune"}, {"Crown", "Road", "Ashes", "Hearth"}, {"Lamp", "Flock", "Altar", "Psalm"}};
    static const char* adj[] = {"Salt", "Silent", "Golden", "Long", "Hollow", "Iron", "Thousand", "Last", "First", "Wandering"};
    Book b;
    b.title = std::string(form[topic][rng.below(2)]) + adj[rng.below(10)] + " " + noun[topic][rng.below(4)];
    b.topic = uint8_t(topic), b.home = b.at = v.id, b.culture = v.culture, b.kind = v.kind, b.written = tick;
    int seen = 0;
    for (auto& c : cr)
        if (!c.dead && c.village == v.id && c.age >= kinds[c.kind].adultAge && rng.below(++seen) == 0) b.author = c.id;
    books.push_back(b);
    ++v.books, realm.lore += 30.f;
    if (v.books % 4 == 1) addLog(v.name + " wrote \"" + b.title + "\" (" + kBookTopicNames[topic] + ")", float(v.x), float(v.y)); // only now and then: they write a lot
}

void World::loseBooks(Village& v, bool burned) {
    int n = 0;
    for (Book& b : books)
        if (b.state == BS_SHELVED && b.at == v.id) b.state = burned ? BS_BURNED : BS_LOST, ++n;
    v.books = 0;
    if (n) addLog(burned ? "The library of " + v.name + " burned, and " + std::to_string(n) + " books with it" : "The books of " + v.name + " were scattered and lost: " + std::to_string(n) + " in all", float(v.x), float(v.y));
}

void World::lootBooks(Village& v, uint16_t captor) {
    const Village* dest = nullptr;
    int bd = 1 << 30;
    for (const Village& u : villages) {
        const int d = (u.x - v.x) * (u.x - v.x) + (u.y - v.y) * (u.y - v.y);
        if (u.alive && !u.planned && u.kingdom == captor && buildingsOf(u, B_LIBRARY) && d < bd) bd = d, dest = &u;
    }
    int n = 0;
    for (Book& b : books)
        if (b.state == BS_SHELVED && b.at == v.id) {
            ++n;
            if (dest && !rng.chance(0.3f)) b.state = BS_CARRIED, b.at = dest->id, b.arrive = tick + YEAR / 8;
            else b.state = BS_BURNED; // what is not worth carrying is burned in the square
        }
    v.books = 0;
    if (n) addLog("Soldiers of " + kingdoms[captor - 1].name + " seized the books of " + v.name + " (" + std::to_string(n) + ")", float(v.x), float(v.y));
}

void World::shareBooks(Village& from, Village& to) { // a caravan carries a copy of one of its home library's books to the other's
    if (!buildingsOf(to, B_LIBRARY) || books.size() >= 480) return;
    const Book* pick = nullptr;
    int seen = 0;
    for (const Book& b : books)
        if (b.state == BS_SHELVED && b.at == from.id && rng.below(++seen) == 0) pick = &b;
    if (!pick) return;
    for (const Book& b : books)
        if (b.title == pick->title && b.at == to.id && b.state != BS_LOST && b.state != BS_BURNED) return; // they already have it
    Book copy = *pick;
    copy.state = BS_CARRIED, copy.at = to.id, copy.arrive = tick + YEAR / 6;
    if (rng.chance(0.3f)) addLog("A caravan carried a copy of \"" + copy.title + "\" from " + from.name + " to " + to.name, float(to.x), float(to.y));
    books.push_back(copy);
}

// ---- festivals and holy days ------------------------------------------------------------------------------------------------------------------------------

void World::festivalFor(Village& v, float mult) {
    const Culture* cu = v.culture && v.culture <= cultures.size() ? &cultures[v.culture - 1] : nullptr;
    const int season = cu ? cu->festSeason : 0;
    if (cu && (cu->traits & CT_FESTIVE)) mult *= 1.8f;
    v.festival = YEAR / 4;
    v.loyalty = std::min(100.f, v.loyalty + 4.f * mult);
    Kingdom& realm = kingdoms[v.kingdom - 1];
    forNear(float(v.x), float(v.y), 10.f, [&](Creature& o) {
        if (o.dead || o.village != v.id) return;
        o.joy = uint8_t(std::min(100, o.joy + 10));
        if (season == 1 && o.age >= kinds[o.kind].adultAge) o.warfare = uint8_t(std::min(100.f, float(o.warfare) + 2.f * mult)); // the games sharpen the young
        if (season == 3) o.st[ST_INSPIRED] = 450;
    });
    if (season == 0) v.food += float(v.pop) * 0.8f * mult;
    if (season == 2) v.food += float(v.pop) * 1.2f * mult, v.stone += 2.f * mult;
    if (season == 3) realm.lore += 40.f * mult;
    addFx(FX_SPARK, float(v.x), float(v.y), 3.f);
}

void World::holyDayFor(Village& v, const Religion& r) {
    const bool temple = buildingsOf(v, B_TEMPLE) > 0;
    const float m = temple ? 1.5f : 1.f;
    Kingdom& realm = kingdoms[v.kingdom - 1];
    v.festival = std::max<uint16_t>(v.festival, YEAR / 8);
    if (r.traits & FT_HARVEST) v.food += (float(v.pop) + 5.f * float(v.farms)) * m;
    if (r.traits & FT_RAIN && hazards.size() < 80) hazards.push_back({H_RAIN, float(v.x), float(v.y), rng.range(-0.05f, 0.05f), rng.range(-0.05f, 0.05f), 1200, 8});
    if (r.traits & FT_TEXTS) {
        realm.lore += (60.f + 4.f * float(v.books)) * m;
        if (buildingsOf(v, B_LIBRARY) && rng.chance(0.25f)) writeBook(v, BK_FAITH);
    }
    forNear(float(v.x), float(v.y), 12.f, [&](Creature& o) {
        if (o.dead || o.village != v.id) return;
        if (r.traits & FT_MARTYR && o.age >= kinds[o.kind].adultAge) o.st[ST_RAGE] = 450;
        if (r.traits & FT_HEALING) o.hp = maxHp(o), o.sick = 0;
        if (r.traits & FT_WARD) o.st[ST_SHIELD] = 450;
        o.joy = uint8_t(std::min(100, o.joy + 6));
    });
    if (r.traits & FT_WARD)
        forNear(float(v.x), float(v.y), 12.f, [&](Creature& o) { if (!o.dead && isMonster(o.kind)) o.hp -= 30.f * m, addFx(FX_BLAST, o.x, o.y, 0.8f); });
    addFx(FX_SPARK, float(v.x), float(v.y), 4.f);
}

// ---- the village step -------------------------------------------------------------------------------------------------------------------------------

void World::cultureVillageStep(Village& v) {
    Kingdom& realm = kingdoms[v.kingdom - 1];
    const Culture* cu = v.culture && v.culture <= cultures.size() ? &cultures[v.culture - 1] : nullptr;
    const Religion* fa = v.faith && v.faith <= religions.size() ? &religions[v.faith - 1] : nullptr;
    const uint16_t ct = cu ? cu->traits : 0;
    const uint8_t ft = fa ? fa->traits : 0;
    if (v.festival) { // everyone is merrier while the festival lasts
        v.festival = uint16_t(v.festival > 32 ? v.festival - 32 : 0);
        v.loyalty = std::min(100.f, v.loyalty + 1.f);
        forNear(float(v.x), float(v.y), 9.f, [&](Creature& o) { if (!o.dead && o.village == v.id) o.joy = uint8_t(std::min(100, o.joy + 3)); });
    }
    // culture traits
    if (ct & CT_HEARTH) v.loyalty = std::min(100.f, v.loyalty + 0.25f);
    if (ct & CT_PROUD) v.loyalty = std::min(100.f, v.loyalty + 0.15f);
    if (ct & CT_SEAFARERS) v.food += 0.2f * float(v.docks);
    if (ct & CT_LOREKEEPERS) realm.lore += 0.3f;
    if (ct & CT_MARTIAL) v.arms = std::min(60.f, v.arms + 0.1f);
    if (ct & CT_CRAFT) v.stone += 0.08f * float(1 + v.mines);
    if (ct & CT_HERBWISE) forNear(float(v.x), float(v.y), 6.f, [&](Creature& o) { if (!o.dead && o.village == v.id) o.sick = uint16_t(std::max(0, int(o.sick) - 40)); });
    // friction: a village whose people differ from the realm's main culture chafes
    if (const uint16_t main = realmCulture(v.kingdom); main && cu && v.culture != main) {
        v.loyalty = std::max(0.f, v.loyalty - (ct & CT_HOSPITABLE ? 0.18f : 0.36f));
        if (rng.chance(0.002f)) addLog("The " + cu->name + " of " + v.name + " chafe under the " + cultures[main - 1].name + " ways of " + realm.name, float(v.x), float(v.y));
    }
    // faith: passive blessings, and a shrine where there is no temple
    const bool holy = fa && (buildingsOf(v, B_TEMPLE) || buildingsOf(v, B_SHRINE));
    if (fa) {
        if (ft & FT_HARVEST) v.food += 0.03f * float(v.farms);
        if (ft & FT_MARTYR && !realm.wars.empty()) v.loyalty = std::min(100.f, v.loyalty + 0.5f);
        if (ft & FT_TEXTS) realm.lore += 0.3f;
        if (holy && (ft & FT_HEALING)) forNear(float(v.x), float(v.y), 7.f, [&](Creature& o) { if (!o.dead && o.village == v.id && o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + 2.f); });
        if (holy && (ft & FT_WARD)) forNear(float(v.x), float(v.y), 10.f, [&](Creature& o) { if (!o.dead && isMonster(o.kind)) o.hp -= 3.f, addFx(FX_SPARK, o.x, o.y, 0.5f); });
    }
    if (v.faith && v.pop >= 10 && v.houses >= 2 && v.wood >= 8 && rng.chance(0.3f) && !buildingsOf(v, B_TEMPLE) && !buildingsOf(v, B_SHRINE) && place(v, B_SHRINE)) v.wood -= 6;
    // books on the shelves
    int n[BK_COUNT] = {};
    for (const Book& b : books)
        if (b.state == BS_SHELVED && b.at == v.id) ++n[b.topic];
    int total = 0;
    for (int c : n) total += c;
    v.books = total;
    if (total) {
        v.food += 0.05f * float(std::min(n[BK_FARMING], 6)) + 0.06f * float(std::min(n[BK_SEA], 6)) * float(v.docks);
        v.arms = std::min(60.f, v.arms + 0.04f * float(std::min(n[BK_WAR], 6)));
        if (n[BK_MEDICINE]) forNear(float(v.x), float(v.y), 6.f, [&](Creature& o) { if (!o.dead && o.village == v.id) o.sick = uint16_t(std::max(0, int(o.sick) - 25 * std::min(n[BK_MEDICINE], 4))); });
    }
}

// ---- the quarter days -------------------------------------------------------------------------------------------------------------------------------

void World::cultureStep() {
    if (tick % 64 == 0) // anyone who has settled but never been given a culture takes their village's
        for (Creature& c : cr)
            if (!c.cult && c.village && isFolk(c.kind) && !c.dead)
                if (const Village* v = village(c.village)) c.cult = v->culture;
    if (tick % (YEAR / 4) != 0 || tick == 0) return;
    const int q = int((tick % YEAR) / (YEAR / 4));
    auto biggest = [&](auto&& pred) { // the largest village satisfying pred, and how many do
        Village* big = nullptr;
        int count = 0;
        for (Village& v : villages)
            if (v.alive && !v.planned && pred(v)) ++count, big = !big || v.pop > big->pop ? &v : big;
        return std::pair<Village*, int>(big, count);
    };
    // books that were on the road arrive, or are lost on it
    for (Book& b : books) {
        if (b.state != BS_CARRIED || b.arrive > tick) continue;
        Village* t = village(b.at);
        if (t && buildingsOf(*t, B_LIBRARY) && !rng.chance(0.08f)) b.state = BS_SHELVED, ++t->books;
        else {
            b.state = BS_LOST;
            if (rng.chance(0.4f)) addLog("\"" + b.title + "\" was lost on the road", t ? float(t->x) : 0.f, t ? float(t->y) : 0.f);
        }
    }
    // festivals: every culture holds one in its season
    for (size_t ci = 0; ci < cultures.size(); ++ci) {
        if (cultures[ci].festSeason != q) continue;
        const uint16_t cid = uint16_t(ci + 1);
        auto [big, count] = biggest([&](const Village& v) { return v.culture == cid; });
        if (!big) continue;
        int pop = 0;
        for (Village& v : villages)
            if (v.alive && !v.planned && v.culture == cid) pop += v.pop, festivalFor(v, 1.f);
        if (pop >= 20 && rng.chance(0.25f)) addLog("The " + cultures[ci].name + " celebrated " + kFestivalNames[q] + (count > 1 ? " in " + std::to_string(count) + " villages" : " in " + big->name), float(big->x), float(big->y));
    }
    // holy days: every faith casts its blessings on its own
    for (size_t ri = 0; ri < religions.size(); ++ri) {
        if (religions[ri].holy != q || !religions[ri].traits) continue;
        const uint16_t fid = uint16_t(ri + 1);
        auto [big, count] = biggest([&](const Village& v) { return v.faith == fid; });
        if (!big) continue;
        int pop = 0;
        for (Village& v : villages)
            if (v.alive && !v.planned && v.faith == fid) pop += v.pop, holyDayFor(v, religions[ri]);
        int first = 0;
        while (first < FTRAITS && !(religions[ri].traits >> first & 1)) ++first;
        if (pop >= 20 && rng.chance(0.25f)) addLog("Followers of the " + religions[ri].name + " kept the " + (first < FTRAITS ? kFaithTraitNames[first] : "holy day") + (count > 1 ? " in " + std::to_string(count) + " villages" : " in " + big->name), float(big->x), float(big->y));
    }
    // spread: twice a year, culture and faith pass between neighbouring villages of the same people (faith crosses peoples)
    if (q == 1 || q == 3) {
        const size_t V = villages.size();
        std::vector<float> weight(V, 0.f), faithWeight(V, 0.f);
        std::vector<int> bookCount(religions.size() + 1, 0);
        for (const Book& b : books)
            if (b.state == BS_SHELVED && b.topic == BK_FAITH)
                if (const Village* h = village(b.at); h && h->faith) ++bookCount[h->faith];
        for (size_t i = 0; i < V; ++i) {
            const Village& v = villages[i];
            if (!v.alive || v.planned) continue;
            const int fire = buildingsOf(v, B_BONFIRE) > 0, temple = buildingsOf(v, B_TEMPLE) > 0, shrine = buildingsOf(v, B_SHRINE) > 0, lib = buildingsOf(v, B_LIBRARY) > 0;
            const uint16_t ct = v.culture && v.culture <= cultures.size() ? cultures[v.culture - 1].traits : 0;
            const float pilgrim = ct & CT_PILGRIMS ? 1.4f : 1.f;
            weight[i] = std::sqrt(float(v.pop + 1)) * (1.f + 0.8f * float(fire) + 1.2f * float(temple) + 0.6f * float(shrine) + 0.4f * float(lib)) * pilgrim;
            faithWeight[i] = std::sqrt(float(v.pop + 1)) * (temple ? 3.f : shrine ? 1.2f : 0.25f) * pilgrim * (1.f + 0.15f * float(v.faith && v.faith < bookCount.size() ? std::min(bookCount[v.faith], 6) : 0));
        }
        struct Conv { size_t village; uint16_t culture, faith; };
        std::vector<Conv> conv;
        for (size_t i = 0; i < V; ++i) {
            const Village& v = villages[i];
            if (!v.alive || v.planned) continue;
            const uint16_t ct = v.culture && v.culture <= cultures.size() ? cultures[v.culture - 1].traits : 0;
            std::vector<std::pair<uint16_t, float>> cs, fs; // culture and faith -> the pull on this village
            auto add = [](std::vector<std::pair<uint16_t, float>>& m, uint16_t key, float w) {
                for (auto& e : m)
                    if (e.first == key) return (void)(e.second += w);
                m.push_back({key, w});
            };
            add(cs, v.culture, weight[i] * (ct & CT_PROUD ? 2.6f : 1.3f)), add(fs, v.faith, faithWeight[i] * 1.3f + 0.5f);
            for (size_t j = 0; j < V; ++j) {
                const Village& u = villages[j];
                if (j == i || !u.alive || u.planned) continue;
                const float d2 = float((u.x - v.x) * (u.x - v.x) + (u.y - v.y) * (u.y - v.y));
                if (d2 > 45.f * 45.f) continue;
                const float reach = (u.kingdom == v.kingdom ? 1.5f : 1.f) / (1.f + std::sqrt(d2) / 12.f);
                if (u.kind == v.kind && u.culture) add(cs, u.culture, weight[j] * reach);
                if (u.faith) add(fs, u.faith, faithWeight[j] * reach);
            }
            uint16_t bc = v.culture, bf = v.faith;
            float vc = 0, vf = 0;
            for (auto& e : cs) if (e.second > vc) vc = e.second, bc = e.first;
            for (auto& e : fs) if (e.second > vf) vf = e.second, bf = e.first;
            float ownC = 0, ownF = 0;
            for (auto& e : cs) if (e.first == v.culture) ownC = e.second;
            for (auto& e : fs) if (e.first == v.faith) ownF = e.second;
            Conv c{i, v.culture, v.faith};
            if (bc != v.culture && vc > ownC * 1.3f && rng.chance(ct & CT_HOSPITABLE ? 0.4f : 0.25f)) c.culture = bc;
            if (bf != v.faith && vf > ownF * 1.2f && rng.chance(0.3f)) c.faith = bf;
            if (c.culture != v.culture || c.faith != v.faith) conv.push_back(c);
        }
        for (const Conv& c : conv) { // applied together, so the order of villages does not matter
            Village& v = villages[c.village];
            if (c.culture != v.culture) {
                if (rng.chance(0.3f)) addLog("The ways of the " + cultures[c.culture - 1].name + " reached " + v.name, float(v.x), float(v.y));
                v.culture = c.culture;
            }
            if (c.faith != v.faith) {
                if (rng.chance(0.3f)) addLog("The " + religions[c.faith - 1].name + " took root in " + v.name, float(v.x), float(v.y));
                v.faith = c.faith;
            }
        }
    }
    if (q != 0) return;
    // ---- the turn of the year ----
    for (auto& c : cultures) c.villages = c.people = 0;
    for (auto& r : religions) r.followers = 0;
    for (const Village& v : villages)
        if (v.alive && !v.planned) {
            if (v.culture && v.culture <= cultures.size()) ++cultures[v.culture - 1].villages, cultures[v.culture - 1].people += v.pop;
            if (v.faith && v.faith <= religions.size()) religions[v.faith - 1].followers += v.pop;
        }
    for (size_t ci = 0; ci < cultures.size(); ++ci) { // tongues drift
        Culture& c = cultures[ci];
        if (!c.villages || c.eras.size() >= 12 || !rng.chance(0.10f)) continue;
        Tongue t = c.eras.back();
        const int slot = rng.below(10);
        const std::string was = t.syl[slot];
        shiftOne(t, rng, slot);
        if (rng.chance(0.3f)) { // an old word is replaced by a new one
            std::strncpy(t.syl[slot], kSyllables[c.kind - K_HUMAN][rng.below(10)], 5);
            for (char* ch = t.syl[slot]; *ch; ++ch) *ch = char(tolower(static_cast<unsigned char>(*ch)));
        }
        if (was == t.syl[slot]) continue;
        c.eras.push_back(t), c.eraFrom.push_back(nextId);
        if (rng.chance(0.5f)) addLog("The " + c.name + " tongue is changing: \"" + was + "\" is now said \"" + t.syl[slot] + "\"", 0, 0);
    }
    for (size_t ri = 0; ri < religions.size(); ++ri) { // schisms
        const Religion& r = religions[ri];
        if (r.followers < 24 || !rng.chance(0.08f) || religions.size() >= 300) continue;
        const uint16_t fid = uint16_t(ri + 1);
        int count = 0;
        Village* rebel = nullptr;
        for (Village& v : villages)
            if (v.alive && !v.planned && v.faith == fid) ++count, rebel = !rebel || v.loyalty < rebel->loyalty ? &v : rebel;
        if (count < 2 || !rebel) continue;
        const uint16_t nf = newReligion(rng.chance(0.3f) ? uint8_t(rng.below(CREEDS)) : r.creed, fid);
        if (nf == fid) continue;
        for (Village& v : villages)
            if (v.alive && !v.planned && v.faith == fid && (&v == rebel || ((v.x - rebel->x) * (v.x - rebel->x) + (v.y - rebel->y) * (v.y - rebel->y) < 22 * 22 && rng.chance(0.5f)))) v.faith = nf;
        addLog("A schism split the " + religions[fid - 1].name + ": " + rebel->name + " now follows the " + religions[nf - 1].name, float(rebel->x), float(rebel->y));
    }
    for (auto& k : kingdoms) { // a realm follows the faith most of its people hold
        if (!k.alive) continue;
        uint16_t best = 0;
        int bp = 0;
        std::vector<std::pair<uint16_t, int>> sum;
        for (const Village& v : villages)
            if (v.alive && !v.planned && v.kingdom == k.id && v.faith) {
                bool found = false;
                for (auto& e : sum)
                    if (e.first == v.faith) e.second += v.pop + 1, found = true;
                if (!found) sum.push_back({v.faith, v.pop + 1});
            }
        for (auto& e : sum) if (e.second > bp) bp = e.second, best = e.first;
        if (best && best != k.faith) {
            k.faith = best;
            if (religions[best - 1].creed != k.creed) {
                k.creed = religions[best - 1].creed;
                addLog(k.name + " turned to the " + religions[best - 1].name, 0, 0);
            }
        }
    }
    { // books: what is shelved adds to its realm's research
        std::vector<int> tech(kingdoms.size() + 1, 0), arc(kingdoms.size() + 1, 0);
        for (const Book& b : books)
            if (b.state == BS_SHELVED && (b.topic == BK_TECH || b.topic == BK_ARCANE))
                if (const Village* h = village(b.at)) ++(b.topic == BK_TECH ? tech : arc)[h->kingdom];
        for (auto& k : kingdoms) {
            if (!k.alive) continue;
            k.techPts += 2.5f * float(std::min(tech[k.id], 12));
            k.arcPts += 2.5f * float(std::min(arc[k.id], 12));
        }
        for (const Book& b : books)
            if (b.state == BS_SHELVED && b.topic == BK_HISTORY)
                if (const Village* h = village(b.at)) kingdoms[h->kingdom - 1].lore += 6.f;
    }
}

// ---- god powers ------------------------------------------------------------------------------------------------------------------------------

void World::culturePower(Power p, int cx, int cy, int r) {
    Village* t = nullptr;
    int bd = (r + 8) * (r + 8);
    for (Village& v : villages) {
        const int d = (v.x - cx) * (v.x - cx) + (v.y - cy) * (v.y - cy);
        if (v.alive && !v.planned && d <= bd && (p != P_TOME || buildingsOf(v, B_LIBRARY))) bd = d, t = &v;
    }
    addFx(FX_SPARK, float(cx), float(cy), float(r) + 1.f);
    if (!t) return;
    const float tx = float(t->x), ty = float(t->y);
    auto near = [&](const Village& v) { return (v.x - t->x) * (v.x - t->x) + (v.y - t->y) * (v.y - t->y) <= (r + 6) * (r + 6); };
    switch (p) {
        case P_PROPHET: { // a prophet founds a new faith that starts with this village (and the neighbours who share its old one)
            const uint16_t old = t->faith;
            const uint8_t creed = old && old <= religions.size() && rng.chance(0.7f) ? religions[old - 1].creed : uint8_t(rng.below(CREEDS));
            const uint16_t nf = newReligion(creed, old);
            for (Village& v : villages)
                if (v.alive && !v.planned && (&v == t || (near(v) && v.faith == old))) v.faith = nf;
            addLog("A prophet arose in " + t->name + " and founded the " + religions[nf - 1].name, tx, ty);
            break;
        }
        case P_FESTIVAL:
            for (Village& v : villages)
                if (v.alive && !v.planned && near(v)) festivalFor(v, 1.f);
            addLog("A festival was proclaimed in " + t->name, tx, ty);
            break;
        case P_TOME: { // a book falls from the sky into the library: rare knowledge
            Kingdom& realm = kingdoms[t->kingdom - 1];
            Book b;
            static const char* noun[] = {"Stars", "Seasons", "Gods", "Deep", "Dawn", "Names"};
            b.title = std::string("The Celestial Book of the ") + noun[rng.below(6)];
            b.topic = uint8_t(rng.below(BK_COUNT)), b.home = b.at = t->id, b.culture = t->culture, b.kind = t->kind, b.written = tick;
            if (books.size() >= 480) {
                auto it = std::find_if(books.begin(), books.end(), [](const Book& x) { return x.state != BS_SHELVED; });
                if (it != books.end()) books.erase(it);
            }
            books.push_back(b), ++t->books, realm.lore += 150.f;
            addLog("A tome of " + std::string(kBookTopicNames[b.topic]) + " fell from the heavens into the library of " + t->name, tx, ty);
            break;
        }
        default: { // Babel: the tongue of the village and its neighbours splits off into a new culture
            const uint16_t old = t->culture;
            if (!old) break;
            const uint16_t nc = newCulture(t->kind, old);
            if (nc == old) break;
            for (Village& v : villages)
                if (v.alive && !v.planned && (&v == t || (near(v) && v.culture == old))) v.culture = nc;
            addLog("Tongues were confounded: " + t->name + " and its neighbours now speak as the " + cultures[nc - 1].name, tx, ty);
            break;
        }
    }
}

} // namespace dm
