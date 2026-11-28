#pragma once
// Medals: 100+ achievements in ten categories, each with a pixel-art medal (tools/pixel_achievements.py reads the table in Achievements.cpp).
// Every medal is "a stat reaches a goal". Stats are either gauges (the best value ever seen in any world) or counters (summed across worlds),
// kept in achievements.txt beside the saves, so progress carries from world to world. Also here: the optional Progression mode, where advanced
// powers stay locked until a medal is earned, and the Achievements window and medal toasts.
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

enum AchCat : uint8_t { AC_CREATION, AC_CIVIL, AC_WAR, AC_NATURE, AC_DISASTER, AC_CREATURE, AC_TECH, AC_CULTURE, AC_EXPLORE, AC_MASTERY, AC_COUNT };
extern const char* const kAchCatNames[AC_COUNT];
extern const char* const kRarityNames[5];
inline int medalTier(int rar) { return rar <= 1 ? 0 : rar == 2 ? 1 : 2; } // 0 bronze, 1 silver, 2 gold

// name, saved key, counter (summed across worlds) or gauge (best ever)
#define DM_STATS(X) \
    X(PEOPLE, "people", 0) X(VILLAGES, "villages", 0) X(TOWNS, "towns", 0) X(CITIES, "cities", 0) X(REALMS, "realms", 0) X(FOLKKINDS, "folkkinds", 0) X(KINDS, "kinds", 0) \
    X(SEEN, "seen", 0) X(YEAR, "year", 0) X(AGE, "age", 0) X(TECH, "tech", 0) X(ARCANA, "arcana", 0) X(ALIEN, "alien", 0) X(WONDERS, "wonders", 0) X(SORCERERS, "sorcerers", 0) \
    X(HEROES, "heroes", 0) X(ALLIES, "allies", 0) X(ATWAR, "atwar", 0) X(VASSALS, "vassals", 0) X(ROADS, "roads", 0) X(BOATS, "boats", 0) X(LIBRARIES, "libraries", 0) \
    X(TEMPLES, "temples", 0) X(MARKETS, "markets", 0) X(BOOKS, "books", 0) X(CULTURES, "cultures", 0) X(FAITHS, "faiths", 0) X(CLANS, "clans", 0) X(STRAINS, "strains", 0) \
    X(BIOMES, "biomes", 0) X(TERRAINS, "terrains", 0) X(FORESTS, "forests", 0) X(LAVA, "lava", 0) X(FIRES, "fires", 0) X(ANIMALS, "animals", 0) X(MONSTERS, "monsters", 0) \
    X(ORE, "ore", 0) X(LEGENDS, "legends", 0) X(BIGREALM, "bigrealm", 0) X(BIGTOWN, "bigtown", 0) X(SICK, "sick", 0) X(WALLS, "walls", 0) X(STATUES, "statues", 0) \
    X(LINEAGE, "lineage", 0) X(MENAGERIE, "menagerie", 0) X(BOSSES, "bosses", 0) X(LABS, "labs", 0) X(POWERPLANTS, "powerplants", 0) X(RADARS, "radars", 0) \
    X(BATTERIES, "batteries", 0) X(SPIRES, "spires", 0) X(FORGES, "forges", 0) X(CIRCLES, "circles", 0) X(ARCHIVES, "archives", 0) X(DISASTERS, "disasters", 0) \
    X(MEDALS, "medals", 0) X(GOLD, "gold", 0) \
    X(AGESSEEN, "agesseen", 0) X(SPAWNERS, "spawners", 0) X(INFERNAL, "infernal", 0) X(PERMAFROST, "permafrost", 0) X(BIGFAITH, "bigfaith", 0) X(BIGCULTURE, "bigculture", 0) X(LANGS, "langs", 0) \
    X(WORLDS, "worlds", 1) X(SECONDS, "seconds", 1) X(YEARS, "years", 1) X(BIRTHS, "births", 1) X(DEATHS, "deaths", 1) X(MONSTERDEATHS, "monsterdeaths", 1) \
    X(STROKES, "strokes", 1) X(SPAWNS, "spawns", 1) X(POWERS, "powers", 1) X(SAVES, "saves", 1) X(LOADS, "loads", 1) X(SCNPLAYED, "scnplayed", 1) X(SCNWON, "scnwon", 1) \
    X(SCNSTARS, "scnstars", 1) X(DAILY, "daily", 1) X(DPOWERS, "dpowers", 1) X(DTERRAIN, "dterrain", 1) X(DSHAPES, "dshapes", 1) X(DSPAWN, "dspawn", 1) X(SCNKINDS, "scnkinds", 1) \
    X(TIPS, "tips", 1) \
    X(L_WARS, "l_wars", 1) X(L_ALLIANCE, "l_alliance", 1) X(L_PEACE, "l_peace", 1) X(L_MARRIAGE, "l_marriage", 1) X(L_SLAIN, "l_slain", 1) X(L_CAPTURED, "l_captured", 1) \
    X(L_FALLEN, "l_fallen", 1) X(L_REBEL, "l_rebel", 1) X(L_BETRAY, "l_betray", 1) X(L_TRIBUTE, "l_tribute", 1) X(L_WONDER, "l_wonder", 1) X(L_AGES, "l_ages", 1) \
    X(L_PLAGUE, "l_plague", 1) X(L_FAMINE, "l_famine", 1) X(L_UFO, "l_ufo", 1) X(L_HATCH, "l_hatch", 1) X(L_MORPH, "l_morph", 1) X(L_HERO, "l_hero", 1) X(L_STATUE, "l_statue", 1) \
    X(L_CALLING, "l_calling", 1) X(L_MASTERY, "l_mastery", 1) X(L_RITUAL, "l_ritual", 1) X(L_PROPHET, "l_prophet", 1) X(L_SCHISM, "l_schism", 1) X(L_FESTIVAL, "l_festival", 1) \
    X(L_TONGUE, "l_tongue", 1) X(L_BOOK, "l_book", 1) X(L_BURNED, "l_burned", 1) X(L_ABDUCT, "l_abduct", 1) X(L_OUTLAW, "l_outlaw", 1) X(L_WEDDED, "l_wedded", 1) \
    X(L_FOUNDED, "l_founded", 1) X(L_STRAIN, "l_strain", 1) X(L_BREACH, "l_breach", 1) X(L_REFUGEE, "l_refugee", 1) X(L_CROWNED, "l_crowned", 1) X(L_SUMMON, "l_summon", 1) \
    X(L_RUNE, "l_rune", 1) X(L_JUDGED, "l_judged", 1) X(L_ASCENDED, "l_ascended", 1) X(L_POSSESSED, "l_possessed", 1) X(L_FRACTURED, "l_fractured", 1) X(L_GIFTED, "l_gifted", 1) \
    X(L_HANDSOME, "l_handsome", 1) X(L_COALITION, "l_coalition", 1) X(L_SOULS, "l_souls", 1) X(L_DOOMED, "l_doomed", 1) X(L_TOWER, "l_tower", 1)

enum StatKey : int {
#define X(n, s, c) SK_##n,
    DM_STATS(X)
#undef X
    SK_NAMED,
    SK_POP = SK_NAMED,       // + kind: the most of that kind ever alive at once
    SK_USE = SK_POP + K_COUNT, // + power id (0..191): times that power was used
    SK_SCN = SK_USE + 192,   // + scenario index (0..15): the best star rating there (0 = not won)
    SK_TOTAL = SK_SCN + 16
};

struct AchDef {
    const char* id;
    const char* name;
    const char* how;
    uint8_t cat, rar; // category, rarity 0 common .. 4 legendary (also picks bronze, silver or gold)
    const char* motif;
    int stat;
    double goal; // -1 = every other medal
};
extern const AchDef kAch[];
extern const int kAchCount;

class Medals {
public:
    bool progression = false; // advanced powers unlock with medals; default off, so everything stays available
    bool open = false;        // the Achievements window
    void load(const std::string& dir); // reads achievements.txt (unlocked ids and saved stats)
    void newWorld(const World& w);     // a world was created or loaded: per-world trackers start from it
    void scanLog(const World& w);      // every frame: counts new chronicle lines
    void update(const World& w);       // about once a second: gauges, counters, unlocks
    void noteTool(int type, int arg);  // type: 1 terrain, 2 spawn, 3 power
    void noteWorld(int shape);         // a new world was made
    void noteStat(int key, double add) { v_[key] += add, dirty_ = true; }
    void noteBest(int key, double val) { if (val > v_[key]) v_[key] = val, dirty_ = true; }
    void seconds(double dt);           // play time
    bool has(const std::string& id) const { return got_.count(id) != 0; }
    double stat(int key) const { return v_[key]; }
    int unlocked() const { return int(got_.size()); }
    const std::vector<std::string>& recent() const { return recent_; } // ids unlocked this session, oldest first
    // Progression: why a tool is locked ("Earn the medal X"), or nullptr if it can be used. type is the tool type (1 terrain, 2 spawn, 3 power).
    const char* lockReason(int type, int arg, const char* name) const;
    void drawWindow(float scale);
    void drawToasts(float scale);
    void flush(); // writes the file if anything changed
    void drawMedal(ImDrawList* dl, const AchDef& a, ImVec2 centre, float box, bool locked) const;
    static int find(const std::string& id);

private:
    double v_[SK_TOTAL] = {};
    uint64_t terrMask_ = 0, spawnMask_ = 0, shapeMask_ = 0;
    std::set<std::string> got_;
    std::vector<std::string> recent_;
    struct Toast { int idx; double t0; };
    std::vector<Toast> toasts_;
    std::string file_;
    bool dirty_ = false;
    double lastSave_ = 0, clock_ = 0;
    int64_t logTick_ = -1, prevTick_ = -1;
    int logSeen_ = 0;
    long prevBirths_ = 0, prevDeaths_ = 0, prevMon_ = 0;
    int cat_ = -1;
    mutable char lockWhy_[160] = "";
    void check();
    void unlock(int idx);
};
Medals& medals();
bool medalsSelfCheck(); // the tables hold together (used by --selftest)

} // namespace dm
