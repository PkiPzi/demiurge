#pragma once
// Painted creature sprites. At start-up every creature's vector drawing (Sprites.hpp) is rendered in software at three times
// the resolution, run through a painterly filter (soft volume lighting, pooled ink at the edges, brush grain, colour bleed) and
// packed into texture atlases: four variants of each kind, four walk frames and an idle frame. A creature is then one textured
// quad; the realm's colour is laid over a separate tint layer.
#include <cstdint>

#include "imgui.h"

namespace dm {

class SpriteAtlas {
public:
    static constexpr int CELL = 128, VARIANTS = 6, FRAMES = 5, COLS = 16; // frames 0-3 walk, 4 idle
    static SpriteAtlas& instance();

    void bake();                // render, filter and upload everything; needs a GL context and an ImGui context
    bool ready() const { return ready_; }

    // Draw the sprite for one creature. Returns the animation time of the frame it used, so accessories can line up with it.
    float draw(ImDrawList* dl, ImVec2 p, float s, int kind, float f, float time, bool animate, const float* nt, ImU32 trimTint, uint32_t seed) const;

private:
    unsigned tex_[3] = {0, 0, 0}, texTint_[3] = {0, 0, 0}; // full, half and quarter size; base and tint layers
    int atlasW_ = 0, atlasH_ = 0, tintH_ = 0;
    bool ready_ = false;

public:
    static constexpr int KINDS_TINT = 8; // the peoples have a tint layer
};

// The same treatment for scenery: trees, peaks and cacti, in a few palettes and shapes each.
class SceneAtlas {
public:
    enum Type { CONIFER, BROAD, GLOW_PINK, GLOW_TEAL, DEAD, CACTUS, PEAK, MUSHROOM, TYPE_COUNT };
    // palettes: conifer 0 green 1 snowy; broad 0 summer 1 autumn 2 bare and frosted; peak 0 grey 1 snow 2 grey with a cap
    static constexpr int CW = 96, CH = 128, VARIANTS = 4, PALETTES = 3, COLS = 12, BAKE_Z = 50;
    static SceneAtlas& instance();
    void bake();
    bool ready() const { return ready_; }
    // c = the tile-relative anchor (where the vector code put the trunk base), z = pixels per tile, scale = size factor, tint = night/season colour
    void draw(ImDrawList* dl, int type, int palette, int variant, ImVec2 c, float z, float scale, ImU32 tint) const;

private:
    unsigned tex_[3] = {0, 0, 0};
    int atlasW_ = 0, atlasH_ = 0;
    bool ready_ = false;
};

// Houses and halls of the six peoples, with the realm's colour on a tint layer.
class BuildingAtlas {
public:
    static constexpr int CELL = 128, KINDS = 8, BAKE_G = 70; // KINDS: the peoples
    static BuildingAtlas& instance();
    void bake();
    bool ready() const { return ready_; }
    // c = the tile centre the vector code used, g = building size in pixels (a tile for a house, one and a half for a hall)
    void draw(ImDrawList* dl, int kind, ImVec2 c, float g, ImU32 night, ImU32 realm) const;

private:
    unsigned tex_[3] = {0, 0, 0}, texTint_[3] = {0, 0, 0};
    int atlasW_ = 0, atlasH_ = 0;
    bool ready_ = false;
};

} // namespace dm
