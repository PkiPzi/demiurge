#pragma once
#include <utility>
#include <vector>
#include <cstdint>
#include <string>

namespace dm {

struct World;

struct Options {
    bool headless = false, selftest = false, help = false, wildlife = true;
    bool ctEd = false, strainEd = false; int ctTarget = -1, ctTab = -1; // screenshots: open the Creature trait editor (target 0 creature 1 strain 2 species 3 brush) or the Subspecies editor
    bool inspectBuilding = false; // --inspect-building: with --inspect, pick the building nearest --at instead of a creature
    bool inspect = false, tree = false, bestiary = false, roster = false, plots = false, fleet = false, faiths = false; int faithTab = 0; bool traits = false; int traitTab = 0; // traits: screenshots: open the Trait editor on a tab (0 realms .. 3 faiths); // tree: screenshots: open the family tree of the most recent birth; faiths: open the Faiths and cultures window on a tab
    // screenshots: select the creature nearest to --at
    int64_t ticks = 9000;
    uint64_t seed = 0; // 0 = random
    int worldW = 512, worldH = 320;
    std::string script;     // god actions to run right after the world is made
    std::string load, save; // world file to start from / write at the end of a headless run
    std::string screenshot; // render N frames, save a PNG, quit
    bool seedSet = false, relations = false; int overlay = 0; // screenshots: open the relations graph, pick a map overlay
    bool search = false, hideUi = false, achievements = false, laws = false; // search: open the tool search (for screenshots)
    int tips = -1;         // --tips N: open the first-run hints at step N
    std::string scenario;  // --scenario id: start that scenario ("daily" for today's world)
    int menu = -1; // -1 = show the main menu only for a plain interactive start, 0 = never, 1 = always
    int shape = -1; // --shape N: continents 0, islands 1, one great land 2, lakeland 3
    std::string wins; // --win plague,armies,history,city,info: open those windows in a screenshot
    int frames = 30, warmup = 0, tab = -1;
    std::vector<std::pair<float, float>> clicks; // --click X,Y (repeatable, screen pixels): synthetic left clicks, one every 6 frames from frame 3, for testing UI paths
    bool noAnim = false;
    bool run = false, dropScript = false; // screenshots: --run keeps the world stepping on a fixed 60 fps clock (animations); --drop makes script-spawned creatures fall from the sky
    int realm = 0;                       // --realm N: open realm N's panel (screenshots)
    std::string late;                    // --late "script": run at the third frame, after the window opened (effects started by `fx` survive)
    int burst = 0, burstStep = 4;        // screenshots: --burst N[,STEP] saves N pictures, STEP frames apart (name_0.png ...)
    float zoom = 0, atX = -1, atY = -1;
    int width = 1600, height = 960;
};

void runScript(World& w, const std::string& script);
int runApp(const Options& opt);

} // namespace dm
