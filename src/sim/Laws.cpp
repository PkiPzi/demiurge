// The rolling events that world laws switch on. Each one is rare, logged, and does nothing while its law is off.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const LawDef kLaws[] = {
    // World
    {"hunger", "World", "Hunger", "Everyone needs food to live.", &Rules::hunger},
    {"aging", "World", "Old age", "Creatures die of old age.", &Rules::aging},
    {"breeding", "World", "Animal babies", "Animals are born and the wild keeps breeding.", &Rules::breeding},
    {"fire", "World", "Fire spreads", "Flames jump from tile to tile.", &Rules::fireSpread},
    {"storms", "World", "Lightning storms", "Rain clouds roam and now and then throw a bolt.", &Rules::storms},
    // Diplomacy
    {"diplomacy", "Diplomacy", "Diplomacy", "Realms talk: alliances, treaties and rebellions only work while this is on. Each creature has a diplomacy skill, and a ruler's decides how their realm fares.", &Rules::diplomacy},
    {"alliances", "Diplomacy", "Alliances", "Neighbours swear to fight each other's wars, and trade.", &Rules::alliances},
    {"war", "Diplomacy", "Wars", "Realms declare war on each other.", &Rules::war},
    {"betrayal", "Diplomacy", "Betrayers", "Allies sometimes stab each other in the back; a skilled ruler is likelier to keep faith.", &Rules::betrayal},
    {"plots", "Diplomacy", "Plots", "Rulers hire assassins against rivals.", &Rules::plots},
    {"rites", "Diplomacy", "Religious rites", "Each year a realm holds a rite shaped by its creed: a feast, a war dance, a healing vigil. At war its faith may turn the rite on the enemy: thorns, a tornado, a flood, lies.", &Rules::rites},
    {"rebellions", "Diplomacy", "Rebellions", "Villages with low loyalty break away. Needs diplomacy.", &Rules::rebellions},
    {"bordertheft", "Diplomacy", "Border theft", "Strong villages creep their borders over weaker neighbours.", &Rules::borderTheft},
    // World and civilisation (Extras.hpp)
    {"handsome", "Civilisation", "Handsome migrants", "Every sixteen months one to three handsome, charming migrants arrive at the bonfire of a village of 100 or fewer.", &Rules::handsome},
    {"angryvillagers", "Diplomacy", "Angry villagers", "When off, soldiers ignore the enemy's civilians and only fight soldiers.", &Rules::angryVillagers},
    {"events", "World", "World events", "Now and then something rises or arrives: bandits, a dragon, a wild mage, a necromancer, snowmen, aliens, demons, moon horrors, madness, a meteorite.", &Rules::events},
    {"ages", "Weather", "World ages", "The world passes through ages: Hope, Sun, Chaos, Despair, Tears, Ash, Wonders, Moon. Each changes the heat, the weather, the harvests and what rises from the earth.", &Rules::ages},
    {"weather", "Weather", "Seasons and weather", "Heat waves, cold snaps, storm fronts and auroras roll in with the seasons; autumn brings a harvest.", &Rules::weather},
    {"hardwinters", "Weather", "Hard winters", "Villages burn wood to keep warm in winter; the unsheltered freeze in the far north.", &Rules::hardWinters},
    {"wildplagues", "Weather", "Outbreaks", "Plagues break out on their own: pox in crowds, fever in swamps, coughs in winter, wasting in famine.", &Rules::wildPlagues},
    {"roads", "Civilisation", "Roads", "Villages link themselves to friendly neighbours with dirt roads, and pave them once they are towns.", &Rules::roads},
    {"citywalls", "Civilisation", "City walls", "Towns in danger and every city ring themselves with stone walls and gates, which sieges can breach.", &Rules::cityWalls},
    {"refugees", "Civilisation", "Refugees", "People flee famine, siege, plague and unrest to a safer village.", &Rules::refugees},
    {"construction", "Civilisation", "Construction", "Buildings go up over time: a scaffold first, then the finished work. Turn off for instant buildings.", &Rules::construction},
    {"marriage", "Civilisation", "Marriage", "Villagers pair off; couples have the children and are seen together.", &Rules::marriage},
    {"mysteries", "Civilisation", "Mysteries", "Now and then something strange happens: lights over the hills, a fallen star, a wandering merchant, a haunted hill, a buried dungeon. Heroes ride out to meet them.", &Rules::mysteries},
    // Civilisation
    {"noosphere", "Civilisation", "Glitched noosphere", "Religions, names and cultures drift off the rails with random changes.", &Rules::noosphere},
    {"terramorph", "Civilisation", "Terramorphing", "Villages slowly turn the land around them into their people's natural biome.", &Rules::terramorph},
    {"settling", "Civilisation", "Kingdom expansion", "Realms send settlers to found new villages.", &Rules::settling},
    {"racewars", "Civilisation", "Angry villagers", "Different peoples fight on sight, whatever their rulers say.", &Rules::raceWars},
    {"civbabies", "Civilisation", "Civ babies", "Children are born in villages.", &Rules::civBabies},
    {"migrants", "Civilisation", "Handsome migrants", "Unreasonably attractive migrants gather at the bonfire of a village whose population has dropped.", &Rules::migrants},
    {"armies", "Civilisation", "Armies", "Realms at war march soldiers on enemy halls.", &Rules::armies},
    // Units
    {"spaghetti", "Units", "Gene spaghetti", "Now and then a newborn is a tangled mess of random traits.", &Rules::geneSpaghetti},
    {"mutantbox", "Units", "Mutant box", "Newborns often come with an extra random trait.", &Rules::mutantBox},
    // Mobs
    {"peaceful", "Mobs", "Peaceful monsters", "Animals and monsters never attack anyone, and never go hungry.", &Rules::peacefulMonsters},
    {"creep", "Mobs", "Forever creep", "Blight stays until a god removes it: rain no longer washes it out.", &Rules::foreverCreep},
    // Spawning
    {"dropofthought", "Spawning", "Drop of thought", "Peoples dropped from the sky float down gently on a cloud of life.", &Rules::dropOfThought},
    {"animalspawn", "Spawning", "Animal spawn", "Animals appear at random across the world.", &Rules::animalSpawn},
    {"clouds", "Spawning", "Clouds of life", "Rain clouds carry pollen, spores and aeroplankton, seeding forests and animals as they drift.", &Rules::cloudsOfLife},
    // Nature
    {"flora", "Nature", "High flora density", "A world packed with trees, plants and fungi.", &Rules::floraDensity},
    {"seeds", "Nature", "Random seeds", "Trees appear at random across fertile ground.", &Rules::randomSeeds},
    {"roots", "Nature", "Roots without borders", "Forests spread over sand, desert, tundra and hills.", &Rules::rootsNoBorders},
    {"entangle", "Nature", "Entanglewood", "Trees slow everyone moving through them.", &Rules::entanglewood},
    {"bark", "Nature", "Bark bites back", "Now and then a felled tree hits back.", &Rules::barkBites},
    // Plants
    {"growth", "Plants", "Plant growth", "Plants grow back and spread.", &Rules::growth},
    {"fastplants", "Plants", "Fast plant growth", "Plants multiply at triple speed.", &Rules::fastPlants},
    {"planticles", "Plants", "Planticles", "Drifting pollen distracts creatures in the woods.", &Rules::planticles},
    {"rootpranks", "Plants", "Root pranks", "Roots occasionally trip creatures walking through forests.", &Rules::rootPranks},
    {"nectarnap", "Plants", "Nectar nap", "Disturbed flowers release sleep-inducing pollen.", &Rules::nectarNap},
    // Fungi
    {"fungi", "Fungi", "Fungi growth", "Mycelium sprouts in the damp and spreads slowly.", &Rules::fungiGrowth},
    {"fastfungi", "Fungi", "Fast fungi growth", "Mycelium spreads three times faster.", &Rules::fastFungi},
    {"shrooms", "Fungi", "Exploding mushrooms", "Now and then a mushroom bursts under whoever walks near it: a small blast that hurts everyone around.", &Rules::explodingShrooms},
    {"minerals", "Nature", "Minerals", "Gold, silver, mythril and adamantine surface in the hills now and then, ready to be mined.", &Rules::minerals},
    {"erosion", "Nature", "Erosion", "Shores crumble: grass, forest and hills beside the water slowly turn to sand.", &Rules::erosion},
    {"treegrowth", "Trees", "Tree growth", "Forests spread slowly into the grass beside them.", &Rules::treeGrowth},
    {"fasttrees", "Trees", "Fast tree growth", "Forests spread five times faster (needs Tree growth).", &Rules::fastTrees},
    {"biomegrowth", "Nature", "Biome growth", "Savanna, jungle, crystal and candy lands creep over the ground around them.", &Rules::biomeGrowth},
    {"biomass", "Fungi", "Biomass overgrowth", "Mycelium tries to overgrow every other biome.", &Rules::biomassOvergrowth},
    // Weather
    {"eternallava", "Weather", "Eternal lava", "Lava never cools into rock.", &Rules::eternalLava},
    {"forevercold", "Weather", "Forever cold", "Snow and frost never melt: it is winter all year.", &Rules::foreverCold},
    // Disasters
    {"disasters", "Disasters", "Natural disasters", "Meteors, quakes, tornadoes, plague and locusts strike at random.", &Rules::disasters},
    {"invasions", "Disasters", "Invasions", "Raiders, hordes and dragons descend on villages from time to time.", &Rules::invasions},
    {"ratking", "Disasters", "Rat king", "A swarm of rats can spark a devastating plague.", &Rules::ratKing},
    {"monoliths", "Disasters", "Monoliths", "Standing stones rise from the earth, then mutate and evolve creatures nearby.", &Rules::monoliths},
    {"restless", "Disasters", "Restless dead", "At night the fallen climb out of their graves.", &Rules::restlessDead},
    {"outlaws", "Civilisation", "Outlaws", "Discontented villagers take to the hills as bandits and raid villages for food. Every village fights them on sight.", &Rules::outlaws},
    {"metamorphosis", "Mobs", "Metamorphosis", "Very old animals in the right place change shape: bears become trolls in the deep forest, turtles harden into golems, crocodiles grow into dragons, fish into sea serpents in the deeps.", &Rules::metamorphosis},
};
const int kLawCount = int(sizeof kLaws / sizeof kLaws[0]);

namespace {
bool isNight(int64_t tick) { const int t = int(tick % 450); return t > 262 && t < 405; } // matches the screen's day and night
}

void World::lawsStep() {
    auto yearly = [&](float perYear) { return rng.chance(perYear / float(YEAR)); };
    if (rules.animalSpawn && yearly(60.f) && cr.size() < 12000) spawnWildAnimal();
    if (rules.invasions && yearly(0.3f)) invade();
    if (rules.ratKing && yearly(0.35f)) ratKing();
    if (rules.monoliths && yearly(0.6f)) raiseMonolith();
    if (rules.restlessDead && isNight(tick) && !graves.empty() && rng.chance(0.004f)) riseDead();
    if (rules.diplomacy && rules.plots && yearly(0.7f)) plot();
    if (rules.metamorphosis) metamorphose();
    if (rules.outlaws && tick % 64 == 0) mintOutlaws();
    if (tick % 60 == 0) monolithsAct();
    natureLaws();
}

// The nature laws that sample a few random tiles every tick (or every few): minerals, erosion, tree and biome growth, exploding mushrooms.
void World::natureLaws() {
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    const int area = std::max(1, W * H / 8000); // sample counts follow the size of the world
    if (rules.minerals && tick % 16 == 0) // deposits surface on bare hills
        for (int n = 0; n < 2 * area; ++n) {
            const int i = rng.below(W * H);
            if (tile[i] == T_HILL && !bld[i] && !ore[i] && !own[i] && rng.chance(0.3f)) {
                const int roll = rng.below(100);
                ore[i] = uint8_t(roll < 55 ? 1 : roll < 85 ? 2 : roll < 97 ? 3 : 4);
            }
        }
    if (rules.erosion && tick % 8 == 0)
        for (int n = 0; n < 24 * area; ++n) {
            const int x = rng.below(W), y = rng.below(H), i = idx(x, y);
            if (!(tile[i] == T_GRASS || tile[i] == T_FOREST || tile[i] == T_HILL) || bld[i] || own[i]) continue;
            bool wet = false;
            for (int d = 0; d < 4; ++d) wet |= in(x + DX[d], y + DY[d]) && tile[idx(x + DX[d], y + DY[d])] <= T_WATER;
            if (wet && rng.chance(0.08f)) tile[i] = T_SAND, veg[i] = 0, elev[i] = uint8_t(kTiles[T_SAND].elev);
        }
    if (rules.treeGrowth)
        for (int n = 0; n < 6 * area; ++n) {
            const int x = rng.below(W), y = rng.below(H), i = idx(x, y);
            if (tile[i] != T_FOREST) continue;
            const int d = rng.below(4), nx = x + DX[d], ny = y + DY[d];
            if (!in(nx, ny)) continue;
            const int ni = idx(nx, ny);
            if (tile[ni] == T_GRASS && veg[ni] > 80 && !bld[ni] && !own[ni] && rng.chance(rules.fastTrees ? 0.2f : 0.04f)) tile[ni] = T_FOREST, veg[ni] = 60;
        }
    if (rules.biomeGrowth && tick % 8 == 0)
        for (int n = 0; n < 4 * area; ++n) {
            const int x = rng.below(W), y = rng.below(H), i = idx(x, y);
            if (!biome[i]) continue;
            const int d = rng.below(4), nx = x + DX[d], ny = y + DY[d];
            if (!in(nx, ny)) continue;
            const int ni = idx(nx, ny);
            if (!biome[ni] && (tile[ni] == T_GRASS || tile[ni] == T_FOREST || tile[ni] == T_SAND || tile[ni] == T_HILL) && !bld[ni] && !own[ni] && rng.chance(0.2f)) biome[ni] = biome[i];
        }
    if (rules.explodingShrooms && tick % 16 == 0 && !cr.empty())
        for (int n = 0; n < 40; ++n) {
            Creature& c = cr[size_t(rng.below(int(cr.size())))];
            if (c.dead || !in(int(c.x), int(c.y)) || tile[idx(int(c.x), int(c.y))] != T_FUNGUS || !rng.chance(0.06f)) continue;
            addFx(FX_BLAST, c.x, c.y, 1.6f);
            hurt(c, 22.f);
            forNear(c.x, c.y, 2.2f, [&](Creature& o) { if (&o != &c && !o.dead) hurt(o, 12.f); });
        }
}

void World::spawnWildAnimal() {
    for (int tries = 0; tries < 24; ++tries) {
        const int x = rng.below(W), y = rng.below(H), i = idx(x, y);
        Kind kind;
        if (tile[i] == T_DEEP || tile[i] == T_WATER) kind = K_FISH;
        else {
            const int r = rng.below(100);
            kind = r < 38 ? K_RABBIT : r < 62 ? K_DEER : r < 78 ? K_BOAR : r < 90 ? K_WOLF : K_BEAR;
        }
        if (own[i] == 0 && spawn(kind, float(x) + 0.5f, float(y) + 0.5f)) return;
    }
}

void World::invade() {
    std::vector<const Village*> homes;
    for (auto& v : villages)
        if (v.alive && !v.planned && v.pop >= 6) homes.push_back(&v);
    if (homes.empty()) return;
    const Village& v = *homes[size_t(rng.below(int(homes.size())))];
    const int r = rng.below(100);
    const Kind kind = r < 42 ? K_TROLL : r < 84 ? K_UNDEAD : K_DRAGON;
    const int count = kind == K_DRAGON ? 1 : 3 + rng.below(4);
    int placed = 0;
    for (int tries = 0; tries < 80 && placed < count; ++tries) {
        const float a = rng.range(0.f, 6.2831853f), d = rng.range(20.f, 30.f);
        if (spawn(kind, float(v.x) + std::cos(a) * d, float(v.y) + std::sin(a) * d)) ++placed;
    }
    if (placed)
        addLog(std::string(kind == K_TROLL ? "A troll war-band" : kind == K_UNDEAD ? "A shambling horde" : "A dragon") + " descends on " + v.name, float(v.x), float(v.y));
}

void World::ratKing() {
    std::vector<const Village*> homes;
    for (auto& v : villages)
        if (v.alive && !v.planned && v.pop >= 8) homes.push_back(&v);
    if (homes.empty()) return;
    const Village& v = *homes[size_t(rng.below(int(homes.size())))];
    power(P_PLAGUE, v.x, v.y, 8);
    addFx(FX_DUST, float(v.x), float(v.y), 5.f);
    for (int k = 0, n = 0; k < 40 && n < 14; ++k) // the swarm itself: vermin (no rat kind yet, so raccoons stand in) pour out of the granaries
        n += spawn(K_RACCOON, float(v.x) + rng.range(-5.f, 5.f), float(v.y) + rng.range(-5.f, 5.f)) != nullptr;
    addLog("A rat king's swarm spread plague through " + v.name, float(v.x), float(v.y));
}

void World::raiseMonolith() {
    if (!monolithsKnown_) {
        monoliths_.clear();
        for (int i = 0; i < W * H; ++i)
            if (bld[i] == B_MONOLITH) monoliths_.push_back(i);
        monolithsKnown_ = true;
    }
    if (monoliths_.size() >= 6) return;
    for (int tries = 0; tries < 60; ++tries) {
        const int x = rng.below(W), y = rng.below(H), i = idx(x, y);
        const Tile t = Tile(tile[i]);
        if (own[i] || bld[i] || !(t == T_GRASS || t == T_HILL || t == T_TUNDRA || t == T_DESERT || t == T_SAND)) continue;
        bld[i] = B_MONOLITH, monoliths_.push_back(i);
        addFx(FX_BLAST, float(x), float(y), 2.f);
        addLog("A monolith rose from the earth", float(x), float(y));
        return;
    }
}

// Monoliths hum: now and then one rewrites a nearby creature, with a trait, or, rarely, a whole new form.
void World::monolithsAct() {
    if (!monolithsKnown_) {
        monoliths_.clear();
        for (int i = 0; i < W * H; ++i)
            if (bld[i] == B_MONOLITH) monoliths_.push_back(i);
        monolithsKnown_ = true;
    }
    if (!rules.monoliths) return;
    std::erase_if(monoliths_, [&](int i) { return bld[i] != B_MONOLITH; });
    const bool month = (tick % YEAR) * 12 / YEAR == 3; // the month of the Monolith (April): it pulses red, stuns, pushes back and evolves up to three at a time (wiki)
    for (int i : monoliths_) {
        if (!rng.chance(month ? 0.6f : 0.18f)) continue;
        const float mx = float(i % W) + 0.5f, my = float(i / W) + 0.5f;
        Creature* pick = nullptr;
        int seen = 0;
        const float reach = month ? 10.f : 6.f;
        forNear(mx, my, reach, [&](Creature& c) {
            if (c.dead || std::hypot(c.x - mx, c.y - my) > reach || (c.traits & TR_MADPROOF)) return; // the Pure (strong minded, or uplifted) are beyond its pulse
            if (month && std::hypot(c.x - mx, c.y - my) < 5.f && c.st[ST_STUN] == 0) { // the red pulse shoves everything near away and stuns it
                const float d = std::max(0.5f, std::hypot(c.x - mx, c.y - my)), nx = c.x + (c.x - mx) / d * 2.f, ny = c.y + (c.y - my) / d * 2.f;
                if (passable(kinds[c.kind], nx, ny)) c.x = c.tx = nx, c.y = c.ty = ny;
                c.st[ST_STUN] = 40;
            }
            if (rng.below(++seen) == 0) pick = &c;
        });
        addFx(FX_BLAST, mx, my, month ? 6.f : 3.f);
        if (!pick) continue;
        if (month && rng.chance(0.2f) && uplift(*pick)) continue; // the April pulse may raise an animal's mind (Repro.cpp)
        if (rng.chance(month ? 0.5f : 0.05f) && !isFolk(pick->kind) && !kinds[pick->kind].aquatic && pick->kind != K_DRAGON && pick->kind != K_GOLEM) { // evolution
            static const Kind forms[] = {K_DEER, K_WOLF, K_BEAR, K_BOAR, K_TROLL};
            pick->kind = forms[rng.below(5)], pick->hp = maxHp(*pick);
            addLog(std::string("A monolith's glow evolved a creature into a ") + kinds[pick->kind].name, mx, my);
        } else
            pick->traits = addTraits(pick->traits, randomTrait(rng));
        addFx(FX_SPARK, pick->x, pick->y, 1.5f);
    }
}

// Sample a few creatures each tick; an animal near the end of its life, standing in the right terrain, may change into something stranger.
void World::metamorphose() {
    struct Morph { Kind from, to; float ageFrac; Tile tile; float chance; int cap; const char* what; };
    static const Morph kMorph[] = {
        {K_BEAR, K_TROLL, 0.55f, T_FOREST, 0.004f, 40, "An old bear twisted into a troll"},
        {K_TURTLE, K_GOLEM, 0.35f, T_SWAMP, 0.003f, 25, "An ancient turtle hardened into a golem"},
        {K_CROC, K_DRAGON, 0.5f, T_SWAMP, 0.004f, 6, "A crocodile unfurled wings and became a dragon"},
        {K_FISH, K_SERPENT, 0.8f, T_DEEP, 0.0006f, 12, "A fish of the deeps grew into a sea serpent"},
    };
    if (cr.empty()) return;
    for (int n = 0; n < 4; ++n) {
        Creature& c = cr[size_t(rng.below(int(cr.size())))];
        if (c.dead || c.frozen) continue;
        for (const Morph& m : kMorph) {
            if (c.kind != m.from || c.age < kinds[m.from].maxAge * m.ageFrac || at(c.x, c.y) != m.tile) continue;
            if (pop[m.to] >= m.cap || !rng.chance(m.chance)) break;
            --pop[m.from], ++pop[m.to];
            c.kind = m.to, c.sub = 0, c.age = kinds[m.to].adultAge, c.hp = maxHp(c), c.food = 0.7f, c.sick = 0;
            addFx(FX_SPARK, c.x, c.y, 2.f);
            addLog(m.what, c.x, c.y);
            break;
        }
    }
}

// Unhappy or hungry villages lose the odd adult to banditry. Outlaws are tracked by the ST_OUTLAW status (it lasts about forty years).
void World::mintOutlaws() {
    for (auto& v : villages) {
        if (!v.alive || v.planned || v.pop < 8 || !(v.loyalty < 45.f || v.food < float(v.pop))) continue;
        if (!rng.chance(0.5f * 64.f / float(YEAR))) continue;
        Creature* pick = nullptr;
        int seen = 0;
        for (auto& o : cr)
            if (!o.dead && o.village == v.id && o.age >= kinds[o.kind].adultAge && o.job != J_SOLDIER && !o.relic && !o.calling && !has(o, TR_GENTLE | TR_PACIFIST) && rng.below(++seen) == 0) pick = &o;
        if (!pick) continue;
        pick->village = 0, pick->follow = 0, pick->job = J_IDLE, pick->carry = C_NONE, pick->st[ST_OUTLAW] = 60000;
        addLog(nameOf(*pick) + " left " + v.name + " to live as an outlaw", pick->x, pick->y);
        if (pop[K_BANDITLORD] < 3 && rng.chance(0.06f)) { // now and then the outlaw becomes a lord with a gang (Beasts.cpp)
            pick->kind = K_BANDITLORD, pick->hp = maxHp(*pick), pick->fam = 0, pick->relic = 0, pick->st[ST_OUTLAW] = 0;
            addLog("An outlaw rose to lead a gang of bandits", pick->x, pick->y);
        }
    }
}

const char* const kPlotNames[PL_COUNT] = {"Alliance", "War", "Peace talks", "Break pact", "Rebellion", "New culture", "Cultural divide", "New language", "New book", "Alliance bond"};

bool World::startPlot(PlotType type, uint16_t kingdom, uint16_t target) {
    Kingdom& k = kingdoms[kingdom - 1];
    if (!k.king) return false;
    for (const Plot& p : plots)
        if (p.kingdom == kingdom && (p.type == type || type == PL_PEACE) && p.target == target) return false; // already in the works
    Plot p;
    p.type = type, p.kingdom = kingdom, p.target = target, p.plotter = k.king, p.start = tick;
    plots.push_back(p);
    const std::string& other = kingdoms[target - 1].name;
    addLog(k.kingName + " of " + k.name + (type == PL_ALLIANCE ? " plots an alliance with " : type == PL_WAR ? " plots war on " : type == PL_BREAK ? " plots to break its pact with " : " seeks peace talks with ") + other, 0, 0);
    return true;
}

void World::plotsStep() {
    for (size_t i = plots.size(); i-- > 0;) {
        Plot& p = plots[i];
        if (p.type >= PL_REBEL) { // W1: village plots and alliance records (CivW1.cpp)
            if (plotW1(p)) plots.erase(plots.begin() + long(i));
            continue;
        }
        Kingdom& k = kingdoms[p.kingdom - 1];
        Kingdom& o = kingdoms[p.target - 1];
        const bool war = atWar(k.id, o.id);
        const bool fails = (p.type == PL_BREAK && !allied(k.id, o.id)) || !k.alive || !o.alive || !k.king || k.king != p.plotter || (p.type == PL_PEACE ? !war : p.type == PL_BREAK ? war : war) || (p.type == PL_ALLIANCE && (allied(k.id, o.id) || k.allies.size() >= 2 || o.allies.size() >= 2));
        if (fails) {
            plots.erase(plots.begin() + long(i));
            continue;
        }
        p.progress += 6.f + float(k.dip) / 20.f - (p.type == PL_BREAK ? 1.2f * float(std::max(1, pactLevel(k.id, o.id)) - 1) : 0.f); // a silver-tongued ruler plots faster; a long-standing pact is harder to break
        if (p.progress < 60.f) continue;
        const std::string a = k.name, b = o.name;
        if (p.type == PL_BREAK) setAlly(k.id, o.id, false), addLog(a + " broke " + pactName(k.id, o.id) + " with " + b + ", as plotted", 0, 0);
        else if (p.type == PL_ALLIANCE) setAlly(k.id, o.id, true), addLog(a + " and " + b + " swore " + pactName(k.id, o.id) + ", long in the making", 0, 0);
        else if (p.type == PL_WAR) {
            setWar(k.id, o.id, true);
            addLog(a + " declared war on " + b + ", as plotted", 0, 0);
            for (int side = 0; side < 2; ++side) { // each side's allies are pulled in
                const uint16_t x = side ? o.id : k.id, y = side ? k.id : o.id;
                for (uint16_t ally : std::vector<uint16_t>(kingdoms[x - 1].allies))
                    if (ally != y && !allied(ally, y) && !atWar(ally, y)) setWar(ally, y, true);
            }
        } else if (forcedWar(k.id, o.id)) {
            addLog("Peace talks between " + a + " and " + b + " failed: the war was forced on them", 0, 0);
        } else {
            setWar(k.id, o.id, false);
            addLog("Peace talks between " + a + " and " + b + " ended their war", 0, 0);
        }
        plots.erase(plots.begin() + long(i));
    }
    if (!rules.diplomacy || !rules.plots) return;
    { // Destroy Alliance (wiki): the strongest or second strongest realm in a pact may plot to break it
        uint16_t first = 0, second = 0;
        for (const Kingdom& q : kingdoms) {
            if (!q.alive) continue;
            if (!first || strength(q.id) > strength(first)) second = first, first = q.id;
            else if (!second || strength(q.id) > strength(second)) second = q.id;
        }
        for (uint16_t id : {first, second})
            if (id && kingdoms[id - 1].king && !kingdoms[id - 1].allies.empty() && kingdoms[id - 1].wars.empty() && rng.chance(0.02f / float(std::max(1, pactLevel(id, kingdoms[id - 1].allies.front())))))
                startPlot(PL_BREAK, id, kingdoms[id - 1].allies[size_t(rng.below(int(kingdoms[id - 1].allies.size())))]);
    }
    villagePlotsW1();
    for (auto& k : kingdoms) { // wars that have dragged on turn rulers toward the table
        if (!k.alive || !k.king) continue;
        for (uint16_t o : k.wars)
            if (const War* w = activeWar(k.id, o))
                if (tick - w->start > 2 * YEAR && rng.chance(0.3f)) startPlot(PL_PEACE, k.id, o);
    }
}

void World::riseDead() {
    const size_t gi = size_t(rng.below(int(graves.size())));
    const Grave g = graves[gi];
    graves.erase(graves.begin() + long(gi));
    Creature z{};
    z.id = nextId++, z.kind = K_UNDEAD, z.hp = kinds[K_UNDEAD].maxHp, z.food = 0.7f, z.dip = 30;
    z.x = z.tx = g.x, z.y = z.ty = g.y;
    born_.push_back(z);
    addFx(FX_DUST, g.x, g.y, 1.5f);
    if (rng.chance(0.2f)) addLog("The restless dead climbed from their graves", g.x, g.y);
}

// Rulers scheme: a sharp tongue and a dagger. The victim's realm names a new ruler at the next half-year.
bool World::realmsConnected(uint16_t a, uint16_t b) const {
    for (const Village& u : villages) {
        if (!u.alive || u.planned || u.kingdom != a) continue;
        for (const Village& v : villages)
            if (v.alive && !v.planned && v.kingdom == b && u.d(v.x, v.y) != 0xFFFF) return true;
    }
    return false;
}

void World::plot() {
    std::vector<Kingdom*> alive;
    for (auto& k : kingdoms)
        if (k.alive && k.king) alive.push_back(&k);
    if (alive.size() < 2) return;
    Kingdom& plotter = *alive[size_t(rng.below(int(alive.size())))];
    Kingdom* victim = nullptr;
    for (uint16_t o : plotter.wars) victim = &kingdoms[o - 1]; // an enemy first
    if (!victim || !victim->alive || !victim->king) {
        victim = alive[size_t(rng.below(int(alive.size())))];
        if (victim == &plotter || !realmsConnected(plotter.id, victim->id)) return; // no reaching across a great wall
    }
    if (!rng.chance(0.35f + 0.4f * (1.f - float(victim->dip) / 100.f))) return; // a skilled diplomat sees it coming
    for (auto& c : cr)
        if (c.id == victim->king && !c.dead) {
            c.dead = true;
            addLog("Assassins of " + plotter.name + " murdered " + victim->kingName + " of " + victim->name, c.x, c.y);
            if (!atWar(plotter.id, victim->id) && rng.chance(0.5f)) setWar(plotter.id, victim->id, true);
            return;
        }
}

// Strong villages take land from weaker neighbours of other realms.
void World::stealBorders() {
    for (auto& a : villages) {
        if (!a.alive || a.planned) continue;
        for (auto& b : villages) {
            if (!b.alive || b.planned || b.kingdom == a.kingdom || allied(a.kingdom, b.kingdom)) continue;
            const float d2 = float((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
            if (d2 > 20.f * 20.f || float(a.pop) < float(b.pop) * 1.15f + 2.f || a.d(b.x, b.y) == 0xFFFF) continue;
            int taken = 0;
            const bool expand = a.kingdom && (kingdoms[a.kingdom - 1].customs & CU_EXPAND); // the Expansionists custom: this realm pushes its borders harder
            for (int n = 0; n < (expand ? 110 : 60); ++n) {
                const int x = a.x + rng.below(17) - 8, y = a.y + rng.below(17) - 8;
                if (!in(x, y)) continue;
                const int i = idx(x, y);
                const float da = float((x - a.x) * (x - a.x) + (y - a.y) * (y - a.y)), db = float((x - b.x) * (x - b.x) + (y - b.y) * (y - b.y));
                if (own[i] == b.id && !bld[i] && da < db) own[i] = a.id, ++taken;
            }
            if (taken >= 4 && rng.chance(0.15f))
                addLog(kingdoms[a.kingdom - 1].name + " crept its borders over " + b.name, float(b.x), float(b.y));
        }
    }
}

// A realm's yearly rite, shaped by its creed.
void World::holdRite(Kingdom& k) {
    static const char* names[CREEDS] = {"harvest feast", "war dance", "blessing of the fleet", "festival of lore", "healing vigil"};
    Village* seat = nullptr;
    for (auto& v : villages)
        if (v.alive && !v.planned && v.kingdom == k.id) {
            seat = seat ? seat : &v;
            if (k.creed == 0) v.food += float(v.pop) * 1.5f;
            if (k.creed == 2) v.food += 6.f + 12.f * float(v.docks);
        }
    if (!seat) return;
    if (k.creed == 3) k.lore += 100.f + float(k.pop);
    for (auto& c : cr)
        if (!c.dead && isFolk(c.kind) && kingdomOf(c) == k.id) c.st[ST_INSPIRED] = 900, c.joy = uint8_t(std::min(100, c.joy + 12)); // a rite lifts everyone's spirits
    if (k.creed == 1 || k.creed == 4)
        for (auto& c : cr)
            if (!c.dead && isFolk(c.kind) && kingdomOf(c) == k.id) {
                c.hp = std::min(maxHp(c), c.hp + maxHp(c) * (k.creed == 1 ? 0.4f : 0.25f)), c.st[k.creed == 1 ? ST_RAGE : ST_SHIELD] = 900;
                if (k.creed == 4) c.sick = c.mad = 0;
            }
    addFx(FX_SPARK, float(seat->x), float(seat->y), 4.f);
    addLog(k.name + " held its " + names[k.creed % CREEDS], float(seat->x), float(seat->y));
    // Wrathful rites: at war, the faith turns its rite on the enemy's nearest village.
    if (k.wars.empty() || !rng.chance(0.6f)) return;
    Village* mark = nullptr;
    float best = 1e9f;
    for (auto& u : villages)
        if (u.alive && !u.planned && atWar(k.id, u.kingdom)) {
            const float d = float((u.x - seat->x) * (u.x - seat->x) + (u.y - seat->y) * (u.y - seat->y));
            if (d < best) best = d, mark = &u;
        }
    if (!mark) return;
    const float mx = float(mark->x), my = float(mark->y);
    switch (k.creed) {
        case 0: // thorns and tangles slow every soldier in the village
            forNear(mx, my, 10.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && atWar(k.id, kingdomOf(o))) o.st[ST_CURSE] = 900; });
            addLog(k.name + " called the Rite of Thorns on " + mark->name, mx, my);
            break;
        case 1: power(P_TORNADO, mark->x, mark->y, 4), addLog(k.name + " summoned a tornado over " + mark->name, mx, my); break;
        case 2: power(P_FLOOD, mark->x, mark->y, 6), addLog(k.name + " called the Rite of Floods on " + mark->name, mx, my); break;
        case 3: // lies spread through the streets
            mark->loyalty = std::max(0.f, mark->loyalty - 30.f);
            addLog(k.name + " whispered the Rite of Dissent into " + mark->name, mx, my);
            if (rules.rebellions && !isCapital(*mark) && mark->loyalty <= 8.f && rng.chance(0.5f)) { // an inflicted rebellion (wiki: Lies): the village turns on its own realm
                const uint16_t old = mark->kingdom;
                const std::string vn = mark->name;
                if (Kingdom* nk = secede(*mark, 0)) setWar(old, nk->id, true, WT_REBELLION), marchingOrders(), addLog("Lies sown by " + k.name + " turned " + vn + " against " + kingdoms[old - 1].name, mx, my);
            }
            break;
        default: // mercy mends its own
            for (auto& o : cr)
                if (!o.dead && isFolk(o.kind) && kingdomOf(o) == k.id) o.hp = std::min(maxHp(o), o.hp + maxHp(o) * 0.6f), o.sick = 0;
            addLog(k.name + " held the Rite of Mending for its wounded", float(seat->x), float(seat->y));
            break;
    }
}

// Ideas run loose: a realm's faith drifts, and its villages' names drift with its tongue.
void World::noosphereDrift(Kingdom& k) {
    if (rng.chance(0.08f)) {
        const uint8_t old = k.creed;
        k.creed = uint8_t((old + 1 + rng.below(CREEDS - 1)) % CREEDS);
        addLog(k.name + " drifted from the " + kCreedNames[old] + " to the " + kCreedNames[k.creed], 0, 0);
    }
    if (rng.chance(0.05f))
        for (auto& v : villages)
            if (v.alive && !v.planned && v.kingdom == k.id && rng.chance(0.3f)) {
                const std::string old = v.name;
                v.name = makeName(v.kind);
                addLog(old + " came to be called " + v.name, float(v.x), float(v.y));
                break;
            }
}

} // namespace dm
