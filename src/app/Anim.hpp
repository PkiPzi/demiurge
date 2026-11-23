#pragma once
// The animation layer. It lives entirely on the render side: nothing here is saved or touches the simulation, so new creature kinds (and their
// sprites) animate with no extra work. For every creature that is drawn it keeps a small record keyed by the creature's id and turns it into an
// AnimPose (see SpriteAtlas.hpp): the walk cycle keyed to how fast it is really moving, idle blinks and breathing, a quick turn when it changes
// direction, smooth gliding between simulation ticks, the drop from the sky (spawn tool, the Hand) with its shadow, bounce and dust, hits and
// lunges, a swing for tools, swimming and wading, birth pop-ins and a death animation. It also owns the particles (dust, footprints, ripples,
// sparkles, wisps, chips, splashes) that those events throw up.
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "app/SpriteAtlas.hpp"
#include "imgui.h"
#include "sim/World.hpp"

namespace dm {

class Anim {
public:
    bool on = true;   // Settings: animations
    int quality = 2;  // Settings: 0 low (poses only), 1 medium (gliding and event effects), 2 high (adds footprints, walking dust, wading splashes)

    struct Out {
        float x = 0, y = 0;  // where to draw it, in tiles
        float face = 1;      // +1 right, -1 left, between while turning
        AnimPose pose;
    };
    struct Ghost { // a creature that just died, finishing its animation
        uint8_t kind;
        uint32_t seed;
        float x, y, radT, face;
        ImU32 trim;
        double t0;
    };
    std::vector<Ghost> ghosts;

    void reset();
    void begin(World& w, double now, float dt, float camX, float camY, float zoom, ImVec2 disp);
    void pose(const Creature& c, const World& w, float radTiles, ImU32 trimRaw, Out& out);
    bool ghostPose(const Ghost& g, AnimPose& po, bool& live) const; // false once it is gone
    void end(World& w);

    void drop(uint32_t id, bool sparkle); // placed from the sky: fall, bounce, dust
    void hold(uint32_t id);               // call every frame while the Hand carries it
    void release(uint32_t id);            // let go: it falls from where it is
    void fx(World& w, const Fx& f);       // simulation effects that mean something to a creature (a hit)
    void burst(int kind, float x, float y, float r); // generic particle bursts (see P_* in Anim.cpp); used by the App for events of its own

    void drawGround(ImDrawList* dl, const float* nt); // footprints and ripples: under the creatures
    void drawAir(ImDrawList* dl, const float* nt);    // dust, sparks, wisps, chips, splashes: over them

    // Particle bursts the App can ask for.
    enum { B_SPARKLE, B_DUST, B_RING, B_POOF, B_CHIPS };

private:
    struct St {
        float cx = 0, cy = 0, fx = 0, fy = 0, tx = 0, ty = 0; // drawn position, glide start and glide target
        double t0 = 0;
        int64_t simTick = -1;
        float spd = 0, phase = 0, stride = 0;
        float face = 1, faceT = 1;
        uint32_t seen = 0;
        uint8_t kind = 0;
        float radT = 0.3f;
        ImU32 trim = 0;
        float hp = 0;
        double hitT = -9, lungeT = -9, born = -9, nextBlink = 0, blinkUntil = 0, nextLook = 0, nextRing = 0;
        float lungeDir = 1, kx = 0, ky = 0;
        int step = 0;
        float hx = 1, hy = 0; // heading
        float sink = 0;
        // falling and being held
        bool dropping = false, sparkle = false, landedFx = false;
        float z = 0, vz = 0, sq = 0, sqv = 0;
        int bounces = 0;
        uint32_t heldFrame = 0;
        float lastAct = 0, heldVx = 0, heldRot = 0;
        bool init = false;
    };
    struct Part {
        float x, y, z, vx, vy, vz, life, max, size, aux;
        ImU32 col;
        uint8_t kind;
    };
    std::unordered_map<uint32_t, St> m_;
    std::unordered_map<uint32_t, bool> pendingDrop_; // id -> sparkle: marked before the creature is first drawn
    std::vector<Part> parts_;
    World* w_ = nullptr;
    double now_ = 0, lastTickTime_ = 0;
    float dt_ = 0.016f, tickDur_ = 1.f / 30.f, camX_ = 0, camY_ = 0, zoom_ = 8;
    ImVec2 disp_{1600, 960};
    int64_t lastTick_ = -1;
    uint32_t frame_ = 1;
    bool warm_ = false; // the first frames after a new world do not pop everything in
    uint32_t rng_ = 12345;
    int budget_ = 0;

    float rnd() { rng_ = rng_ * 1664525u + 1013904223u; return float(rng_ >> 8) / 16777216.f; }
    void add(const Part& p);
    ImVec2 toScreen(float x, float y) const { return {disp_.x * 0.5f + (x - camX_) * zoom_, disp_.y * 0.5f + (y - camY_) * zoom_}; }
    bool alive(uint32_t id) const;
    void footfall(St& a, const Creature& c, bool inWater);
    void landing(St& a, const Creature& c);
};

} // namespace dm
