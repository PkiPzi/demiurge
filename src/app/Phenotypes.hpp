#pragma once
// Phenotypes: every creature belongs to one of a handful of colour sets for its kind, so a single species comes in many looks,
// and one of four marking patterns. The variant number (a creature's id modulo six) picks both.
#include <cstdint>

#include "sim/World.hpp"

namespace dm {

constexpr int PHENOTYPES = 6;
struct Rgb { uint8_t r, g, b; };

// The base coat or skin of each kind, six sets each.
inline const Rgb* coatSets(int kind) {
    static const Rgb rabbit[] = {{240, 236, 226}, {160, 120, 86}, {170, 170, 176}, {70, 66, 74}, {236, 214, 176}, {200, 120, 76}};
    static const Rgb deer[] = {{176, 122, 70}, {190, 96, 60}, {110, 84, 60}, {220, 200, 160}, {150, 140, 130}, {214, 168, 84}};
    static const Rgb wolf[] = {{120, 124, 134}, {220, 224, 232}, {60, 62, 70}, {130, 100, 76}, {170, 96, 70}, {100, 120, 150}};
    static const Rgb bear[] = {{96, 62, 40}, {50, 46, 50}, {236, 236, 240}, {170, 120, 60}, {120, 116, 112}, {130, 60, 44}};
    static const Rgb boar[] = {{124, 96, 84}, {60, 54, 56}, {150, 84, 64}, {130, 128, 126}, {170, 140, 100}, {110, 56, 50}};
    static const Rgb fish[] = {{250, 170, 90}, {90, 160, 230}, {240, 210, 80}, {230, 80, 70}, {80, 210, 190}, {170, 110, 220}};
    static const Rgb dragon[] = {{200, 40, 40}, {70, 160, 80}, {60, 110, 200}, {70, 56, 84}, {220, 170, 50}, {140, 70, 180}};
    static const Rgb serpent[] = {{60, 156, 146}, {70, 110, 200}, {80, 170, 90}, {130, 90, 190}, {190, 80, 80}, {120, 140, 150}};
    static const Rgb troll[] = {{112, 144, 112}, {130, 130, 136}, {130, 108, 84}, {100, 130, 150}, {90, 130, 80}, {140, 140, 120}};
    static const Rgb golem[] = {{150, 152, 164}, {110, 140, 110}, {190, 170, 130}, {76, 76, 94}, {170, 110, 90}, {170, 200, 220}};
    static const Rgb fox[] = {{232, 130, 56}, {204, 84, 48}, {240, 240, 244}, {150, 150, 160}, {60, 54, 60}, {230, 180, 70}};
    static const Rgb frog[] = {{96, 180, 70}, {120, 220, 70}, {70, 170, 150}, {230, 140, 60}, {70, 130, 220}, {220, 210, 70}};
    static const Rgb snake[] = {{120, 160, 70}, {190, 70, 60}, {220, 190, 70}, {60, 64, 70}, {70, 120, 190}, {140, 110, 70}};
    static const Rgb turtle[] = {{90, 140, 90}, {130, 140, 70}, {130, 100, 70}, {70, 150, 140}, {130, 140, 140}, {190, 170, 80}};
    static const Rgb penguin[] = {{50, 60, 80}, {110, 120, 136}, {70, 100, 160}, {90, 76, 70}, {220, 224, 230}, {60, 120, 130}};
    static const Rgb crab[] = {{230, 100, 80}, {240, 150, 70}, {90, 140, 210}, {150, 100, 190}, {210, 180, 130}, {240, 140, 170}};
    static const Rgb butterfly[] = {{250, 180, 230}, {120, 180, 255}, {255, 170, 70}, {250, 230, 90}, {190, 130, 250}, {150, 230, 140}};
    switch (kind) {
        case K_RABBIT: return rabbit;
        case K_DEER: return deer;
        case K_WOLF: return wolf;
        case K_BEAR: return bear;
        case K_BOAR: return boar;
        case K_FISH: return fish;
        case K_DRAGON: return dragon;
        case K_SERPENT: return serpent;
        case K_TROLL: return troll;
        case K_GOLEM: return golem;
        case K_FOX: return fox;
        case K_FROG: return frog;
        case K_SNAKE: return snake;
        case K_TURTLE: return turtle;
        case K_PENGUIN: return penguin;
        case K_CRAB: return crab;
        case K_BUTTERFLY: return butterfly;
        default: return nullptr;
    }
}

// Skin tones of the peoples, six sets each.
inline const Rgb* skinSets(int kind) {
    static const Rgb human[] = {{244, 206, 170}, {222, 172, 130}, {176, 122, 86}, {120, 80, 58}, {250, 220, 200}, {200, 150, 110}};
    static const Rgb moss[] = {{150, 210, 140}, {120, 190, 120}, {170, 220, 120}, {100, 170, 130}, {190, 224, 150}, {130, 200, 110}};
    static const Rgb cinder[] = {{214, 96, 70}, {196, 80, 60}, {230, 120, 80}, {170, 70, 60}, {240, 140, 90}, {150, 80, 74}};
    static const Rgb deep[] = {{170, 170, 190}, {150, 150, 176}, {190, 180, 200}, {130, 136, 160}, {176, 190, 200}, {160, 150, 170}};
    static const Rgb dawn[] = {{246, 216, 122}, {250, 230, 160}, {240, 200, 100}, {252, 240, 190}, {236, 190, 110}, {248, 222, 140}};
    static const Rgb tide[] = {{112, 198, 216}, {90, 170, 210}, {130, 210, 200}, {80, 150, 190}, {150, 220, 230}, {100, 190, 180}};
    static const Rgb frost[] = {{150, 200, 236}, {170, 214, 240}, {130, 180, 224}, {190, 226, 244}, {150, 190, 216}, {176, 210, 230}};
    static const Rgb sand[] = {{224, 180, 122}, {206, 152, 100}, {236, 196, 140}, {190, 130, 84}, {240, 210, 160}, {214, 166, 112}};
    static const Rgb elf[] = {{240, 218, 190}, {226, 200, 170}, {250, 232, 208}, {214, 196, 170}, {236, 210, 196}, {222, 208, 184}};
    static const Rgb dwarf[] = {{226, 172, 130}, {200, 146, 106}, {240, 190, 150}, {176, 124, 90}, {214, 160, 120}, {232, 180, 140}};
    static const Rgb orc[] = {{118, 170, 86}, {96, 148, 70}, {140, 190, 100}, {82, 126, 64}, {126, 160, 110}, {104, 156, 92}};
    static const Rgb magi[] = {{232, 206, 190}, {216, 190, 214}, {240, 220, 230}, {200, 184, 220}, {226, 214, 240}, {212, 196, 200}};
    static const Rgb pond[] = {{110, 190, 100}, {90, 170, 110}, {134, 204, 96}, {76, 150, 96}, {120, 196, 130}, {150, 190, 90}};
    static const Rgb whisker[] = {{226, 170, 104}, {190, 150, 120}, {236, 210, 170}, {120, 110, 110}, {214, 130, 70}, {244, 236, 226}};
    static const Rgb plume[] = {{240, 236, 220}, {226, 190, 120}, {196, 150, 100}, {236, 214, 196}, {150, 130, 120}, {250, 246, 240}};
    switch (kind) {
        case K_PONDKIN: return pond;
        case K_WHISKERKIN: return whisker;
        case K_PLUMEFOLK: return plume;
        case K_ELF: return elf;
        case K_DWARF: return dwarf;
        case K_ORC: return orc;
        case K_MAGI: return magi;
        case K_HUMAN: return human;
        case K_MOSSBORN: return moss;
        case K_CINDERFOLK: return cinder;
        case K_DEEPWRIGHT: return deep;
        case K_DAWNKIN: return dawn;
        case K_TIDECALLER: return tide;
        case K_FROSTBORN: return frost;
        case K_SANDSTRIDER: return sand;
        default: return nullptr;
    }
}

// Hair colours for peoples that grow hair, six sets.
inline Rgb hairColor(int kind, uint32_t variant) {
    static const Rgb common[] = {{100, 66, 38}, {42, 34, 36}, {214, 170, 70}, {170, 70, 40}, {200, 200, 206}, {60, 50, 90}};
    static const Rgb cool[] = {{70, 90, 140}, {110, 150, 200}, {200, 220, 240}, {50, 60, 90}, {150, 120, 190}, {90, 170, 170}};
    static const Rgb warm[] = {{60, 40, 40}, {120, 60, 40}, {200, 120, 50}, {30, 28, 32}, {160, 90, 60}, {220, 180, 90}};
    const Rgb* set = (kind == K_FROSTBORN || kind == K_TIDECALLER) ? cool : (kind == K_SANDSTRIDER || kind == K_CINDERFOLK) ? warm : common;
    return set[variant % PHENOTYPES];
}

// 0 plain, 1 spots, 2 stripes, 3 pale belly or saddle: mixed so that neighbouring variants of one kind differ.
inline int markPattern(int kind, uint32_t variant) { return int((variant * 3u + uint32_t(kind)) % 4u); }

} // namespace dm
