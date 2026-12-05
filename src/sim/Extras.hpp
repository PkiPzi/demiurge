#pragma once
// World and civilisation features that sit beside the core: weather and temperature, named plagues, roads, city walls and sieges, armies with
// captains and morale, realm history, refugees, couples and children, cataclysms and map tools. All their saved state lives in World::ex
// (one struct, one save call); the code is in Weather.cpp, Disease.cpp, Roads.cpp, Walls.cpp, Armies.cpp, Society.cpp, Cataclysm.cpp, MapTools.cpp.
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace dm {

// Powers in their own block so the main Power enum stays untouched. World::power() hands anything >= PW_HOT to worldPower().
enum PowerW : uint8_t {
    PW_HOT = 100, PW_COLD, PW_HEATWAVE, PW_COLDSNAP, PW_STORMFRONT, PW_AURORA,
    PW_COUGH, PW_FEVER, PW_POX, PW_WASTING,
    PW_ROAD, PW_PAVE, PW_WALLS, PW_FAMINE, PW_CUPID,
    PW_ISLAND, PW_RANGE, PW_RIVER,
    PW_SHOWER, PW_TSUNAMI, PW_ERUPT, PW_END
};
constexpr int PW_COUNT = PW_END - PW_HOT;
extern const char* const kWorldPowerNames[PW_COUNT]; // the script verbs

// Building ids above the wild block (40-43): city walls, gates, the infirmary.
enum BldW : uint8_t { B_CWALL = 50, B_GATE, B_GATESHUT, B_INFIRM, B_BLD_END };

enum Weather : uint8_t { WX_CLEAR, WX_HEAT, WX_COLD, WX_STORM, WX_AURORA, WX_COUNT };
extern const char* const kWeatherNames[WX_COUNT];
extern const char* const kWeatherHelp[WX_COUNT];

constexpr int DISEASES = 5;
struct DiseaseDef {
    const char* name;
    const char* help;
    float spread;   // chance per exposure that a neighbour catches it
    float reach;    // tiles
    uint16_t dur;   // ticks of sickness
    float severity; // 1 = the old plague's damage; less is milder, more is deadlier
};
extern const DiseaseDef kDiseases[DISEASES];
struct Infection { uint32_t id; uint8_t disease; uint8_t pad[3]; };
struct DiseaseStat { int32_t cases = 0, deaths = 0, recovered = 0; int64_t started = -1; };

enum CataType : uint8_t { CA_SHOWER, CA_WAVE, CA_ERUPT, CA_CRACKS };
struct Cataclysm { // a disaster that unfolds over time; its look is computed from (type, age, seed), so the screen needs no extra state
    uint8_t type = 0, pad = 0;
    uint16_t r = 0;
    int32_t age = 0, life = 0;
    float x = 0, y = 0, dx = 0, dy = 0;
    uint32_t seed = 0;
};

struct WallHp { int32_t tile; float hp; };
struct VStat { // per-village extras, indexed by village id (slot 0 unused)
    uint32_t captain = 0; // creature id leading its soldiers
    float morale = 70;    // 0..100
    int64_t routUntil = 0;
    int32_t soldiers = 0; // last count, to notice casualties
    uint16_t refIn = 0, refOut = 0; // refugees taken in and sent out, ever
    uint8_t quarantine = 0, gatesShut = 0, pad[2] = {};
    float capX = 0, capY = 0; // where the captain last stood: when he falls the soldier nearest that spot takes the standard
    int32_t sick = 0;
    int64_t hireAt = 0, seaAt = 0, spyUntil = 0; // W5: next soldier may be hired / next sea host may sail / intel on this village's army lasts until
    uint16_t spyBy = 0;                          // the realm that holds that intel
    uint8_t barr = 0, tow = 0, walls = 0, pad5 = 0; // barracks, watch towers and wall tiles counted every 32 ticks (so per-creature code can read them after a load)
    int16_t cap = 0;                             // how many soldiers it may keep
    uint16_t felled = 0, lost = 0;               // the host's record: foes its soldiers killed, soldiers it buried (save v69)
    uint8_t fav = 0, rank = 0, pad6[2] = {};     // fav: starred by the god; rank: the last felled milestone chronicled
};
struct KSample { uint16_t kingdom, wars; int32_t year, pop, villages, soldiers; float wealth; };
struct Couple { uint32_t a, b; int64_t since; uint16_t village, kids; };

struct Extras {
    std::vector<int8_t> heat; // a god-made temperature offset per tile, -127..127 (x0.005 of the 0..1 temperature scale); fades by itself
    float wxTemp = 0, wxGoal = 0;
    uint8_t wx = WX_CLEAR;
    int32_t wxLeft = 0, wxLen = 1;
    std::vector<Infection> infected; // who carries which named disease (a sick creature with no entry has the old grey plague)
    DiseaseStat dis[DISEASES];
    std::vector<WallHp> walls; // only damaged walls are listed; a wall not listed has full strength
    std::vector<VStat> vs;
    std::vector<uint8_t> policy; // per realm (by id): 0 volunteers, 1 levy, 2 total war
    std::vector<KSample> history;
    std::vector<Couple> couples;
    std::vector<Cataclysm> cata;
    uint8_t worldAge = 0;      // WorldAge now in force (Ages.cpp)
    int64_t ageEnd = 0;        // tick it ends
    int32_t agesSeen = 0;      // how many ages have turned
    int32_t weddings = 0, refugeesTotal = 0, roadTiles = 0, wallsBuilt = 0, wallsBreached = 0, armiesBroken = 0;
    // not saved
    std::unordered_map<uint32_t, uint8_t> dmap;
    std::vector<int> active; // tiles holding god-made heat or cold, rescanned as it fades
    std::vector<uint8_t> tempBuf; // temperature picture for the map overlay
};

// A repeatable pseudo-random 0..1 from (seed, a, b): the sim and the screen both use it to place meteors, lava bombs and cracks.
inline float cataRand(uint32_t seed, uint32_t a, uint32_t b) {
    uint32_t h = seed * 2654435761u ^ (a + 0x9E3779B9u) * 2246822519u ^ (b + 1u) * 3266489917u;
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13, h *= 3266489917u, h ^= h >> 16;
    return float(h & 0xFFFFFF) / 16777216.f;
}
struct World;
// A small picture of the map (RGB, tw x th) for save-slot thumbnails; tiles in their own colours, villages as realm-coloured dots.
std::vector<uint8_t> makeThumbnail(const World& w, int tw, int th);

constexpr uint8_t kRoadDirt = 1, kRoadPaved = 2;
inline bool isWallBld(uint8_t b) { return b == B_CWALL || b == B_GATE || b == B_GATESHUT; }

template <class A> void archiveExtras(A& a, Extras& x) {
    a.vec(x.heat), a.pod(x.wxTemp), a.pod(x.wxGoal), a.pod(x.wx), a.pod(x.wxLeft), a.pod(x.wxLen);
    a.vec(x.infected), a.pod(x.dis), a.vec(x.walls), a.vec(x.vs), a.vec(x.policy), a.vec(x.history), a.vec(x.couples), a.vec(x.cata);
    a.pod(x.weddings), a.pod(x.refugeesTotal), a.pod(x.roadTiles), a.pod(x.wallsBuilt), a.pod(x.wallsBreached), a.pod(x.armiesBroken), a.pod(x.worldAge), a.pod(x.ageEnd), a.pod(x.agesSeen);
}

} // namespace dm
