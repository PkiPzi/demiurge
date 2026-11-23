#pragma once
// Scenarios: preset worlds with goals and win and lose conditions, tracked live and wrapped up with a summary screen. All state is kept here, in
// the app layer (never in the saved world): a running scenario writes a small sidecar file beside a save (<save>.scn). Also the daily world.
#include <cstdint>
#include <string>
#include <vector>

#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

enum GoalKind : uint8_t {
    // win goals: a value that must reach a target
    GK_YEAR, GK_PEOPLE, GK_PEOPLE_KIND, GK_VILLAGES, GK_TOWNS, GK_CITIES, GK_REALMS, GK_AGE, GK_TECH, GK_ARCANA, GK_ALIEN, GK_WONDERS, GK_SORCERERS, GK_SLAIN, GK_KINDS, GK_ISLANDS,
    GK_ALLIES, GK_BLOCTECH, GK_ONEREALM, GK_RITUALS, GK_PCT_OF_START, GK_ANIMALS, GK_BIOMES, GK_BOATS,
    // lose conditions: true means defeat
    LK_EXTINCT, LK_REALMDEAD, LK_BLOCDEAD, LK_PCT_BELOW, LK_YEAR
};
struct Goal {
    uint8_t kind;
    int a = 0, b = 0; // target (a) and an extra argument (b: a creature kind)
    const char* text; // shown in the Goals panel; "%d" is replaced by the target
};

struct ScenDef {
    const char* id;
    const char* name;
    const char* tagline;
    const char* blurb;
    int difficulty; // 1..3
    int w, h;       // map size
    bool godsOnly;  // no peoples may be dropped by hand
    int par;        // three stars: faster than this many years (starsByPeople = 0) or this many people at the end (starsByPeople = 1)
    bool starsByPeople;
    std::vector<Goal> win, lose;
};

struct ScenParams { // what the player picks on the scenarios page
    int west = 0, east = 1, wall = 6; // the Arena's peoples and wall
    int seed = 0;                     // 0 = random
    int w = 0, h = 0;                 // 0 = the scenario's own size
};

struct ScenRun {
    int def = -1;
    uint64_t seed = 0;
    bool active = false, ended = false, won = false, keepPlaying = false, summary = false;
    int64_t startTick = 0, lastEval = -1000, endTick = 0;
    int basePop = 0, peakPop = 0, waves = 0, rituals = 0, stars = 0, score = 0, variant = 0, dayKey = 0;
    bool newBest = false;
    size_t medalBase = 0; // how many medals had been earned this session when it began
    uint16_t realms[4] = {0, 0, 0, 0};
    int nRealms = 0;
    std::vector<Goal> win, lose;
    std::vector<double> cur;  // progress of each win goal
    std::vector<uint8_t> done, lost; // met win goals; fired lose conditions
    std::vector<int64_t> ritualSeen;  // per realm: when it last worked a ritual
    std::vector<int> land;            // land mass label of every tile (for Island Hop), rebuilt now and then
    int64_t landTick = -100000;
    std::vector<std::string> medals;  // medals earned while it ran
    std::string endText;
};

int scenarioCount();
const ScenDef& scenarioDef(int i);
int scenarioFind(const std::string& id);
int dailyKey();                    // yyyymmdd of today
uint64_t dailySeed(int key);
ScenRun& scenarioRun();            // the one running scenario (also used by the headless script verb)
void scenarioInit(const std::string& dir); // loads best results (scenarios.txt)
void scenarioStart(World& w, int def, uint64_t seed, const ScenParams& p); // builds the world, places the peoples and starts the goals
void scenarioTick(World& w);       // after a world step: scripted events, goals, the end
void scenarioStop();               // leaves scenario mode (the world stays)
std::string scenarioReport(const World& w); // text for the headless report ("" if no scenario runs)
bool scenarioSave(const std::string& path), scenarioLoad(const std::string& path);
// A reason a tool is blocked by the scenario (gods-only worlds), or nullptr. type 1 terrain, 2 spawn, 3 power.
const char* scenarioBlocks(int type, int arg);
int scenarioBest(int def);         // best star rating (0 = never won)

struct ScenAction { bool retry = false, menu = false, scenarios = false, keep = false; };
void drawGoals(const World& w, float scale);                  // the Goals panel (top centre)
ScenAction drawSummary(const World& w, float scale);          // the end-of-scenario screen (a window; empty action while nothing was chosen)
int drawScenarioPage(float scale, float panelW, ScenParams& p, bool& back); // the Scenarios menu page: returns the scenario to start, or -1; index scenarioCount() is the daily world

} // namespace dm
