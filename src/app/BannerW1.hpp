#pragma once
// W1: generated banners. A banner is a 10 x 14 pixel pennant built from a seed (frame, texture, symbol) and a base colour; kingdoms, clans, cultures and faiths all use it,
// so a banner is never saved: it is worked out again from the id each frame.
#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

struct BannerLookW1 {
    int frame = 0, texture = 0, symbol = 0;
    ImU32 field = 0, dark = 0, light = 0, edge = 0, emblem = 0; // emblem: the second colour (gold, cream, ink or a contrasting hue)
};
BannerLookW1 bannerLookW1(uint32_t seed, uint8_t r, uint8_t g, uint8_t b);
void drawBannerW1(ImDrawList* dl, ImVec2 p, float cell, uint32_t seed, uint8_t r, uint8_t g, uint8_t b); // 10 x 14 cells
uint32_t realmBannerSeed(const Kingdom& k);
void drawClanBanner(ImDrawList* dl, ImVec2 p, float cell, const Family& f, uint16_t id);
void drawCultureBanner(ImDrawList* dl, ImVec2 p, float cell, const Culture& c, uint16_t id);
void drawRealmMottoW1(const World& w, const Kingdom& k);   // the realm's motto line, with its effect on hover
void drawRealmHistoryW1(const World& w, const Kingdom& k); // a collapsible page: founding, wars with outcomes, pacts and the chronicle lines that name the realm
void drawFaithBanner(ImDrawList* dl, ImVec2 p, float cell, const Religion& r, uint16_t id);

} // namespace dm
