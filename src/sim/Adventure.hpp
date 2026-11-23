#pragma once
// The adventure layer: ancient ruins and dungeons (sites) with guardians, traps and treasure, hero parties that take quests from a board kept for
// each realm, a Hall of Heroes, and mystery events (strange lights, fallen stars, wandering merchants, haunted hills, buried dungeons).
// All saved state lives in World::adv (one struct, one save call); the code is in Adventure.cpp, the interface in app/AdventureUi.cpp.
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace dm {

// Building ids 60-65 (the block between the world-session ids 50-53 and the powers >= 100). One per kind of site.
enum BldAdv : uint8_t { B_ADV0 = 60, B_TEMPLE_RUIN = 60, B_BARROW, B_VAULT, B_WIZRUIN, B_CURSEDSHRINE, B_STARFALL, B_ADV_END };
enum SiteType : uint8_t { AS_TEMPLE, AS_BARROW, AS_VAULT, AS_WIZARD, AS_CURSED, AS_STAR, AS_COUNT };
enum SiteState : uint8_t { SS_GUARDED, SS_CLEARED, SS_LOOTED };
enum SiteFlag : uint8_t { SF_SPRUNG = 1, SF_CURSED = 2, SF_HAUNTED = 4, SF_PLANTED = 8 };
enum TrapType : uint8_t { TP_NONE, TP_SPIKES, TP_CURSE, TP_FIRE, TP_COLLAPSE, TP_COUNT };
enum LootBit : uint8_t { LT_METAL = 1, LT_BOOK = 2, LT_RELIC = 4, LT_ARMS = 8, LT_STORES = 16 };
extern const char* const kSiteNames[AS_COUNT];
extern const char* const kTrapNames[TP_COUNT];

struct Site {
    int32_t tile = 0;                 // where it stands (its building id is B_ADV0 + type); also its identity
    uint8_t type = 0, danger = 1, trap = 0, loot = 0; // danger 0 (empty) to 4
    uint8_t flags = 0, state = 0, metalKind = 0, metalN = 0; // metalKind 1-4 as World::ore
    uint16_t seed = 0, claimVillage = 0;
    uint32_t guard[3] = {0, 0, 0};    // creature ids of the guardians that keep it (0 = none or slain)
    uint32_t claimer = 0;             // creature id of whoever took the treasure
    int64_t born = 0, closed = 0;     // when it appeared, when it was looted
};

enum QuestType : uint8_t { QT_CLEAR, QT_SLAY, QT_ESCORT, QT_EXPLORE, QT_RELIC, QT_COUNT };
enum QuestState : uint8_t { QS_OPEN, QS_ACTIVE, QS_DONE, QS_FAILED };
extern const char* const kQuestNames[QT_COUNT];
struct Quest {
    uint32_t id = 0;
    uint16_t kingdom = 0, village = 0; // the realm that posted it; the village its party sets out from
    uint8_t type = 0, rank = 0, state = 0, pad = 0; // rank 0-4 mirrors the danger it faces
    int32_t site = -1;                 // site tile (clear, explore, relic)
    uint32_t target = 0;               // creature id (slay)
    uint16_t dest = 0, party = 0;      // village an escort delivers to; the party on it
    float tx = 0, ty = 0;              // where it leads
    int64_t posted = 0, closed = 0;
};

enum PartyState : uint8_t { PS_GATHER, PS_MARCH, PS_RETURN, PS_ENDED };
struct Party {
    uint16_t id = 0, kingdom = 0, village = 0, detours = 0;
    uint32_t quest = 0;
    uint32_t member[4] = {0, 0, 0, 0};
    uint8_t n = 0, state = 0, pad[2] = {0, 0};
    float tx = 0, ty = 0, lastX = 0, lastY = 0;  // the goal; where the leader stood at the last check
    float wx = 0, wy = 0;                        // a detour waypoint when the way is blocked (0 = none)
    int64_t formed = 0, since = 0, detourUntil = 0;
};

struct Hero { // the Hall of Heroes: everyone who bore a relic or rode on an expedition
    uint32_t id = 0;
    uint16_t cult = 0, village = 0, kingdom = 0;
    uint8_t kind = 0, rank = 0, fallen = 0, cause = 0; // cause: 1 + the quest type they fell on, 0 = no expedition
    uint16_t quests = 0, slain = 0, fame = 0, kills0 = 0;
    int64_t since = 0, died = 0;
};
extern const char* const kRankNames[5];
inline int rankForFame(int fame) { return fame >= 700 ? 4 : fame >= 300 ? 3 : fame >= 120 ? 2 : fame >= 40 ? 1 : 0; }

enum Mystery : uint8_t { MY_LIGHTS, MY_STAR, MY_MERCHANT, MY_HAUNT, MY_DUNGEON, MY_COUNT };
extern const char* const kMysteryNames[MY_COUNT];
struct MysteryRec { int64_t tick = 0; float x = 0, y = 0; uint8_t type = 0, pad[3] = {0, 0, 0}; };
struct Wanderer { uint32_t id = 0; uint16_t dest = 0; uint8_t type = 0, pad = 0; int64_t until = 0; }; // a wandering merchant on the road to a village

struct PathField { int cx = 0, cy = 0; int64_t tick = -100000; std::vector<uint16_t> d; }; // walking distance to a party's goal (193 x 193 tiles around it); never saved

struct Adventure {
    std::vector<Site> sites;
    std::vector<Quest> quests;
    std::vector<Party> parties;
    std::vector<Hero> heroes;
    std::vector<Wanderer> wanderers;
    std::vector<MysteryRec> mysteries;
    uint32_t nextQuest = 1;
    uint16_t nextParty = 1;
    int32_t done = 0, failed = 0, fallen = 0, delved = 0;
    int64_t lastMystery = 0;
    // not saved: rebuilt after a load and after any change
    std::unordered_map<uint32_t, uint16_t> pmap; // creature id -> party id (0xFFFF = a wandering merchant)
    std::unordered_map<uint32_t, int> hmap;      // creature id -> index in heroes
    std::unordered_map<uint16_t, PathField> fields; // party id -> path to its goal
    bool known = false;
};
constexpr uint16_t kMerchantTag = 0xFFFF;
struct World;
std::string siteTitle(const Site& s);                    // "Hollow Barrow": a name made from the site's seed
std::string questText(World& w, const Quest& q);          // "Clear the Hollow Barrow near Ashford"
const char* mysteryKeyword(int type);                      // the phrase its chronicle line always contains (the toast matcher looks for it)

template <class A> void archiveAdventure(A& a, Adventure& x) {
    a.vec(x.sites), a.vec(x.quests), a.vec(x.parties), a.vec(x.heroes), a.vec(x.wanderers), a.vec(x.mysteries);
    a.pod(x.nextQuest), a.pod(x.nextParty), a.pod(x.done), a.pod(x.failed), a.pod(x.fallen), a.pod(x.delved), a.pod(x.lastMystery);
}

} // namespace dm
