#pragma once
// First-run hints: a short walk through the screen with a card and an arrow pointing at each part of the interface (the palette, the top bar,
// the minimap...). Shown once, when a first game starts; "Tips" in the World tab and the F1 key show them again.
#include <string>

namespace dm {

void tipsInit(const std::string& dir, int forceStep, bool firstRun); // forceStep >= 0 (the --tips option) starts at that step; firstRun = show them once, on the first game, if never seen
void tipsMaybeStart();                                // a game just started: begins the walk-through if this is the first run
void tipsStart();                                     // begin again from the first hint
bool tipsActive();
void drawTips(float scale);                           // call last in the frame, after every window it points at

} // namespace dm
