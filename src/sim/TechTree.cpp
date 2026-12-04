#include <algorithm>

#include "sim/World.hpp"

namespace dm {

const char* const kBranchNames[BRANCHES] = {"Farming", "Craft", "Seafaring", "War", "Learning", "Sorcery"};

const TechDef kTech[TECHS] = {
    {"Irrigation", BR_FARM, -1, 60, "+0.2 food per farm each step"},
    {"Crop rotation", BR_FARM, TC_IRRIGATION, 140, "+0.3 more food per farm each step"},
    {"Masonry", BR_CRAFT, -1, 70, "Towers hit 25% harder"},
    {"Engineering", BR_CRAFT, TC_MASONRY, 160, "Siege ships can be built; upgrades cost a quarter less"},
    {"Paving", BR_CRAFT, TC_MASONRY, 120, "Caravans walk 30% faster and wear roads sooner"},
    {"Seafaring", BR_SEA, -1, 80, "Docks yield 50% more food"},
    {"Shipwrights", BR_SEA, TC_SEAFARING, 150, "Ships hit harder in sea battles"},
    {"Navigation", BR_SEA, TC_SHIPWRIGHTS, 230, "+0.25 food more per dock each step"},
    {"Bronze working", BR_WAR, -1, 80, "The armoury fills faster"},
    {"Iron", BR_WAR, TC_BRONZE, 150, "Caravans get an extra guard; the armoury fills faster still"},
    {"Tactics", BR_WAR, TC_IRON, 240, "Towers hit 25% harder again"},
    {"Writing", BR_LORE, -1, 70, "Libraries write books faster"},
    {"Medicine", BR_LORE, TC_WRITING, 150, "Every house shelters five instead of four"},
    {"Currency", BR_LORE, TC_WRITING, 130, "Markets pay more; caravans carry half as much again"},
    {"Philosophy", BR_LORE, TC_MEDICINE, 260, "People are a little more loyal; the realm gains lore"},
    {"Runes", BR_ARCANE, -1, 90, "Libraries and academies add sorcery research"},
    {"Warding", BR_ARCANE, TC_RUNES, 170, "Temples calm the people more"},
    {"High magic", BR_ARCANE, TC_WARDING, 280, "A steady flow of sorcery research"},
    {"Horsemanship", BR_WAR, TC_BRONZE, 170, "Barracks raise horsemen: faster, harder-hitting, with a charge"},
    {"Terracing", BR_FARM, TC_ROTATION, 260, "+0.3 more food per farm each step"},
    {"Composting", BR_FARM, TC_TERRACING, 420, "+0.3 more food per farm each step, and the stores keep better"},
    {"Seed breeding", BR_FARM, TC_COMPOST, 650, "+0.4 more food per farm each step"},
    {"Architecture", BR_CRAFT, TC_ENGINEERING, 300, "Every house shelters one more again; upgrades cost less"},
    {"Mechanics", BR_CRAFT, TC_ARCHITECTURE, 450, "Buildings go up half as fast again"},
    {"Cartography", BR_SEA, TC_NAVIGATION, 330, "+0.25 food more per dock each step"},
    {"Naval doctrine", BR_SEA, TC_CARTOGRAPHY, 480, "Ships hit harder and sail truer"},
    {"Conscription", BR_WAR, TC_TACTICS, 400, "A tenth more of the people answer the call to arms"},
    {"Printing", BR_LORE, TC_PHILOSOPHY, 380, "Libraries write books faster again; the realm gains more lore"},
    {"Ley-lines", BR_ARCANE, TC_HIGHMAGIC, 360, "Sorcery research flows from every library, spire and circle"},
    {"Astral binding", BR_ARCANE, TC_LEYLINES, 520, "A great flow of sorcery research, and the temples calm the people more"},
};

namespace {
float lean(uint8_t people, int branch) { // what each people is quick at: a cost multiplier
    switch (people) {
        case K_DWARF: return branch == BR_CRAFT || branch == BR_WAR ? 0.7f : 1.f;
        case K_ELF: return branch == BR_ARCANE || branch == BR_FARM ? 0.75f : 1.f;
        case K_ORC: return branch == BR_WAR ? 0.65f : 1.f;
        case K_MAGI: return branch == BR_ARCANE || branch == BR_LORE ? 0.7f : 1.f;
        case K_SANDSTRIDER: return branch == BR_LORE ? 0.8f : 1.f;
        case K_TIDECALLER: return branch == BR_SEA ? 0.65f : 1.f;
        case K_PONDKIN: return branch == BR_SEA || branch == BR_FARM ? 0.8f : 1.f;
        case K_WHISKERKIN: return branch == BR_LORE || branch == BR_WAR ? 0.85f : 1.f;
        case K_PLUMEFOLK: return branch == BR_FARM ? 0.75f : 1.f;
        default: return 1.f;
    }
}
} // namespace

bool World::mounted(const Creature& c) const {
    if (c.job != J_SOLDIER || c.id % 3 != 0 || !isFolk(c.kind) || !c.village || c.village > villages.size()) return false;
    const Village& v = villages[c.village - 1];
    return v.alive && v.barracks && v.kingdom && (kingdoms[v.kingdom - 1].techs >> TC_HORSEMANSHIP & 1) && c.age >= kinds[c.kind].adultAge;
}

float World::techCost(const Kingdom& k, int t) const { return float(kTech[t].cost) * lean(k.kind, kTech[t].branch); }

bool World::canResearch(const Kingdom& k, int t) const { return t >= 0 && t < TECHS && !(k.techs >> t & 1) && (kTech[t].pre < 0 || (k.techs >> kTech[t].pre & 1)); }

void World::learnTech(Kingdom& k, int t) {
    k.techs |= 1u << t;
    if (k.researching == t) k.researching = kNoResearch;
    addLog("The realm of " + k.name + " discovered " + kTech[t].name, 0.f, 0.f);
}

void World::techStep(Village& v, int academies) {
    if (!v.kingdom) return;
    Kingdom& k = kingdoms[v.kingdom - 1];
    const uint32_t T = k.techs;
    auto has = [&](int t) { return T >> t & 1; };
    // research: every village adds a little; libraries and academies a lot
    float pts = 0.15f + 0.01f * float(v.pop) + 0.4f * float(v.libraries) + 0.5f * float(academies) + 0.3f * float(v.up[4]);
    if (has(TC_WRITING)) pts *= 1.25f;
    if (has(TC_PRINTING)) pts *= 1.2f;
    k.sci += pts;
    if (k.researching < 0 || !canResearch(k, k.researching)) { // choose the next discovery: the cheapest for its people, with some whim
        int best = -1;
        float bc = 1e9f;
        for (int t = 0; t < TECHS; ++t) {
            if (!canResearch(k, t)) continue;
            const float c = techCost(k, t) * (0.8f + 0.4f * rng.range(0.f, 1.f));
            if (c < bc) bc = c, best = t;
        }
        k.researching = int8_t(best);
    }
    if (k.researching >= 0 && k.sci >= techCost(k, k.researching)) k.sci -= techCost(k, k.researching), learnTech(k, k.researching);
    // what it has learned
    if (has(TC_IRRIGATION)) v.food += 0.2f * float(v.farms);
    if (has(TC_ROTATION)) v.food += 0.3f * float(v.farms);
    if (has(TC_SEAFARING) && v.docks && !blockaded(v)) v.food += 0.125f * float(v.docks);
    if (has(TC_NAVIGATION) && v.docks && !blockaded(v)) v.food += 0.25f * float(v.docks);
    if (has(TC_CARTOGRAPHY) && v.docks && !blockaded(v)) v.food += 0.25f * float(v.docks);
    if (has(TC_TERRACING)) v.food += 0.3f * float(v.farms);
    if (has(TC_COMPOST)) v.food += 0.3f * float(v.farms);
    if (has(TC_SEEDBREEDING)) v.food += 0.4f * float(v.farms);
    if (has(TC_BRONZE)) v.arms = std::min(60.f, v.arms + 0.03f * float(v.barracks + 1));
    if (has(TC_IRON)) v.arms = std::min(60.f, v.arms + 0.03f * float(v.barracks + 1));
    if (has(TC_CURRENCY)) v.food += 0.2f * float(v.markets), v.stone += 0.2f * float(v.markets);
    if (has(TC_PHILOSOPHY)) v.loyalty = std::min(100.f, v.loyalty + 0.05f), k.lore += 0.1f;
    if (has(TC_PRINTING)) k.lore += 0.15f * float(v.libraries + 1);
    if (has(TC_LEYLINES)) k.arcPts += 0.15f * float(v.libraries + v.spires + v.circles);
    if (has(TC_ASTRAL)) k.arcPts += 0.3f, v.loyalty = std::min(100.f, v.loyalty + 0.05f * float(v.temples));
    if (has(TC_RUNES)) k.arcPts += 0.1f * float(v.libraries + academies);
    if (has(TC_WARDING)) v.loyalty = std::min(100.f, v.loyalty + 0.1f * float(v.temples));
    if (has(TC_HIGHMAGIC)) k.arcPts += 0.2f;
    if (has(TC_WRITING) && v.libraries && rng.chance(has(TC_PRINTING) ? 0.014f : 0.008f)) writeBook(v);
}

} // namespace dm
