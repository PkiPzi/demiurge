// Village mottos and innovations. A village chooses a motto from its own character (soldiers, docks, libraries, temples, mines, farms, its realm's creed)
// and again, perhaps, when it grows into a town or a city. Its people also devise innovations over the years, faster with libraries and a lore-minded motto;
// caravans and neighbours pass them on. Both work through the same effect channels as traits (Traits.hpp), so every villager benefits.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kThemeNames[TH_COUNT] = {"War", "Trade", "Faith", "Craft", "Lore", "Sea"};

const LoreDef kMottos[MOTTOS] = {
    {"Never Kneel", "A village that would sooner die standing: more of its people take up arms.", TH_WAR, {{MOD_ARMY, 0.15f}, {MOD_DEF, 0.04f}}},
    {"Iron and Oath", "Sworn soldiers with good steel: they hit harder and the armoury fills.", TH_WAR, {{MOD_DMG, 0.1f}, {MOD_ARMS, 0.03f}}},
    {"Blood for the Hall", "Everyone fights for the hall: far more people march.", TH_WAR, {{MOD_ARMY, 0.25f}, {MOD_LOYAL, 0.05f}}},
    {"Hold the Gate", "Watch towers and walls matter most here.", TH_WAR, {{MOD_TOWER, 0.25f}, {MOD_DEF, 0.08f}}},
    {"Plenty for All", "Full tables: the fields yield a little more.", TH_TRADE, {{MOD_FOOD, 0.4f}}},
    {"Open Roads", "Settlers and merchants come and go: more settlers, some extra food.", TH_TRADE, {{MOD_SETTLE, 0.2f}, {MOD_FOOD, 0.2f}}},
    {"Coin Keeps the Peace", "A rich, content market town: loyal and cheerful.", TH_TRADE, {{MOD_LOYAL, 0.12f}, {MOD_JOY, 0.6f}}},
    {"Full Granaries", "No winter frightens them: extra food and more babies.", TH_TRADE, {{MOD_FOOD, 0.5f}, {MOD_GROW, 0.06f}}},
    {"By Light We Stand", "Faith mends the body: people near the hall heal faster.", TH_FAITH, {{MOD_HEAL, 0.3f}, {MOD_JOY, 0.5f}}},
    {"Pray and Plant", "Prayer in the furrow: extra food and quiet hearts.", TH_FAITH, {{MOD_FOOD, 0.25f}, {MOD_LOYAL, 0.08f}}},
    {"Quiet Hearts", "Peace is the highest virtue: very loyal people.", TH_FAITH, {{MOD_LOYAL, 0.2f}}},
    {"Bless This Hearth", "Every home is a shrine: healing and happiness.", TH_FAITH, {{MOD_HEAL, 0.4f}, {MOD_JOY, 0.8f}}},
    {"Strength in Stone", "Masons first: more stone from the mines, room for more houses.", TH_CRAFT, {{MOD_STONE, 1.0f}, {MOD_HOUSE, 0.1f}}},
    {"Hammer and Hearth", "Every house has an anvil: the armoury fills and stone comes in.", TH_CRAFT, {{MOD_ARMS, 0.08f}, {MOD_STONE, 0.5f}}},
    {"Built to Last", "Sturdy houses: more of them fit, and people take less harm.", TH_CRAFT, {{MOD_HOUSE, 0.2f}, {MOD_DEF, 0.05f}}},
    {"Many Hands", "Big families, brisk work: faster births.", TH_CRAFT, {{MOD_GROW, 0.2f}}},
    {"Seek and Know", "Curiosity above all: the realm learns faster through this village.", TH_LORE, {{MOD_LORE, 1.0f}}},
    {"Written in Ink", "Scribes everywhere: more books, and more learning.", TH_LORE, {{MOD_BOOK, 0.5f}, {MOD_LORE, 0.5f}}},
    {"The Mind Is a Torch", "Tinkerers and engineers: technology research.", TH_LORE, {{MOD_TECH, 0.8f}}},
    {"Secrets of the Stars", "Stargazers and spell-readers: sorcery research.", TH_LORE, {{MOD_ARC, 0.8f}}},
    {"Salt and Sail", "The sea feeds and sends them: fish from the docks, more settlers.", TH_SEA, {{MOD_FISH, 1.0f}, {MOD_SETTLE, 0.2f}}},
    {"Root and Branch", "Living with the land: food and gentle healing.", TH_SEA, {{MOD_FOOD, 0.4f}, {MOD_HEAL, 0.2f}}},
    {"Wild and Free", "Open sky, open hearts: merry people and many children.", TH_SEA, {{MOD_GROW, 0.3f}, {MOD_JOY, 1.0f}}},
    {"With the Seasons", "They plan by the year: food and steady loyalty.", TH_SEA, {{MOD_FOOD, 0.5f}, {MOD_LOYAL, 0.05f}}},
};

const LoreDef kInnos[INNOS] = {
    {"Crop Rotation", "Fields rest in turn: more food.", TH_TRADE, {{MOD_FOOD, 0.3f}}},
    {"Hand Mills", "Grain ground faster: a little food, a little room.", TH_TRADE, {{MOD_FOOD, 0.2f}, {MOD_HOUSE, 0.03f}}},
    {"Wells and Cisterns", "Clean water: healing and loyalty.", TH_FAITH, {{MOD_HEAL, 0.15f}, {MOD_LOYAL, 0.05f}}},
    {"Masonry Guild", "Trained stonecutters: stone and room for houses.", TH_CRAFT, {{MOD_STONE, 0.5f}, {MOD_HOUSE, 0.1f}}},
    {"Timber Framing", "Tall frames: more houses fit.", TH_CRAFT, {{MOD_HOUSE, 0.15f}}},
    {"Watch Horns", "A warning carries over the fields: towers hit harder.", TH_WAR, {{MOD_TOWER, 0.15f}, {MOD_DEF, 0.03f}}},
    {"Drill Yards", "Soldiers drill in the square: more march.", TH_WAR, {{MOD_ARMY, 0.1f}, {MOD_ARMS, 0.05f}}},
    {"Shield Wall", "Locked shields: less harm taken.", TH_WAR, {{MOD_DEF, 0.1f}}},
    {"Longbow Practice", "Archery on feast days: harder hits.", TH_WAR, {{MOD_DMG, 0.08f}}},
    {"Scribe Schools", "Children learn letters: books and learning.", TH_LORE, {{MOD_BOOK, 0.3f}, {MOD_LORE, 0.3f}}},
    {"Star Charts", "Maps of the night sky: sorcery and technology.", TH_LORE, {{MOD_ARC, 0.3f}, {MOD_TECH, 0.2f}}},
    {"Market Scales", "Honest weights: food and loyalty.", TH_TRADE, {{MOD_FOOD, 0.15f}, {MOD_LOYAL, 0.05f}}},
    {"Healers' Herbs", "A garden of cures: healing.", TH_FAITH, {{MOD_HEAL, 0.25f}}},
    {"Festival Calendar", "Feast days to look forward to: merrier people.", TH_FAITH, {{MOD_JOY, 1.0f}}},
    {"Net Weaving", "Strong nets: more fish.", TH_SEA, {{MOD_FISH, 0.6f}}},
    {"Midwife Lore", "Safer births: faster growth.", TH_FAITH, {{MOD_GROW, 0.15f}}},
    {"Road Signs", "Everyone knows the way out: more settlers.", TH_TRADE, {{MOD_SETTLE, 0.15f}}},
    {"Smelting Furnaces", "Hotter fires: the armoury fills.", TH_CRAFT, {{MOD_ARMS, 0.1f}}},
    {"Granary Seals", "No rot, no theft: food and loyalty.", TH_TRADE, {{MOD_FOOD, 0.2f}, {MOD_LOYAL, 0.03f}}},
    {"Law Stones", "The rules carved where all can read them: loyalty.", TH_LORE, {{MOD_LOYAL, 0.15f}}},
    {"Aqueduct Plans", "Water to every street: room and health.", TH_CRAFT, {{MOD_HOUSE, 0.1f}, {MOD_HEAL, 0.1f}}},
    {"Beekeeping", "Honey and wax: food and cheer.", TH_SEA, {{MOD_FOOD, 0.2f}, {MOD_JOY, 0.5f}}},
    {"Windcatchers", "Cool, airy rooms: more houses fit.", TH_CRAFT, {{MOD_HOUSE, 0.1f}}},
    {"Fire Brigades", "Buckets in a chain: less harm from flame and raiders.", TH_WAR, {{MOD_DEF, 0.04f}, {MOD_LOYAL, 0.03f}}},
};

Mods World::loreMods(const Village& v) const {
    Mods m;
    if (v.motto && v.motto <= MOTTOS)
        for (const ModEff& e : kMottos[v.motto - 1].eff) m[e.ch] += e.v;
    for (int i = 0; i < INNOS; ++i)
        if (v.inno >> i & 1)
            for (const ModEff& e : kInnos[i].eff) m[e.ch] += e.v;
    return m;
}

void World::shareInno(Village& a, Village& b) {
    for (int dir = 0; dir < 2; ++dir) {
        Village& from = dir ? b : a;
        Village& to = dir ? a : b;
        const uint32_t gap = from.inno & ~to.inno;
        if (!gap || !rng.chance(0.6f)) continue;
        int pick = rng.below(__builtin_popcount(gap));
        int bit = 0;
        for (uint32_t g = gap; g; g &= g - 1, --pick)
            if (!pick) { bit = __builtin_ctz(g); break; }
        to.inno |= 1u << bit;
        to.fx = villageMods(to);
        if (rng.chance(0.4f)) addLog(to.name + " learned " + kInnos[bit].name + " from " + from.name, float(to.x), float(to.y));
    }
}

void World::loreStep(Village& v) { // one village step (every 32 ticks)
    const Kingdom& realm = kingdoms[v.kingdom - 1];
    if (v.pop >= 6 && (!v.motto || (v.tier > v.mottoTier && rng.chance(0.4f)))) { // choose a motto from the village's own character
        float w[TH_COUNT] = {1, 1, 1, 1, 1, 1};
        w[TH_WAR] += 1.5f * float(std::min(2, v.barracks)) + (realm.creed == 1 ? 3.f : 0.f) + (!realm.wars.empty() ? 1.f : 0.f) + (v.kind == K_ORC ? 2.f : 0.f);
        w[TH_TRADE] += float(std::min(3, v.markets)) * 1.5f + float(std::min(4, v.farms)) * 0.5f + (realm.creed == 0 ? 3.f : 0.f);
        w[TH_FAITH] += 2.f * float(std::min(2, v.temples)) + (realm.creed == 4 ? 3.f : 0.f) + (v.kind == K_DAWNKIN ? 3.f : 0.f);
        w[TH_CRAFT] += float(std::min(4, v.houses / 5)) + 1.5f * float(std::min(3, v.mines)) + float(std::min(2, v.forges)) + (v.kind == K_DWARF || v.kind == K_DEEPWRIGHT ? 3.f : 0.f);
        w[TH_LORE] += 2.f * float(std::min(3, v.libraries)) + (realm.creed == 3 ? 3.f : 0.f) + (v.kind == K_MAGI || v.kind == K_ELF ? 2.f : 0.f);
        w[TH_SEA] += 2.f * float(std::min(3, v.docks)) + (v.kind == K_TIDECALLER ? 4.f : 0.f) + (v.kind == K_MOSSBORN ? 2.f : 0.f);
        float total = 0;
        for (float x : w) total += x;
        float roll = rng.uniform() * total;
        int theme = 0;
        for (; theme < TH_COUNT - 1 && roll >= w[theme]; ++theme) roll -= w[theme];
        int idx = 0, n = 0;
        for (int i = 0; i < MOTTOS; ++i)
            if (kMottos[i].theme == theme && i + 1 != v.motto && rng.below(++n) == 0) idx = i;
        v.motto = uint8_t(idx + 1), v.mottoTier = v.tier;
        if (rng.chance(0.5f)) addLog(v.name + " took the motto \"" + kMottos[idx].name + "\"", float(v.x), float(v.y));
    }
    if (v.pop >= 8 && v.inno != (1u << INNOS) - 1) { // devise something new
        float p = 0.008f * (1.f + 0.7f * float(std::min(4, v.libraries)) + float(v.adults) * 0.02f) * (1.f + std::max(0.f, villageMods(v)[MOD_LORE])); // fresh, not the cached v.fx: a saved and loaded world must decide exactly alike
        p *= 1.f + 0.04f * float(__builtin_popcount(realm.techs));
        if (rng.chance(std::min(0.25f, p))) {
            float wt[INNOS];
            float sum = 0;
            for (int i = 0; i < INNOS; ++i) {
                wt[i] = v.inno >> i & 1 ? 0.f : 1.f;
                if (wt[i] > 0 && v.motto && kInnos[i].theme == kMottos[v.motto - 1].theme) wt[i] = 3.f; // the village's character steers what it invents
                sum += wt[i];
            }
            float roll = rng.uniform() * sum;
            int pick = 0;
            for (; pick < INNOS - 1 && roll >= wt[pick]; ++pick) roll -= wt[pick];
            if (wt[pick] > 0) {
                v.inno |= 1u << pick;
                const Creature* inv = nullptr;
                forNear(float(v.x), float(v.y), 8.f, [&](Creature& o) {
                    if (!o.dead && o.village == v.id && isFolk(o.kind) && o.age >= kinds[o.kind].adultAge && (!inv || o.intel > inv->intel)) inv = &o;
                });
                if (rng.chance(0.5f)) addLog((inv ? nameOf(*inv) + " of " + v.name : v.name) + " devised " + kInnos[pick].name + ": " + kInnos[pick].help, float(v.x), float(v.y));
            }
        }
    }
    if (tick % YEAR < 32 && v.inno) { // each year a village trades ideas with the nearest village of its own realm
        Village* near = nullptr;
        float bd = 30.f * 30.f;
        for (Village& u : villages) {
            const float d = float((u.x - v.x) * (u.x - v.x) + (u.y - v.y) * (u.y - v.y));
            if (u.alive && !u.planned && u.id != v.id && u.kingdom == v.kingdom && d < bd) bd = d, near = &u;
        }
        if (near) shareInno(v, *near);
    }
    faithStep(v);
    if (tick % YEAR < 32 && v.pop >= 3) readStep(v); // the yearly reading
    if (rules.handsome && tick % 1200 < 32 && v.bonfires && v.pop >= 3 && v.pop <= 100 && v.food >= 10.f && roomForPeople(3)) { // handsome migrants arrive at the bonfire (wiki: Handsome Migrants)
        int made = 0;
        for (int n = 1 + rng.below(3); n > 0; --n)
            if (Creature* m = spawn(Kind(v.kind), float(v.x) + rng.range(-2.f, 2.f), float(v.y) + rng.range(-2.f, 2.f), true)) m->village = v.id, m->job = J_IDLE, m->dip = uint8_t(std::min(100, m->dip + 15)), m->traits |= TR_CHARISMA, ++made;
        if (made && rng.chance(0.4f)) addLog(std::to_string(made) + " handsome migrant" + (made > 1 ? "s" : "") + " arrived at the bonfire of " + v.name, float(v.x), float(v.y));
    }
    v.fx = villageMods(v); // keep the cached effects current, so a saved and loaded world resumes identically
}

} // namespace dm
