#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#include "core/Random.hpp"
#include "sim/Adventure.hpp"
#include "sim/Arcane.hpp"
#include "sim/CreatureTraits.hpp"
#include "sim/TechTree.hpp"
#include "sim/Extras.hpp"
#include "sim/Gear.hpp"
#include "sim/Skyline.hpp"
#include "sim/Traits.hpp"

namespace dm {

constexpr int YEAR = 900; // ticks per year; 1x speed runs 30 ticks a second

enum Tile : uint8_t { T_DEEP, T_WATER, T_SAND, T_GRASS, T_FOREST, T_HILL, T_MOUNTAIN, T_SNOW, T_LAVA, T_ASH, T_TUNDRA, T_SWAMP, T_DESERT, T_GLOW, T_BLIGHT, T_FUNGUS, T_WALL, T_COUNT };
struct TileDef {
    const char* name;
    uint8_t r, g, b;
    uint8_t elev; // height a painted tile gets
    float burn;   // chance weight of catching fire, 0 = never
};
extern const TileDef kTiles[T_COUNT];

enum Kind : uint8_t { K_RABBIT, K_DEER, K_WOLF, K_BEAR, K_FISH, K_DRAGON, K_UNDEAD, K_BOAR, K_SERPENT, K_TROLL, K_GOLEM, K_FOX, K_FROG, K_SNAKE, K_TURTLE, K_PENGUIN, K_CRAB, K_BUTTERFLY, K_SHEEP, K_CHICKEN, K_CAT, K_CROC, K_RACCOON, K_SEAL, K_OSTRICH, K_CRABZILLA, K_HYENA, K_BEE, K_UFO, K_NECROMANCER, K_SNOWMAN, K_EVILMAGE, K_WHITEMAGE, K_PLAGUEDOCTOR, K_ANT, K_ANTSOLDIER, K_BROODMASS, K_MUTANT, K_ACIDBLOB, K_DRAGONEGG, K_DRAKE, K_LEVIATHAN, K_APE, K_BANDITLORD, K_FIREEL, K_STORMEL, K_SPECTRE,
    K_MIMIC, K_DUNEWYRM, K_NIMBUS, K_LODESTONE, K_FROSTWYRM, K_ROOTWALKER, K_BLASTBEETLE, K_LEECH, // the menagerie (Menagerie.cpp); at most 8 kinds fit under 64
    K_HUMAN, K_MOSSBORN, K_CINDERFOLK, K_DEEPWRIGHT, K_DAWNKIN, K_TIDECALLER, K_FROSTBORN, K_SANDSTRIDER, K_ELF, K_DWARF, K_ORC, K_MAGI,
    K_PONDKIN, K_WHISKERKIN, K_PLUMEFOLK, K_COUNT }; // the last three are animals that awoke to a mind (frog, cat, fowl): Repro.cpp awaken()
// The key of each people, lower-case: sprite and building names (b_house_<key>) are built from it.
inline const char* peopleKey(int kind) {
    static const char* const keys[] = {"human", "mossborn", "cinderfolk", "deepwright", "dawnkin", "tidecaller", "frostborn", "sandstrider", "elf", "dwarf", "orc", "magi", "pondkin", "whiskerkin", "plumefolk"};
    const int i = kind - K_HUMAN;
    return keys[i < 0 ? 0 : i > 14 ? 14 : i];
}
using KMask = unsigned __int128; // one bit per Kind: 128 bits, so there is room for more than 64 kinds
constexpr KMask FOLK_MASK = ((KMask(1) << (K_COUNT - K_HUMAN)) - 1) << K_HUMAN; // one bit per people, for hunters' prey lists
enum Diet : uint8_t { D_GRAZER, D_PREDATOR, D_OMNIVORE, D_NONE, D_FOLK };
enum Bld : uint8_t { B_NONE, B_HALL, B_HOUSE, B_FARM, B_RUIN, B_MILL, B_TOWER, B_DOCK, B_MINE, B_WONDER, B_MONOLITH, B_LIBRARY, B_STATUE, B_TEMPLE, B_BARRACKS, B_MARKET, B_WELL, B_DUMMY, B_STOCKPILE, B_BONFIRE, B_SPIRE, B_BATTERY, B_LAB, B_POWER, B_RADAR, B_WRECK, B_CIRCLE, B_FORGE, B_ARCHIVE, B_SHRINE, B_SCAFFOLD, B_COUNT };
enum BldWild : uint8_t { B_MOUND1 = 40, B_MOUND2, B_MOUND3, B_NEST, B_RUBBLE, B_GARDEN, B_FOUNTAIN, B_LAMP }; // ant mound in three stages, a dragon's nest (Beasts.cpp), and rubble: a ruin collapsed past mending, cleared by villagers (Civ.cpp); a separate block so other building ids can keep appending above
// Methods: what a realm learns by reaching level 4 or 5 in a school (wiki: culture knowledge at a high level, such as Offensive Strategy, Way of Life, Ancestors
// Knowledge). Derived from the levels, so nothing is saved. Effects live where they bite (dmgMul, defMul, lifespan, births, village room, the army step).
enum Method : uint8_t { M_COMBINED, M_AUTOMATION, M_ANCESTRAL, M_LONGEVITY, M_PHASE, M_SYMBIOSIS, M_COUNT };
struct MethodDef { const char* name; uint8_t school, level; const char* help; }; // school: 0 technology, 1 sorcery, 2 alien
extern const MethodDef kMethods[M_COUNT];
enum Job : uint8_t { J_IDLE, J_FOOD, J_WOOD, J_STONE, J_HOME, J_SOLDIER, J_CRAFT };
enum Carry : uint8_t { C_NONE, C_FOOD, C_WOOD, C_STONE };
struct KindDef {
    const char* name;
    uint8_t r, g, b;
    float size;      // draw radius in tiles
    float speed;     // tiles per tick
    float maxHp;
    float maxAge;    // years
    float adultAge;  // years
    float attack;    // damage per bite
    Diet diet;
    bool aquatic;
    float sight;     // tiles
    float metab;     // food lost per tick (food is 0..1)
    int breedCool;   // ticks between litters
    int crowd;       // stops breeding when this many of its kind are near
    KMask prey;      // bit per Kind it hunts
    float meat;      // food a hunter gets from eating it
    bool flying = false; // crosses any terrain
};
extern const KindDef kKinds[K_COUNT];

// Temporary conditions, each a countdown in ticks on the creature.
enum Status : uint8_t { ST_BURN, ST_POISON, ST_SHIELD, ST_RAGE, ST_INSPIRED, ST_ENCHANT, ST_CURSE, ST_SLEEP, ST_STUN, ST_OUTLAW, ST_SILENCE, ST_SPELLREC, ST_ACTREC, ST_FROZEN, ST_STARVE, ST_LOVE, ST_FESTIVE, ST_DREAM, ST_NIGHTMARE, ST_CONFUSED, ST_TANTRUM, ST_PREGNANT, ST_SOUL, ST_CAFF, ST_POSSESSED, ST_FOLLOWER, ST_SING, ST_SURPRISED, ST_ONGUARD,
    ST_RALLIED, ST_SCHEMING, ST_AFTERGLOW, ST_BUDDING, ST_SUSPICIOUS, ST_PAIDTAX, ST_CREEPED, ST_BOUNTY, ST_SPY, ST_CAPTIVE, ST_W6A, ST_W6B, // reserved: two statuses per parallel worker, to be renamed by whoever uses them
    ST_COUNT };
extern const char* const kStatusNames[ST_COUNT];
extern const char* const kStatusHelp[ST_COUNT];
// How each kind reproduces (Repro.cpp, kRepro): the default is two parents of one kind close together.
enum ReproMode : uint8_t { RM_SEXUAL, RM_PARTHENO, RM_EGG, RM_BUD, RM_FISSION, RM_SPORE, RM_VEGE, RM_COUNT };
ReproMode reproModeOf(int kind);
extern const char* const kReproNames[RM_COUNT];
extern const char* const kReproHelp[RM_COUNT];

enum WarType : uint8_t { WT_CONQUEST, WT_SPITE, WT_REBELLION, WT_DIVINE, WT_BETRAYAL, WT_COUNT }; // why a war began; Spite and Divine wars are forced and no peace talks can end them
extern const char* const kWarTypeNames[WT_COUNT];
struct War { // a war between two realms, kept for the record
    uint8_t type = WT_CONQUEST;
    uint16_t a = 0, b = 0;
    int64_t start = 0, end = -1; // end = -1 while it rages
    int lossA = 0, lossB = 0;    // people each side has lost
    std::string name;
    int takenA = 0, takenB = 0;  // villages each side has captured (W5: war score)
    int jailA = 0, jailB = 0;    // prisoners each side has taken
    uint8_t outcome = 0;         // WarOutcome: how it ended
};
enum WarOutcome : uint8_t { WO_RAGING, WO_ATTACKERS, WO_DEFENDERS, WO_PEACE, WO_COUNT }; // the wiki's three ways a war ends: the attacker wins, the defender wins, or a white peace
extern const char* const kWarOutcomeNames[WO_COUNT];
struct Family { // a bloodline; with enough living members it becomes a clan
    std::string name;
    uint8_t kind = 0;
    int members = 0;
    bool clan = false;
    uint32_t traits = 0; // ClanTrait bits (Traits.cpp): rolled when the family becomes a clan, or set by the god
    uint32_t chief = 0;  // creature id of the clan chief (0 = none); chosen yearly by the realm's succession customs
    uint16_t seat = 0;   // village the chief lives in: the clan's village-wide traits work there
};
struct Lineage { // who a villager's parents were; only people born in villages have one (founders and settlers' children of founders start the tree)
    uint32_t id, mother, father;
    uint16_t cult;
};
// Plots (from the wiki): realms scheme in secret before they act. With the plots law on, alliances, wars and peace talks are plots that
// take a few years to ripen; a ruler's diplomacy speeds them, and they fail if circumstances change.
// Village plots (W1, CivW1.cpp): a village leader's secret scheme, with the plotter's creature id in `plotter` and kingdom = target = the leader's realm. PL_PACT is not a scheme but
// the record of an alliance (start = when it was sworn; the bond's level grows with its years); keeping it here saves it with the world.
enum PlotType : uint8_t { PL_ALLIANCE, PL_WAR, PL_PEACE, PL_BREAK, PL_REBEL, PL_CULTURE, PL_DIVIDE, PL_LANG, PL_BOOK, PL_PACT, PL_COUNT }; // PL_BREAK: a strong realm plots to break its own alliance
extern const char* const kPlotNames[PL_COUNT];
struct Plot {
    uint8_t type = 0;
    uint16_t kingdom = 0, target = 0; // the plotting realm and the realm it plots against (or with)
    uint32_t plotter = 0;             // creature id of the ruler behind it
    float progress = 0;               // 0..60
    int64_t start = 0;
};
// Faiths grant their followers blessings (traits); a holy day each year the faith casts them, and temples and shrines spread the faith to neighbours.
struct Religion { // a faith: a named expression of one of the creeds
    std::string name;
    uint8_t creed = 0;
    int followers = 0; // people in villages that follow it
    uint32_t traits = 0; // FaithTrait bits
    uint8_t holy = 0;    // the season (0-3) of its holy day
    uint16_t parent = 0;          // 1-based faith it split from, 0 = original
};

// Cultures: a people's ways, apart from the realm. A culture has a language (syllables that name its villages and the people born into it, drifting over
// the years), culture traits, and a yearly festival. It spreads between neighbouring villages (bonfires and temples carry it); two cultures in one realm chafe.
extern const char* const kSeasonNames[4];
extern const char* const kFestivalNames[4];
struct Tongue { char syl[10][6]; }; // ten lower-case syllables
struct Culture {
    std::string name;
    uint8_t kind = 0;            // the people it belongs to
    uint64_t traits = 0;         // CultureTrait bits (2-4 at the start; the god may add more)
    uint8_t festSeason = 0;      // season (0 spring .. 3 winter) of its festival
    uint8_t lang = 0;            // index into kLangs (Lang.cpp): the quality of its language
    uint16_t parent = 0;         // 1-based culture it branched from
    int64_t founded = 0;
    std::vector<Tongue> eras;    // the language, one entry per drift; a person's name uses the era they were born in
    std::vector<uint32_t> eraFrom; // creature id at which each era began
    int villages = 0, people = 0;  // recounted every year, saved only for the window
};
// Books: written in libraries, with a topic that gives the village (and its realm) a bonus while shelved; copies travel with caravans; fire and war lose them.
enum BookTopic : uint8_t { BKT_FARMING, BKT_WAR, BKT_MEDICINE, BKT_SEA, BKT_TECH, BKT_ARCANE, BKT_HISTORY, BKT_FAITH, BKT_COUNT };
enum BookState : uint8_t { BS_SHELVED, BS_CARRIED, BS_LOST, BS_BURNED };
extern const char* const kBookTopicNames[BKT_COUNT];
extern const char* const kBookTopicHelp[BKT_COUNT];
struct Book {
    std::string title;
    uint32_t author = 0;   // creature id of the writer
    uint16_t home = 0, at = 0, culture = 0; // village that wrote it, village it is in (or travelling to), culture of its writer
    uint8_t topic = 0, state = 0, kind = 0; // BookTopic, BookState, the author's people
    int64_t written = 0, arrive = 0;
};

struct Subspecies { // a strain that branched off: its own look, inherited traits and strain-wide genes (Traits.hpp)
    uint8_t kind = 0, r = 255, g = 255, b = 255;
    CTraits traits = 0; // handed to every newborn of the strain
    uint32_t genes = 0;  // GN_* strain-wide qualities
    std::string name;
    uint8_t sorc = 0, intel = 0; // selective breeding: bloodline levels 0..10 in sorcery and in intellect (Selection.cpp); saved
    uint8_t focus = 0;           // what births deepen: 0 nothing, 1 sorcery, 2 intellect
    uint8_t loci[LOCI] = {}; // the chromosome: gene index + 1 in each cell, 0 = empty (saved)
    uint32_t gold = 0, weak = 0; // genes that are golden (double bonus) or weakened (half): worked out from the loci, not saved
};
void synergize(Subspecies& s); // recomputes gold and weak from the loci (clears loci of genes the strain no longer has)
// A strain's multiplier for one channel, with golden and weakened genes counted.
inline float strainProd(const Subspecies& s, float CrMods::*f) {
    float v = 1.f;
    for (uint32_t g = s.genes; g; g &= g - 1) {
        const int i = __builtin_ctz(g);
        float m = kGenes[i].m.*f;
        if (s.gold >> i & 1) m *= m;
        else if (s.weak >> i & 1) m = std::sqrt(m);
        v *= m;
    }
    return v;
}
inline float strainSum(const Subspecies& s, float CrMods::*f) {
    float v = 0.f;
    for (uint32_t g = s.genes; g; g &= g - 1) {
        const int i = __builtin_ctz(g);
        v += (kGenes[i].m.*f) * (s.gold >> i & 1 ? 2.f : s.weak >> i & 1 ? 0.5f : 1.f);
    }
    return v;
}

// Arms and arcana. Every realm fights with martial kit (tied to its age), and may also master technology (crossbows to repeating rifles) or sorcery
// (hedge staves to archmage's staves). An item id is 1 + doctrine * ITIERS + tier; 0 is nothing.
enum Doctrine : uint8_t { DO_MARTIAL, DO_TECH, DO_ARCANE, DO_ALIEN, DO_COUNT }; // alien kit is reverse-engineered from crashed UFOs (Kingdom::alien)
enum Quality : uint8_t { Q_COMMON, Q_FINE, Q_RARE, Q_EPIC, Q_LEGEND, Q_COUNT };
constexpr int ITIERS = 5, NITEMS = DO_COUNT * ITIERS; // five tiers a doctrine: the fifth is the kit of a level-5 realm
extern const char* const kDoctrineNames[DO_COUNT];
extern const char* const kQualityNames[Q_COUNT];
extern const char* const kTechNames[6];   // what each technology level is called (0 = none)
extern const char* const kArcanaNames[6]; // and each sorcery level
extern const char* const kAlienNames[6];  // and each level of alien technology (0 = none)
inline int itemDoctrine(int item) { return (item - 1) / ITIERS; }
inline int itemTier(int item) { return (item - 1) % ITIERS; }
float weaponPower(int item, int q);
float weaponRange(int item);
float armorGuard(int item, int q);
std::string itemLabel(int item, int q, uint16_t seed, bool armor, int rune = 0); // "Stormfang (iron sword)" for a legend, "fine bronze sword" otherwise
struct Heirloom { uint16_t village; uint8_t item, q, armor; uint16_t seed; }; // a great item whose owner died, waiting for a worthy heir

// Callings: a scholar in a town with a library may become a sorcerer with one of four arts.
enum Calling : uint8_t { CL_NONE, CL_LIGHT, CL_EMBER, CL_WILD, CL_SEER, CL_STORM, CL_WARDEN, CL_COUNT };
extern const char* const kCallingNames[CL_COUNT];
extern const char* const kCallingHelp[CL_COUNT];

struct Creature {
    uint32_t id;
    float x, y, tx, ty;
    float hp, food, age;
    int cool; // ticks until it can breed again
    uint8_t kind;
    bool dead;
    // Peoples only
    uint16_t village; // 0 = homeless
    uint16_t follow;  // walk down this village's distance field instead of straight at tx,ty
    uint8_t job, carry, amount;
    // Afflictions (anyone)
    uint16_t sick, mad; // ticks left
    uint16_t kills;
    bool immune;
    CTraits traits; // bit per Trait
    bool sail;       // a settler crossing the sea: may move over deep water until it lands
    uint16_t frozen; // ticks left in stasis: it neither moves, eats nor ages
    uint16_t cult;   // 1-based index into World::cultures: the culture it was raised in (its name is spoken in that tongue)
    uint8_t dip;     // diplomacy skill 0..100: how well it talks, trades and holds a crown
    uint16_t fam;    // 1-based index into World::families
    uint16_t relic;  // 1-based index into World::relics: a hero's named weapon
    uint16_t sub;    // 1-based index into World::subspecies, 0 = the original stock
    uint8_t joy;     // mood 0..100: fed, healthy, safe creatures are happy; happy villages are loyal and fertile
    uint8_t calling; // CL_*: a villager who took up the arcane arts in a library town (0 = none)
    uint8_t intel, warfare, steward; // 0..100 skills: learning (drives research), fighting (hits harder, grows with kills), stewardship (a ruler's talent for plenty)
    uint8_t weapon, armor, wq, aq;   // item ids and Quality of what they carry
    uint16_t wseed, aseed;           // names a legendary item
    uint16_t st[ST_COUNT]; // status countdowns
    uint16_t bound;        // a summoned guardian or spectre: the realm that bound it (0 = free)
    uint8_t rune, arune;   // RU_*: the rune graven on the weapon and on the armour
    uint8_t cd[3];         // a sorcerer's spell cooldowns, in casts
    uint8_t mana = 100;    // spells cost mana; it comes back slowly, faster in wells' villages and on arcane desert
    uint8_t gear[EXTRA_SLOTS], gq[EXTRA_SLOTS]; // helm, boots, ring, amulet: item ids and Quality (Gear.hpp)
    uint16_t gseed[EXTRA_SLOTS];
    uint8_t wear[6];       // condition of the six slots, 0 new .. 100 broken (Gear.cpp: fights wear it, workshops mend it)
    uint16_t xp;           // experience towards the next level (Levels.cpp)
    uint8_t stam = 100;    // stamina 0..100: blows and swimming spend it, rest, sleep and lemon groves restore it; under 25 it is winded (slower, softer blows)
    uint8_t lvl;           // level 0..20 (monsters stop at 10): +4% health, +3% damage and +1% critical chance each
};
// How well an item still works: 1 when new, 0.6 when about to break (Creature::wear).
inline float condMul(const Creature& c, int s) { return 1.f - 0.4f * float(c.wear[s]) / 100.f; }
// A creature's item in any of the six slots (0 weapon, 1 armour, 2-5 helm, boots, ring, amulet).
inline uint8_t& itemRef(Creature& c, int s) { return s == SL_WEAPON ? c.weapon : s == SL_ARMOR ? c.armor : c.gear[s - 2]; }
inline uint8_t& qualRef(Creature& c, int s) { return s == SL_WEAPON ? c.wq : s == SL_ARMOR ? c.aq : c.gq[s - 2]; }
inline uint16_t& seedRef(Creature& c, int s) { return s == SL_WEAPON ? c.wseed : s == SL_ARMOR ? c.aseed : c.gseed[s - 2]; }
inline uint8_t itemOf(const Creature& c, int s) { return s == SL_WEAPON ? c.weapon : s == SL_ARMOR ? c.armor : c.gear[s - 2]; }
inline uint8_t qualOf(const Creature& c, int s) { return s == SL_WEAPON ? c.wq : s == SL_ARMOR ? c.aq : c.gq[s - 2]; }
inline uint16_t seedOf(const Creature& c, int s) { return s == SL_WEAPON ? c.wseed : s == SL_ARMOR ? c.aseed : c.gseed[s - 2]; }

struct Wreck { // a crashed UFO that villages near it pick over for alien technology
    int tile = 0;
    float salvage = 0; // points left to recover
};

struct Fx { // something for the screen to animate; never saved, never part of the simulation
    uint8_t type;
    float x, y, r;
    float x2 = 0, y2 = 0; // where a projectile lands
};
enum FxType : uint8_t { FX_BOLT, FX_BLAST, FX_SPARK, FX_RAIN, FX_ACID, FX_DUST, FX_HIT, FX_MEND, FX_WARD, FX_SIGIL, FX_FROST, FX_ARROW, FX_STONE, FX_FIREBALL, FX_BOMB, FX_CAST, FX_MISSILE, FX_METEOR };
struct Battle { // a fight between soldiers of two realms at war; worked out every 32 ticks, never saved
    uint32_t id = 0;
    float x = 0, y = 0;           // middle of the fighting
    uint16_t ka = 0, kb = 0;      // the realms
    int na = 0, nb = 0;           // soldiers still on each side
    int peakA = 0, peakB = 0;
    int64_t start = 0, last = 0;
};
struct Grave { // where one of the peoples fell; shown for a few years, never saved
    float x, y;
    int64_t tick;
};

// What makes each people different.
struct FolkDef {
    float aggression; // chance per half year of starting a war with a neighbour
    int birthEvery;   // ticks between births in a village with room and food
    float clearing;   // chance a felled forest tile stays cleared
    Tile home;        // terrain they like to settle on
    const char* realm; // "%s" gets the capital's name
    const char* blurb;
};
extern const FolkDef kFolk[K_COUNT - K_HUMAN];
extern const char* kSyllables[K_COUNT - K_HUMAN][10]; // each people's base syllables; cultures speak shifted versions of them
inline bool isFolk(int kind) { return kind >= K_HUMAN; }
inline bool isBeast(int kind) { return kind == K_DRAGON || (kind >= K_ANT && kind <= K_BANDITLORD); } // kinds with custom behaviour in Beasts.cpp
inline bool isMenagerie(int kind) { return kind >= K_MIMIC && kind <= K_LEECH; } // kinds with custom behaviour in Menagerie.cpp
inline bool isMonster(int kind) { return kind == K_MIMIC || kind == K_DUNEWYRM || kind == K_FROSTWYRM || kind == K_LEECH || kind == K_DRAGON || kind == K_ANTSOLDIER || kind == K_BROODMASS || kind == K_MUTANT || kind == K_ACIDBLOB || kind == K_DRAKE || kind == K_LEVIATHAN || kind == K_APE || kind == K_BANDITLORD || kind == K_UNDEAD || kind == K_SERPENT || kind == K_TROLL || kind == K_CRABZILLA || kind == K_UFO || kind == K_NECROMANCER || kind == K_EVILMAGE; }

struct Scaffold { // a building going up: it works only when finished
    int32_t tile = 0;
    uint8_t type = 0;      // what it will be
    uint16_t left = 0, total = 1; // ticks of work left, and in all
};

struct Village {
    uint16_t id = 0, kingdom = 0;
    uint8_t kind = 0;
    bool alive = true, planned = false; // planned = settlers are still on their way
    bool overseas = false;              // planned across the sea: its settlers sail
    uint8_t tier = 0;                   // 0 village, 1 town, 2 city, 3 metropolis, 4 world city (levels 1-5): each allows more houses
    int x = 0, y = 0;
    int pop = 0, adults = 0, houses = 0, farms = 0;
    int up[8] = {};                  // summed upgrade levels per upgradable kind (Civ.cpp kUp), recounted every step, not saved
    int mills = 0, towers = 0, docks = 0, mines = 0; // recounted every village step, not saved
    float food = 20, wood = 12, stone = 0;
    std::string name;
    int64_t founded = 0, lastBirth = 0, lastSettle = 0, lastMigrant = 0;
    float loyalty = 70;   // 0..100: below about 25 the village may break away
    float money = 10;     // treasury in coins (Economy.cpp): taxes, markets, mines and caravans fill it; crafting, mending, walls and army pay drain it; saved
    float mat[4] = {};    // leather, bones, dragon scales, gems in store (MT_LEATHER-1 ..); saved
    float rare = 0;       // value of rare metals in store: better odds of fine kit (spent as it is forged)
    uint16_t metal[4] = {0, 0, 0, 0}; // gold, silver, mythril and adamantine mined here, ever
    float arms = 0;       // forged from stone and wood in towns and mining villages; 0..60
    int books = 0;        // written in its library
    int libraries = 0;    // recounted every village step, not saved
    int forges = 0, circles = 0, archives = 0;       // arcane works, recounted every village step, not saved
    int labs = 0, plants = 0, radars = 0, alert = 0; // laboratories, power plants and radars (recounted every village step); alert = ticks of raider warning left. Not saved
    int temples = 0, barracks = 0, markets = 0, wells = 0, dummies = 0, stockpiles = 0, bonfires = 0, spires = 0, batteries = 0; // recounted every village step, not saved
    uint16_t culture = 0, faith = 0; // 1-based indices into World::cultures and World::religions: what its people live by and believe
    uint8_t motto = 0, mottoTier = 0; // 1-based index into kMottos (0 = none yet) and the town tier it was chosen at; saved
    uint32_t inno = 0;                // bit per village innovation (kInnos) its people have devised or learned; saved
    uint16_t festival = 0;           // ticks of festival left (everyone is merrier)
    Mods fx;                         // trait effects on this village (realm + culture + faith + clans seated here), refreshed every step, not saved
    int fountains = 0;    // a plaza fountain (loyalty); recounted, not saved
    int gardens = 0;      // likewise: pleasure gardens of a planned town (loyalty, room for houses)
    int statues = 0;      // likewise: monuments to fallen heroes, each makes the people prouder (and more loyal)
    float joySum = 0;     // summed over its people every tick, not saved
    uint16_t parent = 0;  // village its settlers came from
    uint16_t attack = 0;  // enemy village its soldiers march on
    uint16_t captor = 0;  // kingdom whose soldiers stand at the hall
    int capture = 0;      // how close they are to taking it
    std::vector<int> blds;      // tile indices of its buildings
    // Walking distance to the hall for the FIELD x FIELD tiles around it; 0xFFFF = cannot walk there.
    static constexpr int FIELD = 193;
    std::vector<uint16_t> dist;
    int64_t distTick = -1;
    int gear() const { return arms >= 40 ? 2 : arms >= 15 ? 1 : 0; } // armoury level: soldiers hit harder and take less damage
    uint16_t d(int tx, int ty) const {
        tx -= x - FIELD / 2, ty -= y - FIELD / 2;
        return tx < 0 || ty < 0 || tx >= FIELD || ty >= FIELD || dist.empty() ? 0xFFFF : dist[ty * FIELD + tx];
    }
};

struct Kingdom {
    uint16_t id = 0;
    uint8_t kind = 0;
    bool alive = true;
    uint8_t r = 0, g = 0, b = 0;
    std::string name;
    std::vector<uint16_t> wars;
    int64_t founded = 0;
    int pop = 0, villages = 0;
    uint32_t king = 0; // creature id of the ruler
    std::string kingName;
    float lore = 0;               // people-years of experience; enough of it starts a new age
    uint8_t age = 0;              // index into kAgeNames; each age makes its fighters hit harder
    std::vector<uint16_t> allies; // realms that join its wars
    uint8_t creed = 0;            // index into kCreedNames: what the realm believes, and the bonus that brings
    uint8_t dip = 50;             // the ruler's diplomacy skill
    uint16_t faith = 0;           // 1-based index into World::religions
    uint16_t overlord = 0;        // realm it pays tribute to after losing a war; 0 = free
    uint64_t customs = 0;         // bit per Custom (Traits.hpp): the realm's traits
    uint16_t royal = 0;           // 1-based family of the royal clan (the ruler's house), 0 = none
    int64_t crownAt = 0;          // an interregnum: the throne stays empty until this tick (1-4 months after a king dies)
    uint8_t tax = 1, tribute = 1; // 0 low, 1 normal, 2 high: what it takes from its villages and what its vassals owe; set yearly by the ruler's way
    uint32_t seenKing = 0, seenAt = 0; // the ruler noticed at the last check and the year he took the throne, so a change of ruler can be written down
    int16_t hx = -1, hy = -1; // where its last capital stood; a fallen realm's dead walk there until hauntUntil (save v70)
    int64_t hauntUntil = 0;
    std::string seenName, past;   // that ruler's title and name; past = earlier rulers, one per line ("Title Name, years 12-31"), the last twelve
    uint32_t heir = 0;            // creature id of the heir, worked out yearly
    Mods fx;                      // summed trait effects of the realm, its main culture and its faith; refreshed every step, never saved
    uint8_t plan = 0;             // index into kPlanNames: where its buildings go
    uint8_t tech = 0, arcana = 0; // 0..4: mastery of technology and of sorcery (they unlock new weapons and armour)
    uint8_t focus = 0;            // 0 balanced, 1 favours technology, 2 favours sorcery
    float techPts = 0, arcPts = 0; // research so far
    uint32_t techs = 0;           // bit per TechId (TechTree.hpp): discoveries made
    int8_t researching = -1;      // TechId being worked on, -1 = choose next
    float sci = 0;                // research points toward it
    int64_t warTick = 0;          // when it last used a realm-scale weapon (missile strike, meteor storm)
    int64_t ritualTick = 0;        // when it last worked a great ritual
    uint8_t alien = 0;             // 0..4: mastery of salvaged alien technology (plasma pistols to disintegrators, deflector vests to phase armour)
    float alienPts = 0;            // points salvaged from crashed UFOs
    uint8_t steward = 0;           // the ruler's stewardship skill, copied with the personality
    uint8_t persona = 0;           // ruler's personality (Statecraft.cpp kPersonaNames); refreshed every diplomacy step, never saved
};

enum Power : uint8_t {
    P_LIGHTNING, P_FIRE, P_RAIN, P_BLESS, P_PLAGUE, P_MADNESS, P_SMITE,
    P_METEOR, P_BOMB, P_QUAKE, P_VOLCANO, P_TORNADO, P_DISCORD, P_HARMONY, P_RAISE, P_LOWER, P_ACID, P_GIFT, P_STRIP, P_CROWN, P_UPRISING, P_DROUGHT, P_FROST, P_STORM, P_LOCUST,
    P_VERDANT, P_OASIS, P_ENCHANT, P_CLEANSE, P_RESURRECT, P_SHAPE, P_BANISH, P_MUTATE, P_STASIS, P_TIMEWARP, P_WARD, P_CHARM, P_FLOOD, P_MONOLITH, P_AEGIS, P_FURY, P_MUSE, P_VENOM, P_HEX, P_SNOWCLOUD, P_ACIDCLOUD, P_HELLCLOUD, P_LIFECLOUD, P_LOOT, P_LEGEND, P_CLONE, P_RAGECLOUD, P_MAGICCLOUD, P_ASHCLOUD, P_LAVACLOUD, P_GEYSER, P_ACIDGEYSER, P_SAVANNA, P_JUNGLE, P_CRYSTAL, P_CANDY, P_BUSH, P_FRIENDSHIP, P_SPITE, P_GOLD, P_SILVER, P_MYTHRIL, P_ADAMANT, P_CRASH, P_RUNESTORM, P_CIRCLE, P_SHIPWRECK, P_WHIRLPOOL, P_PROPHET, P_FESTIVAL, P_TOME, P_BABEL, P_TAME, P_HORDE, P_EVOLVE, P_EGGSTORM,
    P_BOON, P_BANE, P_GENE, P_CLONESTRAIN, P_PURGE, P_WHISPER_REALM, P_WHISPER_CULTURE, P_WHISPER_CLAN, P_WHISPER_FAITH,
    P_RAISERUIN, P_PLANTTREASURE, P_WANDERHERO, P_CURSESITE, P_TELEPORT, P_SKELETONS, P_SEVER, P_UNITY, P_COUNT
};
extern const char* const kPowerNames[P_COUNT];
// More powers in their own id block (the main enum must stay under 100: ids from PW_HOT up belong to the world, gear and build powers). World::power() hands 125..135 to bigPower().
enum PowerX : uint8_t { PX_INFERNAL = 125, PX_CORRUPT, PX_PERMAFROST, PX_FREEZE, PX_NAPALM, PX_ATOMIC, PX_ANTIMATTER, PX_TSAR, PX_INFINITY, PX_CRABBOMB, PX_ZOMBIE, PX_END };
constexpr Power P_INFERNAL = Power(PX_INFERNAL), P_CORRUPT = Power(PX_CORRUPT), P_PERMAFROST = Power(PX_PERMAFROST), P_FREEZE = Power(PX_FREEZE), P_NAPALM = Power(PX_NAPALM), P_ATOMIC = Power(PX_ATOMIC),
                P_ANTIMATTER = Power(PX_ANTIMATTER), P_TSAR = Power(PX_TSAR), P_INFINITY = Power(PX_INFINITY), P_CRABBOMB = Power(PX_CRABBOMB), P_ZOMBIE = Power(PX_ZOMBIE);
// Spawner and desire buildings (Spawners.cpp), in their own building id block.
enum BldSp : uint8_t { B_SP0 = 110, B_SP_ICE = 110, B_SP_FLAME, B_SP_ANGLE, B_SP_BIOMASS, B_SP_PUMPKIN, B_SP_HIVE, B_SP_DESIRE, B_SP_GOLDBRAIN, B_SP_CORRBRAIN, B_SP_END };
inline bool isSpawner(uint8_t b) { return b >= B_SP0 && b < B_SP_END; }
struct SpawnDef { const char* name; const char* sprite; const char* help; uint8_t kind; int every, cap, batch; };
constexpr int SPAWNERS = B_SP_END - B_SP0;
extern const SpawnDef kSpawners[SPAWNERS];
// More powers: biome seeds 136-139 and spawners and oddities 144-156 (ids 140-143 are the gear powers).
enum PowerZ : uint8_t { PZ_PARADOX = 136, PZ_SINGULAR, PZ_LEMON, PZ_ARCANE, PZ_END = 140 };
enum PowerY : uint8_t { PY_ICE = 144, PY_FLAME, PY_ANGLE, PY_BIOMASS, PY_PUMPKIN, PY_HIVE, PY_DESIRE, PY_GOLDBRAIN, PY_CORRBRAIN, PY_REFORGE, PY_GOO, PY_MUSH, PY_POSSESS, PY_DISPEL, PY_DIVINE, PY_POKE, PY_END };
constexpr Power P_PARADOX = Power(PZ_PARADOX), P_SINGULAR = Power(PZ_SINGULAR), P_LEMON = Power(PZ_LEMON), P_ARCANE = Power(PZ_ARCANE), P_ICETOWER = Power(PY_ICE), P_FLAMETOWER = Power(PY_FLAME), P_ANGLETOWER = Power(PY_ANGLE), P_BIOMASS = Power(PY_BIOMASS), P_PUMPKIN = Power(PY_PUMPKIN), P_HIVE = Power(PY_HIVE), P_DESIRE = Power(PY_DESIRE), P_GOLDBRAIN = Power(PY_GOLDBRAIN), P_CORRBRAIN = Power(PY_CORRBRAIN), P_REFORGE = Power(PY_REFORGE), P_GOO = Power(PY_GOO), P_MUSH = Power(PY_MUSH), P_POSSESS = Power(PY_POSSESS), P_DISPEL = Power(PY_DISPEL), P_DIVINE = Power(PY_DIVINE), P_POKE = Power(PY_POKE);
// Worker blocks: ids 225-254, five per worker (W1 225-229 ... W6 250-254). Each worker's powers live in src/sim/PowersWn.cpp (powersWn dispatches, kPowerNamesWn names the script verbs).
constexpr int PQ_FIRST = 225, PQ_END = 255;
inline bool isQPower(int p) { return p >= PQ_FIRST && p < PQ_END; }
constexpr Power P_SOWPLOT = Power(225), P_RAISEBANNER = Power(226), P_SEALPACT = Power(227); // W1 powers (PowersW1.cpp)
// Worker building ids: 120-179, ten per worker (W1 120-129 ... W6 170-179); the sprite of building id N is b_xN. They are saved and drawn but not burnable until the worker says so.
constexpr int B_X0 = 120, B_X_END = 180;
inline bool isXBuilding(uint8_t b) { return b >= B_X0 && b < B_X_END; }
inline bool isBigPower(int p) { return (p >= PX_INFERNAL && p < PX_END) || (p >= PZ_PARADOX && p < PZ_END) || (p >= PY_ICE && p < PY_END) || isQPower(p); }
constexpr int PX_COUNT = PY_END - PX_INFERNAL; // names are indexed by id - 125; unused slots are empty strings
extern const char* const kBigPowerNames[PX_COUNT]; // the script verbs
extern const char* const kPowerNamesW1[5]; extern const char* const kPowerNamesW2[5]; extern const char* const kPowerNamesW3[5];
extern const char* const kPowerNamesW4[5]; extern const char* const kPowerNamesW5[5]; extern const char* const kPowerNamesW6[5];
extern const char* const kAgeNames[5];
enum WorldAge : uint8_t { AG_HOPE, AG_SUN, AG_CHAOS, AG_DESPAIR, AG_TEARS, AG_ASH, AG_WONDERS, AG_MOON, AG_ICE, AG_DARK, AG_PLENTY, AG_COUNT };
extern const char* const kWorldAgeNames[AG_COUNT];
extern const char* const kWorldAgeHelp[AG_COUNT];
// Village mottos and innovations (Mottos.cpp): every village picks a motto that shows its character and gives its people an edge, and slowly devises or learns
// innovations (crop rotation, shield walls, scribe schools ...) that spread along caravans and between neighbours.
enum LoreTheme : uint8_t { TH_WAR, TH_TRADE, TH_FAITH, TH_CRAFT, TH_LORE, TH_SEA, TH_COUNT };
extern const char* const kThemeNames[TH_COUNT];
struct LoreDef { const char* name; const char* help; uint8_t theme; ModEff eff[2]; };
constexpr int MOTTOS = 24, INNOS = 24;
extern const LoreDef kMottos[MOTTOS];
extern const LoreDef kInnos[INNOS];
constexpr int REALM_MOTTOS = 12; // W1 (CivW1.cpp): a realm's own motto, drawn from its creed and id; two per theme at most
extern const LoreDef kRealmMottos[REALM_MOTTOS];
extern const char* const kCultureRuleNames[6]; // how a culture picks its chiefs and rulers
const char* plotNameW1(int plotType);           // the village plots' names (CivW1.cpp)
const char* langName(int i); // Lang.cpp
const char* langHelp(int i);
bool selftestW1(); bool selftestW2(); bool selftestW3(); bool selftestW4(); bool selftestW5(); bool selftestW6(); // src/selftest/SelftestWn.cpp
extern const char* const kPersonaNames[5];
extern const char* const kPersonaHelp[5];
// Customs (Traits.hpp): a realm's traits, Kingdom::customs. With none of the succession customs the deadliest adult rules.
inline uint8_t planOf(const Kingdom& k) { return k.customs & CU_GRID ? 1 : k.customs & CU_RINGS ? 3 : k.plan; } // the town plan in force: Gridwrights and Ring Builders override the realm's own
constexpr int PLANS = 6; // town plans: how a realm lays out its buildings around the hall
extern const char* const kPlanNames[PLANS];
constexpr int CREEDS = 5;
extern const char* const kCreedNames[CREEDS];
extern const char* const kCreedHelp[CREEDS];

enum HazardType : uint8_t { H_TORNADO, H_VENT, H_RAIN, H_LOCUST, H_WARD, H_SNOWC, H_ACIDC, H_HELLC, H_LIFEC, H_RAGEC, H_MAGICC, H_ASHC, H_LAVAC, H_GEYSER, H_ACIDGEYSER, H_WHIRL }; // the last four are weather clouds with their own rain
struct Hazard { // a disaster that keeps going for a while
    uint8_t type;
    float x, y, vx, vy;
    int life, r;
    uint16_t seed = 0; // a fixed look for the cloud (set on its first step), so it does not change shape as it drifts
};

struct LogEntry {
    int64_t tick;
    std::string text;
    float x, y;
};

struct GenOptions { // how the next world is shaped
    int shape = 0; // 0 continents, 1 islands, 2 one great land, 3 lakeland
    float sea = 0, forest = 0, heat = 0; // each -1..1 around the default
};

struct Rules {
    // World laws that have always been there
    bool hunger = true, breeding = true, aging = true, fireSpread = true, growth = true, war = true, settling = true;
    bool storms = true, disasters = false, rebellions = true, alliances = true, construction = true; // construction: buildings go up over time, as scaffolds first
    // Diplomacy
    bool diplomacy = true, betrayal = false, plots = false, rites = false, borderTheft = false;
    // Civilisation
    bool noosphere = false, terramorph = false, raceWars = false, civBabies = true, migrants = false, armies = true;
    // Units
    bool geneSpaghetti = false, mutantBox = false;
    // Mobs and spawning
    bool peacefulMonsters = false, foreverCreep = false, dropOfThought = true, animalSpawn = false, cloudsOfLife = false;
    // Nature, plants, fungi
    bool floraDensity = false, randomSeeds = false, rootsNoBorders = false, entanglewood = false, barkBites = false;
    bool fastPlants = false, planticles = false, rootPranks = false, nectarNap = false;
    bool fungiGrowth = false, biomassOvergrowth = false, fastFungi = false, explodingShrooms = false;
    bool minerals = false, erosion = false, treeGrowth = false, fastTrees = false, biomeGrowth = false; // more nature laws (Laws.cpp)
    // Weather and disasters
    bool eternalLava = false, foreverCold = false, invasions = false, ratKing = false, monoliths = false, restlessDead = false, metamorphosis = false, outlaws = false;
    int maxPeople = 0; // 0 = no limit; otherwise villages stop having children and migrants stop arriving at this many people
    int gaia = 1;      // Gaia's covenant: 0 spares the land from explosions, fire and disasters, 1 normal, 2 amplified
    // World and civilisation (Extras.hpp)
    bool handsome = true;       // handsome migrants now and then arrive at a village's bonfire
    bool angryVillagers = true; // off: soldiers ignore the enemy's civilians
    bool events = true; // random world events: monster hordes, bandits, a wandering dragon (Events.cpp)
    bool ages = true; // world ages: Hope, Sun, Chaos, Despair, Tears, Ash, Wonders, Moon (Ages.cpp)
    bool weather = true, hardWinters = true, wildPlagues = true, roads = true, cityWalls = true, refugees = true, marriage = true;
    bool mysteries = true; // adventure layer (Adventure.cpp): strange events that open ruins and send merchants
};

struct LawDef { // one switch in the world-laws window
    const char* id;
    const char* category;
    const char* name;
    const char* help;
    bool Rules::* flag;
};
extern const LawDef kLaws[];
extern const int kLawCount;


// Ships (Navy.cpp): docks launch boats that sail over water tiles. Fishing boats bring food, traders carry goods between friendly realms, ferries carry
// overseas settlers, warships fight enemy ships, shoot the coast and land marines. A boat that sinks leaves a wreck (a drawn-only Grave in World::wrecks).
enum BoatType : uint8_t { BT_FISH, BT_TRADE, BT_TRANSPORT, BT_WAR, BT_SIEGE, BT_COUNT };
enum BoatTask : uint8_t { BK_MOORED, BK_SAIL, BK_WORK, BK_HOME, BK_FERRY, BK_COUNT };
extern const char* const kBoatNames[BT_COUNT];
extern const char* const kBoatTasks[BK_COUNT];
constexpr float kBoatHpMax[BT_COUNT] = {30, 45, 55, 100, 75};
struct Boat {
    uint32_t id = 0;
    uint8_t type = 0, task = 0;
    uint16_t village = 0; // home port
    uint16_t dest = 0;    // village it trades with, raids or ferries settlers to; 0 = none (a warship with dest 0 hunts enemy boats)
    int dock = -1;        // tile index of the home dock
    float x = 0, y = 0, tx = 0, ty = 0, hp = 0;
    uint16_t timer = 0;   // ticks left moored or at work
    uint8_t cargo = 0;    // catch, goods or marines aboard
    int8_t face = 1;      // 1 faces right
    std::vector<int> path; // tile indices still to sail, the next one last
};

struct Strike { // a missile or a meteor on its way down: it lands at `land` and does its damage then (the screen draws the flight)
    int64_t land = 0;
    float x = 0, y = 0, r = 4.f, dmg = 40.f;
    uint16_t kingdom = 0; // whose weapon it is: its friends are spared
    uint8_t kind = 0;     // 0 missile, 1 meteor
    uint8_t pad = 0;
};

struct Caravan { // a trade train walking between two friendly villages (Navy.cpp); raiders can plunder it
    uint32_t id = 0;
    uint16_t from = 0, to = 0;
    float x = 0, y = 0, hp = 40, cargo = 0; // cargo = food aboard
    int8_t face = 1;
    uint8_t escort = 0;  // soldiers guarding the train
    uint8_t disease = 0; // 1 + the sickness its people carry from the home village, 0 = none
    uint8_t pad = 0;
};

enum EngineType : uint8_t { EN_RAM, EN_CATAPULT, EN_TOWER, EN_TANK, EN_WALKER, EN_COLOSSUS, EN_SAUCER, EN_COUNT }; // the last three come with level 5: technology fields walkers, sorcery arcane colossi, alien tech saucers (Siege.cpp); // the tank is the technology realms' engine: armoured, fast, it drives with the host and shells soldiers and buildings
extern const char* const kEngineNames[EN_COUNT];
extern const float kEngineHp[EN_COUNT];
inline bool heavyEngine(uint8_t t) { return t >= EN_TANK; } // armoured, shoots, and keeps to the host (tank and the level-5 engines)
inline int engineWeight(uint8_t t) { return t == EN_WALKER || t == EN_COLOSSUS ? 10 : t == EN_SAUCER ? 7 : t == EN_TANK ? 8 : t == EN_TOWER ? 6 : t == EN_RAM ? 3 : 2; } // what an engine adds to an occupation
struct Engine { // a siege engine rolling out with an army (Siege.cpp): a ram breaks walls and buildings, a catapult hurls stone from a distance, a tower adds weight to an occupation
    uint32_t id = 0;
    uint16_t from = 0, to = 0; // the village that built it and the enemy village it marches on
    uint8_t type = EN_RAM;
    int8_t face = 1;
    uint8_t pad[2] = {};
    float x = 0, y = 0, hp = 100;
};

struct World {
    int W = 0, H = 0;
    uint64_t seed = 0;
    int64_t tick = 0;
    std::vector<uint8_t> tile, elev, veg, fire; // fire = ticks left burning
    std::vector<uint8_t> bld;                   // Bld on each tile
    std::vector<uint16_t> own;                  // village id owning each tile, 0 = wild
    std::vector<uint8_t> road;                  // 1 = a road runs over this tile
    std::vector<uint8_t> biome;                 // 0 none, 1 savanna, 2 jungle, 3 crystal, 4 candy: a living skin over the land
    std::vector<uint8_t> ore;                   // 0 none, 1 gold, 2 silver, 3 mythril, 4 adamantine: a deposit on a hill, mined by villages
    static float oreValue(int type, int people); // what one deposit is worth to a village of this people (silver for Mossborn, mythril for Deepwrights, gold for Dawnkin)
    std::deque<Village> villages;               // index = id - 1, never erased; deque keeps references valid
    std::deque<Kingdom> kingdoms;               // index = id - 1, never erased
    std::vector<int> burning;                   // tile indices on fire
    std::vector<Creature> cr;
    std::vector<LogEntry> log;
    std::vector<Hazard> hazards;
    std::vector<Boat> boats;
    std::vector<Grave> flotsam; // where ships went down; drawn for a few years, never saved
    long boatsBuilt = 0, boatsLost = 0; // not saved
    std::vector<Caravan> caravans;      // saved
    std::vector<Engine> engines;        // saved
    uint32_t nextEngine = 1;            // saved
    std::vector<Strike> strikes;        // saved: weapons in flight
    uint32_t nextCaravan = 1;
    int tripsDone = 0, caravansLost = 0; // saved: caravans that arrived, and ones plundered
    Rules rules;
    GenOptions gen;
    std::array<KindDef, K_COUNT> kinds;   // this world's species table; starts as kKinds, edited in the Genes tab
    float aggression[K_COUNT - K_HUMAN];  // same for each people's taste for war
    CTraits brushTraits = TR_STRONG;     // what the gift and strip powers hand out
    std::vector<Fx> fx;
    std::vector<Grave> graves;
    Rng rng;
    uint32_t nextId = 1;
    int pop[K_COUNT] = {};
    std::vector<int> subCount; // living members of each strain, recounted every tick
    KMask seenKinds = 0; // bestiary: a bit per Kind that has ever lived in this world
    long births[K_COUNT] = {}, deaths[K_COUNT] = {};

    World() { resetGenes(); }
    // World and civilisation features (Extras.hpp; Weather.cpp, Disease.cpp, Roads.cpp, Walls.cpp, Armies.cpp, Society.cpp, Cataclysm.cpp, MapTools.cpp)
    Extras ex;
    void extrasStep();
    void weatherStep(), diseaseStep(), roadsStep(), wallsStep(), armiesStep(), societyStep(), cataclysmStep();
    void worldPower(int p, int cx, int cy, int r);
    bool extrasValid() const;
    float tempAt(int i) const;                  // 0 frozen .. 1 scorching: latitude, height, season, weather and god-made heat
    void startWeather(Weather t, int ticks);
    uint8_t diseaseOf(uint32_t id) const { auto it = ex.dmap.find(id); return it == ex.dmap.end() ? 0 : it->second; }
    bool infect(Creature& c, int disease);
    void wallRing(Village& v, int maxNew);      // lays up to maxNew wall tiles of the ring round the hall
    int wallHpAt(int tile) const;
    void pickParents(Village& v, Creature& child, uint32_t& ia, uint32_t& ib, uint16_t& pa, uint16_t& pb, uint16_t& fa, const Creature*& p1, const Creature*& p2);
    bool followElder(Creature& c, Village& v);  // a small child trails the nearest grown-up of its village
    std::string hostName(uint16_t village) const;  // "The Ashen Banner of Hearthmoor": the village's host, named from its id (not saved)
    int armyQuota(const Village& v) const;      // percent of adults who answer the call to arms
    bool armyBroken(const Village& v) const { return v.id < ex.vs.size() && ex.vs[v.id].routUntil > tick; }
    uint8_t* tempPicture();                     // temperature of every tile, 0..255, for the map overlay
    void floodFill(int x, int y, Tile t);
    void worldTerrainPower(int p, int cx, int cy, int r); // island, range, river, shower, tsunami, eruption
    void resetGenes();
    uint32_t genesOf(const Creature& c) const { return c.sub && c.sub <= subspecies.size() ? subspecies[c.sub - 1].genes : 0; }
    bool has(const Creature& c, CTraits t) const { return (c.traits & t) || (c.sub && (impliedTraits(genesOf(c)) & t)); } // a trait of its own, or one its strain's genes imply
    float mod(const Creature& c, float CrMods::*f) const { return (c.traits ? modProd(c.traits, f) : 1.f) * (c.sub && c.sub <= subspecies.size() ? strainProd(subspecies[c.sub - 1], f) : 1.f); } // product of every trait's and gene's multiplier
    float joyMod(const Creature& c) const { return (c.traits ? modSum(c.traits, &CrMods::joy) : 0.f) + (c.sub && c.sub <= subspecies.size() ? strainSum(subspecies[c.sub - 1], &CrMods::joy) : 0.f); }
    bool paragon(const Creature& c) const { // level 5's elite: a veteran soldier of a realm that has mastered technology, sorcery or alien science (derived, so nothing is saved)
        if (c.job != J_SOLDIER || c.kills < 10 || !c.village || c.village > villages.size() || !villages[c.village - 1].kingdom) return false;
        const Kingdom& k = kingdoms[villages[c.village - 1].kingdom - 1];
        return std::max({k.tech, k.arcana, k.alien}) >= 5;
    }
    float maxHp(const Creature& c) const { return kinds[c.kind].maxHp * mod(c, &CrMods::hp) * (c.st[ST_BUDDING] ? 2.f : 1.f) * (1.f + 0.04f * float(c.lvl)) * (paragon(c) ? 1.4f : 1.f); }
    float atkMul(const Creature& c) const; // traits and genes that change the damage it deals (Strong, Berserker, ...)
    uint16_t realmOf(const Creature& c) const { return c.village && c.village <= villages.size() ? villages[c.village - 1].kingdom : 0; }
    bool knows(uint16_t realm, Method m) const { // has the realm reached the level that teaches this method?
        if (!realm || realm > kingdoms.size()) return false;
        const Kingdom& k = kingdoms[realm - 1];
        return (kMethods[m].school == 0 ? k.tech : kMethods[m].school == 1 ? k.arcana : k.alien) >= kMethods[m].level;
    }
    float defMul(const Creature& c) const { return mod(c, &CrMods::def) * (knows(realmOf(c), M_PHASE) ? 0.95f : 1.f); } // and what it takes
    void onHit(Creature& c, Creature& victim, float damage); // on-hit trait effects: venom, vampirism, stunning, fire, plague; thorns and kill rewards
    void onKill(Creature& c, Creature& victim);
    void gainXp(Creature& c, int amount);  // experience and levels (Levels.cpp)
    static int xpNeed(int level) { return 40 + 30 * level; }
    void levelsYearly();                   // rulers and captains learn from office
    void secondLife(Creature& c, float mh), explode(Creature& c); // Undying / Favourite survive a killing blow; Volatile bursts on death
    void traitStep(Creature& c, float mh); // per-tick trait specials (auras, pyromania, stumbling, skills); called when it has any
    bool passableFor(const Creature& c, float x, float y) const; // its kind's terrain, widened by strain genes (aquatic, hovering)
    CTraits rollTraits();
    CTraits inherit(CTraits a, CTraits b);
    std::array<CTraits, K_COUNT> kindTraits{}; // species-wide edits: every newborn of a kind gets these too (saved)
    // Strains (Subspecies.cpp)
    int newStrain(Creature& c, const char* name = nullptr); // a new strain founded by this creature (it moves into it); returns its index + 1
    void removeStrain(int index);                           // its members return to the stock; later strains shift down
    int strainFrom(const Creature& parent, uint32_t genes, CTraits traits); // copies the parent's strain with changed genes/traits as a new strain, returns index + 1 or 0
    void addFx(FxType t, float x, float y, float r) { if (fx.size() < 64) fx.push_back({t, x, y, r}); }
    void addShot(FxType t, float x, float y, float x2, float y2, float style = 0) { if (fx.size() < 64) fx.push_back({t, x, y, style, x2, y2}); } // style (arrows): 0 arrow, 1 bullet, 2 plasma, 3 magic bolt, 4 beam // a projectile in flight
    std::vector<Battle> battles;      // live battles, biggest first (Armies.cpp); never saved
    uint32_t nextBattle = 1;
    void battleStep();
    // Selective breeding (Selection.cpp)
    int sorcLevel(const Creature& c) const;
    int intelLevel(const Creature& c) const;
    void selectionGain(const Creature& kid);
    void selectionStep();
    // Combat actions and spells (Combat.cpp): the wiki's dodge, block, deflect, dash, backstep and thrown bombs, and the casters' spells
    void combatFlair(Creature& c, Creature& foe, float dist2, bool ranged); // before the blow: spells, bombs, dashes and backsteps
    bool defend(Creature& att, Creature& def, float& dmg, bool projectile); // as the blow lands: true when the defender turned it aside
    void warMachines(); // realm-scale weapons of high technology and high sorcery: missile strikes and meteor storms
    void generate(int w, int h, uint64_t seed, bool wildlife = true);
    void generateBlank(int w, int h, uint64_t seed, Tile ground); // an empty world of one ground type (sea or flat land) with nothing living on it, to build by hand
    void step();

    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    int idx(int x, int y) const { return y * W + x; }
    Tile at(float x, float y) const { return in(int(x), int(y)) ? Tile(tile[idx(int(x), int(y))]) : T_DEEP; }
    bool passable(const KindDef& k, float x, float y) const;

    // God actions. All take tile coordinates.
    void paint(int cx, int cy, int r, Tile t);
    void generateBox(int w, int h, uint64_t seed, Kind west, Kind east, int wallWidth); // an arena: flat land split by a great wall, one people on each side
    void seedWildlife();                                                              // herds on every suitable tile
    int removeWalls();                                                                // turns every wall tile to grass; returns how many
    Creature* spawn(Kind k, float x, float y, bool adult = true);
    void power(Power p, int cx, int cy, int r);
    void ignite(int x, int y);
    void addLog(const std::string& s, float x, float y) { log.push_back({tick, s, x, y}); }

    // Civilisations (Civ.cpp)
    Village* village(uint16_t id) { return id && villages[id - 1].alive ? &villages[id - 1] : nullptr; }
    Kingdom* kingdom(uint16_t id) { return id && kingdoms[id - 1].alive ? &kingdoms[id - 1] : nullptr; }
    uint16_t kingdomOf(const Creature& c) { Village* v = village(c.village); return v ? v->kingdom : 0; }
    // Names are derived from the creature's id, so they cost no memory and survive saving.
    // (not static any more: a culture's tongue shapes the names of those born into it, so they need the world; Culture.cpp)
    std::string nameOf(const Creature& c) const { return nameFor(c.id, c.kind, c.cult); }
    std::string nameFor(uint32_t id, int kind, uint16_t cult = 0) const; // the same name from an id, so the dead can still be named
    float season() const { return rules.foreverCold ? 0.875f : float(tick % YEAR) / YEAR; } // 0 spring, .25 summer, .5 autumn, .75 winter
    void traceRoad(Village& v);
    void crown(Creature& c);
    Kingdom* secede(Village& rebel, int radius); // the village and its neighbours within radius form a new realm
    bool atWar(uint16_t a, uint16_t b) const;
    bool allied(uint16_t a, uint16_t b) const;
    void setAlly(uint16_t a, uint16_t b, bool on);
    void trade();
    // Technology tree (TechTree.cpp)
    float techCost(const Kingdom& k, int t) const;
    bool canResearch(const Kingdom& k, int t) const;
    void learnTech(Kingdom& k, int t);
    void techStep(Village& v, int academies);
    bool mounted(const Creature& c) const; // a soldier of a realm that knows Horsemanship, from a village with a barracks: every third one rides
    void caravanStep();
    void statusStep(Creature& c, float mh, int ti);        // Statuses.cpp: starving, dreams, festive spirit, confusion, the biomes' touch
    std::vector<int> spawners;                             // tiles holding a spawner building: rebuilt on load and when one is raised; never saved
    bool raiseSpawner(int type, int x, int y);             // Spawners.cpp: a spawner or desire building at a tile
    void spawnersStep();                                   // every spawner makes its creatures, every desire tower pulls minds
    void fractureRealm(Kingdom& k);                        // Statecraft.cpp: a crown with no royal house left: the villages go their own ways, without a war
    void bump(Creature& c, int delta) { c.joy = uint8_t(std::clamp(int(c.joy) + delta, 0, 100)); } // a life event lifts or sinks the mood (wiki, Happiness)
    void mourn(const Creature& dead);                      // Life.cpp: kin and lovers of someone who died grieve
    void readStep(Village& v);                             // Life.cpp: villagers read the shelved books
    void giftStep();                                       // Gear.cpp: gifts between old and young, yearly
    void clanJudge();                                      // Deathbound and Blood Pact clans deal with kin who side with the enemy; the Rite of Ascension
    void reproStep(Creature& c);                           // Repro.cpp: every way of reproducing (kRepro), pregnancy, rooting, dream weavers
    void conceive(Village& v);                             // a village's next child: one adult becomes Pregnant (needs food); it is born when the status ends
    void giveBirth(Creature& mother);                      // the child of a village mother, with her partner (or a villager) as the other parent
    bool rooted(const Creature& c) const;                  // a Rootwalker in the Taking Roots pose: still, healing, until it uproots
    void dreamStep(Creature& c);                           // dreamers near a Seer: good dreams, conversion of faith and culture, freed possession
    bool awaken(Creature& c);                              // a frog, cat or fowl whose whole flock wakes to a mind and becomes a people (Repro.cpp)
    bool uplift(Creature& c);                              // a monolith's gift: a wise, Pure animal that may join the nearest village
    void hatchEgg(Creature& egg);                          // a dragon egg or a species' egg hatches now
    void spawnCopy(Creature& c, float spread, int budding, float hpFrac, bool young); // a budded or split-off copy of c
    void sporeFrom(Creature& c);                           // a brood mass lets go of a spore that takes root far away
    int deathMorph(Creature& c);                           // an old animal dies and is reborn as something else, in the right place (Repro.cpp)
    Mods langMods(const Culture& c) const;                 // Lang.cpp: what a culture's language gives its speakers
    void languageStep();                                   // Lang.cpp: yearly, a language may divide
    void biomeStep();                                      // Biomes.cpp: infernal fires, corrupted ground, permafrost
    void eventsStep();                                     // Events.cpp: random world events
    void powersW1(Power p, int cx, int cy, int r); void powersW2(Power p, int cx, int cy, int r); void powersW3(Power p, int cx, int cy, int r);
    void powersW4(Power p, int cx, int cy, int r); void powersW5(Power p, int cx, int cy, int r); void powersW6(Power p, int cx, int cy, int r);
    void bigPower(Power p, int cx, int cy, int r);         // Toys.cpp: the three biome seeds, freeze, napalm, atomic, antimatter, Tsar bomb, Infinity Coin, crab bomb, zombie infection
    std::vector<std::pair<float, float>> ghosts;           // where people died on corrupted ground: spectres rise there; never saved
    void agesStep();                                       // Ages.cpp: the world's era turns, and acts on the land, the weather and the peoples
    void setAge(uint8_t age, int years = 0);               // begin an age now (years 0 = a random length)
    float ageTemp() const;                                 // temperature the age adds to the whole world
    float ageWar() const;                                  // how much the age stirs realms to war
    void engineStep();                                     // Siege.cpp: build, march, batter, get burnt
    bool spawnEngine(Village& from, const Village& to, uint8_t type);
    int engineForce(const Village& v, uint16_t realm) const; // the occupation weight of a realm's engines at a village
    bool blockaded(const Village& v) const; // an enemy fleet stands off its coast
    bool landRoute(const Village& a, const Village& b) const; // an unbroken walk of land between two villages
    void boatsStep(), ferry(const Village& from, const Village& to); // Navy.cpp
    int sinkBoats(float x, float y, float r, const char* why); // sinks every boat within r; returns how many
    void whirlpool(float x, float y, int r);
    std::vector<Subspecies> subspecies;
    std::vector<War> wars;
    std::vector<Family> families;
    std::vector<Heirloom> heirlooms;
    std::vector<Plot> plots;
    std::vector<Wreck> wrecks;
    void crashUfo(float x, float y); // a UFO comes down: leaves a wreck on the nearest free land (Arms.cpp)
    bool startPlot(PlotType type, uint16_t kingdom, uint16_t target);
    bool realmsConnected(uint16_t a, uint16_t b) const; // can anyone of one realm walk to a village of the other? (a great wall says no)
    void plotsStep(); // every half-year: plots ripen, and realms start new ones
    // --- W1: civilisation and diplomacy (CivW1.cpp) ---
    bool plotW1(Plot& p);                       // one village plot or alliance record ripens; true = remove it
    void villagePlotsW1();                      // leaders start village plots (rebellion, new culture, cultural divide, new language, new book)
    bool startVillagePlot(PlotType t, Village& v, Creature& leader, bool force = false); // force: the god's Sow Plot skips the stat gates
    Creature* plotterOf(const Plot& p);
    void syncPactsW1();                         // alliance records follow the alliance lists
    std::vector<uint16_t> reliefW1;             // by village id: the besieged ally it marches to relieve (0 = none); rebuilt every 32 ticks, never saved
    int pactLevel(uint16_t a, uint16_t b) const; // 0 = not allied; 1..4 grows with the years together
    int pactYears(uint16_t a, uint16_t b) const;
    void pactRecord(uint16_t a, uint16_t b, bool on); // called by setAlly
    Mods realmExtraMods(const Kingdom& k) const; // motto and alliance bonuses, added to every village's effects
    int realmMotto(const Kingdom& k) const;      // 0..REALM_MOTTOS-1, derived from the realm's id and creed (never saved)
    int cultureRule(uint16_t culture) const;      // how a culture picks leaders: 0 renown .. 5 (derived from the culture's id, daughters often keep it)
    float leaderScore(const Creature& c, int rule) const; // the rule's stat, plus an "attribute dice" luck roll fixed per creature and year
    void allyReliefW1(bool quiet = false);      // every 32 ticks: allied hosts march to relieve a village under siege
    std::string warOutcome(const War& w) const;  // "attackers prevailed", "defenders held", "ended in peace"
    std::vector<Lineage> lineage; // ordered by id, so it can be searched
    const Lineage* parentsOf(uint32_t id) const {
        auto it = std::lower_bound(lineage.begin(), lineage.end(), id, [](const Lineage& l, uint32_t v) { return l.id < v; });
        return it != lineage.end() && it->id == id ? &*it : nullptr;
    }
    std::vector<Religion> religions;
    std::vector<Culture> cultures;
    std::vector<Book> books;
    // Culture, faith and books (Culture.cpp)
    uint16_t newCulture(uint8_t kind, uint16_t parent); // a new culture, or a daughter that speaks a shifted tongue of its parent
    void cultureInit(Village& v);                       // a new village takes its realm's culture and faith (or founds its own)
    void cultureVillageStep(Village& v);                // traits, faith blessings, friction, festival and books for one village step
    void cultureStep();                                 // festivals, holy days, spread and drift on the quarter days
    void festivalFor(Village& v, float mult);           // a village holds its culture's festival
    void holyDayFor(Village& v, const Religion& r);     // a village receives its faith's blessings
    uint16_t realmCulture(uint16_t kingdom) const;      // the culture most of a realm's people share
    void culturePower(Power p, int cx, int cy, int r);  // prophet, festival, tome and Babel
    void writeBook(Village& v, int topic = -1);
    void loseBooks(Village& v, bool burned);
    void lootBooks(Village& v, uint16_t captor);
    void shareBooks(Village& from, Village& to);
    int buildingsOf(const Village& v, Bld b) const;
    std::vector<std::string> relics;
    War* activeWar(uint16_t a, uint16_t b);
    void warLoss(uint16_t victimRealm, uint16_t killerRealm);
    // Statecraft.cpp (ideas from the Worldbox wiki: kingdom power, renown, opinions, supreme kingdom, coalitions, village limits, rulers' personalities)
    std::vector<int> kWarriors;                            // soldiers per realm, refreshed every diplomacy step, never saved
    uint16_t supreme = 0;                                  // the strongest realm when it clearly towers over the rest, else 0; never saved
    void shatterCrown(Kingdom& k);                         // a crown without an heir: a restless village breaks away
    std::vector<uint16_t> capitals;                        // per realm: the village that is its capital; never saved
    bool isCapital(const Village& v) const { return v.kingdom < capitals.size() && capitals[v.kingdom] == v.id; }
    Mods villageMods(const Village& v) const;               // realm + culture + faith + clan + motto + innovations: the village's trait effects
    Mods loreMods(const Village& v) const;                 // what a village's motto and innovations add to its trait effects
    void loreStep(Village& v);                             // choose a motto, devise an innovation, share with a neighbour
    void faithStep(Village& v);                            // Faith.cpp: dreams of seers, prophets from learned temple towns
    void pilgrims(Village& from, Village& to);             // a caravan may carry its faith to the village it reaches
    void shareInno(Village& a, Village& b);                // two villages teach each other one thing
    void statecraftStep();                                 // refresh warriors, personalities, the supreme realm; coalitions; shattered crowns
    int warriorsOf(uint16_t k) const { return k < kWarriors.size() ? kWarriors[k] : 0; }
    int strength(uint16_t k) const;                        // kingdom power: warriors x 2 + villages x 5 + 1
    int allyStrength(uint16_t k) const;                    // its own strength plus its allies'
    int renown(uint16_t k) const;                          // 0..100 prestige: age, villages, wars won, soldiers
    int opinion(uint16_t a, uint16_t b) const;             // what a's court thinks of b: ruler charm, kin, faith, creed, old wars, alliance, war
    int maxVillages(const Kingdom& k) const;               // past this many villages every village loses loyalty
    std::string pactName(uint16_t a, uint16_t b) const;   // a stable name for the alliance of two realms ("the Golden Accord of Bears")
    int64_t sinceWar(uint16_t k) const;                    // ticks since the realm's last war ended (large when it never fought one)
    float warLust(const Kingdom& k);                       // personality's multiplier on declaring war
    bool muster(const Village& v) const { return v.id < ex.vs.size() && ex.vs[v.id].pad[0]; } // enough soldiers gathered to march (70% of the quota)
    uint16_t newReligion(uint8_t creed, uint16_t parent = 0);
    uint16_t newFamily(uint8_t kind);
    void yearlyRecords(); // counts families, clans and followers
    void maybeBranch(Creature& kid, const Creature& parent); // a newborn animal may found a new subspecies
    void hurt(Creature& v, float damage); // damage after a shield, and it wakes the sleeping
    float dmgMul(const Creature& c) const {
        return (c.st[ST_RAGE] ? 2.f : 1.f) * (c.st[ST_BUDDING] ? 2.f : 1.f) * (c.st[ST_ENCHANT] ? 1.25f : 1.f) * (c.st[ST_CURSE] ? 0.8f : 1.f) * (c.relic ? 1.4f : 1.f) * (1.f + traitMod(c, MOD_DMG)) * (1.f + 0.03f * float(c.lvl)) * (c.stam < 25 ? 0.7f : 1.f) * masteryMul(c) * (knows(realmOf(c), M_COMBINED) ? 1.05f : 1.f);
    }
    // Level 5 is mastery: a soldier whose weapon belongs to a doctrine its realm has fully mastered hits a fifth harder.
    float masteryMul(const Creature& c) const {
        if (!c.weapon || !c.village || c.village > villages.size()) return 1.f;
        const uint16_t kd = villages[c.village - 1].kingdom;
        if (!kd || kd > kingdoms.size()) return 1.f;
        const Kingdom& k = kingdoms[kd - 1];
        const int d = itemDoctrine(c.weapon);
        return (d == DO_TECH && k.tech >= 5) || (d == DO_ARCANE && k.arcana >= 5) || (d == DO_ALIEN && k.alien >= 5) ? 1.2f : 1.f;
    }
    int totalPeople() const { int n = 0; for (int k = K_HUMAN; k < K_COUNT; ++k) n += pop[k]; return n; }
    bool roomForPeople(int more = 1) const { return rules.maxPeople <= 0 || totalPeople() + more <= rules.maxPeople; }
    void lawsStep(); // the rolling, world-wide events the laws switch on (Laws.cpp)
    void stealBorders(), holdRite(Kingdom& k), noosphereDrift(Kingdom& k), plot();
    uint64_t rollCustoms(uint64_t inherited = 0); // picks 1-2 customs for a new realm, or lets a breakaway keep its parent's with a change
    // Traits (Traits.cpp): realm, culture, clan and faith traits, their effects, clan chiefs and heirs, and the god's editing powers
    Mods modsFor(uint64_t realm, uint16_t culture, uint16_t faith) const; // summed effects of a realm's traits plus a culture's and a faith's
    void traitVillageStep(Village& v);                  // applies a village's trait effects (called from cultureVillageStep)
    void traitCreatureStep(Creature& c);                // mood and healing from the creature's village and clan (every 32 ticks)
    float traitMod(const Creature& c, int ch) const;    // a creature's clan (+10% damage once a clan) and realm effect on one channel
    void refreshMods();                                 // the realms' cached effects
    void clanElections();                               // yearly: clan chiefs, seats, royal houses and heirs
    uint64_t rollTraits(TraitSet s, int n, uint64_t have = 0); // n rarity-weighted traits added to `have`
    void clanBirth(Creature& c);                        // a newborn of a trait-bearing clan gets its family's talents
    bool editTrait(TraitSet s, uint16_t id, int idx, bool on, bool log = true); // god edit: false if it does not fit (cap, bad id)
    int whisper(TraitSet s, uint16_t id);               // adds one random rarity-weighted trait; returns its index or -1
    void traitPower(Power p, int cx, int cy, int r);    // the four Whisper powers
    bool betterRuler(uint64_t customs, const Creature& a, const Creature& b, uint16_t royal = 0) const; // would a make a better ruler (or clan chief) than b under these customs?
    // Colonies, bosses and the dragon life cycle (Beasts.cpp)
    bool beastThink(Creature& c);            // custom behaviour for isBeast kinds; true = handled, false = fall back to the usual hunting and roaming
    void beastStep(Creature& c);             // per-tick effects: hatching, spreading, dissolving, pounding
    void seedBeasts();                       // ant mounds, leviathans, apes and acid blobs for a new world
    int spotNear(float x, float y, float r, int lo, int hi); // nearest tile whose building id is in [lo, hi] among the mounds and nests (-1 = none)
    Creature* later(Kind k, float x, float y); // a newborn that joins at the end of this step
    bool strike(Creature& c, Creature& prey, float hit); // one bite; true if it killed
    std::vector<int> spots_;                 // mound and nest tiles, rescanned now and then; not saved
    int64_t spotsTick_ = -1000000;
    // The menagerie (Menagerie.cpp): mimics, dune wyrms, nimbus spirits, ore-eating lodestones, frost wyrms, rootwalkers, blast beetles and mind leeches
    bool menagerieThink(Creature& c);        // custom behaviour for isMenagerie kinds; true = handled
    void menagerieStep(Creature& c);         // per-tick effects (burrowing, riding a host)
    void menagerieDeath(Creature& c);        // what a dead one leaves behind: loot, blast, ore, a grove
    void seedMenagerie();                    // a few of each for a new world
    void menageriePower(Power p, int cx, int cy, int r); // tame, horde, evolution, egg storm
    bool disguised(const Creature& c) const { return c.kind == K_MIMIC && c.cool == 0; } // a sleeping mimic passes for a chest: villagers do not hunt it
    void natureLaws();
    void spawnWildAnimal(), invade(), ratKing(), raiseMonolith(), monolithsAct(), riseDead(), metamorphose(), mintOutlaws(), sorcerersAct();
    // Items, crafting and equipment slots (Gear.cpp)
    GearState gs;
    void gearStep();                                       // pickups, workshops, distribution, caravans, charisma
    float gearMod(const Creature& c, int fx) const;        // what a person's helm, boots, ring and amulet give in one channel
    float guardOf(const Creature& c) const;                // share of damage turned aside: armour plus the helm (never above 85%)
    void gearOnDeath(Creature& c);                         // the fallen leave their kit as loot (or as heirlooms)
    bool takeCraftJob(Creature& c, Village& v);            // an idle villager goes to the workshop
    void craftWork(Creature& c, Village& v);               // one working step of a craftsman
    void wearItem(Creature& c, int slot, int amount);       // wear and tear; at 100 the item breaks
    void gearHeal(Creature& c);                            // regeneration amulets, every 32 ticks
    void equip(Creature& c, int slot, int item, int q, uint16_t seed, const char* how); // puts an item on, with its history
    void noteMake(int slot, int item, int q, uint16_t seed, uint32_t maker, uint16_t village, const std::string& how); // an epic or legendary item gets a history
    void noteEvent(int slot, int item, int q, uint16_t seed, const std::string& line, int state, uint32_t holder);
    void dropLoot(float x, float y, int slot, int item, int q, uint16_t seed);
    void gearPower(int p, int cx, int cy, int r);          // loot drop, relic rain, full kit
    void giveRandomKit(Creature& c);                       // loot rain: all six slots
    bool gearValid() const;
    // Coins, materials, item modifiers and thieves (Economy.cpp)
    uint16_t itemSeed(int q);                              // a fresh item seed: name bits, no material, and one in fifty non-legendary items cursed
    float econDmgMul(const Creature& c) const;             // cursed weapon +25%, bone weapon +8%
    float econMood(const Creature& c) const;               // paid taxes (-5, -10 under high tax) and the weight of a cursed item (-10)
    void modStrike(Creature& att, Creature& def);          // Flame, Ice, Slowness and Stun weapons
    void econYear();                                       // taxes, markets, mines, army pay, desperate thieves; yearly
    void econKill(const Creature& dead);                   // animals and dragons near a village yield leather, bones, scales and gems; a slain thief is chronicled
    bool thiefFlee(Creature& c);                           // a suspicious thief runs from soldiers (thinkFolk)
    void stealFrom(Creature& thief, Village& v, float coin, float food); // the theft itself: coin and food leave the stores, the thief turns suspicious
    float realmMoney(uint16_t kingdomId) const;            // the sum of its villages' treasuries
    void powersW3Reforge(int cx, int cy, int r, int rolls);
    bool placeShop(Village& v) { return place(v, Bld(B_WORKSHOP)); }
    bool canUse(const Creature& c, int item) const;
    // Adventure layer (Adventure.cpp): ruins and dungeons, hero parties and quest boards, the Hall of Heroes, mysteries
    Adventure adv;
    void adventureStep();                          // called each tick right after the spatial hash is built
    bool adventureThink(Creature& c);              // party members and merchants steer here (from thinkFolk); false = behave as usual
    void seedAdventure();                          // a few ruins and dungeons for a new world
    int makeSite(int type, int tile, int danger, int flags = 0); // raises a site and its guardians; -1 if it cannot
    Site* siteAt(int tile);
    void mystery(int which, float x = -1, float y = -1);        // one of the MY_* events, at a random wild spot or at (x, y)
    void adventurePower(Power p, int cx, int cy, int r);
    bool advValid() const;
    // Skyline buildings (Skyline.cpp)
    std::array<int, SKY_COUNT> skyCounts(const Village& v) const;
    void skylineBuild(Village& v, Kingdom& realm);             // raises at most one of them per village step
    void raiseBuilding(int placeable, int cx, int cy);           // the Build tab: raises one by hand for the nearest village
    void skylineWork(Village& v, Kingdom& realm);              // what they do, once a village step
    static bool razable(uint8_t b) { return b < B_MOUND1 || isSky(b); } // fire, monsters and war turn these into ruins (walls, mounds and ruins of old do not)
    // Sorcery (Arcane.cpp)
    void runeStrike(Creature& att, Creature& def, float dmg); // weapon runes of the striker, armour runes of the struck
    std::vector<uint8_t> blvl;                                // upgrade level (0..4: levels 1-5) of the building on each tile; empty until the first upgrade (Civ.cpp)
    std::vector<Scaffold> scaffolds;                          // buildings under construction (Civ.cpp)
    void startBuilding(int tile, uint8_t type);               // puts a scaffold up (or the finished building at once if construction is off or instant)
    int townPlan(const Village& v) const;                     // the layout a village builds to: its realm's plan, else towns and cities lay themselves out on a grid or a cross (Civ.cpp)
    void announceMethods(const Kingdom& k, int school, int level); // a log line for each method a new level teaches (Methods.cpp)
    void upgradeMastery(Village& v, Kingdom& realm);          // what buildings at upgrade level 4 and 5 can do that lower levels cannot (Methods.cpp)
    void layStreets(Village& v);                              // a planned town lays dirt lanes along its plan, paves them in a town, and raises a plaza fountain and lamp posts (Civ.cpp)
    void tidyTown(Village& v);                                // civic works: fell the stray trees, drain swamp and level hills in the town core, keeping groves on a lattice (Civ.cpp)
    void clearRubble(Village& v);                             // a village clears collapsed ruins near it for salvage (Civ.cpp)
    void weatherRuins();                                      // every 256 ticks: old light ruins collapse into rubble
    bool derelict(int i) const { return bld[size_t(i)] == B_RUIN || bld[size_t(i)] == B_RUBBLE; }
    void constructStep();                                     // every 8 ticks: work goes on, finished buildings appear
    uint8_t scaffoldType(int tile) const;                     // what the scaffold on a tile will be (0 if none)
    uint8_t builtType(int tile) const { return bld[size_t(tile)] == B_SCAFFOLD ? scaffoldType(tile) : bld[size_t(tile)]; } // counts a scaffold as the thing it will be
    void arcaneBuild(Village& v, Kingdom& realm);             // forges, summoning circles and archives: placed and put to work
    void greatRitual(Kingdom& k);                             // a realm of high arcana works a ritual: storm, spectral host, harvest, runes, veil
    void runeStorm(int cx, int cy, int r);                    // god power
    void raiseCircle(int cx, int cy);                         // god power
    Creature* summonBound(uint16_t realm, Kind kind, float x, float y); // a bound guardian for a realm
    void rollStats(Creature& c);              // random skills for a new person
    void outfit(Creature& c, Village& v);     // hand a villager the best kit their realm can make
    void researchAll();                       // yearly: technology and sorcery progress, and breakthroughs
    std::vector<int> monoliths_;
    bool monolithsKnown_ = false;
    float mutationRate = 0.08f; // chance a newborn's traits mutate; not saved
    void setWar(uint16_t a, uint16_t b, bool war, uint8_t type = WT_CONQUEST);
    bool forcedWar(uint16_t a, uint16_t b); // a war the gods forced: peace talks cannot end it
    Village* foundVillage(Kind kind, int x, int y, uint16_t kingdom, bool planned);
    void destroyVillage(Village& v, const char* why);
    bool flammable(int i) const { return (bld[i] < B_MOUND1 || isSky(bld[i])) && (kTiles[tile[i]].burn > 0.f || (bld[i] && bld[i] != B_RUIN && bld[i] != B_WRECK)); } // mounds and nests are bare earth
    Creature* nearest(float x, float y, float r);
    uint64_t hash() const; // cheap state fingerprint for regression checks
    void syncCaches();                  // rebuild the unsaved trait-effect caches (realms and villages) from the saved state
    bool save(const std::string& path); // Save.cpp
    bool load(const std::string& path); // false = unreadable or wrong version; the world is left as it was

    // Spatial hash, rebuilt every step: creature indices bucketed by 8x8 tile cell.
    static constexpr int CS = 8;
    int gw = 0, gh = 0;
    std::vector<int> cellStart, cellItems;
    std::vector<int> hostile; // indices of creatures that hunt people (dragons, trolls...): a short list for peaceful villagers to check
    template <class F> void forNear(float x, float y, float r, F&& f) {
        int x0 = std::max(0, int(x - r) / CS), x1 = std::min(gw - 1, int(x + r) / CS);
        int y0 = std::max(0, int(y - r) / CS), y1 = std::min(gh - 1, int(y + r) / CS);
        for (int cy = y0; cy <= y1; ++cy)
            for (int cx = x0; cx <= x1; ++cx)
                for (int i = cellStart[cy * gw + cx]; i < cellStart[cy * gw + cx + 1]; ++i)
                    if (size_t(cellItems[i]) < cr.size()) f(cr[cellItems[i]]); // the guard covers a list edited since the build
    }

    // Upgrades: a house becomes a townhouse, a library an academy... up to two levels, each with a cost and a bonus the village step applies.
    struct UpgradeInfo { bool exists = false, allowed = false; uint8_t level = 0; const char* cur = ""; const char* name = ""; const char* gives = ""; int wood = 0, stone = 0; std::string why; };
    int bldLevel(int tile) const { return blvl.empty() ? 0 : blvl[size_t(tile)]; }
    UpgradeInfo upgradeInfo(int tile) const;
    bool addBuilding(Village& v, Bld b) { return place(v, b); } // raises one of a kind for a village (test aids and scripts)
    bool upgradeBuilding(int tile);                           // spends the owning village's stock; false when it is not allowed
    void autoUpgrade(Village& v);
private:
    std::vector<Creature> born_;
    void buildHash();
    void stepTiles();
    void think(Creature& c);
    void move(Creature& c);
    void thinkFolk(Creature& c);
    void thinkBound(Creature& c);
    void stepCiv();
    void stepVillage(Village& v);
    void stepTech(Village& v, Kingdom& realm); // Tech.cpp: wreck salvage, radar, power
    void diplomacy();
    void marchingOrders();
public: // War, armies, navy and espionage (W5): WarW5.cpp, Navy.cpp
    void warW5Step(const std::vector<int>& adults);                                  // every 32 ticks from armiesStep: healing, weariness, spies, sea hosts, fire arrows
    bool seaReach(const Village& a, const Village& b); // a boat route links a's dock to b's coast
    bool seaLanding(Village& from, Village& to);       // load soldiers on a transport and sail for an enemy coast
    void seaLandingStep();                             // each tick: ride, land, return (Navy.cpp)
    bool seaAboard(Creature& c);                       // a soldier on a boat: stays put
    bool marineThink(Creature& c, Village& v);         // a landed soldier of a sea host
    bool spareFoe(Creature& c, Creature& foe);         // Join or Die and prisoners: a fallen enemy soldier lives on
    bool captiveThink(Creature& c);
    bool spyThink(Creature& c);
    bool sendSpy(uint16_t realm);
    bool hireSoldier(Village& v);                      // true when the village may take another soldier now (cap, cooldown, not under attack)
    int armyCap(const Village& v) const;
    int warScore(const War& w) const;                  // > 0 favours side a
    float warWeariness(uint16_t realm) const;          // 0..6 points off the loyalty of every village of a realm at war
    void warTaken(uint16_t taker, uint16_t lost);      // a village changed hands
    void warEnded(War& w);                             // fix the outcome, free prisoners
    void freePrisoners(uint16_t a, uint16_t b, bool ransom);
    int soldiersSeen(uint16_t realm) const;            // army counted by spies (0 if no fresh intel)
private:
    void stepHazards();
    void wreck(int i) { if (rules.gaia != 0 && bld[i] && bld[i] != B_MONOLITH) bld[i] = bld[i] == B_FARM ? B_NONE : B_RUIN; } // Gaia's covenant spares buildings from disasters
    void buildField(Village& v);
    bool place(Village& v, Bld b);
    void claim(Village& v, int cx, int cy, int r);
    void raiseHall(Village& v);
    std::string makeName(int kind, uint16_t culture = 0);
};

} // namespace dm
