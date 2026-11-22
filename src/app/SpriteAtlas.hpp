#pragma once
// Painted creature sprites. At start-up every creature's vector drawing (Sprites.hpp) is rendered in software at three times
// the resolution, run through a painterly filter (soft volume lighting, pooled ink at the edges, brush grain, colour bleed) and
// packed into texture atlases: four variants of each kind, four walk frames and an idle frame. A creature is then one textured
// quad; the realm's colour is laid over a separate tint layer.
#include <cstdint>

#include "imgui.h"

namespace dm {

// Everything render-side that bends a creature's sprite (see Anim.hpp). A default-constructed pose is the plain standing sprite.
struct AnimPose {
    bool moving = false;   // play the walk cycle
    float phase = 0;       // walk phase in radians, advanced by distance travelled
    float stride = 1;      // 0..1: how hard the legs are working (the generic leg bend uses it)
    bool blink = false;    // eyes shut
    float bob = 0;         // hop height, in radii
    float lift = 0;        // height above the ground, in radii (falling, held in the Hand)
    float sx = 1, sy = 1;  // squash and stretch about the feet
    float rot = 0;         // radians about the feet, + = clockwise on screen
    float dx = 0;          // sideways offset in radii (a lunge), already signed for the screen
    float flash = 0;       // 0..1: a white flash (hurt, dying)
    float alpha = 1;
    float sink = 0;        // 0..1: how much of the body is under the water
    float act = -1;        // swing of a tool or weapon, 0..1; -1 = none
    float shadow = 1;      // ground shadow scale (it shrinks as the body rises)
    float time = 0;        // seconds, for swimmers' body waves and flyers' flaps
};

class SpriteAtlas {
public:
    // Cells per kind and variant: 0 idle, 1 blink, 2-5 the four steps of a walk cycle. Kinds with a sprite sheet (tools/pixel_walk.py) or a vector
    // drawing have all six; other painted kinds have just the idle cell and are bent at run time instead.
    static constexpr int CELL = 128, VARIANTS = 6, FRAMES = 6, COLS = 16, F_IDLE = 0, F_BLINK = 1, F_WALK = 2, MAXK = 64;
    static SpriteAtlas& instance();

    void bake();                // render, filter and upload everything; needs a GL context and an ImGui context
    bool ready() const { return ready_; }

    // Draw the sprite for one creature (f = +1 facing right, -1 left, in between while it turns). The pose picks the frame and bends the quads;
    // the caller applies the body transform (squash, tilt, lift) to the vertices afterwards. flashPass draws one base-layer copy in a flat colour.
    void drawPosed(ImDrawList* dl, ImVec2 p, float s, int kind, float f, const AnimPose& pose, const float* nt, ImU32 trimTint, uint32_t seed, ImU32 flashCol = 0) const;
    bool hasFrames(int kind) const { return kind >= 0 && kind < MAXK && nf_[kind] >= FRAMES; } // real walk frames, so no run-time leg bend
    bool painted(int kind) const;
    static void beginAdditive(ImDrawList* dl); // draw what follows with additive blending (flashes, glows) until endAdditive
    static void endAdditive(ImDrawList* dl);
    float feetOffset(int kind) const; // how far below the creature's centre its feet are, in radii

private:
    unsigned tex_[3] = {0, 0, 0}, texTint_[3] = {0, 0, 0}; // full, half and quarter size; base and tint layers
    int atlasW_ = 0, atlasH_ = 0, tintH_ = 0;
    int cols_ = COLS;
    int base_[MAXK] = {}, nf_[MAXK] = {}, tbase_[MAXK] = {}; // first cell, frames per variant, first tint cell of each kind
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
    // sway = how far the crown leans, in pixels at the top of the sprite (wind)
    void draw(ImDrawList* dl, int type, int palette, int variant, ImVec2 c, float z, float scale, ImU32 tint, float sway = 0.f) const;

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
