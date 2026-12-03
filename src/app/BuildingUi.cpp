#include "app/BuildingUi.hpp"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>

#include "app/AdventureUi.hpp"
#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"
#include "app/PxDraw.hpp"
#include "app/WorldUi.hpp"
#include "sim/Skyline.hpp"

namespace dm {
namespace {
struct Row { uint8_t b; const char* name; const char* sprite; const char* what; };
// What each of the first-wave buildings is for. Numbers here mirror the rules in Civ.cpp / Arcane.cpp; the live numbers come from describeBuilding().
const Row kRows[] = {
    {B_HALL, "Hall", "b_hall_human", "The heart of a village: its people gather and rule from here. A town raises a stone tower beside it, a city two."},
    {B_HOUSE, "House", "b_house_human", "Shelters about four people. More houses mean more room for children; a village grows into a town and a city as its houses fill."},
    {B_FARM, "Farm", "b_mill", "A field of crops. Farmers work it for the village's food; about one farm for every three people."},
    {B_RUIN, "Ruin", "b_ruin", "What is left of a burnt or wrecked building. A village can build over it at twice the speed; left alone for years it collapses into rubble."},
    {B_RUBBLE, "Rubble", "b_rubble", "A ruin collapsed past mending, or a fallen village's remains. Nothing can be built until villagers clear it (they keep the stone and timber); painting terrain over it clears it at once."},
    {B_MILL, "Windmill", "b_mill", "Grinds the harvest: every farm's yield is bigger. A village raises one more mill for every tier it reaches."},
    {B_TOWER, "Watch tower", "b_tower", "Shoots arrows at raiders and monsters that come near, and warns the village."},
    {B_DOCK, "Dock", "b_dock", "Boats land here. Fishers bring in food every step (three times as much for the sea-loving Tidecallers)."},
    {B_MINE, "Mine", "b_mine", "Miners dig stone and turn up deposits of gold, silver, mythril and adamantine in the hills nearby."},
    {B_WONDER, "Wonder", "b_wonder", "A great work of the whole realm. It keeps the realm's scholars busy: a flood of lore every step."},
    {B_MONOLITH, "Monolith", "b_monolith", "A standing stone raised by the gods. It hums with power and lifts the mood of the people nearby."},
    {B_LIBRARY, "Library", "b_library", "Scholars write books here and keep them. Books raise the realm's lore and unlock learning."},
    {B_GARDEN, "Garden", "b_garden", "A pleasure garden laid out by a planned town. It makes the people fonder of home (loyalty) and gives room for another house."},
    {B_FOUNTAIN, "Fountain", "b_fountain", "The plaza fountain of a planned town. The people love to gather here: loyalty."},
    {B_LAMP, "Lamp post", "b_lamp", "A lamp on a paved street of a city. It lights the way at night."},
    {B_STATUE, "Statue", "b_statue", "A monument to a fallen hero. It makes the people prouder and more loyal."},
    {B_TEMPLE, "Temple", "b_temple", "A place of calm. Everyone within ten tiles grows merrier, the realm gains lore, and the village has room for more houses."},
    {B_BARRACKS, "Barracks", "b_barracks", "Soldiers drill here: fighters within eight tiles sharpen their skill. A village with barracks trains warriors faster."},
    {B_MARKET, "Market", "b_market", "Traders bring food and goods to the village every step."},
    {B_WELL, "Well", "b_well", "Puts out fires within six tiles and mends the hurt who drink from it. Makes room for more houses."},
    {B_DUMMY, "Training dummy", "b_dummy", "Soldiers practise on it, and now and then one is left permanently stronger."},
    {B_STOCKPILE, "Stockpile", "b_stockpile", "A store for goods: the village wastes less food."},
    {B_BONFIRE, "Bonfire", "b_bonfire", "A new village's first fire. People gather round it; it draws handsome strangers to settle."},
    {B_SPIRE, "Spire", "b_spire", "A tower of sorcery: hurls bolts of power at enemies and monsters in reach."},
    {B_BATTERY, "Battery", "b_battery", "Cannon fire with splash damage against enemies in reach."},
    {B_LAB, "Laboratory", "b_lab", "Scientists work here: research for both technology and sorcery."},
    {B_POWER, "Power plant", "b_power", "Drives the laboratories, workshops and batteries of the village."},
    {B_RADAR, "Radar", "b_radar", "Watches for raiders: the village is warned of an attack in time."},
    {B_WRECK, "Wreck", "b_wreck", "The salvage of a crashed craft. Scholars of alien technology study it."},
    {B_CIRCLE, "Summoning circle", "b_circle", "Sorcerers bind guardians here (elementals and golems) to serve the realm in war."},
    {B_FORGE, "Enchanted forge", "b_forge", "Tempers weapons and armour to better quality and graves runes on them. Feeds the armoury."},
    {B_ARCHIVE, "Arcane archive", "b_archive", "Sorcerers study here: lore and arcane research flow in every step."},
    {B_SHRINE, "Shrine", "b_shrine", "A small holy place. Its faith is cared for by those nearby."},
};
const Row* rowFor(int b) {
    for (const Row& r : kRows)
        if (r.b == b) return &r;
    return nullptr;
}
std::string fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));
std::string fmt(const char* f, ...) {
    char buf[256];
    va_list a;
    va_start(a, f);
    std::vsnprintf(buf, sizeof buf, f, a);
    va_end(a);
    return buf;
}
} // namespace

std::string buildingTypeName(uint8_t b) {
    if (isSky(b)) return kSky[b - B_SKY0].name;
    if (const Row* r = rowFor(b)) return r->name;
    if (b == B_WORKSHOP) return "Workshop";
    if (b == B_CWALL) return "Wall segments";
    if (b == B_GATE || b == B_GATESHUT) return "Gates";
    if (b == B_INFIRM) return "Infirmary";
    return "Building";
}

int& locateRequest() { static int r = 0; return r; }
uint16_t& locateRequestVillage() { static uint16_t v = 0; return v; }

std::vector<int> findBuildings(const World& w, int bld, uint16_t village, float fx, float fy) {
    std::vector<int> out;
    for (size_t i = 0; i < w.bld.size(); ++i) {
        const uint8_t b = w.bld[i];
        if (b != bld && !(bld == B_GATE && b == B_GATESHUT)) continue;
        if (village && w.own[i] != village) continue;
        out.push_back(int(i));
    }
    std::sort(out.begin(), out.end(), [&](int a, int b2) {
        const float da = std::hypot(float(a % w.W) - fx, float(a / w.W) - fy), db = std::hypot(float(b2 % w.W) - fx, float(b2 / w.W) - fy);
        return da < db;
    });
    return out;
}

// What a building upgraded to level 4 or 5 can do beyond the steady gains (Methods.cpp upgradeMastery)
static const char* masteryText(uint8_t b, bool top) {
    switch (b) {
        case B_TOWER: return top ? "Level 5: a double volley of fire arrows (30 damage, burning) every step" : "Level 4: lobs a fire arrow (20 damage, burning) at an enemy within 14 tiles";
        case B_BARRACKS: return top ? "Level 5: soldiers within 10 tiles drill fast and recover stamina" : "Level 4: soldiers within 10 tiles drill and gain warfare";
        case B_TEMPLE: return top ? "Level 5: mends 4 hp within 12 tiles and sometimes calls a festival" : "Level 4: mends 2 hp within 12 tiles";
        case B_LIBRARY: return top ? "Level 5: +1.2 lore, faster books, and research in both schools" : "Level 4: +0.6 lore and faster books";
        case B_MARKET: return top ? "Level 5: +3 stone, rare goods and loyalty each step" : "Level 4: +1.5 stone each step";
        case B_MILL: return top ? "Level 5: +3 food each step" : "Level 4: +1.5 food each step";
        case B_FARM: return top ? "Level 5: +1 food each step" : "Level 4: +0.5 food each step";
        case B_HOUSE: return top ? "Level 5: a little loyalty every step" : nullptr;
        default: return nullptr;
    }
}

static const char* const kTierLabels[5] = {"Village", "Town", "City", "Metropolis", "World city"};

BuildingInfo describeBuilding(const World& w, int tile) {
    BuildingInfo bi;
    const uint8_t b = w.bld[size_t(tile)];
    const uint16_t vid = w.own[size_t(tile)];
    const Village* v = vid && vid <= w.villages.size() && w.villages[vid - 1].alive ? &w.villages[vid - 1] : nullptr;
    const Kingdom* k = v && v->kingdom ? &w.kingdoms[v->kingdom - 1] : nullptr;
    const std::string pkey = peopleKey(v ? v->kind : K_HUMAN);
    if (isSky(b)) {
        const SkyDef& d = kSky[b - B_SKY0];
        bi.name = d.name, bi.sprite = std::string("b_sky_") + d.sprite, bi.what = d.blurb;
        switch (b) {
            case B_APARTMENT: bi.facts.push_back("Counts as two houses for the village's room"); break;
            case B_SKYSCRAPER: bi.facts.push_back("Counts as five houses for the village's room"); bi.facts.push_back("+0.5 research and a little loyalty every step"); break;
            case B_FACTORY: bi.facts.push_back(v && v->plants ? "Running: +4 stone, +3 wood, a little arms each step" : "Idle: it needs a power plant in the village"); break;
            case B_ACADEMY: bi.facts.push_back("+1 lore each step; young minds within 8 tiles sharpen"); break;
            case B_OBSERVATORY: bi.facts.push_back("+0.4 technology and sorcery research each step; the village sees raiders coming"); break;
            case B_GREENHOUSE: bi.facts.push_back("+3 food every step, whatever the season"); break;
            case B_BANK: bi.facts.push_back(fmt("+%.1f stone each step (1.5 per market) and a little loyalty", v ? 1.5 * v->markets : 0.0)); break;
            case B_AIRFIELD: bi.facts.push_back("+0.3 rare goods and +1 food each step; keeps watch"); break;
            case B_LAUNCHPAD: bi.facts.push_back("+0.8 technology research each step; now and then a launch (+30 lore)"); break;
            case B_WIZTOWER: bi.facts.push_back("+0.6 sorcery research each step; people within 9 tiles are enchanted now and then"); break;
            case B_ALCHEMIST: bi.facts.push_back("Mends 3 hp within 6 tiles each step; turns a little stone into rare goods"); break;
            case B_PYLON: bi.facts.push_back("+1 sorcery research each step; mends 2 hp and enchants people within 12 tiles"); break;
            case B_CATHEDRAL: bi.facts.push_back("Everyone within 14 tiles is merrier (+4); +1 lore, +0.4 loyalty; sometimes a festival"); break;
            case B_MONASTERY: bi.facts.push_back("Mends 3 hp within 7 tiles; +0.5 lore; copies books in a library town"); break;
            case B_KEEP: bi.facts.push_back(fmt("Garrison: %d shots per step at enemies within 13 tiles, %.0f damage each", 3 + (v && v->alert ? 1 : 0), 18.0 + 4.0 * (k ? k->age : 0))); break;
            case B_COLOSSEUM: bi.facts.push_back("Games: +3 joy within 12 tiles, fighters there drill, sometimes a festival"); break;
            case B_PRISON: bi.facts.push_back("Outlaws within 10 tiles are brought to heel; +0.3 loyalty"); break;
            case B_LIGHTHOUSE: bi.facts.push_back("+1.5 food each step; keeps watch for raiders"); break;
            case B_INN: bi.facts.push_back("+3 joy within 9 tiles, +0.2 loyalty"); break;
            case B_THEATRE: bi.facts.push_back("+4 joy within 12 tiles; +0.8 lore; sometimes a festival"); break;
            case B_GRANARY: bi.facts.push_back(fmt("+%.1f food each step", 0.5 + 0.05 * (v ? v->farms : 0))); break;
            case B_SAWMILL: bi.facts.push_back("+2 wood each step"); break;
            case B_QUARRY: bi.facts.push_back("+3 stone each step"); break;
            case B_AQUEDUCT: bi.facts.push_back("+2 food each step; puts out fires within 8 tiles and cures the sick within 10"); break;
            case B_FUSION: bi.facts.push_back("+1.2 technology research, +3 stone, +1 wood, a little arms and loyalty every step"); break;
            case B_LEYOBELISK: bi.facts.push_back(fmt("+1 sorcery research; bolts of %.0f damage on up to two enemies within 14 tiles", 30.0 + 5.0 * (k ? k->arcana : 0))); break;
            case B_ASTRALGATE: bi.facts.push_back("+1.5 sorcery research; now and then a guardian steps through (up to twelve bound to the realm)"); break;
            case B_MOTHERSHIP: bi.facts.push_back("+1 alien and +0.4 technology research, rare finds; a stunning beam (40 damage) on up to two enemies within 16 tiles"); break;
            case B_SEEDVAULT: bi.facts.push_back(fmt("+%.1f food each step; a reserve of 8 food whenever the stores run low", 1.5 + 0.1 * (v ? v->farms : 0))); break;
            case B_PALACE: bi.facts.push_back("+1 lore, +3 stone, loyalty and joy here, and every village of the realm grows a little more loyal"); break;
            default: break;
        }
    } else if (b == B_WORKSHOP) {
        bi.name = "Workshop", bi.sprite = "b_workshop", bi.what = "Craftsmen turn stone, wood and rare metal into helmets, boots, rings, amulets, weapons and armour, and mend worn kit.";
        if (v && v->id < w.gs.vg.size()) {
            const VGear& g = w.gs.vg[v->id];
            bi.facts.push_back(fmt("Orders queued %zu, pieces in store %zu, crafted here %u", g.queue.size(), g.stock.size(), g.crafted));
            bi.facts.push_back(fmt("Craftsmen at work %d", int(g.crafters)));
        }
    } else if (b >= B_ADV0 && b < B_ADV_END) {
        static const char* n[] = {"Temple ruin", "Barrow", "Sunken vault", "Wizard's ruin", "Cursed shrine", "Starfall"};
        bi.name = n[b - B_ADV0], bi.sprite = advBuildingSprite(w, tile);
        bi.what = "A place of old danger and treasure. Guardians keep it; heroes ride out from nearby villages to clear it.";
        for (const Site& s : w.adv.sites)
            if (s.tile == tile) bi.facts.push_back(fmt("Danger %d, %s", int(s.danger), s.state == SS_GUARDED ? "guarded" : s.state == SS_CLEARED ? "cleared" : "looted"));
    } else if (b >= B_CWALL && b <= B_INFIRM) {
        const std::string sp = worldBuildingSprite(w, tile);
        bi.sprite = sp;
        bi.name = b == B_CWALL ? "Wall" : b == B_INFIRM ? "Infirmary" : (b == B_GATESHUT ? "Gate (shut)" : "Gate");
        bi.what = b == B_CWALL ? "A stretch of the city wall. Besiegers must break it." : b == B_INFIRM ? "The sick are tended here and quarantined from the rest." : "A gate in the wall: it shuts when enemies come near.";
    } else if (b >= B_MOUND1 && b <= B_NEST) {
        bi.name = b == B_NEST ? "Dragon's nest" : "Ant mound", bi.sprite = b == B_NEST ? "b_nest" : b == B_MOUND1 ? "b_mound1" : b == B_MOUND2 ? "b_mound2" : "b_mound3";
        bi.what = b == B_NEST ? "A dragon's nest: eggs hatch into drakes that grow into dragons." : "A colony of ants. It grows through three stages and sends workers and soldiers out.";
    } else if (const Row* r = rowFor(b)) {
        bi.name = r->name, bi.sprite = r->sprite, bi.what = r->what;
        if (const World::UpgradeInfo up = w.upgradeInfo(tile); up.level) { bi.name = up.cur; bi.facts.push_back(fmt("An upgraded %s (level %d of 5)", r->name, up.level + 1)); if (up.level >= 3) if (const char* mt = masteryText(b, up.level >= 4)) bi.facts.push_back(mt); }
        if (b == B_LIBRARY && w.bldLevel(tile)) bi.sprite = "b_sky_academy"; else if (b == B_MARKET && w.bldLevel(tile)) bi.sprite = "b_sky_bank";
        if (b == B_HOUSE || b == B_HALL) bi.sprite = std::string(b == B_HOUSE ? "b_house_" : "b_hall_") + pkey;
        if (v) {
            switch (b) {
                case B_HOUSE: bi.facts.push_back(fmt("Village has %d houses for %d people (room for %d)", v->houses, v->pop, 5 + v->houses * 4)); break;
                case B_HALL: bi.facts.push_back(fmt("%s, %d people, stores: food %.0f, wood %.0f, stone %.0f", kTierLabels[std::min(4, int(v->tier))], v->pop, v->food, v->wood, v->stone)); break;
                case B_FARM: bi.facts.push_back(fmt("Village has %d farms for %d people", v->farms, v->pop)); break;
                case B_MILL: bi.facts.push_back(fmt("Serving %d farms", v->farms)); break;
                case B_DOCK: bi.facts.push_back(fmt("+%.2f food per step", (v->kind == K_TIDECALLER ? 0.75 : 0.25) * 1.0)); break;
                case B_MINE: bi.facts.push_back(fmt("+0.15 stone per step; mined so far: gold %d, silver %d, mythril %d, adamantine %d", v->metal[0], v->metal[1], v->metal[2], v->metal[3])); break;
                case B_TOWER: bi.facts.push_back(fmt("Arrows: %.0f damage, up to 3 shots a step", 8.0 + 4.0 * (k ? k->age : 0))); break;
                case B_SPIRE: bi.facts.push_back(fmt("Bolts: %.0f damage, reach 14 tiles, up to 2-3 shots a step", 10.0 + 7.0 * (k ? k->arcana : 0))); break;
                case B_BATTERY: bi.facts.push_back(fmt("Shells: %.0f damage with splash, reach 16 tiles", 14.0 + 9.0 * (k ? k->tech : 0))); break;
                case B_LIBRARY: bi.facts.push_back(fmt("%d books written here", v->books)); break;
                case B_MARKET: bi.facts.push_back(fmt("Village has %d markets: +%.2f food per step", v->markets, 0.25 * v->markets)); break;
                case B_TEMPLE: bi.facts.push_back("+3 joy within 10 tiles, +0.5 lore per step"); break;
                case B_BARRACKS: bi.facts.push_back("Fighters within 8 tiles gain skill (5% a step)"); break;
                case B_WELL: bi.facts.push_back("Mends 2 hp within 5 tiles, douses fires within 6"); break;
                case B_WONDER: bi.facts.push_back("+12 lore per step for the realm"); break;
                case B_GARDEN: bi.facts.push_back(fmt("Village has %d gardens (+1.5 loyalty each, up to 6)", v->gardens)); break;
                case B_STATUE: bi.facts.push_back(fmt("Village has %d statues (+loyalty, up to 5)", v->statues)); break;
                case B_LAB: bi.facts.push_back(fmt("Village has %d laboratories", v->labs)); break;
                case B_POWER: bi.facts.push_back(fmt("Village has %d power plants", v->plants)); break;
                case B_FORGE: bi.facts.push_back(fmt("Armoury %.0f of 60", v->arms)); break;
                default: break;
            }
        }
    } else {
        bi.name = "Structure", bi.sprite = "", bi.what = "A building.";
    }
    return bi;
}

int drawBuildingPanel(World& w, int tile, float scale) {
    int result = 0;
    const BuildingInfo bi = describeBuilding(w, tile);
    const Village* v = w.own[size_t(tile)] ? w.village(w.own[size_t(tile)]) : nullptr;
    ImGui::PushFont(nullptr);
    ImGui::Dummy({0, 0});
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const float box = 56 * scale;
    ImGui::Dummy({box, box});
    PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), bi.sprite, {o.x + box * 0.5f, o.y + box * 0.5f}, box);
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::TextColored({1.f, 0.85f, 0.4f, 1.f}, "%s", bi.name.c_str());
    ImGui::TextDisabled("at %d, %d", tile % w.W, tile / w.W);
    if (v) {
        const Kingdom& k = w.kingdoms[v->kingdom - 1];
        ImGui::TextColored({k.r / 255.f, k.g / 255.f, k.b / 255.f, 1.f}, "%s", v->name.c_str());
        ImGui::TextDisabled("%s", k.name.c_str());
    } else ImGui::TextDisabled("Owned by no one");
    ImGui::EndGroup();
    ImGui::PopFont();
    ImGui::Separator();
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 270 * scale);
    ImGui::TextWrapped("%s", bi.what.c_str());
    if (!bi.facts.empty()) ImGui::Spacing();
    for (const std::string& f : bi.facts) ImGui::TextColored({0.72f, 0.88f, 1.f, 1.f}, ICON_CHECK "  %s", f.c_str());
    ImGui::PopTextWrapPos();
    if (const World::UpgradeInfo up = w.upgradeInfo(tile); up.exists) { // upgrades: a house to a townhouse, a library to an academy
        ImGui::Spacing();
        ImGui::TextColored({1.f, 0.85f, 0.4f, 1.f}, "Level %d of 5", up.level + 1);
        if (up.level < 4) {
            ImGui::TextDisabled("Next: %s. %s", up.name, up.gives);
            ImGui::BeginDisabled(!up.allowed);
            if (ImGui::Button((std::string(ICON_UP "  Upgrade (") + std::to_string(up.wood) + " wood, " + std::to_string(up.stone) + " stone)").c_str())) w.upgradeBuilding(tile);
            ImGui::EndDisabled();
            if (!up.allowed) ImGui::SetItemTooltip("%s", up.why.c_str());
        }
    }
    ImGui::Separator();
    if (v && ImGui::Button(ICON_FLAG "  Village")) result = 1;
    if (v) ImGui::SameLine();
    if (ImGui::Button(ICON_SEARCH "  Find more")) result = 2;
    ImGui::SetItemTooltip("Flashes every building of this kind in the village and flies to the nearest other one. Click again to visit the next.");
    ImGui::SameLine();
    if (ImGui::Button(ICON_TIMES "  Close")) result = 3;
    return result;
}

} // namespace dm
