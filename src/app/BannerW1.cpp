#include "app/BannerW1.hpp"

#include <algorithm>
#include <cmath>

namespace dm {
namespace {

uint32_t mix(uint32_t h) {
    h ^= h >> 16, h *= 2246822519u, h ^= h >> 13, h *= 3266489917u, h ^= h >> 16;
    return h;
}

ImU32 scale(uint8_t r, uint8_t g, uint8_t b, float m) { return IM_COL32(int(std::min(255.f, r * m)), int(std::min(255.f, g * m)), int(std::min(255.f, b * m)), 255); }

// Eight 4 x 5 symbols, drawn at cells (3..6, 4..8).
const char* const kSymbols[8][5] = {{".XX.", "XXXX", "XXXX", "XXXX", ".XX."}, {".XX.", ".XX.", "XXXX", ".XX.", ".XX."}, {"X..X", ".XX.", "XXXX", ".XX.", "X..X"}, {".XX.", "XXXX", ".XX.", ".XX.", "XXXX"},
                                    {".XX.", "X...", "X...", "X...", ".XX."}, {".XX.", "XXXX", "XXXX", ".XX.", ".XX."}, {"XXX.", "XXXX", "XXX.", ".X..", ".X.."}, {"....", "X.X.", ".X.X", "X.X.", ".X.X"}};

} // namespace

BannerLookW1 bannerLookW1(uint32_t seed, uint8_t r, uint8_t g, uint8_t b) {
    const uint32_t h = mix(seed + 0x9E3779B9u);
    BannerLookW1 l;
    l.frame = int(h % 4), l.texture = int((h >> 3) % 7), l.symbol = int((h >> 8) % 8);
    const float lum = 0.3f * r + 0.59f * g + 0.11f * b;
    l.field = scale(r, g, b, 1.f), l.dark = scale(r, g, b, 0.72f), l.light = scale(r, g, b, 1.28f), l.edge = scale(r, g, b, 0.5f);
    static const ImU32 gold = IM_COL32(236, 198, 84, 255), cream = IM_COL32(246, 240, 224, 255), ink = IM_COL32(38, 34, 46, 255);
    switch ((h >> 12) % 3) {
        case 0: l.emblem = lum > 150.f ? ink : gold; break;
        case 1: l.emblem = lum > 120.f ? ink : cream; break;
        default: l.emblem = scale(uint8_t(255 - r), uint8_t(255 - g), uint8_t(255 - b), 1.f); // the complement, pulled toward the extremes so it stays readable
    }
    const float el = 0.3f * float((l.emblem >> 0) & 255) + 0.59f * float((l.emblem >> 8) & 255) + 0.11f * float((l.emblem >> 16) & 255);
    if (std::fabs(el - lum) < 60.f) l.emblem = lum > 130.f ? ink : cream;
    return l;
}

void drawBannerW1(ImDrawList* dl, ImVec2 p, float cell, uint32_t seed, uint8_t r, uint8_t g, uint8_t b) {
    constexpr int BW = 10, BH = 14;
    const BannerLookW1 l = bannerLookW1(seed, r, g, b);
    for (int y = 0; y < BH; ++y)
        for (int x = 0; x < BW; ++x) {
            if (y >= 11 && std::fabs(float(x) - 4.5f) < float(y - 10)) continue; // the pennant's notch
            const float fx = float(x) - 4.5f;
            ImU32 col = l.field;
            const bool border = x == 0 || x == BW - 1 || y == 0 || y == BH - 1;
            switch (l.texture) { // the cloth
                case 1: if (y / 3 % 2) col = l.dark; break;                                          // bands
                case 2: if (x / 2 % 2) col = l.dark; break;                                          // stripes
                case 3: if ((x + y) / 2 % 2) col = l.dark; break;                                    // diagonals
                case 4: if ((x / 2 + y / 2) % 2) col = l.dark; break;                                // chequy
                case 5: if (std::fabs(float(y) - (3.f + std::fabs(fx) * 0.9f)) < 1.3f) col = l.light; break; // chevron
                case 6: if ((x >= 5) != (y >= 6)) col = l.dark; break;                               // quartered
                default: break;
            }
            if (border) col = l.edge;
            else switch (l.frame) {
                case 1: if (x == 1 || x == BW - 2 || y == 1) col = l.emblem; break;                 // an inner line
                case 2: if ((x == 1 || x == BW - 2) && y % 2 == 0) col = l.emblem; break;           // studs down the sides
                case 3: if (y == 1 || (y == 2 && x % 2 == 0)) col = l.emblem; break;               // a fringe along the top
                default: break;
            }
            const int sx = x - 3, sy = y - 4;
            if (sx >= 0 && sx < 4 && sy >= 0 && sy < 5 && kSymbols[l.symbol][sy][sx] == 'X') col = l.emblem;
            dl->AddRectFilled({p.x + float(x) * cell, p.y + float(y) * cell}, {p.x + float(x + 1) * cell, p.y + float(y + 1) * cell}, col);
        }
}

uint32_t realmBannerSeed(const Kingdom& k) { return (uint32_t(k.id) * 2654435761u) ^ (uint32_t(k.kind) * 40503u); }

void drawClanBanner(ImDrawList* dl, ImVec2 p, float cell, const Family& f, uint16_t id) {
    uint32_t h = mix(uint32_t(id) * 40503u + 11u);
    for (char ch : f.name) h = mix(h * 31u + uint32_t(static_cast<unsigned char>(ch)));
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(float(h & 255) / 255.f, 0.5f + 0.25f * float((h >> 8) & 1), 0.62f + 0.18f * float((h >> 9) & 1), r, g, b);
    drawBannerW1(dl, p, cell, h, uint8_t(r * 255), uint8_t(g * 255), uint8_t(b * 255));
}

void drawCultureBanner(ImDrawList* dl, ImVec2 p, float cell, const Culture& c, uint16_t id) {
    uint32_t h = mix(uint32_t(id) * 2654435761u + 5u);
    for (char ch : c.name) h = mix(h * 33u + uint32_t(static_cast<unsigned char>(ch)));
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(float((h >> 4) & 255) / 255.f, 0.5f, 0.74f, r, g, b);
    drawBannerW1(dl, p, cell, h, uint8_t(r * 255), uint8_t(g * 255), uint8_t(b * 255));
}

void drawFaithBanner(ImDrawList* dl, ImVec2 p, float cell, const Religion& rel, uint16_t id) {
    static const uint8_t col[CREEDS][3] = {{220, 174, 60}, {204, 76, 66}, {76, 132, 220}, {152, 108, 220}, {108, 200, 142}}; // the creeds' colours
    uint32_t h = mix(uint32_t(id) * 40503u + 99u);
    for (char ch : rel.name) h = mix(h * 29u + uint32_t(static_cast<unsigned char>(ch)));
    const uint8_t* c = col[rel.creed % CREEDS];
    drawBannerW1(dl, p, cell, h, c[0], c[1], c[2]);
}

void drawRealmMottoW1(const World& w, const Kingdom& k) {
    const LoreDef& m = kRealmMottos[w.realmMotto(k)];
    ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.4f, 1), "\"%s\"", m.name);
    ImGui::SetItemTooltip("Realm motto (%s): %s", kThemeNames[m.theme], m.help);
}

void drawRealmHistoryW1(const World& w, const Kingdom& k) {
    if (!ImGui::TreeNode("Realm history")) return;
    ImGui::TextDisabled("Founded in year %lld (%lld years ago), now the %s.", (long long)(k.founded / YEAR) + 1, (long long)((w.tick - k.founded) / YEAR), kAgeNames[k.age % 5]);
    int shown = 0;
    for (size_t i = w.wars.size(); i-- > 0 && shown < 6;) {
        const War& x = w.wars[i];
        if (x.a != k.id && x.b != k.id) continue;
        ++shown;
        const bool atk = x.a == k.id;
        const Kingdom& o = w.kingdoms[(atk ? x.b : x.a) - 1];
        const std::string res = w.warOutcome(x);
        const char* verdict = x.end < 0 ? "still raging" : res[0] == 'e' ? "ended in peace" : (res[0] == 'a') == atk ? "won" : "lost";
        ImGui::BulletText("%s against %s (%s, %s)", x.name.c_str(), o.name.c_str(), atk ? "declared" : "defended", verdict);
    }
    if (!shown) ImGui::TextDisabled("No wars fought yet.");
    for (uint16_t o : k.allies) ImGui::BulletText("Bound to %s for %d years (bond level %d)", w.kingdoms[o - 1].name.c_str(), w.pactYears(k.id, o), w.pactLevel(k.id, o));
    shown = 0;
    for (size_t i = w.log.size(); i-- > 0 && shown < 5;)
        if (w.log[i].text.find(k.name) != std::string::npos) ++shown, ImGui::TextDisabled("Year %lld: %s", (long long)(w.log[i].tick / YEAR) + 1, w.log[i].text.c_str());
    ImGui::TreePop();
}

} // namespace dm
