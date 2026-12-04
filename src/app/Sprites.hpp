#pragma once
// Creature art. Every kind is drawn from layered, shaded vector shapes: a dark rim, a shadowed underside, the base colour and
// a highlight, so it reads well up close. Limbs swing while it walks, tails and ears move, and the peoples carry their trade.
#include <cmath>

#include "core/Math.hpp"
#include "imgui.h"
#include "app/PxDraw.hpp"
#include "sim/World.hpp"
#include "app/Phenotypes.hpp"
#include "app/SpriteAtlas.hpp"

namespace dm {

// Bits of the flags word passed to drawCreature.
enum {
    CF_SOLDIER = 1, CF_KING = 2, CF_HERO = 4, CF_NOSHADOW = 8,
    CF_CARRY_SHIFT = 4,  // bits 4-5: what it carries
    CF_MOVING = 64,      // walking: swing the limbs
    CF_TOOL_SHIFT = 8,   // bits 8-9: 0 none, 1 hoe, 2 axe, 3 pickaxe
    CF_TIER_SHIFT = 10,  // bits 10-11: the realm's age, which decides helmets and armour
    CF_CALL_SHIFT = 12,  // bits 12-14: a sorcerer's calling (CL_*), drawn as a pointed hat
    CF_PARAGON = 128,    // a level-5 elite soldier: a golden halo and a bright aura
    CF_TIER4 = 1 << 15,  // the realm's fifth age: added to the two tier bits (3 + 1), so the star-age kit gets its own look
};

inline ImU32 mulc(ImU32 c, float k) { // darken (k < 1) or brighten a colour, keeping its alpha
    auto ch = [&](int shift) { return int(clampf(float((c >> shift) & 255) * k, 0.f, 255.f)); };
    return IM_COL32(ch(IM_COL32_R_SHIFT), ch(IM_COL32_G_SHIFT), ch(IM_COL32_B_SHIFT), int((c >> IM_COL32_A_SHIFT) & 255));
}
inline ImU32 mixc(ImU32 a, ImU32 b, float t) { // blend two colours
    auto ch = [&](int shift) { return int(lerp(float((a >> shift) & 255), float((b >> shift) & 255), t)); };
    return IM_COL32(ch(IM_COL32_R_SHIFT), ch(IM_COL32_G_SHIFT), ch(IM_COL32_B_SHIFT), int((a >> IM_COL32_A_SHIFT) & 255));
}
inline ImU32 alphac(ImU32 c, int a) { return (c & ~IM_COL32_A_MASK) | (ImU32(a) << IM_COL32_A_SHIFT); }

// Animation helpers shared by the vector renderer, the baker and the accessory overlay.
inline float spriteRnd(uint32_t seed) { return float(seed * 2654435761u >> 8 & 0xFFFF) / 65535.f; } // 0..1, fixed per creature
inline float spriteRate(int kind) { return kind == K_FISH ? 6.f : kind == K_DRAGON ? 7.f : kind == K_SERPENT ? 3.f : 9.f; } // animation radians per second
inline bool spriteAlwaysAnimated(int kind) { return kind == K_FISH || kind == K_DRAGON || kind == K_SERPENT; }

// How a kind moves. New kinds default to M_WALK, which the generic leg bend (and walk sheets, where they exist) animate.
enum Motion { M_WALK, M_SWIM, M_FLY, M_BLOB };
inline Motion motionOf(int kind) {
    switch (kind) {
        case K_FISH: case K_SERPENT: case K_LEVIATHAN: case K_SNAKE: return M_SWIM;
        case K_DRAGON: case K_DRAKE: case K_BEE: case K_BUTTERFLY: case K_UFO: case K_STORMEL: case K_SPECTRE: case K_FIREEL: return M_FLY;
        case K_ACIDBLOB: case K_BROODMASS: case K_SNOWMAN: case K_DRAGONEGG: return M_BLOB;
        default: return M_WALK;
    }
}

// The body transform of a pose, applied to the vertices a creature just added to the draw list (sprite, accessories and vector art alike).
struct PoseXf {
    ImVec2 pivot, off;
    float sx = 1, sy = 1, rot = 0;
    bool identity() const { return sx == 1.f && sy == 1.f && rot == 0.f && off.x == 0.f && off.y == 0.f; }
};
inline void applyXf(ImDrawList* dl, int v0, const PoseXf& xf) {
    if (xf.identity()) return;
    const float cs = std::cos(xf.rot), sn = std::sin(xf.rot);
    ImDrawVert* v = dl->VtxBuffer.Data;
    for (int i = v0; i < dl->VtxBuffer.Size; ++i) {
        const float x = (v[i].pos.x - xf.pivot.x) * xf.sx, y = (v[i].pos.y - xf.pivot.y) * xf.sy;
        v[i].pos = ImVec2(xf.pivot.x + x * cs - y * sn + xf.off.x, xf.pivot.y + x * sn + y * cs + xf.off.y);
    }
}
inline void rotateVerts(ImDrawList* dl, int v0, int v1, ImVec2 c, float ang) {
    const float cs = std::cos(ang), sn = std::sin(ang);
    ImDrawVert* v = dl->VtxBuffer.Data;
    for (int i = v0; i < v1 && i < dl->VtxBuffer.Size; ++i) {
        const float x = v[i].pos.x - c.x, y = v[i].pos.y - c.y;
        v[i].pos = ImVec2(c.x + x * cs - y * sn, c.y + x * sn + y * cs);
    }
}
// A tool or weapon swing, act 0..1: wind up, strike, recover. Returns radians (positive = down in front of the body).
inline float swingAngle(float act) {
    if (act < 0.5f) return lerp(-0.2f, -1.1f, act / 0.5f);
    if (act < 0.65f) return lerp(-1.1f, 1.2f, (act - 0.5f) / 0.15f);
    return lerp(1.2f, -0.2f, (act - 0.65f) / 0.35f);
}

// Walking, idling and flying bends of the plain sprite; the Anim layer calls these too, then adds its own events on top.
inline void ambientPose(AnimPose& po, int kind, float time, float rnd, bool hasFrames) {
    po.time = time;
    switch (motionOf(kind)) {
        case M_FLY:
            if (kind == K_DRAGON || kind == K_DRAKE) po.bob = std::sin(time * 4.f + rnd * 6.f) * 0.18f, po.rot = std::sin(time * 4.f + rnd * 6.f + 1.f) * 0.05f;
            else if (kind == K_BUTTERFLY || kind == K_BEE) po.bob = (0.5f + 0.5f * std::sin(time * 6.f + rnd * 6.f)) * 0.3f, po.rot = std::sin(time * 9.f + rnd * 6.f) * 0.12f, po.sx = 1.f + 0.14f * std::sin(time * 24.f + rnd * 6.f);
            else po.bob = std::sin(time * 3.f + rnd * 6.f) * 0.1f, po.rot = std::sin(time * 2.f + rnd * 5.f) * 0.04f;
            break;
        case M_SWIM:
            po.bob = std::sin(time * 2.f + rnd * 6.f) * 0.08f, po.rot = std::sin(time * 5.f + rnd * 6.f) * 0.09f;
            break;
        case M_BLOB:
            if (po.moving) po.sy = 1.f + 0.14f * std::sin(po.phase), po.sx = 1.f - 0.1f * std::sin(po.phase), po.bob = std::max(0.f, std::sin(po.phase)) * 0.18f;
            else po.sy = 1.f + 0.03f * std::sin(time * 2.f + rnd * 9.f), po.sx = 1.f - 0.02f * std::sin(time * 2.f + rnd * 9.f);
            break;
        default:
            if (po.moving) {
                const float a = hasFrames ? 0.5f : 1.f; // walk sheets carry the bob themselves
                po.bob = std::fabs(std::sin(po.phase)) * 0.11f * a * po.stride, po.rot = std::sin(po.phase) * 0.045f * a * po.stride, po.sy = 1.f + 0.03f * a * std::sin(po.phase * 2.f);
            } else po.sy = 1.f + 0.02f * std::sin(time * 2.1f + rnd * 9.f); // breathing
            break;
    }
}
inline AnimPose basicPose(int kind, float time, unsigned flags, uint32_t seed) {
    AnimPose po;
    const float rnd = spriteRnd(seed);
    po.moving = (flags & CF_MOVING) != 0;
    po.phase = time * spriteRate(kind) + rnd * 6.28f;
    ambientPose(po, kind, time, rnd, SpriteAtlas::instance().hasFrames(kind));
    return po;
}

// One creature. p = feet-ish centre, s = its radius in pixels, f = +1 facing right / -1 left, body = its fur or skin,
// trim = its realm's colour, nt = the night tint, seed = an id so individuals differ a little.
inline void drawCreatureVector(ImDrawList* dl, ImVec2 p, float s, int kind, ImU32 body, ImU32 trim, float f, float time, unsigned flags, const float* nt,
                               uint32_t seed = 0, bool bake = false) {
    auto C = [&](int r, int g, int b, int a = 255) { return IM_COL32(int(r * nt[0]), int(g * nt[1]), int(b * nt[2]), a); };
    float oy = 0.f; // whole-body vertical offset in radii (hops)
    auto P = [&](float x, float y) { return ImVec2(p.x + x * s * f, p.y + (y + oy) * s); };
    const int SM = bake ? 3 : 1;                // baked at high resolution: more polygon segments
    const bool hi = s >= 5.f || bake;           // enough pixels for the fine layers
    const bool mv = flags & CF_MOVING;
    const float rnd = spriteRnd(seed);
    const uint32_t variant = seed % uint32_t(PHENOTYPES); // phenotype: which of the kind's colour sets this one wears
    if (const Rgb* set = coatSets(kind)) body = C(set[variant].r, set[variant].g, set[variant].b);
    else if (const Rgb* sk = skinSets(kind)) body = C(sk[variant].r, sk[variant].g, sk[variant].b);
    const int pattern = markPattern(kind, variant);
    const float ph = time * 9.f + rnd * 6.28f;  // walk phase
    const float walk = mv ? std::sin(ph) : 0.f, walk2 = mv ? std::cos(ph) : 0.f;
    const float idle = std::sin(time * 2.1f + rnd * 9.f);
    const float lw = std::max(1.f, s * 0.13f);
    auto edge = [&](ImU32 c) { return mulc(c, 0.36f); };
    auto blob = [&](float x, float y, float rx, float ry, ImU32 col) { // shaded, outlined ellipse
        dl->AddEllipseFilled(P(x, y), {rx * s + lw * 0.8f, ry * s + lw * 0.8f}, edge(col), 0, 16 * SM);
        if (hi) {
            dl->AddEllipseFilled(P(x, y), {rx * s, ry * s}, mixc(mulc(col, 0.7f), C(70, 44, 100), 0.16f), 0, 16 * SM); // shadows lean cool
            dl->AddEllipseFilled(P(x, y - ry * 0.12f), {rx * s * 0.95f, ry * s * 0.84f}, col, 0, 16 * SM);
            dl->AddEllipseFilled(P(x - rx * 0.22f, y - ry * 0.42f), {rx * s * 0.5f, ry * s * 0.26f}, alphac(mixc(col, IM_COL32(255, 255, 255, 255), 0.45f), 120), 0, 12 * SM);
        } else
            dl->AddEllipseFilled(P(x, y), {rx * s, ry * s}, col, 0, 12 * SM);
    };
    auto rect = [&](ImVec2 a, ImVec2 b, ImU32 col, float r = 0.f) { // facing left flips x, and ImGui draws a rounded rect with reversed corners as spikes
        dl->AddRectFilled({std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)}, col, r);
    };
    auto limb = [&](float x0, float y0, float x1, float y1, ImU32 col, float w) { // a rounded, outlined bone
        dl->AddLine(P(x0, y0), P(x1, y1), edge(col), lw * (w + 1.3f));
        dl->AddLine(P(x0, y0), P(x1, y1), col, lw * w);
        if (hi) dl->AddCircleFilled(P(x1, y1), lw * w * 0.55f, col, 8 * SM);
    };
    auto tri = [&](float x0, float y0, float x1, float y1, float x2, float y2, ImU32 col) {
        dl->AddTriangleFilled(P(x0, y0), P(x1, y1), P(x2, y2), edge(col));
        const float cx = (x0 + x1 + x2) / 3, cy = (y0 + y1 + y2) / 3, k = 0.82f;
        dl->AddTriangleFilled(P(cx + (x0 - cx) * k, cy + (y0 - cy) * k), P(cx + (x1 - cx) * k, cy + (y1 - cy) * k), P(cx + (x2 - cx) * k, cy + (y2 - cy) * k), col);
    };
    auto eye = [&](float x, float y, ImU32 col, float r = 0.11f) {
        dl->AddCircleFilled(P(x, y), std::max(1.2f, s * r) + (hi ? lw * 0.4f : 0), C(20, 18, 22), 8 * SM);
        if (hi) dl->AddCircleFilled(P(x, y), std::max(1.f, s * r * 0.8f), col, 8 * SM);
        else dl->AddCircleFilled(P(x, y), std::max(1.f, s * r), col, 6);
        if (s >= 7.f) dl->AddCircleFilled(P(x + r * 0.35f, y - r * 0.35f), std::max(0.8f, s * r * 0.3f), IM_COL32(255, 255, 255, 230), 5);
    };
    // A leg that swings and lifts. ph0 offsets the phase so diagonal pairs move together.
    auto leg = [&](float x, float hipY, float len, float ph0, ImU32 col, float w) {
        const float sw = mv ? std::sin(ph + ph0) * 0.42f : 0.f, lift = mv ? std::max(0.f, std::cos(ph + ph0)) * 0.22f : 0.f;
        const float fx = x + sw, fy = hipY + len - lift;                 // foot
        const float kx = x + sw * 0.55f + 0.1f, ky = hipY + len * 0.5f - lift * 0.4f; // knee, bent forward
        limb(x, hipY, kx, ky, col, w * 1.35f);                          // thick thigh
        limb(kx, ky, fx, fy, mulc(col, 0.92f), w * 0.85f);               // slimmer shin
        dl->AddEllipseFilled(P(fx + 0.04f, fy + 0.02f), {s * 0.14f + lw * 0.5f, s * 0.08f + lw * 0.4f}, mulc(col, 0.4f), 0, 10 * SM); // hoof or paw
    };
    const ImU32 white = C(246, 244, 238), dark = C(36, 30, 34);
    const ImU32 belly = mixc(body, IM_COL32(int(255 * nt[0]), int(244 * nt[1]), int(224 * nt[2]), 255), 0.55f);
    // Markings over a body ellipse: none, spots, stripes or a pale belly, chosen by the phenotype.
    auto marks = [&](float cx, float cy, float rx, float ry) {
        if (pattern == 0) return;
        const float lum = 0.299f * float((body >> IM_COL32_R_SHIFT) & 255) + 0.587f * float((body >> IM_COL32_G_SHIFT) & 255) + 0.114f * float((body >> IM_COL32_B_SHIFT) & 255);
        const ImU32 mk = alphac(lum > 150.f ? mulc(body, 0.6f) : mixc(body, white, 0.4f), 205);
        if (pattern == 1) {
            for (int i = 0; i < 6; ++i) {
                const float a = float(i) * 2.4f + rnd * 6.f, d = 0.15f + 0.55f * std::fmod(float(i) * 0.37f + rnd, 1.f);
                dl->AddCircleFilled(P(cx + std::cos(a) * rx * d, cy + std::sin(a) * ry * d * 0.9f), std::max(1.f, s * (0.06f + 0.035f * float(i % 3))), mk, 8 * SM);
            }
        } else if (pattern == 2) {
            for (int i = -2; i <= 2; ++i) {
                const float u = float(i) * 0.3f, h = ry * std::sqrt(std::max(0.f, 1.f - u * u)) * 0.85f;
                dl->AddLine(P(cx + u * rx, cy - h), P(cx + u * rx + 0.05f, cy + h), mk, std::max(1.2f, lw * 0.9f));
            }
        } else
            dl->AddEllipseFilled(P(cx, cy + ry * 0.42f), {rx * s * 0.8f, ry * s * 0.42f}, alphac(mixc(body, white, 0.55f), 170), 0, 14 * SM);
    };

    switch (kind) {
        case K_RABBIT: {
            if (mv) oy = -std::fabs(std::sin(ph * 0.75f)) * 0.5f;
            const float ear = std::sin(time * 0.9f + rnd * 7.f) * 0.06f;
            blob(-0.5f, 0.5f, 0.52f, 0.36f, mulc(body, 0.85f)); // far haunch and foot
            blob(-0.15f, 0.88f, 0.42f, 0.16f, mulc(body, 0.9f));
            limb(0.55f, 0.35f, 0.7f + walk * 0.12f, 0.95f, mulc(body, 0.88f), 0.95f);
            blob(0.0f, 0.05f, 0.98f, 0.7f, body);
            marks(0.0f, 0.05f, 0.98f, 0.7f);
            blob(0.5f, 0.28f, 0.44f, 0.38f, belly);
            blob(-0.45f, 0.35f, 0.55f, 0.5f, body); // near haunch
            blob(-1.0f, 0.0f, 0.25f, 0.25f, white);  // tail
            limb(0.62f, -0.62f, 0.4f + ear, -1.65f, body, 1.35f), limb(0.92f, -0.6f, 1.0f + ear, -1.7f, mulc(body, 0.9f), 1.3f);
            if (hi) limb(0.62f, -0.7f, 0.46f + ear, -1.45f, C(240, 170, 180), 0.5f), limb(0.92f, -0.7f, 0.99f + ear, -1.5f, C(240, 170, 180), 0.5f);
            blob(0.88f, -0.4f, 0.5f, 0.45f, body);
            dl->AddCircleFilled(P(1.32f, -0.3f), std::max(1.2f, s * 0.09f), C(236, 150, 160), 6);
            if (hi) dl->AddLine(P(1.25f, -0.22f), P(1.6f, -0.3f), alphac(white, 200), 1.f), dl->AddLine(P(1.25f, -0.18f), P(1.6f, -0.1f), alphac(white, 200), 1.f);
            eye(1.0f, -0.5f, dark, 0.1f);
            break;
        }
        case K_DEER: {
            const bool stag = (seed & 1) == 0;
            const ImU32 dk = mulc(body, 0.78f);
            leg(-0.7f, 0.3f, 0.95f, PI, dk, 1.0f), leg(0.6f, 0.3f, 0.95f, 0.f, dk, 1.0f); // far legs
            blob(-1.12f, -0.12f, 0.22f, 0.18f, white);                                      // tail
            limb(0.7f, -0.1f, 1.1f, -0.85f + idle * 0.02f, body, 2.4f);                    // neck
            blob(0.0f, 0.0f, 1.12f, 0.56f, body);
            marks(0.0f, 0.0f, 1.12f, 0.56f);
            dl->AddEllipseFilled(P(0.0f, 0.3f), {s * 0.9f, s * 0.2f}, alphac(belly, 150), 0, 14);
            if (hi)
                for (int i = 0; i < 5; ++i) dl->AddCircleFilled(P(-0.6f + i * 0.32f, -0.22f + 0.08f * std::sin(float(i) * 2.f)), std::max(1.f, s * 0.07f), alphac(white, 190), 5); // dappled back
            leg(-0.62f, 0.32f, 0.98f, 0.f, body, 1.1f), leg(0.72f, 0.32f, 0.98f, PI, body, 1.1f);
            blob(1.2f, -0.92f, 0.42f, 0.3f, body), blob(1.52f, -0.82f, 0.22f, 0.16f, belly);
            dl->AddCircleFilled(P(1.68f, -0.84f), std::max(1.2f, s * 0.07f), dark, 6);
            tri(0.98f, -1.1f, 1.12f, -1.5f, 1.2f, -1.08f, body); // ear
            if (stag) { // antlers
                const ImU32 ant = C(232, 220, 190);
                limb(1.2f, -1.14f, 1.02f, -1.75f, ant, 0.6f), limb(1.04f, -1.45f, 0.78f, -1.62f, ant, 0.5f), limb(1.08f, -1.62f, 1.25f, -1.95f, ant, 0.5f);
                limb(1.32f, -1.1f, 1.45f, -1.7f, ant, 0.6f), limb(1.4f, -1.4f, 1.68f, -1.55f, ant, 0.5f);
            }
            eye(1.34f, -0.96f, dark, 0.09f);
            break;
        }
        case K_WOLF: {
            const ImU32 dk = mulc(body, 0.72f), light = mixc(body, white, 0.35f);
            leg(-0.62f, 0.25f, 0.95f, PI, dk, 1.0f), leg(0.55f, 0.25f, 0.95f, 0.f, dk, 1.0f);
            const float sway = mv ? std::sin(ph * 0.5f) * 0.12f : idle * 0.05f;
            limb(-0.95f, -0.05f, -1.4f, 0.15f + sway, body, 1.7f), limb(-1.4f, 0.15f + sway, -1.7f, 0.5f + sway, dk, 1.3f); // bushy tail
            blob(0.0f, 0.0f, 1.12f, 0.52f, body);
            marks(0.0f, 0.0f, 1.12f, 0.52f);
            blob(0.2f, -0.18f, 0.7f, 0.28f, dk);                // darker saddle
            blob(0.55f, 0.18f, 0.5f, 0.32f, light);              // pale chest ruff
            leg(-0.55f, 0.28f, 0.97f, 0.f, body, 1.15f), leg(0.62f, 0.28f, 0.97f, PI, body, 1.15f);
            blob(1.0f, -0.3f, 0.44f, 0.38f, body);
            blob(1.45f, -0.2f, 0.34f, 0.19f, light);             // muzzle
            dl->AddCircleFilled(P(1.76f, -0.26f), std::max(1.3f, s * 0.08f), dark, 6);
            tri(0.78f, -0.5f, 1.02f, -1.1f, 1.12f, -0.52f, dk), tri(1.0f, -0.52f, 1.26f, -1.05f, 1.28f, -0.46f, body); // ears
            if (hi) dl->AddLine(P(1.55f, -0.08f), P(1.25f, -0.05f), alphac(dark, 190), 1.f);
            eye(1.14f, -0.38f, C(252, 214, 70), 0.09f);
            break;
        }
        case K_BEAR: {
            const ImU32 dk = mulc(body, 0.72f);
            leg(-0.6f, 0.45f, 0.62f, PI, dk, 1.9f), leg(0.55f, 0.45f, 0.62f, 0.f, dk, 1.9f);
            blob(-1.0f, 0.1f, 0.22f, 0.2f, body); // stub tail
            blob(0.0f, 0.05f, 1.05f, 0.86f, body);
            marks(0.0f, 0.05f, 1.05f, 0.86f);
            blob(0.4f, -0.45f, 0.5f, 0.38f, mulc(body, 1.08f)); // shoulder hump
            leg(-0.55f, 0.5f, 0.6f, 0.f, body, 2.1f), leg(0.62f, 0.5f, 0.6f, PI, body, 2.1f);
            if (hi) dl->AddEllipseFilled(P(0.62f, 1.1f), {s * 0.22f, s * 0.1f}, mulc(body, 0.5f), 0, 8);
            blob(0.5f, -0.98f, 0.2f, 0.2f, body), blob(1.05f, -0.92f, 0.2f, 0.2f, body); // round ears
            blob(0.8f, -0.5f, 0.52f, 0.46f, body);
            blob(1.2f, -0.38f, 0.3f, 0.24f, C(204, 164, 122));
            dl->AddCircleFilled(P(1.4f, -0.46f), std::max(1.4f, s * 0.09f), dark, 6);
            eye(0.95f, -0.62f, dark, 0.08f);
            break;
        }
        case K_BOAR: {
            const ImU32 dk = mulc(body, 0.7f);
            leg(-0.55f, 0.3f, 0.7f, PI, dk, 1.1f), leg(0.45f, 0.3f, 0.7f, 0.f, dk, 1.1f);
            limb(-0.95f, 0.0f, -1.25f, -0.2f + idle * 0.05f, dk, 0.5f); // curly tail
            blob(0.0f, 0.0f, 1.02f, 0.62f, body);
            marks(0.0f, 0.0f, 1.02f, 0.62f);
            if (hi) // bristled mane along the spine
                for (int i = 0; i < 7; ++i) tri(-0.8f + i * 0.28f, -0.5f, -0.68f + i * 0.28f, -0.98f - 0.06f * (i % 2), -0.56f + i * 0.28f, -0.52f, dk);
            else tri(-0.7f, -0.45f, 0.6f, -0.5f, -0.1f, -0.95f, dk);
            leg(-0.5f, 0.32f, 0.72f, 0.f, body, 1.2f), leg(0.5f, 0.32f, 0.72f, PI, body, 1.2f);
            blob(0.92f, 0.0f, 0.46f, 0.4f, body);
            blob(1.34f, 0.12f, 0.24f, 0.2f, C(218, 164, 154));
            limb(1.15f, 0.3f, 1.3f, -0.12f, C(250, 246, 226), 0.55f); // tusk
            tri(0.72f, -0.3f, 0.86f, -0.66f, 0.98f, -0.3f, dk);
            eye(1.02f, -0.1f, dark, 0.08f);
            break;
        }
        case K_FISH: {
            const float sway = std::sin(time * 6.f + rnd * 6.28f) * 0.28f;
            tri(-0.55f, 0.0f, -1.45f, -0.55f + sway, -1.45f, 0.55f + sway, mulc(body, 0.9f)); // tail
            tri(-0.2f, -0.4f, 0.25f, -0.4f, 0.0f, -0.82f, mulc(body, 0.8f));                  // dorsal fin
            blob(0.0f, 0.0f, 0.92f, 0.5f, body);
            marks(0.0f, 0.0f, 0.92f, 0.5f);
            if (hi) {
                dl->AddEllipseFilled(P(0.0f, 0.22f), {s * 0.8f, s * 0.2f}, alphac(white, 120), 0, 12); // pale belly
                dl->AddLine(P(-0.5f, 0.0f), P(0.6f, 0.0f), alphac(white, 110), 1.f);
                dl->AddLine(P(0.0f, -0.35f), P(-0.05f, 0.4f), alphac(mulc(body, 0.5f), 150), 1.f);
            }
            eye(0.55f, -0.12f, white, 0.11f);
            break;
        }
        case K_DRAGON: {
            const float flap = std::sin(time * 7.f + rnd * 6.28f) * 0.55f;
            const ImU32 skin = mulc(body, 0.62f), wing = mixc(body, C(60, 10, 20), 0.35f), cream = C(248, 196, 120);
            dl->AddEllipseFilled({p.x, p.y + s * 1.6f}, {s * 1.0f, s * 0.3f}, IM_COL32(0, 0, 0, 70), 0, 12); // it flies: a shadow on the ground
            // far wing
            tri(0.2f, -0.2f, -0.7f, -1.9f - flap, 0.7f, -0.45f, mulc(wing, 0.8f));
            // tail
            limb(-1.0f, 0.1f, -1.6f, 0.3f + 0.1f * flap, body, 1.9f), limb(-1.6f, 0.3f + 0.1f * flap, -2.2f, 0.1f + 0.2f * flap, skin, 1.2f);
            tri(-2.1f, 0.1f + 0.2f * flap, -2.6f, -0.1f + 0.3f * flap, -2.2f, 0.35f + 0.2f * flap, C(160, 30, 36));
            // legs
            limb(-0.4f, 0.35f, -0.55f, 0.85f, skin, 1.1f), limb(0.35f, 0.35f, 0.55f, 0.85f, skin, 1.1f);
            blob(0.0f, 0.0f, 1.2f, 0.5f, body);
            marks(0.0f, 0.0f, 1.2f, 0.5f);
            dl->AddEllipseFilled(P(0.05f, 0.3f), {s * 0.95f, s * 0.17f}, alphac(cream, 200), 0, 14); // belly plates
            if (hi) for (int i = 0; i < 5; ++i) dl->AddLine(P(-0.6f + i * 0.3f, 0.16f), P(-0.6f + i * 0.3f, 0.42f), alphac(mulc(cream, 0.6f), 160), 1.f);
            for (int i = 0; i < 5; ++i) tri(-0.85f + i * 0.4f, -0.42f, -0.7f + i * 0.4f, -0.78f, -0.55f + i * 0.4f, -0.42f, skin); // back spikes
            limb(0.9f, -0.15f, 1.3f, -0.72f, body, 2.1f);                                        // neck
            blob(1.52f, -0.78f, 0.4f, 0.29f, body);                                              // skull
            blob(1.9f, -0.66f, 0.38f, 0.15f, body);                                              // upper jaw
            const float gape = 0.07f + (mv ? 0.f : 0.03f * (idle + 1.f));
            blob(1.82f, -0.46f + gape, 0.32f, 0.1f, mulc(body, 0.8f));                           // lower jaw
            if (hi) for (int i = 0; i < 3; ++i) tri(1.7f + i * 0.16f, -0.53f, 1.78f + i * 0.16f, -0.53f, 1.74f + i * 0.16f, -0.4f, white); // teeth
            dl->AddCircleFilled(P(2.12f, -0.7f), std::max(1.2f, s * 0.05f), dark, 5);              // nostril
            limb(1.34f, -1.0f, 0.95f, -1.3f, cream, 0.6f), limb(1.5f, -1.02f, 1.2f, -1.4f, cream, 0.55f); // horns
            eye(1.5f, -0.88f, C(255, 230, 80), 0.1f);
            // near wing, over the body
            tri(0.15f, -0.15f, -1.05f, -2.0f - flap * 1.3f, 0.95f, -0.4f, wing);
            if (hi) limb(0.15f, -0.15f, -1.05f, -2.0f - flap * 1.3f, skin, 0.5f), limb(0.15f, -0.15f, 0.2f, -1.9f - flap * 1.2f, skin, 0.4f);
            tri(0.15f, -0.15f, 0.2f, -1.9f - flap * 1.2f, 0.95f, -0.4f, mulc(wing, 1.1f));
            break;
        }
        case K_SERPENT: {
            const ImU32 dk = mulc(body, 0.7f), frill = C(236, 128, 70);
            // ripples where it breaks the surface
            for (int i = 0; i < 3; ++i) dl->AddEllipse(P(-0.9f + i * 0.9f, 0.62f), {s * (0.55f + 0.1f * std::sin(time * 2.f + i)), s * 0.16f}, C(230, 245, 250, 110), 0, 12, 1.3f);
            for (int i = 0; i < 3; ++i) { // three humps rising and sinking in turn
                const float rise = 0.5f + 0.25f * std::sin(time * 3.f + i * 1.5f + rnd * 6.f);
                const float cx = -1.3f + i * 0.85f;
                dl->AddEllipseFilled(P(cx, 0.65f - rise * 0.5f), {s * 0.55f + lw, s * (rise + 0.04f)}, edge(body), 0, 16);
                dl->AddEllipseFilled(P(cx, 0.65f - rise * 0.5f), {s * 0.55f, s * rise}, i % 2 ? dk : body, 0, 16);
                if (hi) {
                    dl->AddEllipseFilled(P(cx - 0.12f, 0.65f - rise * 0.95f), {s * 0.28f, s * rise * 0.26f}, alphac(white, 100), 0, 10);
                    for (int k = 0; k < 3; ++k) dl->AddLine(P(cx - 0.3f + k * 0.3f, 0.65f - rise * 0.6f), P(cx - 0.3f + k * 0.3f, 0.65f - rise * 0.15f), alphac(mulc(body, 0.55f), 120), 1.f); // scale rows
                }
            }
            tri(-1.9f, 0.55f, -2.6f, 0.2f + 0.15f * std::sin(time * 4.f), -2.0f, 0.8f, dk); // tail fluke
            limb(0.5f, 0.45f, 0.78f, -0.1f, body, 2.9f), limb(0.78f, -0.1f, 0.98f, -0.62f, body, 2.7f); // curving neck
            tri(0.8f, -1.0f, 1.14f, -0.92f, 0.78f, -1.7f, frill), tri(0.68f, -0.85f, 0.92f, -1.0f, 0.45f, -1.45f, mulc(frill, 0.8f)), tri(0.6f, -0.7f, 0.8f, -0.9f, 0.32f, -1.1f, mulc(frill, 0.65f)); // head frill
            blob(1.15f, -0.8f, 0.55f, 0.36f, body);
            blob(1.55f, -0.7f, 0.3f, 0.15f, mulc(body, 0.9f));
            if (hi) dl->AddLine(P(1.8f, -0.68f), P(1.25f, -0.62f), alphac(dark, 220), 1.1f);
            eye(1.28f, -0.92f, C(255, 226, 80), 0.11f);
            break;
        }
        case K_FOX: {
            const ImU32 dk = mulc(body, 0.7f), sock = mulc(body, 0.38f), tip = white;
            const float sway = mv ? std::sin(ph * 0.5f) * 0.1f : idle * 0.05f;
            leg(-0.6f, 0.25f, 0.95f, PI, sock, 1.0f), leg(0.55f, 0.25f, 0.95f, 0.f, sock, 1.0f);
            blob(-1.15f, -0.28f + sway, 0.78f, 0.4f, body);       // the big brush, rising from the rump
            blob(-1.78f, -0.5f + sway, 0.34f, 0.28f, tip);         // white tip
            blob(0.0f, 0.0f, 1.0f, 0.46f, body);
            marks(0.0f, 0.0f, 1.0f, 0.46f);
            blob(0.55f, 0.2f, 0.48f, 0.28f, tip);                  // white chest
            leg(-0.55f, 0.28f, 0.97f, 0.f, sock, 1.1f), leg(0.62f, 0.28f, 0.97f, PI, sock, 1.1f);
            blob(1.0f, -0.32f, 0.42f, 0.36f, body);
            blob(1.0f, -0.1f, 0.3f, 0.16f, tip);                   // pale cheek
            blob(1.45f, -0.2f, 0.3f, 0.15f, mixc(body, white, 0.5f));
            dl->AddCircleFilled(P(1.74f, -0.24f), std::max(1.3f, s * 0.08f), dark, 6);
            tri(0.74f, -0.5f, 0.88f, -1.2f, 1.08f, -0.52f, body), tri(1.0f, -0.5f, 1.16f, -1.14f, 1.3f, -0.46f, dk); // tall ears
            tri(0.8f, -0.56f, 0.88f, -1.0f, 1.0f, -0.56f, dark);
            eye(1.18f, -0.38f, C(250, 200, 70), 0.09f);
            break;
        }
        case K_FROG: {
            if (mv) oy = -std::fabs(std::sin(ph * 0.8f)) * 0.45f;
            const ImU32 dk = mulc(body, 0.72f);
            blob(-0.6f, 0.55f, 0.55f, 0.32f, dk);                   // folded hind leg
            blob(-0.1f, 0.88f, 0.5f, 0.14f, dk);
            blob(0.0f, 0.15f, 0.92f, 0.62f, body);
            marks(0.0f, 0.15f, 0.92f, 0.62f);
            blob(0.55f, 0.4f, 0.4f, 0.26f, belly);                  // pale throat
            limb(0.62f, 0.5f, 0.8f + walk * 0.08f, 1.0f, dk, 1.0f);
            blob(0.6f, -0.12f, 0.52f, 0.42f, body);
            dl->AddLine(P(1.05f, 0.0f), P(0.3f, 0.14f), alphac(dark, 220), std::max(1.f, lw * 0.9f)); // a wide mouth
            for (float ex : {0.35f, 0.75f}) {
                blob(ex, -0.62f, 0.24f, 0.22f, body);
                dl->AddCircleFilled(P(ex + 0.04f, -0.62f), std::max(1.6f, s * 0.15f), white, 8 * SM);
                dl->AddCircleFilled(P(ex + 0.07f, -0.62f), std::max(1.f, s * 0.08f), dark, 6 * SM);
            }
            break;
        }
        case K_SNAKE: {
            const int n = 10;
            ImVec2 head{};
            for (int i = 0; i < n; ++i) { // a wavy chain of rings, tail first
                const float t = float(i) / float(n - 1), x = -1.6f + t * 2.7f, y = 0.55f + std::sin(time * 4.f + t * 6.5f + rnd * 6.f) * 0.2f * (1.f - t * 0.35f);
                const float r = 0.09f + 0.22f * std::min(1.f, t * 1.6f) * (t > 0.85f ? 0.92f : 1.f);
                const ImU32 band = (i % 2) && pattern != 0 ? mulc(body, 0.62f) : body;
                blob(x, y, r, r * 0.95f, band);
                if (pattern == 3 && i % 2 == 0) dl->AddEllipseFilled(P(x, y + r * 0.35f), {r * s * 0.7f, r * s * 0.35f}, alphac(belly, 150), 0, 10 * SM);
                if (i == n - 1) head = P(x, y);
            }
            const float hx = 1.15f, hy = 0.55f + std::sin(time * 4.f + 6.5f + rnd * 6.f) * 0.13f;
            blob(hx, hy, 0.34f, 0.24f, body);
            if (std::sin(time * 5.f + rnd * 9.f) > 0.4f) { // tongue flick
                dl->AddLine(P(hx + 0.3f, hy + 0.02f), P(hx + 0.62f, hy + 0.02f), C(210, 50, 70), std::max(1.f, lw * 0.7f));
                dl->AddLine(P(hx + 0.62f, hy + 0.02f), P(hx + 0.75f, hy - 0.06f), C(210, 50, 70), std::max(1.f, lw * 0.6f));
                dl->AddLine(P(hx + 0.62f, hy + 0.02f), P(hx + 0.75f, hy + 0.1f), C(210, 50, 70), std::max(1.f, lw * 0.6f));
            }
            eye(hx + 0.12f, hy - 0.08f, C(250, 220, 70), 0.08f);
            (void)head;
            break;
        }
        case K_TURTLE: {
            const ImU32 skin = mixc(body, C(200, 190, 120), 0.45f), dk = mulc(body, 0.62f);
            const float step = mv ? walk * 0.12f : 0.f;
            blob(-0.5f + step, 0.62f, 0.22f, 0.2f, skin), blob(0.5f - step, 0.62f, 0.22f, 0.2f, skin); // stubby legs
            tri(-1.0f, 0.3f, -1.4f, 0.45f, -0.95f, 0.5f, skin);                                      // tail
            blob(1.15f, 0.05f, 0.4f, 0.32f, skin);
            eye(1.3f, -0.02f, dark, 0.08f);
            dl->AddLine(P(1.35f, 0.14f), P(1.05f, 0.14f), alphac(dark, 200), 1.f);
            blob(0.0f, 0.1f, 1.08f, 0.78f, body);                                                      // the shell
            blob(0.0f, 0.5f, 1.06f, 0.2f, dk);                                                         // its rim
            if (hi) {
                for (int i = -1; i <= 1; ++i) dl->AddLine(P(i * 0.42f, -0.5f), P(i * 0.34f, 0.4f), alphac(dk, 190), std::max(1.f, lw * 0.9f));
                dl->AddLine(P(-0.8f, -0.1f), P(0.8f, -0.1f), alphac(dk, 190), std::max(1.f, lw * 0.9f));
            }
            marks(0.0f, 0.1f, 1.08f, 0.78f);
            break;
        }
        case K_PENGUIN: {
            if (mv) oy = std::sin(ph) * 0.05f;
            const ImU32 orange = C(240, 150, 50), dk = mulc(body, 0.6f);
            const float sway = mv ? walk * 0.25f : 0.f;
            blob(-0.3f + sway * 0.3f, 1.0f, 0.3f, 0.12f, orange), blob(0.3f - sway * 0.3f, 1.0f, 0.3f, 0.12f, orange);
            limb(-0.62f, 0.0f, -0.95f, 0.6f + sway, dk, 1.4f);
            blob(0.0f, 0.1f, 0.74f, 1.0f, body);
            blob(0.14f, 0.25f, 0.5f, 0.78f, white);
            limb(0.62f, 0.0f, 0.95f, 0.6f - sway, dk, 1.4f);
            blob(0.08f, -0.95f, 0.5f, 0.45f, body);
            blob(0.22f, -0.82f, 0.32f, 0.26f, white);
            marks(0.0f, 0.1f, 0.74f, 1.0f);
            tri(0.5f, -0.92f, 1.0f, -0.82f, 0.5f, -0.68f, orange);
            dl->AddEllipseFilled(P(-0.15f, -1.1f), {s * 0.12f, s * 0.08f}, alphac(C(250, 220, 90), 200), 0, 8 * SM); // a yellow crest
            eye(0.34f, -1.0f, white, 0.09f);
            break;
        }
        case K_CRAB: {
            const ImU32 dk = mulc(body, 0.65f);
            for (int i = 0; i < 3; ++i) { // six legs scuttling
                const float sw = mv ? std::sin(ph + float(i)) * 0.14f : 0.f;
                limb(-0.35f - i * 0.18f, 0.3f, -0.85f - i * 0.2f + sw, 0.95f, dk, 0.7f), limb(0.35f + i * 0.18f, 0.3f, 0.85f + i * 0.2f - sw, 0.95f, dk, 0.7f);
            }
            blob(0.0f, 0.1f, 0.95f, 0.55f, body);
            marks(0.0f, 0.1f, 0.95f, 0.55f);
            for (int side = -1; side <= 1; side += 2) { // raised claws
                const float cl = float(side);
                limb(cl * 0.75f, -0.05f, cl * 1.15f, -0.5f + 0.1f * idle, body, 1.3f);
                blob(cl * 1.25f, -0.75f + 0.1f * idle, 0.3f, 0.26f, body);
                dl->AddLine(P(cl * 1.25f, -0.75f), P(cl * 1.35f, -0.62f), alphac(dark, 210), std::max(1.f, lw * 0.8f));
                limb(cl * 0.22f, -0.3f, cl * 0.28f, -0.62f, body, 0.5f);
                eye(cl * 0.28f, -0.68f, white, 0.1f);
            }
            break;
        }
        case K_BUTTERFLY: {
            const float flap = 0.3f + 0.7f * std::fabs(std::sin(time * 11.f + rnd * 6.f));
            oy = -0.4f + std::sin(time * 3.f + rnd * 5.f) * 0.1f;
            const ImU32 wing2 = mixc(body, white, 0.35f), edgeC = mulc(body, 0.55f);
            for (int side = -1; side <= 1; side += 2) {
                const float sd = float(side);
                blob(sd * 0.55f * flap, -0.5f, 0.6f * flap, 0.52f, body);        // upper wing
                blob(sd * 0.42f * flap, 0.2f, 0.4f * flap, 0.36f, wing2);          // lower wing
                dl->AddCircleFilled(P(sd * 0.62f * flap, -0.55f), std::max(1.f, s * 0.12f * flap), pattern == 1 ? alphac(white, 230) : alphac(edgeC, 200), 8 * SM);
                if (pattern >= 2) dl->AddCircleFilled(P(sd * 0.45f * flap, 0.22f), std::max(1.f, s * 0.08f * flap), alphac(edgeC, 200), 8 * SM);
            }
            limb(0.0f, -0.45f, 0.0f, 0.5f, mulc(body, 0.4f), 1.3f);
            dl->AddCircleFilled(P(0.0f, -0.55f), std::max(1.5f, s * 0.12f), mulc(body, 0.35f), 8 * SM);
            dl->AddLine(P(0.0f, -0.6f), P(-0.25f, -0.95f), alphac(dark, 220), 1.f), dl->AddLine(P(0.0f, -0.6f), P(0.25f, -0.95f), alphac(dark, 220), 1.f);
            break;
        }
        case K_TROLL: {
            const ImU32 dk = mulc(body, 0.7f), hide = C(116, 84, 52);
            limb(-0.4f, 0.8f, -0.45f, 1.45f + walk * 0.12f, dk, 2.6f), limb(0.4f, 0.8f, 0.45f, 1.45f - walk * 0.12f, dk, 2.6f);
            limb(-0.65f, -0.1f, -1.1f, 0.75f - walk * 0.1f, dk, 2.2f);
            blob(0.0f, 0.2f, 0.88f, 0.9f, body);
            marks(0.0f, 0.2f, 0.88f, 0.9f);
            blob(0.05f, 0.45f, 0.62f, 0.55f, belly);
            rect(P(-0.62f, 0.78f), P(0.62f, 1.05f), edge(hide), 3.f), rect(P(-0.56f, 0.8f), P(0.56f, 1.0f), hide, 3.f); // loincloth
            if (hi) for (int i = 0; i < 4; ++i) dl->AddCircleFilled(P(-0.5f + i * 0.35f, -0.15f + 0.12f * (i % 2)), std::max(1.f, s * 0.06f), alphac(dk, 200), 5); // warts
            limb(0.62f, -0.1f, 1.3f, 0.55f + walk * 0.1f, body, 2.3f);
            limb(1.3f, 0.55f + walk * 0.1f, 1.62f, -0.95f, C(110, 76, 46), 2.4f); // club
            blob(1.62f, -1.0f, 0.22f, 0.26f, C(96, 66, 40));
            blob(0.15f, -0.85f, 0.5f, 0.42f, body);
            blob(0.5f, -0.78f, 0.18f, 0.16f, mulc(body, 0.85f)); // nose
            blob(-0.2f, -1.2f, 0.34f, 0.16f, C(76, 120, 60)); // a mossy tuft
            limb(0.28f, -0.62f, 0.3f, -0.95f, C(250, 246, 228), 0.5f), limb(0.02f, -0.62f, 0.0f, -0.92f, C(250, 246, 228), 0.5f);
            eye(0.2f, -0.98f, C(255, 226, 80), 0.09f), eye(0.42f, -0.96f, C(255, 226, 80), 0.09f);
            break;
        }
        case K_GOLEM: {
            const ImU32 dk = mulc(body, 0.7f), lt = mixc(body, white, 0.4f), glow = C(120, 232, 255), moss = C(84, 130, 70);
            const float step = mv ? walk * 0.15f : 0.f;
            auto block = [&](float x0, float y0, float x1, float y1, ImU32 col) {
                rect(P(x0, y0), P(x1, y1), edge(col), s * 0.14f);
                rect(P(x0 + 0.04f, y0 + 0.04f), P(x1 - 0.04f, y1 - 0.04f), col, s * 0.12f);
                if (hi) rect(P(x0 + 0.06f, y0 + 0.05f), P(x1 - 0.06f, y0 + 0.16f), alphac(lt, 140), s * 0.08f);
            };
            block(-0.7f, 0.7f + step, -0.12f, 1.5f, dk), block(0.12f, 0.7f - step, 0.7f, 1.5f, dk);
            block(-1.45f, -0.25f, -0.88f, 0.75f - step, dk), block(0.88f, -0.25f, 1.45f, 0.75f + step, dk); // arms
            block(-0.9f, -0.5f, 0.9f, 0.85f, body);                                                    // torso
            block(-0.5f, -1.4f, 0.5f, -0.6f, lt);                                                      // head
            rect(P(-0.95f, -0.62f), P(-0.4f, -0.4f), moss, s * 0.1f), rect(P(0.45f, -0.55f), P(0.9f, -0.4f), moss, s * 0.08f);
            const float pulse = 0.6f + 0.4f * std::sin(time * 2.5f + rnd * 6.f);
            dl->AddCircleFilled(P(0.0f, 0.15f), s * (0.55f + 0.1f * pulse), alphac(glow, int(40 * pulse)), 14);
            dl->AddCircleFilled(P(0.0f, 0.15f), std::max(1.6f, s * 0.2f), glow, 10);
            if (hi) dl->AddLine(P(-0.6f, -0.2f), P(-0.25f, 0.4f), alphac(dark, 200), 1.2f), dl->AddLine(P(0.5f, 0.0f), P(0.7f, 0.6f), alphac(dark, 200), 1.2f);
            eye(-0.2f, -1.02f, glow, 0.1f), eye(0.2f, -1.02f, glow, 0.1f);
            break;
        }
        default: { // the peoples and the undead
            const bool undead = kind == K_UNDEAD;
            const bool wide = kind == K_DEEPWRIGHT;
            const float bw = wide ? 0.66f : 0.5f; // half-width of the torso
            const ImU32 tunic = undead ? C(64, 74, 62) : trim, tunicDk = mulc(tunic, 0.66f);
            const ImU32 skin = mulc(body, 0.92f + 0.14f * rnd); // each person a slightly different tone
            const float swing = mv ? walk * 0.55f : 0.f, bounce = mv ? std::fabs(walk2) * 0.06f : idle * 0.015f;
            oy = -bounce;
            const bool robe = kind == K_DAWNKIN;
            // far arm and leg first
            limb(-bw * 0.8f, -0.15f, -bw * 0.9f - swing * 0.3f, 0.55f + swing * 0.25f, mulc(skin, 0.8f), 0.9f);
            if (!robe) limb(-0.2f, 0.7f, -0.2f - swing * 0.5f, 1.1f, mulc(skin, 0.7f), 1.0f), limb(0.2f, 0.7f, 0.2f + swing * 0.5f, 1.1f, mulc(skin, 0.7f), 1.0f);
            // soldier's shield on the far arm
            if ((flags & CF_SOLDIER) && hi && !bake) {
                dl->AddCircleFilled(P(-bw - 0.1f, 0.35f), s * 0.42f, edge(tunic), 12), dl->AddCircleFilled(P(-bw - 0.1f, 0.35f), s * 0.34f, mixc(tunic, white, 0.15f), 12);
                dl->AddCircleFilled(P(-bw - 0.1f, 0.35f), s * 0.12f, C(210, 210, 216), 8);
            }
            // torso
            if (robe) { // a long robe to the ground
                dl->AddTriangleFilled(P(-bw, -0.3f), P(bw, -0.3f), P(0.0f, 1.12f), edge(tunic));
                dl->AddQuadFilled(P(-bw, -0.3f), P(bw, -0.3f), P(bw * 1.25f, 1.05f), P(-bw * 1.25f, 1.05f), edge(tunic));
                dl->AddQuadFilled(P(-bw + 0.05f, -0.26f), P(bw - 0.05f, -0.26f), P(bw * 1.2f, 1.0f), P(-bw * 1.2f, 1.0f), C(248, 244, 232));
                dl->AddQuadFilled(P(-0.12f, -0.26f), P(0.12f, -0.26f), P(0.2f, 1.0f), P(-0.2f, 1.0f), tunic);
                dl->AddLine(P(-bw * 1.2f, 0.98f), P(bw * 1.2f, 0.98f), C(252, 208, 80), std::max(1.5f, lw));
            } else {
                rect(P(-bw - 0.04f, -0.3f), P(bw + 0.04f, 0.86f), edge(tunic), s * 0.3f);
                rect(P(-bw, -0.26f), P(bw, 0.8f), tunicDk, s * 0.26f);
                rect(P(-bw, -0.26f), P(bw, 0.62f), tunic, s * 0.26f);
                if (hi) rect(P(-bw + 0.06f, -0.2f), P(-bw + 0.28f, 0.45f), alphac(mixc(tunic, white, 0.4f), 110), s * 0.1f);
                dl->AddLine(P(-bw, 0.44f), P(bw, 0.44f), C(70, 48, 32), std::max(1.5f, lw * 1.2f)); // belt
                if (hi) rect(P(-0.06f, 0.4f), P(0.08f, 0.5f), C(236, 200, 90));
            }
            if (undead && hi) { // ragged hem and bare ribs
                for (int i = 0; i < 4; ++i) tri(-bw + i * (bw * 0.5f), 0.78f, -bw + (i + 0.5f) * (bw * 0.5f), 1.15f + 0.08f * (i % 2), -bw + (i + 1) * (bw * 0.5f), 0.78f, tunicDk);
                for (int i = 0; i < 3; ++i) dl->AddLine(P(-0.22f, -0.1f + i * 0.2f), P(0.22f, -0.1f + i * 0.2f), alphac(C(220, 226, 210), 150), 1.f);
            }
            // peoples' own touches that sit behind the head
            if (kind == K_CINDERFOLK) limb(-bw, 0.6f, -bw - 0.5f, 0.95f + swing * 0.1f, C(150, 52, 40), 0.6f); // tail
            // head
            const ImVec2 hc = P(0.0f, -0.82f);
            if (kind == K_HUMAN) { // hair: six styles, six colours
                const Rgb hc2 = hairColor(kind, variant + 2);
                const ImU32 hair = C(hc2.r, hc2.g, hc2.b), hairDk = mulc(hair, 0.7f);
                const int style = int(variant);
                if (style == 1) { // long hair falls behind the head and shoulders
                    dl->AddEllipseFilled({hc.x, hc.y + s * 0.35f}, {s * 0.66f, s * 0.78f}, edge(hair), 0, 16 * SM);
                    dl->AddEllipseFilled({hc.x, hc.y + s * 0.35f}, {s * 0.62f, s * 0.74f}, hairDk, 0, 16 * SM);
                }
                dl->AddCircleFilled(hc, s * 0.56f + lw * 0.8f, edge(skin), 16 * SM);
                dl->AddCircleFilled(hc, s * 0.56f, mixc(mulc(skin, 0.72f), C(70, 44, 100), 0.12f), 16 * SM);
                dl->AddCircleFilled({hc.x, hc.y - s * 0.05f}, s * 0.52f, skin, 16 * SM);
                if (style == 2) { // a mohawk
                    for (int i = -1; i <= 1; ++i) tri(i * 0.2f - 0.12f, -1.25f, i * 0.2f + 0.12f, -1.25f, i * 0.2f, -1.78f + std::fabs(i) * 0.1f, hair);
                } else if (style == 4) { // curls
                    for (int i = 0; i < 5; ++i) dl->AddCircleFilled({hc.x + std::cos(PI + float(i) * PI * 0.25f) * s * 0.5f, hc.y + std::sin(PI + float(i) * PI * 0.25f) * s * 0.5f}, s * 0.2f, hair, 10 * SM);
                } else {
                    dl->PathArcTo(hc, 0.6f * s, PI, TAU, 12 * SM), dl->PathFillConvex(hair);
                    dl->PathArcTo(hc, 0.6f * s, PI * 1.05f, PI * 1.55f, 6 * SM), dl->PathStroke(mixc(hair, white, 0.3f), 0, std::max(1.f, lw));
                    if (style == 3) limb(-0.45f, -1.0f, -1.0f, -0.35f, hair, 1.1f);                      // a ponytail
                    if (style == 5) dl->AddCircleFilled({hc.x, hc.y - s * 0.68f}, s * 0.24f, hair, 10 * SM); // a bun
                }
            }
            if (kind != K_HUMAN) {
                dl->AddCircleFilled(hc, s * 0.56f + lw * 0.8f, edge(skin), 16 * SM);
                dl->AddCircleFilled(hc, s * 0.56f, mixc(mulc(skin, 0.72f), C(70, 44, 100), 0.12f), 16 * SM);
                dl->AddCircleFilled({hc.x, hc.y - s * 0.05f}, s * 0.52f, skin, 16 * SM);
            }
            if (hi) dl->AddCircleFilled({hc.x - s * 0.18f * f, hc.y - s * 0.28f}, s * 0.22f, alphac(mixc(skin, white, 0.5f), 100), 10);
            // species features
            switch (kind) {
                case K_HUMAN: break; // hair is drawn above
                case K_MOSSBORN:
                    for (int i = -1; i <= 1; ++i) tri(i * 0.28f, -1.2f, i * 0.28f + 0.2f, -1.45f - 0.1f * (i == 0), i * 0.28f + 0.34f, -1.18f, C(92, 168, 74));
                    limb(-0.5f, 0.0f, -0.62f, 0.5f, C(76, 140, 64), 0.5f); // a trailing vine
                    break;
                case K_CINDERFOLK:
                    limb(-0.34f, -1.25f, -0.62f, -1.7f, C(54, 28, 26), 0.8f), limb(0.34f, -1.25f, 0.62f, -1.7f, C(54, 28, 26), 0.8f);
                    if (hi) dl->AddCircleFilled(P(0.0f, 0.0f), s * 0.2f, alphac(C(255, 140, 50), int(60 + 40 * idle)), 10); // an ember glowing at the chest
                    break;
                case K_DEEPWRIGHT:
                    dl->PathArcTo(hc, 0.6f * s, PI, TAU, 10), dl->PathFillConvex(C(128, 130, 146));
                    rect(P(-0.62f, -0.88f), P(0.62f, -0.76f), C(96, 98, 112)); // helm rim
                    dl->AddTriangleFilled(P(-0.46f, -0.58f), P(0.46f, -0.58f), P(0.0f, 0.5f), edge(C(232, 232, 236))), dl->AddTriangleFilled(P(-0.38f, -0.58f), P(0.38f, -0.58f), P(0.0f, 0.4f), C(232, 232, 236)); // beard
                    break;
                case K_DAWNKIN:
                    dl->AddEllipse(P(0.0f, -1.55f), {s * 0.52f, s * 0.16f}, C(255, 232, 130), 0, 16, std::max(1.6f, lw * 1.3f));
                    dl->AddEllipseFilled(P(0.0f, -1.55f), {s * 0.5f, s * 0.14f}, C(255, 232, 130, 60), 0, 16);
                    dl->PathArcTo(hc, 0.56f * s, PI, TAU, 10), dl->PathFillConvex(C(246, 226, 150));
                    break;
                case K_FROSTBORN: { // a fur hood and a frosted beard
                    dl->PathArcTo(hc, 0.66f * s, PI * 0.92f, TAU + PI * 0.08f, 12 * SM), dl->PathFillConvex(C(120, 132, 152));
                    dl->PathArcTo(hc, 0.66f * s, PI * 0.92f, TAU + PI * 0.08f, 12 * SM), dl->PathStroke(edge(C(120, 132, 152)), 0, std::max(1.f, lw));
                    for (int i = -2; i <= 2; ++i) tri(i * 0.24f - 0.1f, -1.38f, i * 0.24f + 0.1f, -1.38f, i * 0.24f, -1.62f + std::fabs(i) * 0.06f, C(196, 206, 222)); // fur tufts
                    tri(-0.26f, -0.52f, 0.26f, -0.52f, 0.0f, -0.18f, C(214, 226, 238)); // frosted beard
                    break;
                }
                case K_SANDSTRIDER: { // a wound head-cloth with a trailing tail
                    limb(0.3f, -1.15f, 0.85f, -0.7f + 0.06f * idle, C(226, 206, 166), 0.9f);
                    dl->PathArcTo(hc, 0.62f * s, PI * 0.96f, TAU + PI * 0.04f, 12 * SM), dl->PathFillConvex(C(240, 226, 190));
                    dl->PathArcTo(hc, 0.62f * s, PI * 0.96f, TAU + PI * 0.04f, 12 * SM), dl->PathStroke(edge(C(240, 226, 190)), 0, std::max(1.f, lw));
                    dl->AddLine(P(-0.5f, -0.98f), P(0.5f, -0.94f), C(196, 70, 60), std::max(1.5f, lw * 1.2f)); // a coloured band
                    dl->AddLine(P(-0.3f, -1.2f), P(0.4f, -1.22f), alphac(C(150, 110, 70), 150), 1.f);
                    break;
                }
                case K_TIDECALLER:
                    tri(-0.18f, -1.32f, 0.0f, -1.85f, 0.2f, -1.32f, C(60, 150, 190)), tri(0.14f, -1.3f, 0.45f, -1.7f, 0.5f, -1.2f, C(86, 176, 206)), tri(-0.14f, -1.3f, -0.45f, -1.7f, -0.5f, -1.2f, C(86, 176, 206));
                    if (hi) dl->AddLine(P(0.28f, -0.55f), P(0.28f, -0.4f), alphac(C(40, 100, 140), 200), 1.f), dl->AddLine(P(0.36f, -0.55f), P(0.36f, -0.4f), alphac(C(40, 100, 140), 200), 1.f);
                    dl->AddCircleFilled(P(0.0f, -0.18f), std::max(1.5f, s * 0.12f), C(250, 236, 220), 8); // shell necklace
                    break;
                default: break; // the undead: bare skull
            }
            // face
            if (hi || undead) {
                const ImU32 ec = undead ? C(210, 40, 40) : dark;
                eye(-0.2f, -0.82f, ec, 0.09f), eye(0.22f, -0.82f, ec, 0.09f);
                if (hi && !undead && kind != K_DEEPWRIGHT) dl->AddLine(P(-0.12f, -0.52f), P(0.14f, -0.52f), alphac(dark, 150), 1.f); // mouth
            }
            // carried load on the back
            if (unsigned carry = bake ? 0u : (flags >> CF_CARRY_SHIFT) & 3) {
                static const int load[4][3] = {{0, 0, 0}, {236, 208, 90}, {128, 84, 44}, {170, 170, 176}};
                const ImU32 lc = C(load[carry][0], load[carry][1], load[carry][2]);
                blob(-bw - 0.3f, 0.1f, 0.4f, 0.4f, lc);
                if (hi) dl->AddLine(P(-bw, -0.1f), P(-bw - 0.2f, 0.0f), C(70, 48, 32), std::max(1.f, lw));
            }
            // near arm, then whatever it holds
            const float hx = bw * 0.95f + swing * 0.25f, hy = 0.5f - swing * 0.2f;
            limb(bw * 0.8f, -0.12f, hx, hy, skin, 1.0f);
            const unsigned tool = bake ? 0u : (flags >> CF_TOOL_SHIFT) & 3;
            const ImU32 wood = C(130, 92, 56), iron = C(190, 192, 202);
            if ((flags & CF_SOLDIER) && !bake) { // a sword raised
                limb(hx, hy, hx + 0.1f, -1.55f, iron, 0.55f);
                dl->AddLine(P(hx - 0.22f, hy - 0.05f), P(hx + 0.28f, hy - 0.05f), C(150, 110, 60), std::max(1.5f, lw * 1.2f));
            } else if (tool == 1) { // hoe
                limb(hx, hy + 0.2f, hx + 0.2f, -1.3f, wood, 0.5f);
                tri(hx + 0.1f, -1.3f, hx + 0.7f, -1.2f, hx + 0.2f, -1.0f, iron);
            } else if (tool == 2) { // axe
                limb(hx, hy + 0.2f, hx + 0.2f, -1.2f, wood, 0.5f);
                tri(hx + 0.15f, -1.3f, hx + 0.72f, -1.05f, hx + 0.18f, -0.75f, iron);
            } else if (tool == 3) { // pickaxe
                limb(hx, hy + 0.2f, hx + 0.2f, -1.2f, wood, 0.5f);
                limb(hx - 0.38f, -1.05f, hx + 0.78f, -1.25f, iron, 0.55f);
            }
            dl->AddCircleFilled(P(hx, hy), std::max(1.2f, s * 0.14f), skin, 6);
            if ((flags & CF_KING) && !bake) { // crown with gems
                const ImU32 gold = C(252, 208, 62);
                rect(P(-0.44f, -1.5f), P(0.44f, -1.22f), edge(gold)), rect(P(-0.4f, -1.46f), P(0.4f, -1.26f), gold);
                for (float cx : {-0.32f, 0.f, 0.32f}) tri(cx - 0.14f, -1.46f, cx + 0.14f, -1.46f, cx, -1.9f, gold);
                if (hi) dl->AddCircleFilled(P(0.0f, -1.36f), std::max(1.2f, s * 0.07f), C(220, 50, 60), 6);
            }
            if ((flags & CF_HERO) && !(flags & CF_KING) && !bake) { // a hero: a pulsing gold star
                const float pulse = 0.85f + 0.15f * std::sin(time * 4.f);
                dl->AddNgonFilled(P(0.0f, -2.0f), 0.42f * s * pulse, C(255, 226, 90), 5);
                dl->AddNgon(P(0.0f, -2.0f), 0.42f * s * pulse, dark, 5, 1.f);
            }
            break;
        }
    }
}


// What a person holds or wears that changes from one villager to the next: the sword and shield, tools, a load on the back, a crown,
// a hero's star. Drawn over a baked sprite; `time` is already quantised to the sprite's frame so the hand and the tool agree.
inline void drawAccessories(ImDrawList* dl, ImVec2 p, float s, int kind, ImU32 trim, float f, float time, unsigned flags, const float* nt, float act = -1.f) {
    const unsigned carry = (flags >> CF_CARRY_SHIFT) & 3, tool = (flags >> CF_TOOL_SHIFT) & 3;
    const unsigned calling = (flags >> CF_CALL_SHIFT) & 7;
    if (!(flags & (CF_SOLDIER | CF_KING | CF_HERO)) && !carry && !tool && !calling) return;
    const unsigned tier = ((flags >> CF_TIER_SHIFT) & 3) + ((flags & CF_TIER4) ? 1u : 0u);
    auto C = [&](int r, int g, int b, int a = 255) { return IM_COL32(int(r * nt[0]), int(g * nt[1]), int(b * nt[2]), a); };
    const bool mv = flags & CF_MOVING;
    const float ph = time * 9.f, walk = mv ? std::sin(ph) : 0.f, walk2 = mv ? std::cos(ph) : 0.f;
    const float oy = mv ? -std::fabs(walk2) * 0.06f : 0.f, lw = std::max(1.f, s * 0.13f);
    auto P = [&](float x, float y) { return ImVec2(p.x + x * s * f, p.y + (y + oy) * s); };
    auto edge = [&](ImU32 c) { return mulc(c, 0.36f); };
    auto limb = [&](float x0, float y0, float x1, float y1, ImU32 col, float w) {
        px::line(dl, P(x0, y0), P(x1, y1), edge(col), lw * (w + 1.3f));
        px::line(dl, P(x0, y0), P(x1, y1), col, lw * w);
    };
    auto tri = [&](float x0, float y0, float x1, float y1, float x2, float y2, ImU32 col) {
        px::tri(dl, P(x0, y0), P(x1, y1), P(x2, y2), edge(col));
        const float cx = (x0 + x1 + x2) / 3, cy = (y0 + y1 + y2) / 3, k = 0.82f;
        px::tri(dl, P(cx + (x0 - cx) * k, cy + (y0 - cy) * k), P(cx + (x1 - cx) * k, cy + (y1 - cy) * k), P(cx + (x2 - cx) * k, cy + (y2 - cy) * k), col);
    };
    auto rect = [&](ImVec2 a, ImVec2 b, ImU32 col) { dl->AddRectFilled({std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)}, col); };
    const float bw = kind == K_DEEPWRIGHT ? 0.66f : 0.5f, swing = mv ? walk * 0.55f : 0.f;
    const ImU32 tunic = kind == K_UNDEAD ? C(64, 74, 62) : trim;
    if (carry) {
        static const int load[4][3] = {{0, 0, 0}, {236, 208, 90}, {128, 84, 44}, {170, 170, 176}};
        const ImU32 lc = C(load[carry][0], load[carry][1], load[carry][2]);
        px::ellipse(dl, P(-bw - 0.3f, 0.1f), {s * 0.44f, s * 0.44f}, edge(lc));
        px::ellipse(dl, P(-bw - 0.3f, 0.08f), {s * 0.4f, s * 0.4f}, lc);
        px::ellipse(dl, P(-bw - 0.38f, -0.06f), {s * 0.18f, s * 0.12f}, alphac(mixc(lc, IM_COL32(255, 255, 255, 255), 0.5f), 140));
    }
    if ((flags & CF_SOLDIER) && tier >= 4 && s >= 4.f) { // a star-age soldier's cape, streaming behind with a bright lining
        const ImU32 cape = C(150, 30, 70);
        tri(-bw * 0.6f, -0.2f, -bw - 0.75f + swing * 0.2f, 1.0f, -bw * 0.2f, 1.05f, cape);
        px::line(dl, P(-bw * 0.6f, -0.2f), P(-bw - 0.7f + swing * 0.2f, 0.98f), C(255, 214, 120), std::max(1.f, lw * 0.7f));
    }
    if ((flags & CF_SOLDIER) && s >= 5.f) { // shield held at the far side
        px::disc(dl, P(-bw - 0.1f, 0.35f), s * 0.42f, edge(tunic)), px::disc(dl, P(-bw - 0.1f, 0.35f), s * 0.34f, mixc(tunic, IM_COL32(246, 244, 238, 255), 0.15f));
        px::disc(dl, P(-bw - 0.1f, 0.35f), s * 0.12f, C(210, 210, 216));
    }
    if (calling) { // a sorcerer's pointed hat, in the colour of its art, with a glint at the tip
        static const int col[7][3] = {{0, 0, 0}, {236, 224, 150}, {226, 82, 52}, {70, 170, 80}, {140, 90, 210}, {90, 150, 240}, {190, 196, 210}};
        const ImU32 hatc = C(col[calling % 7][0], col[calling % 7][1], col[calling % 7][2]);
        px::ellipse(dl, P(0.0f, -1.08f), {s * 0.72f, s * 0.16f}, edge(hatc));
        px::ellipse(dl, P(0.0f, -1.1f), {s * 0.68f, s * 0.13f}, hatc);
        const ImVec2 a = P(-0.34f, -1.12f), b = P(0.34f, -1.12f), t = P(0.12f * f, -2.0f);
        px::tri(dl, a, b, t, edge(hatc)), px::tri(dl, {a.x + s * 0.05f, a.y}, {b.x - s * 0.05f, b.y}, {t.x, t.y + s * 0.06f}, mulc(hatc, 0.92f));
        px::disc(dl, t, s * 0.1f, C(255, 250, 200));
    }
    // Headgear and armour by job and age: straw hats for farmers, bandanas for woodcutters, lamp helmets for miners, and soldiers' kit that improves with the realm's age.
    {
        const ImVec2 hc = P(0.0f, -0.82f);
        const bool bare = kind == K_FROSTBORN || kind == K_SANDSTRIDER || kind == K_DEEPWRIGHT || kind == K_DAWNKIN; // they already wear something on their heads
        auto cap = [&](ImU32 col, float r) { px::arcFill(dl, hc, r * s, PI * 1.02f, TAU - PI * 0.02f, edge(col)); px::arcFill(dl, {hc.x, hc.y + s * 0.02f}, (r - 0.05f) * s, PI * 1.04f, TAU - PI * 0.04f, col); };
        if (flags & CF_SOLDIER) {
            static const int metal[5][3] = {{150, 106, 64}, {200, 142, 72}, {172, 174, 184}, {214, 218, 230}, {196, 232, 250}};
            const ImU32 m = C(metal[tier][0], metal[tier][1], metal[tier][2]);
            if (!bare || kind == K_DEEPWRIGHT) {
                cap(m, 0.64f);
                dl->AddRectFilled({std::min(P(-0.62f, -0.88f).x, P(0.62f, -0.88f).x), hc.y - s * 0.02f}, {std::max(P(-0.62f, -0.88f).x, P(0.62f, -0.88f).x), hc.y + s * 0.09f}, mulc(m, 0.75f));
                if (tier >= 2) px::line(dl, P(0.0f, -0.88f), P(0.0f, -0.5f), mulc(m, 0.6f), std::max(1.5f, lw * 1.2f)); // nose guard
                if (tier >= 4) { // a winged crest: two gold feathers swept back from the brow
                    tri(0.0f, -1.2f, -0.95f, -1.75f, -0.3f, -1.0f, C(252, 208, 62));
                    tri(0.0f, -1.2f, 0.95f, -1.75f, 0.3f, -1.0f, C(252, 208, 62));
                    px::disc(dl, P(0.0f, -1.28f), std::max(1.2f, s * 0.09f), C(120, 230, 255));
                }
                if (tier == 3) { px::ellipse(dl, P(-0.1f, -1.55f), {s * 0.12f, s * 0.34f}, C(220, 50, 56)), px::ellipse(dl, P(-0.22f, -1.42f), {s * 0.1f, s * 0.26f}, C(240, 90, 90)); }
            }
            if (tier >= 1) { // a breastplate, and from the Iron Age pauldrons
                const ImVec2 a = P(-bw * 0.78f, -0.18f), b = P(bw * 0.78f, 0.5f);
                dl->AddRectFilled({std::min(a.x, b.x) - 1, a.y - 1}, {std::max(a.x, b.x) + 1, b.y + 1}, edge(m));
                dl->AddRectFilled({std::min(a.x, b.x), a.y}, {std::max(a.x, b.x), b.y}, alphac(m, 235));
                px::line(dl, P(0.0f, -0.12f), P(0.0f, 0.44f), alphac(mulc(m, 0.55f), 200), std::max(1.f, lw * 0.8f));
                if (tier >= 2) px::disc(dl, P(-bw * 0.9f, -0.15f), s * 0.2f, m), px::disc(dl, P(bw * 0.9f, -0.15f), s * 0.2f, m);
                if (tier >= 4) px::disc(dl, P(0.0f, 0.15f), s * 0.11f, C(120, 230, 255)); // a glowing core on the chest
            }
        } else if (tool == 1 && !bare) { // a wide straw hat
            px::ellipse(dl, P(0.0f, -1.12f), {s * 0.9f, s * 0.2f}, edge(C(232, 200, 110)));
            px::ellipse(dl, P(0.0f, -1.12f), {s * 0.86f, s * 0.17f}, C(236, 206, 118));
            px::arcFill(dl, {hc.x, hc.y - s * 0.28f}, s * 0.42f, PI, TAU, C(226, 192, 100));
            px::line(dl, P(-0.4f, -1.16f), P(0.4f, -1.16f), C(160, 70, 60), std::max(1.5f, lw));
        } else if (tool == 2 && !bare) { // a red bandana
            px::line(dl, P(-0.55f, -1.0f), P(0.55f, -1.0f), edge(C(196, 56, 52)), std::max(2.f, lw * 2.4f));
            px::line(dl, P(-0.55f, -1.0f), P(0.55f, -1.0f), C(210, 66, 60), std::max(1.5f, lw * 1.8f));
            tri(-0.5f, -0.98f, -0.9f, -0.82f, -0.62f, -0.7f, C(196, 56, 52));
        } else if (tool == 3) { // a miner's helmet with a lamp
            cap(C(236, 196, 56), 0.66f);
            px::disc(dl, P(0.4f, -1.2f), std::max(1.8f, s * 0.14f), C(255, 240, 160));
            px::disc(dl, P(0.4f, -1.2f), s * 0.32f, IM_COL32(255, 240, 160, 60));
        }
    }
    const float hx = bw * 0.95f + swing * 0.25f, hy = 0.5f - swing * 0.2f;
    const ImU32 wood = C(130, 92, 56), iron = C(190, 192, 202);
    const int vTool0 = dl->VtxBuffer.Size;
    if (flags & CF_SOLDIER) {
        if (tier >= 4) { // an energy blade: a pale halo under a bright core
            px::line(dl, P(hx, hy), P(hx + 0.1f, -1.75f), alphac(C(120, 230, 255), 90), lw * 2.4f);
            limb(hx, hy, hx + 0.1f, -1.75f, C(214, 248, 255), 0.55f);
        } else limb(hx, hy, hx + 0.1f, -1.55f, iron, 0.55f);
        px::line(dl, P(hx - 0.22f, hy - 0.05f), P(hx + 0.28f, hy - 0.05f), C(150, 110, 60), std::max(1.5f, lw * 1.2f));
    } else if (tool == 1) {
        limb(hx, hy + 0.2f, hx + 0.2f, -1.3f, wood, 0.5f);
        tri(hx + 0.1f, -1.3f, hx + 0.7f, -1.2f, hx + 0.2f, -1.0f, iron);
    } else if (tool == 2) {
        limb(hx, hy + 0.2f, hx + 0.2f, -1.2f, wood, 0.5f);
        tri(hx + 0.15f, -1.3f, hx + 0.72f, -1.05f, hx + 0.18f, -0.75f, iron);
    } else if (tool == 3) {
        limb(hx, hy + 0.2f, hx + 0.2f, -1.2f, wood, 0.5f);
        limb(hx - 0.38f, -1.05f, hx + 0.78f, -1.25f, iron, 0.55f);
    }
    if (act >= 0.f && (tool || (flags & CF_SOLDIER))) rotateVerts(dl, vTool0, dl->VtxBuffer.Size, P(hx, hy), swingAngle(act) * f); // the swing
    px::disc(dl, P(hx, hy), std::max(1.2f, s * 0.14f), C(236, 200, 168)); // the gripping hand
    if ((flags & CF_PARAGON) && s >= 4.f) { // a paragon: a spinning halo over the head and a soft aura at the feet
        const float pu = 0.8f + 0.2f * std::sin(time * 3.f);
        px::ellipse(dl, P(0.0f, 0.75f), {s * 0.9f * pu, s * 0.22f}, IM_COL32(120, 230, 255, 70));
        px::ellipse(dl, P(0.0f, -1.95f), {s * 0.5f, s * 0.14f}, edge(C(252, 208, 62)));
        px::ellipse(dl, P(0.0f, -1.95f), {s * 0.44f, s * 0.09f}, C(255, 236, 140));
    }
    if (flags & CF_KING) {
        const ImU32 gold = C(252, 208, 62);
        rect(P(-0.44f, -1.5f), P(0.44f, -1.22f), edge(gold)), rect(P(-0.4f, -1.46f), P(0.4f, -1.26f), gold);
        for (float cx : {-0.32f, 0.f, 0.32f}) tri(cx - 0.14f, -1.46f, cx + 0.14f, -1.46f, cx, -1.9f, gold);
        if (s >= 5.f) px::disc(dl, P(0.0f, -1.36f), std::max(1.2f, s * 0.07f), C(220, 50, 60));
    } else if (flags & CF_HERO) {
        const float pulse = 0.85f + 0.15f * std::sin(time * 4.f);
        px::ngon(dl, P(0.0f, -2.0f), 0.42f * s * pulse, C(255, 226, 90), 5);
        px::ngonRing(dl, P(0.0f, -2.0f), 0.42f * s * pulse, C(36, 30, 34), 5, 1.f);
    }
}

// The one entry point: a soft ground shadow, then the painted sprite if the atlas is ready (and the creature is big enough to
// matter), else the vector drawing. Accessories ride on top of either. `pose` (from Anim) bends and moves the whole body; without
// one, a plain walk or still pose is made from the flags and the clock.
inline void drawCreature(ImDrawList* dl, ImVec2 p, float s, int kind, ImU32 body, ImU32 trim, float f, float time, unsigned flags, const float* nt,
                         uint32_t seed = 0, const AnimPose* posep = nullptr) {
    AnimPose local;
    if (!posep) local = basicPose(kind, time, flags, seed), posep = &local;
    const AnimPose& po = *posep;
    SpriteAtlas& atlas = SpriteAtlas::instance();
    const float feet = atlas.ready() && s >= 2.f ? atlas.feetOffset(kind) : 1.f;
    if (!(flags & CF_NOSHADOW) && kind != K_FISH && kind != K_SERPENT && kind != K_DRAGON && s >= 2.5f && po.alpha > 0.05f)
        px::ellipse(dl, {p.x - 0.1f * s * f, p.y + (kind >= K_HUMAN || kind == K_UNDEAD || kind == K_TROLL ? 1.0f : 0.95f) * s}, {s * (kind == K_BEAR ? 1.1f : 0.95f) * po.shadow, s * 0.26f * po.shadow}, IM_COL32(0, 0, 0, int(56 * (0.5f + 0.5f * nt[1]) * po.alpha * (0.4f + 0.6f * po.shadow))));
    PoseXf xf;
    xf.pivot = ImVec2(p.x, p.y + feet * s);
    xf.sx = po.sx, xf.sy = po.sy, xf.rot = po.rot, xf.off = ImVec2(po.dx * s, -(po.bob + po.lift) * s);
    const int v0 = dl->VtxBuffer.Size;
    const float t9 = po.phase / 9.f; // accessories keep their own 9 rad/s phase
    if (atlas.ready() && s >= 2.f) {
        atlas.drawPosed(dl, p, s, kind, f, po, nt, trim, seed);
        { const float oc = px::cell; px::cell = std::max(1.f, s * 0.125f); // accessories sit on the sprite's own pixel grid (one source pixel is 1/8 of the creature's radius)
          drawAccessories(dl, p, s, kind, trim, f, t9, (flags & ~CF_MOVING) | (po.moving ? CF_MOVING : 0), nt, po.act);
          px::cell = oc; }
    } else
        drawCreatureVector(dl, p, s, kind, body, trim, f, po.time, (flags & ~CF_MOVING) | (po.moving ? CF_MOVING : 0), nt, seed, false);
    const int v1 = dl->VtxBuffer.Size;
    applyXf(dl, v0, xf);
    if (po.flash > 0.02f && atlas.ready() && s >= 2.f) { // a white flash: the sprite again, added on top
        SpriteAtlas::beginAdditive(dl);
        const int v2 = dl->VtxBuffer.Size;
        for (int pass = 0; pass < 2; ++pass) atlas.drawPosed(dl, p, s, kind, f, po, nt, trim, seed, IM_COL32(255, 255, 255, int(150 * std::min(1.f, po.flash))));
        applyXf(dl, v2, xf);
        SpriteAtlas::endAdditive(dl);
    }
    (void)v1;
}

} // namespace dm
