#include "app/SpriteAtlas.hpp"

#include <SDL3/SDL.h>
#include <epoxy/gl.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <future>
#include <vector>

#include "app/Sprites.hpp"
#include "imgui_internal.h"

namespace dm {
namespace {

constexpr int CELL = SpriteAtlas::CELL, VARIANTS = SpriteAtlas::VARIANTS, FRAMES = SpriteAtlas::FRAMES, COLS = SpriteAtlas::COLS;
static_assert(K_COUNT <= SpriteAtlas::MAXK, "raise SpriteAtlas::MAXK");
constexpr int PHENOTYPES_N = 6;
constexpr int SS = 3;           // supersampling while painting
constexpr int RW = CELL * SS;   // painting canvas size

struct Info {
    float spx;   // pixels per radius inside the cell
    float ax, ay; // where the creature's anchor sits in the cell
};
Info infoFor(int kind) {
    switch (kind) {
        case K_RABBIT: return {34, 60, 80};
        case K_FOX: return {32, 62, 72};
        case K_FROG: return {40, 60, 76};
        case K_SNAKE: return {34, 62, 74};
        case K_TURTLE: return {38, 62, 76};
        case K_PENGUIN: return {34, 60, 80};
        case K_CRAB: return {38, 62, 72};
        case K_BUTTERFLY: return {36, 64, 70};
        case K_DEER: return {30, 50, 78};
        case K_WOLF: return {30, 64, 70};
        case K_BEAR: return {36, 58, 66};
        case K_BOAR: return {34, 56, 66};
        case K_FISH: return {40, 68, 64};
        case K_DRAGON: return {24, 68, 82};
        case K_SERPENT: return {26, 72, 74};
        case K_TROLL: return {32, 54, 66};
        case K_GOLEM: return {34, 64, 62};
        default: return {30, 64, 76}; // the peoples and the undead
    }
}
bool hasTint(int kind) { return isFolk(kind) && kind != K_UNDEAD; }

// ---- a tiny software rasteriser for ImDrawList triangles -----------------------------------------------------------------
struct Img {
    int w, h;
    std::vector<float> px; // premultiplied RGBA
    Img(int w_, int h_) : w(w_), h(h_), px(size_t(w_) * h_ * 4, 0.f) {}
};

void rasterize(const ImDrawList& dl, Img& im) {
    const ImDrawVert* vtx = dl.VtxBuffer.Data;
    const ImDrawIdx* idx = dl.IdxBuffer.Data;
    for (int i = 0; i + 2 < dl.IdxBuffer.Size; i += 3) {
        const ImDrawVert &a = vtx[idx[i]], &b = vtx[idx[i + 1]], &c = vtx[idx[i + 2]];
        const ImU32 col = a.col;
        const float ca = float((col >> IM_COL32_A_SHIFT) & 255) / 255.f;
        if (ca <= 0.f) continue;
        const float cr = float((col >> IM_COL32_R_SHIFT) & 255) / 255.f * ca, cg = float((col >> IM_COL32_G_SHIFT) & 255) / 255.f * ca, cb = float((col >> IM_COL32_B_SHIFT) & 255) / 255.f * ca;
        const float area = (b.pos.x - a.pos.x) * (c.pos.y - a.pos.y) - (b.pos.y - a.pos.y) * (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(0, int(std::floor(std::min({a.pos.x, b.pos.x, c.pos.x})))), x1 = std::min(im.w - 1, int(std::ceil(std::max({a.pos.x, b.pos.x, c.pos.x}))));
        const int y0 = std::max(0, int(std::floor(std::min({a.pos.y, b.pos.y, c.pos.y})))), y1 = std::min(im.h - 1, int(std::ceil(std::max({a.pos.y, b.pos.y, c.pos.y}))));
        const float inv = 1.f / area;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float px = float(x) + 0.5f, py = float(y) + 0.5f;
                const float w0 = ((b.pos.x - px) * (c.pos.y - py) - (b.pos.y - py) * (c.pos.x - px)) * inv;
                const float w1 = ((c.pos.x - px) * (a.pos.y - py) - (c.pos.y - py) * (a.pos.x - px)) * inv;
                const float w2 = 1.f - w0 - w1;
                if (w0 < -1e-5f || w1 < -1e-5f || w2 < -1e-5f) continue;
                float* d = &im.px[(size_t(y) * im.w + x) * 4];
                const float k = 1.f - ca;
                d[0] = cr + d[0] * k, d[1] = cg + d[1] * k, d[2] = cb + d[2] * k, d[3] = ca + d[3] * k;
            }
    }
}

// ---- the painterly filter -----------------------------------------------------------------------------------------------
float hash2(int x, int y) {
    uint32_t h = uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u;
    h ^= h >> 13, h *= 0x5bd1e995u, h ^= h >> 15;
    return float(h & 0xFFFF) / 65535.f;
}
float vnoise(float x, float y) {
    const int xi = int(std::floor(x)), yi = int(std::floor(y));
    float fx = x - float(xi), fy = y - float(yi);
    fx = fx * fx * (3.f - 2.f * fx), fy = fy * fy * (3.f - 2.f * fy);
    return lerp(lerp(hash2(xi, yi), hash2(xi + 1, yi), fx), lerp(hash2(xi, yi + 1), hash2(xi + 1, yi + 1), fx), fy);
}
void boxBlur(std::vector<float>& v, int w, int h, int r) { // separable box blur, edges clamped
    std::vector<float> tmp(v.size());
    const float inv = 1.f / float(2 * r + 1);
    for (int y = 0; y < h; ++y) {
        float sum = 0;
        for (int k = -r; k <= r; ++k) sum += v[size_t(y) * w + std::clamp(k, 0, w - 1)];
        for (int x = 0; x < w; ++x) {
            tmp[size_t(y) * w + x] = sum * inv;
            sum += v[size_t(y) * w + std::min(w - 1, x + r + 1)] - v[size_t(y) * w + std::max(0, x - r)];
        }
    }
    for (int x = 0; x < w; ++x) {
        float sum = 0;
        for (int k = -r; k <= r; ++k) sum += tmp[size_t(std::clamp(k, 0, h - 1)) * w + x];
        for (int y = 0; y < h; ++y) {
            v[size_t(y) * w + x] = sum * inv;
            sum += tmp[size_t(std::min(h - 1, y + r + 1)) * w + x] - tmp[size_t(std::max(0, y - r)) * w + x];
        }
    }
}

void paint(Img& im) {
    const int w = im.w, h = im.h, n = w * h;
    std::vector<float> H(n);
    for (int i = 0; i < n; ++i) H[i] = im.px[size_t(i) * 4 + 3];
    const int r = int(2.2f * SS);
    boxBlur(H, w, h, r), boxBlur(H, w, h, r);
    // Volume: light from the upper left lifts the edges that face it and sinks the ones that face away; ink pools at the rim.
    for (int y = 1; y < h - 1; ++y)
        for (int x = 1; x < w - 1; ++x) {
            const int i = y * w + x;
            float* p = &im.px[size_t(i) * 4];
            if (p[3] <= 0.001f) continue;
            const float gx = (H[i + 1] - H[i - 1]) * 0.5f, gy = (H[i + w] - H[i - w]) * 0.5f;
            const float lam = (0.6f * gx + 0.8f * gy) * float(r) * 1.7f;
            const float shade = 1.f + std::clamp(lam * 0.6f, -0.42f, 0.34f);
            const float e = std::clamp((H[i] - 0.30f) / 0.62f, 0.f, 1.f), edge = e * e * (3.f - 2.f * e);
            const float ink = 0.72f + 0.28f * edge;
            const float n1 = vnoise(float(x) / (2.4f * SS), float(y) / (2.4f * SS)), n2 = vnoise(float(x) / (10.f * SS), float(y) / (1.7f * SS) + 7.f);
            const float grain = 1.f + 0.11f * (n1 - 0.5f) + 0.13f * (n2 - 0.5f);
            const float k = shade * ink * grain;
            const float warm = std::max(0.f, lam) * 0.05f * p[3]; // a little sunlight on the lit rim
            p[0] = p[0] * k + warm, p[1] = p[1] * k + warm * 0.7f, p[2] = p[2] * k;
        }
    // Colour bleed: a short blur of each channel, mixed in, so flat vector fills melt into one another.
    std::vector<float> ch(n);
    for (int c = 0; c < 3; ++c) {
        for (int i = 0; i < n; ++i) ch[i] = im.px[size_t(i) * 4 + c];
        boxBlur(ch, w, h, int(0.9f * SS));
        for (int i = 0; i < n; ++i) {
            float& v = im.px[size_t(i) * 4 + c];
            v = std::min(im.px[size_t(i) * 4 + 3], lerp(v, ch[i], 0.38f));
        }
    }
    // A soft dark halo around the silhouette so the sprite lifts off any ground.
    for (int i = 0; i < n; ++i) {
        float* p = &im.px[size_t(i) * 4];
        const float halo = std::clamp((H[i] - 0.06f) / 0.3f, 0.f, 1.f) * (1.f - p[3]) * 0.5f;
        if (halo <= 0.f) continue;
        p[0] += 0.12f * halo, p[1] += 0.09f * halo, p[2] += 0.1f * halo, p[3] += halo;
    }
}

struct Cell {
    std::vector<uint8_t> base, tint; // CELL*CELL*4 straight RGBA
};

void downsample(const Img& im, std::vector<uint8_t>& out, const std::vector<float>* maskNum, const std::vector<float>* maskDen, bool asTint) {
    out.assign(size_t(CELL) * CELL * 4, 0);
    for (int y = 0; y < CELL; ++y)
        for (int x = 0; x < CELL; ++x) {
            float r = 0, g = 0, b = 0, a = 0, mn = 0, md = 0;
            for (int sy = 0; sy < SS; ++sy)
                for (int sx = 0; sx < SS; ++sx) {
                    const size_t i = size_t(y * SS + sy) * im.w + size_t(x * SS + sx);
                    r += im.px[i * 4], g += im.px[i * 4 + 1], b += im.px[i * 4 + 2], a += im.px[i * 4 + 3];
                    if (maskNum) mn += (*maskNum)[i], md += (*maskDen)[i];
                }
            const float k = 1.f / float(SS * SS);
            r *= k, g *= k, b *= k, a *= k;
            uint8_t* o = &out[(size_t(y) * CELL + x) * 4];
            if (a < 1e-4f) continue;
            float ur = r / a, ug = g / a, ub = b / a, oa = a;
            if (asTint) { // the tunic's own shading, as near-white, with alpha where the tunic is
                const float m = md > 1e-4f ? std::clamp(mn / md, 0.f, 1.f) : 0.f;
                const float inv = 1.f / 0.92f;
                ur = std::min(1.f, ur * inv), ug = std::min(1.f, ug * inv), ub = std::min(1.f, ub * inv);
                oa = a * m;
            }
            o[0] = uint8_t(std::clamp(ur, 0.f, 1.f) * 255.f + 0.5f), o[1] = uint8_t(std::clamp(ug, 0.f, 1.f) * 255.f + 0.5f), o[2] = uint8_t(std::clamp(ub, 0.f, 1.f) * 255.f + 0.5f);
            o[3] = uint8_t(std::clamp(oa, 0.f, 1.f) * 255.f + 0.5f);
        }
}

// Transparent texels take the colour of their opaque neighbours so bilinear sampling does not pull in black.
void dilate(std::vector<uint8_t>& px) {
    std::vector<uint8_t> src = px;
    for (int pass = 0; pass < 2; ++pass) {
        for (int y = 0; y < CELL; ++y)
            for (int x = 0; x < CELL; ++x) {
                uint8_t* o = &px[(size_t(y) * CELL + x) * 4];
                if (o[3] > 8) continue;
                int sr = 0, sg = 0, sb = 0, cnt = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= CELL || ny >= CELL) continue;
                        const uint8_t* q = &src[(size_t(ny) * CELL + nx) * 4];
                        if (q[3] > 40) sr += q[0], sg += q[1], sb += q[2], ++cnt;
                    }
                if (cnt) o[0] = uint8_t(sr / cnt), o[1] = uint8_t(sg / cnt), o[2] = uint8_t(sb / cnt);
            }
        src = px;
    }
}


// ---- painted sprites: real artwork loaded from assets/sprites/<name>.png --------------------------------------------------
struct PaintedInfo {
    bool ok = false;
    float widthS = 3.f;  // on-screen width of the drawn artwork, in creature radii
    float feetS = 1.f;   // where the artwork's feet sit below the creature's centre, in radii
    int sw = 1, sh = 1;  // size of the artwork inside its 128 cell
};
PaintedInfo gPainted[K_COUNT];

const char* spriteFile(int kind) {
    switch (kind) {
        case K_RABBIT: return "rabbit"; case K_DEER: return "deer"; case K_WOLF: return "wolf"; case K_BEAR: return "bear"; case K_FISH: return "fish";
        case K_DRAGON: return "dragon"; case K_UNDEAD: return "undead"; case K_BOAR: return "boar"; case K_SERPENT: return "serpent"; case K_TROLL: return "troll";
        case K_GOLEM: return "golem"; case K_FOX: return "fox"; case K_FROG: return "frog"; case K_SNAKE: return "snake"; case K_TURTLE: return "turtle";
        case K_PENGUIN: return "penguin"; case K_CRAB: return "crab"; case K_BUTTERFLY: return "butterfly"; case K_SHEEP: return "sheep"; case K_CHICKEN: return "chicken"; case K_CAT: return "cat"; case K_CROC: return "croc"; case K_RACCOON: return "raccoon"; case K_SEAL: return "seal"; case K_OSTRICH: return "ostrich"; case K_CRABZILLA: return "crabzilla"; case K_HYENA: return "hyena"; case K_BEE: return "bee"; case K_UFO: return "ufo"; case K_NECROMANCER: return "necromancer"; case K_SNOWMAN: return "snowman"; case K_EVILMAGE: return "evilmage"; case K_WHITEMAGE: return "whitemage"; case K_PLAGUEDOCTOR: return "plaguedoctor";
        case K_ANT: return "ant"; case K_ANTSOLDIER: return "antsoldier"; case K_BROODMASS: return "broodmass"; case K_MUTANT: return "mutant"; case K_ACIDBLOB: return "acidblob"; case K_DRAGONEGG: return "dragonegg"; case K_DRAKE: return "drake"; case K_LEVIATHAN: return "leviathan"; case K_APE: return "ape"; case K_BANDITLORD: return "banditlord"; case K_FIREEL: return "fireel"; case K_STORMEL: return "stormel"; case K_SPECTRE: return "spectre";
        case K_MIMIC: return "mimic"; case K_DUNEWYRM: return "dunewyrm"; case K_NIMBUS: return "nimbus"; case K_LODESTONE: return "lodestone"; case K_FROSTWYRM: return "frostwyrm"; case K_ROOTWALKER: return "rootwalker"; case K_BLASTBEETLE: return "blastbeetle"; case K_LEECH: return "leech";
        case K_HUMAN: return "human"; case K_MOSSBORN: return "mossborn"; case K_CINDERFOLK: return "cinderfolk"; case K_DEEPWRIGHT: return "deepwright";
        case K_DAWNKIN: return "dawnkin"; case K_TIDECALLER: return "tidecaller"; case K_FROSTBORN: return "frostborn"; case K_SANDSTRIDER: return "sandstrider";
        default: return nullptr;
    }
}
// How wide each artwork is drawn, in radii of the creature, and how far below centre its feet land.
void paintedMetrics(int kind, float& widthS, float& feetS) {
    feetS = 1.0f;
    switch (kind) {
        case K_RABBIT: widthS = 2.6f; break;
        case K_DEER: widthS = 3.6f; break;
        case K_WOLF: widthS = 3.8f; break;
        case K_BEAR: widthS = 4.0f; break;
        case K_BOAR: widthS = 3.6f; break;
        case K_FOX: widthS = 3.4f; break;
        case K_FISH: widthS = 2.8f, feetS = 0.5f; break;
        case K_DRAGON: widthS = 6.2f, feetS = 0.5f; break;
        case K_SERPENT: widthS = 4.6f, feetS = 0.7f; break;
        case K_TROLL: widthS = 3.6f; break;
        case K_GOLEM: widthS = 3.8f; break;
        case K_FROG: widthS = 2.6f; break;
        case K_SNAKE: widthS = 3.4f; break;
        case K_TURTLE: widthS = 3.0f; break;
        case K_PENGUIN: widthS = 2.2f; break;
        case K_CRAB: widthS = 2.8f; break;
        case K_BUTTERFLY: widthS = 2.4f, feetS = 0.3f; break;
        case K_UNDEAD: widthS = 2.8f; break;
        case K_RACCOON: widthS = 3.0f; break;
        case K_CRABZILLA: widthS = 8.5f; break;
        case K_HYENA: widthS = 3.4f; break;
        case K_BEE: widthS = 1.4f, feetS = 0.3f; break;
        case K_UFO: widthS = 4.0f, feetS = 0.5f; break;
        case K_NECROMANCER: widthS = 3.0f; break;
        case K_SNOWMAN: widthS = 2.4f; break;
        case K_EVILMAGE: case K_WHITEMAGE: case K_PLAGUEDOCTOR: widthS = 3.0f; break;
        case K_FIREEL: case K_SPECTRE: widthS = 2.8f; break;
        case K_STORMEL: widthS = 3.4f, feetS = 0.6f; break;
        case K_LEVIATHAN: widthS = 9.f, feetS = 0.7f; break;
        case K_NIMBUS: case K_FROSTWYRM: case K_LEECH: widthS = 3.f, feetS = 0.5f; break; // flyers
        case K_SEAL: widthS = 3.8f; break;
        case K_OSTRICH: widthS = 3.0f; break;
        default: widthS = 3.0f; break; // the peoples
    }
}

void rgb2hsv(float r, float g, float b, float& h, float& s, float& v) {
    const float mx = std::max({r, g, b}), mn = std::min({r, g, b}), d = mx - mn;
    v = mx, s = mx > 0.f ? d / mx : 0.f, h = 0.f;
    if (d > 1e-5f) {
        if (mx == r) h = 60.f * std::fmod((g - b) / d + 6.f, 6.f);
        else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
        else h = 60.f * ((r - g) / d + 4.f);
    }
}
void hsv2rgb(float h, float s, float v, float& r, float& g, float& b) {
    h = std::fmod(h + 720.f, 360.f);
    const float c = v * s, x = c * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f)), m = v - c;
    const int i = int(h / 60.f) % 6;
    const float rr[] = {c, x, 0, 0, x, c}, gg[] = {x, c, c, x, 0, 0}, bb[] = {0, 0, x, c, c, x};
    r = rr[i] + m, g = gg[i] + m, b = bb[i] + m;
}

// Phenotype by recolouring: mild natural shifts first, bright fantasy colours after. Greys and whites take the hue too.
void recolor(std::vector<uint8_t>& px, int variant, bool person) {
    if (variant == 0) return;
    static const float hue[PHENOTYPES_N] = {0, 10, -12, -6, 150, 250}, sat[PHENOTYPES_N] = {1, 1.05f, 0.95f, 0.8f, 0.9f, 1.0f}, val[PHENOTYPES_N] = {1, 1.08f, 0.84f, 0.7f, 1, 0.95f};
    static const float pBright[PHENOTYPES_N] = {1, 1.08f, 0.8f, 0.94f, 1.0f, 0.88f}, pSat[PHENOTYPES_N] = {1, 0.88f, 1.12f, 1.12f, 0.85f, 0.7f}, pHue[PHENOTYPES_N] = {0, 0, 0, 6, -6, 0};
    for (size_t i = 0; i + 3 < px.size(); i += 4) {
        if (px[i + 3] < 8) continue;
        float h, s, v;
        rgb2hsv(float(px[i]) / 255.f, float(px[i + 1]) / 255.f, float(px[i + 2]) / 255.f, h, s, v);
        if (v < 0.28f) continue; // outlines, eyes and nostrils stay dark
        if (person) {
            v = std::min(1.f, v * pBright[variant]), s = std::min(1.f, s * pSat[variant]), h += pHue[variant];
        } else {
            if (s < 0.22f && v > 0.35f) { if (variant >= 4) h = 30.f + hue[variant] * 1.6f, s = std::max(s, 0.34f); } // greys and whites go fantasy only in the bright variants
            else h += hue[variant], s = std::min(1.f, s * sat[variant]);
            v = std::min(1.f, v * val[variant]);
        }
        float r, g, b;
        hsv2rgb(h, s, v, r, g, b);
        px[i] = uint8_t(std::clamp(r, 0.f, 1.f) * 255.f + 0.5f), px[i + 1] = uint8_t(std::clamp(g, 0.f, 1.f) * 255.f + 0.5f), px[i + 2] = uint8_t(std::clamp(b, 0.f, 1.f) * 255.f + 0.5f);
    }
}

// Pixel art from assets/sprites/<name>.png is scaled up by a whole number so every source pixel stays a crisp block, feet on the cell's bottom edge.
bool loadCell(const std::string& file, int& outW, int& outH, int& factor, std::vector<uint8_t>& cell, int nFrames = 1, int frame = 0) {
    const std::string path = std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "./") + "assets/sprites/" + file + ".png";
    SDL_Surface* raw = SDL_LoadPNG(path.c_str());
    if (!raw) return false;
    SDL_Surface* sf = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    if (!sf) return false;
    if (nFrames > 1 && sf->w % nFrames) { SDL_DestroySurface(sf); return false; }
    const int w = sf->w / nFrames, h = sf->h;
    if (factor == 0) factor = std::max(1, std::min(122 / w, 122 / h));
    const int dw = w * factor, dh = h * factor;
    if (dw > CELL - 2 || dh > CELL - 2) { SDL_DestroySurface(sf); return false; }
    const int ox = (CELL - dw) / 2, oy = 124 - dh;
    cell.assign(size_t(CELL) * CELL * 4, 0);
    for (int y = 0; y < dh; ++y)
        for (int x = 0; x < dw; ++x)
            std::copy_n(static_cast<uint8_t*>(sf->pixels) + size_t(y / factor) * sf->pitch + size_t(frame * w + x / factor) * 4, 4, &cell[(size_t(oy + y) * CELL + ox + x) * 4]);
    SDL_DestroySurface(sf);
    outW = w, outH = h;
    return true;
}

// Load the artwork for one kind into six phenotype cells; the peoples also get their tunic on the tint layer (<name>_tint.png).
bool loadPainted(int kind, std::vector<Cell>& out) {
    const char* name = spriteFile(kind);
    if (!name) return false;
    int w = 0, h = 0, factor = 0;
    std::vector<uint8_t> base, tint;
    if (!loadCell(name, w, h, factor, base)) return false;
    const bool hasT = hasTint(kind) && [&] { int tw, th, tf = factor; return loadCell(std::string(name) + "_tint", tw, th, tf, tint); }();
    PaintedInfo& pi = gPainted[kind];
    pi.sw = w * factor, pi.sh = h * factor;
    paintedMetrics(kind, pi.widthS, pi.feetS);
    pi.widthS = float(w) * 0.125f * (kind == K_DRAGON ? 1.1f : kind == K_TROLL || kind == K_GOLEM ? 0.9f : 1.f); // one source pixel is the same size on screen, bar the giants
    std::vector<uint8_t> styles[3] = {base, base, base}; // hairstyles: variant v wears style v % 3 (name_s1, name_s2 hold the other cuts; same grid, so the tunic layer is shared)
    if (isFolk(kind))
        for (int st = 1; st <= 2; ++st) {
            int sw, sh, sf = factor;
            std::vector<uint8_t> alt;
            if (loadCell(std::string(name) + "_s" + std::to_string(st), sw, sh, sf, alt) && sw == w && sh == h) styles[st] = std::move(alt);
        }
    // Walk sheets (tools/pixel_walk.py): six frames side by side, per hairstyle, and one for the tunic layer.
    std::vector<std::vector<uint8_t>> sheet[3], tsheet;
    for (int st = 0; st < 3; ++st) {
        const std::string nm = std::string(name) + (st ? "_s" + std::to_string(st) : "") + "_sheet";
        for (int f = 0; f < FRAMES; ++f) {
            int sw, sh, sf = factor;
            std::vector<uint8_t> c;
            if (!loadCell(nm, sw, sh, sf, c, FRAMES, f) || sw != w || sh != h) { sheet[st].clear(); break; }
            sheet[st].push_back(std::move(c));
        }
        if (!isFolk(kind)) break;
    }
    const bool walk = sheet[0].size() == size_t(FRAMES);
    if (walk && hasT)
        for (int f = 0; f < FRAMES; ++f) {
            int sw, sh, sf = factor;
            std::vector<uint8_t> c;
            if (!loadCell(std::string(name) + "_tint_sheet", sw, sh, sf, c, FRAMES, f) || sw != w || sh != h) { tsheet.clear(); break; }
            tsheet.push_back(std::move(c));
        }
    out.clear();
    const int nf = walk ? FRAMES : 1;
    for (int v = 0; v < VARIANTS; ++v)
        for (int f = 0; f < nf; ++f) {
            Cell c;
            const int st = v % 3;
            c.base = walk ? (sheet[st].size() == size_t(FRAMES) ? sheet[st][size_t(f)] : sheet[0][size_t(f)]) : styles[st];
            recolor(c.base, v, isFolk(kind));
            dilate(c.base);
            if (hasT) {
                c.tint = tsheet.size() == size_t(FRAMES) ? tsheet[size_t(f)] : tint;
                dilate(c.tint);
            }
            out.push_back(std::move(c));
        }
    pi.ok = true;
    return true;
}

// Render one sprite twice (tunic light, then tunic black) so the difference tells where the tunic is.
Cell bakeOne(int kind, int variant, int frame) {
    const Info info = infoFor(kind);
    const KindDef& kd = kKinds[kind];
    const ImU32 body = IM_COL32(kd.r, kd.g, kd.b, 255);
    const float nt[3] = {1, 1, 1};
    const float rnd = spriteRnd(uint32_t(variant)), rate = spriteRate(kind);
    const bool walking = frame >= SpriteAtlas::F_WALK;
    const float target = float(frame - SpriteAtlas::F_WALK) * (PI * 0.5f);
    const float time = walking ? (target - rnd * 6.28f) / rate : 0.f;
    const unsigned flags = walking ? unsigned(CF_MOVING) : 0u;
    ImDrawListSharedData shared; // one per call: ImDrawList's thick-line path writes into a scratch buffer held by the shared data
    shared.SetCircleTessellationMaxError(0.12f);
    auto render = [&](ImU32 trim) {
        ImDrawList dl(&shared);
        dl._ResetForNewFrame();
        dl.PushClipRect(ImVec2(0, 0), ImVec2(float(RW), float(RW)));
        dl.Flags = ImDrawListFlags_None;
        drawCreatureVector(&dl, ImVec2(info.ax * SS, info.ay * SS), info.spx * SS, kind, body, trim, 1.f, time, flags, nt, uint32_t(variant), true);
        Img im(RW, RW);
        rasterize(dl, im);
        return im;
    };
    Cell cell;
    const bool tinted = hasTint(kind);
    const ImU32 trimA = kind == K_UNDEAD ? IM_COL32(70, 84, 70, 255) : IM_COL32(235, 235, 235, 255);
    Img A = render(trimA);
    std::vector<float> num, den;
    if (tinted) {
        Img B = render(IM_COL32(0, 0, 0, 255));
        num.resize(size_t(RW) * RW), den.resize(size_t(RW) * RW);
        for (size_t i = 0; i < num.size(); ++i) {
            const float la = 0.299f * A.px[i * 4] + 0.587f * A.px[i * 4 + 1] + 0.114f * A.px[i * 4 + 2];
            const float lb = 0.299f * B.px[i * 4] + 0.587f * B.px[i * 4 + 1] + 0.114f * B.px[i * 4 + 2];
            num[i] = std::max(0.f, la - lb), den[i] = A.px[i * 4 + 3] * 0.92f;
        }
    }
    paint(A);
    downsample(A, cell.base, nullptr, nullptr, false);
    if (tinted) {
        downsample(A, cell.tint, &num, &den, true);
        dilate(cell.tint);
    }
    dilate(cell.base);
    return cell;
}

unsigned upload(const std::vector<uint8_t>& px, int w, int h) {
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    return t;
}

// 2x box reduction of an atlas (premultiplied average), for creatures drawn well below their baked size.
std::vector<uint8_t> halve(const std::vector<uint8_t>& src, int w, int h) {
    std::vector<uint8_t> out(size_t(w / 2) * (h / 2) * 4);
    for (int y = 0; y < h / 2; ++y)
        for (int x = 0; x < w / 2; ++x) {
            float r = 0, g = 0, b = 0, a = 0;
            for (int dy = 0; dy < 2; ++dy)
                for (int dx = 0; dx < 2; ++dx) {
                    const uint8_t* q = &src[(size_t(2 * y + dy) * w + 2 * x + dx) * 4];
                    const float qa = q[3] / 255.f;
                    r += q[0] * qa, g += q[1] * qa, b += q[2] * qa, a += qa;
                }
            uint8_t* o = &out[(size_t(y) * (w / 2) + x) * 4];
            if (a > 1e-4f) o[0] = uint8_t(r / a), o[1] = uint8_t(g / a), o[2] = uint8_t(b / a);
            o[3] = uint8_t(std::clamp(a * 0.25f, 0.f, 1.f) * 255.f + 0.5f);
        }
    return out;
}

} // namespace

SpriteAtlas& SpriteAtlas::instance() {
    static SpriteAtlas a;
    return a;
}

void SpriteAtlas::bake() {
    // One task per kind: ImDrawList only reads the shared tessellation tables, so the kinds paint in parallel.
    std::vector<std::future<std::vector<Cell>>> jobs;
    for (int kind = 0; kind < K_COUNT; ++kind)
        jobs.push_back(std::async(std::launch::async, [kind] {
            std::vector<Cell> out;
            if (loadPainted(kind, out)) return out; // real artwork wins when the file exists
            for (int v = 0; v < VARIANTS; ++v)
                for (int f = 0; f < FRAMES; ++f) out.push_back(bakeOne(kind, v, f));
            return out;
        }));
    std::vector<std::vector<Cell>> all(K_COUNT);
    int cells = 0, tcells = 0;
    for (int kind = 0; kind < K_COUNT; ++kind) {
        all[size_t(kind)] = jobs[size_t(kind)].get();
        nf_[kind] = int(all[size_t(kind)].size()) / VARIANTS;
        base_[kind] = cells, cells += int(all[size_t(kind)].size());
        tbase_[kind] = tcells;
        if (!all[size_t(kind)].empty() && !all[size_t(kind)][0].tint.empty()) tcells += int(all[size_t(kind)].size());
    }
    int maxTex = 8192; glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTex); maxTex = std::min(maxTex, 16384);
    cols_ = COLS;
    while (((cells + cols_ - 1) / cols_) * CELL > maxTex && (cols_ * 2) * CELL <= maxTex) cols_ *= 2; // wider rather than taller when many kinds exist
    const int rows = (cells + cols_ - 1) / cols_;
    atlasW_ = cols_ * CELL, atlasH_ = rows * CELL;
    tintH_ = std::max(1, (tcells + cols_ - 1) / cols_) * CELL;
    std::vector<uint8_t> base(size_t(atlasW_) * atlasH_ * 4, 0), tint(size_t(atlasW_) * tintH_ * 4, 0);
    for (int kind = 0; kind < K_COUNT; ++kind) {
        std::vector<Cell>& cs = all[size_t(kind)];
        for (size_t i = 0; i < cs.size(); ++i) {
            const int idx = base_[kind] + int(i), cx = idx % cols_, cy = idx / cols_;
            const Cell& c = cs[i];
            for (int y = 0; y < CELL; ++y) {
                std::copy_n(&c.base[size_t(y) * CELL * 4], CELL * 4, &base[(size_t(cy * CELL + y) * atlasW_ + cx * CELL) * 4]);
                if (!c.tint.empty()) {
                    const int tIdx = tbase_[kind] + int(i), tx = tIdx % cols_, ty = tIdx / cols_;
                    std::copy_n(&c.tint[size_t(y) * CELL * 4], CELL * 4, &tint[(size_t(ty * CELL + y) * atlasW_ + tx * CELL) * 4]);
                }
            }
        }
        std::vector<Cell>().swap(cs);
    }
    tex_[0] = upload(base, atlasW_, atlasH_), texTint_[0] = upload(tint, atlasW_, tintH_);
    const std::vector<uint8_t> hb = halve(base, atlasW_, atlasH_), ht = halve(tint, atlasW_, tintH_);
    tex_[1] = upload(hb, atlasW_ / 2, atlasH_ / 2), texTint_[1] = upload(ht, atlasW_ / 2, tintH_ / 2);
    tex_[2] = upload(halve(hb, atlasW_ / 2, atlasH_ / 2), atlasW_ / 4, atlasH_ / 4), texTint_[2] = upload(halve(ht, atlasW_ / 2, tintH_ / 2), atlasW_ / 4, tintH_ / 4);
    ready_ = true;
}

void SpriteAtlas::beginAdditive(ImDrawList* dl) {
    dl->AddCallback([](const ImDrawList*, const ImDrawCmd*) { glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ONE_MINUS_SRC_ALPHA); }, nullptr);
}
void SpriteAtlas::endAdditive(ImDrawList* dl) { dl->AddCallback(ImDrawCallback_ResetRenderState, nullptr); }

bool SpriteAtlas::painted(int kind) const { return kind >= 0 && kind < K_COUNT && gPainted[kind].ok; }
float SpriteAtlas::feetOffset(int kind) const { return kind >= 0 && kind < K_COUNT && gPainted[kind].ok ? gPainted[kind].feetS : 1.0f; }

void SpriteAtlas::drawPosed(ImDrawList* dl, ImVec2 p, float s, int kind, float f, const AnimPose& pose, const float* nt, ImU32 trimTint, uint32_t seed, ImU32 flashCol) const {
    const int variant = int(seed % uint32_t(VARIANTS));
    f = clampf(f, -1.f, 1.f);
    if (std::fabs(f) < 0.07f) f = f < 0 ? -0.07f : 0.07f; // never quite edge-on
    const bool paintedArt = gPainted[kind].ok;
    const int nf = nf_[kind];
    float k, ax, ay, offY;
    if (paintedArt) {
        const PaintedInfo& pi = gPainted[kind];
        k = pi.widthS * s / float(pi.sw), ax = 64.f, ay = 124.f, offY = pi.feetS * s;
    } else {
        const Info info = infoFor(kind);
        k = s / info.spx, ax = info.ax, ay = info.ay, offY = 0.f;
    }
    int frame = F_IDLE;
    if (nf >= FRAMES) {
        if (pose.moving) frame = F_WALK + (int(std::floor(pose.phase / (PI * 0.5f))) & 3);
        else if (pose.blink) frame = F_BLINK;
    }
    const int level = k * float(CELL) < 36.f ? 2 : k * float(CELL) < 70.f ? 1 : 0; // the GL backend forces plain linear filtering, so no mipmaps
    const int idx = base_[kind] + variant * nf + frame, cx = idx % cols_, cy = idx / cols_;
    const float aw = float(atlasW_), ah = float(atlasH_);
    const ImU32 night = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), int(255 * clampf(pose.alpha, 0.f, 1.f)));
    // Pieces: the whole cell, or (for art without walk frames) a body and two feet, or vertical slices that ripple for swimmers.
    struct Piece { float x0, y0, x1, y1, ox, oy; };
    Piece pc[12];
    int np = 0;
    const float artH = paintedArt ? float(gPainted[kind].sh) : 80.f, artW = paintedArt ? float(gPainted[kind].sw) : 100.f;
    float yMax = float(CELL);
    if (paintedArt && pose.sink > 0.f) yMax = ay - pose.sink * artH;
    const Motion mot = motionOf(kind);
    if (paintedArt && nf < FRAMES && pose.moving && pose.stride > 0.15f && mot == M_WALK && s >= 6.f) {
        const float ys = ay - artH * 0.3f, sn = std::sin(pose.phase), cs = std::cos(pose.phase), st = pose.stride;
        pc[np++] = {0, ys, 64, yMax, cs * 0.07f * s * st, -std::max(0.f, sn) * 0.16f * s * st};
        pc[np++] = {64, ys, float(CELL), yMax, -cs * 0.07f * s * st, -std::max(0.f, -sn) * 0.16f * s * st};
        pc[np++] = {0, 0, float(CELL), std::min(yMax, ys + 3.f), 0, 0};
    } else if (paintedArt && mot == M_SWIM && s >= 5.f && pose.sink <= 0.f) {
        const int N = 8;
        const float x0 = ax - artW * 0.5f, w = artW / float(N);
        for (int i = 0; i < N; ++i)
            pc[np++] = {x0 + w * float(i), 0, x0 + w * float(i + 1), yMax, 0, std::sin(pose.time * 6.f + float(i) * 0.9f + spriteRnd(seed) * 6.f) * 0.045f * s};
    } else
        pc[np++] = {0, 0, float(CELL), yMax, 0, 0};
    auto emit = [&](unsigned texId, int cellX, int cellY, float aTexW, float aTexH, ImU32 col) {
        const float u0b = float(cellX * CELL), v0b = float(cellY * CELL);
        for (int i = 0; i < np; ++i) {
            const Piece& q = pc[i];
            if (q.y1 <= q.y0 || q.x1 <= q.x0) continue;
            auto X = [&](float c) { return p.x + (c - ax) * k * f + q.ox; };
            auto Y = [&](float c) { return p.y + offY + (c - ay) * k + q.oy; };
            const float u0 = (u0b + q.x0) / aTexW, u1 = (u0b + q.x1) / aTexW, v0 = (v0b + q.y0) / aTexH, v1 = (v0b + q.y1) / aTexH;
            dl->AddImageQuad(ImTextureID(texId), {X(q.x0), Y(q.y0)}, {X(q.x1), Y(q.y0)}, {X(q.x1), Y(q.y1)}, {X(q.x0), Y(q.y1)}, {u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}, col);
        }
    };
    if (flashCol) {
        emit(tex_[level], cx, cy, aw, ah, flashCol);
        return;
    }
    emit(tex_[level], cx, cy, aw, ah, night);
    if (hasTint(kind)) {
        const int tIdx = tbase_[kind] + variant * nf + frame, tx = tIdx % cols_, ty = tIdx / cols_;
        emit(texTint_[level], tx, ty, aw, float(tintH_), trimTint);
    }
}


// ======================================================================================================================
// Scenery
namespace {

constexpr int SCW = SceneAtlas::CW, SCH = SceneAtlas::CH, SRW = SCW * SS, SRH = SCH * SS;
constexpr float SANCHOR_X = 48.f, SANCHOR_Y = 88.f;

void drawSceneVector(ImDrawList* dl, ImVec2 c, float z, int type, int pal, float n, float n2) {
    const int SM = 3;
    auto col = [&](float r, float g, float b) { return IM_COL32(int(std::clamp(r, 0.f, 255.f)), int(std::clamp(g, 0.f, 255.f)), int(std::clamp(b, 0.f, 255.f)), 255); };
    auto edge = [&](ImU32 c0) { return mulc(c0, 0.4f); };
    auto circ = [&](ImVec2 p, float r, ImU32 c0) {
        dl->AddCircleFilled(p, r + z * 0.018f, edge(c0), 14 * SM);
        dl->AddCircleFilled(p, r, mulc(c0, 0.72f), 14 * SM);
        dl->AddCircleFilled({p.x - r * 0.08f, p.y - r * 0.12f}, r * 0.88f, c0, 14 * SM);
        dl->AddCircleFilled({p.x - r * 0.3f, p.y - r * 0.4f}, r * 0.38f, alphac(mixc(c0, IM_COL32(255, 255, 255, 255), 0.4f), 130), 10 * SM);
    };
    auto tri = [&](ImVec2 a, ImVec2 b, ImVec2 d, ImU32 c0) {
        dl->AddTriangleFilled(a, b, d, edge(c0));
        const ImVec2 m((a.x + b.x + d.x) / 3, (a.y + b.y + d.y) / 3);
        auto in = [&](ImVec2 v) { return ImVec2(m.x + (v.x - m.x) * 0.86f, m.y + (v.y - m.y) * 0.86f); };
        dl->AddTriangleFilled(in(a), in(b), in(d), c0);
    };
    auto rect = [&](ImVec2 a, ImVec2 b, ImU32 c0) { dl->AddRectFilled({std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)}, c0); };
    switch (type) {
        case SceneAtlas::CONIFER: {
            const float h = z * (0.75f + n * 0.5f);
            float r = 30 + n * 20, g = 92 + n * 36, b = 56;
            const float snow = pal == 1 ? 0.62f : 0.f;
            const ImU32 trunk = col(94, 66, 44);
            rect({c.x - z * 0.07f, c.y - z * 0.05f}, {c.x + z * 0.07f, c.y + z * 0.4f}, edge(trunk)), rect({c.x - z * 0.055f, c.y - z * 0.05f}, {c.x + z * 0.055f, c.y + z * 0.4f}, trunk);
            for (int k = 0; k < 3; ++k) { // three tiers, widest at the bottom
                const float by = c.y + z * 0.3f - float(k) * h * 0.3f, hw = z * (0.44f - float(k) * 0.1f), ty = by - h * (k == 2 ? 0.55f : 0.48f);
                const ImU32 lit = col(lerp(r * 1.1f, 236.f, snow), lerp(g * 1.1f, 240.f, snow), lerp(b * 1.1f, 246.f, snow)), dk = col(lerp(r * 0.62f, 200.f, snow * 0.9f), lerp(g * 0.62f, 210.f, snow * 0.9f), lerp(b * 0.62f, 224.f, snow * 0.9f));
                tri({c.x - hw, by}, {c.x + hw, by}, {c.x, ty}, dk);
                tri({c.x - hw * 0.92f, by - z * 0.01f}, {c.x + hw * 0.05f, by - z * 0.01f}, {c.x - z * 0.01f, ty + z * 0.02f}, lit);
            }
            break;
        }
        case SceneAtlas::BROAD: {
            const float h = z * (0.75f + n * 0.5f);
            float r = 58 + n * 30, g = 132 + n * 40, b = 60;
            if (pal == 1) { const float k = 0.55f + 0.4f * n; r = lerp(r, 214, k), g = lerp(g, 128 - n2 * 40, k), b = lerp(b, 40, k); }
            if (pal == 2) r = lerp(r, 184, 0.8f), g = lerp(g, 178, 0.8f), b = lerp(b, 176, 0.8f);
            const ImU32 trunk = col(100, 70, 46);
            rect({c.x - z * 0.07f, c.y - z * 0.1f}, {c.x + z * 0.07f, c.y + z * 0.4f}, edge(trunk)), rect({c.x - z * 0.055f, c.y - z * 0.1f}, {c.x + z * 0.055f, c.y + z * 0.4f}, trunk);
            const ImVec2 m(c.x, c.y - h * 0.5f);
            const ImU32 leaf = col(r, g, b);
            if (pal == 2) { // bare, frosted: forked branches
                for (int k = -1; k <= 1; ++k) dl->AddLine({c.x, c.y - h * 0.1f}, {c.x + float(k) * h * 0.32f, c.y - h * 0.95f}, edge(col(150, 140, 135)), z * 0.07f), dl->AddLine({c.x, c.y - h * 0.1f}, {c.x + float(k) * h * 0.32f, c.y - h * 0.95f}, col(170, 160, 156), z * 0.045f);
                circ({m.x, m.y - h * 0.15f}, h * 0.3f, alphac(col(216, 224, 230), 150));
            } else {
                circ({m.x - h * 0.26f, m.y + h * 0.1f}, h * 0.34f, mulc(leaf, 0.9f)), circ({m.x + h * 0.27f, m.y + h * 0.08f}, h * 0.33f, mulc(leaf, 0.95f));
                circ({m.x, m.y - h * 0.1f}, h * 0.46f, leaf);
                circ({m.x - h * 0.1f, m.y - h * 0.28f}, h * 0.26f, mulc(leaf, 1.08f));
            }
            break;
        }
        case SceneAtlas::GLOW_PINK:
        case SceneAtlas::GLOW_TEAL: {
            const bool pink = type == SceneAtlas::GLOW_PINK;
            const float h = z * (0.8f + n * 0.5f);
            const ImU32 trunk = col(214, 206, 220);
            rect({c.x - z * 0.06f, c.y - z * 0.1f}, {c.x + z * 0.06f, c.y + z * 0.4f}, edge(trunk)), rect({c.x - z * 0.045f, c.y - z * 0.1f}, {c.x + z * 0.045f, c.y + z * 0.4f}, trunk);
            const ImVec2 m(c.x, c.y - h * 0.5f);
            const ImU32 crown = pink ? col(236, 140, 220) : col(90, 222, 214);
            dl->AddCircleFilled(m, h * 0.78f, alphac(pink ? col(255, 170, 240) : col(140, 255, 240), 36), 20 * SM); // a glow around the crown
            circ({m.x - h * 0.24f, m.y + h * 0.1f}, h * 0.32f, mulc(crown, 0.9f)), circ({m.x + h * 0.25f, m.y + h * 0.08f}, h * 0.3f, mulc(crown, 0.95f));
            circ(m, h * 0.44f, crown);
            break;
        }
        case SceneAtlas::DEAD: {
            const ImU32 dead = col(70, 50, 74);
            const float h = z * (0.6f + n);
            auto branch = [&](ImVec2 a, ImVec2 b, float w) { dl->AddLine(a, b, edge(dead), w * 1.5f), dl->AddLine(a, b, dead, w); };
            branch({c.x, c.y + z * 0.3f}, {c.x, c.y - h}, z * 0.1f);
            branch({c.x, c.y - h * 0.4f}, {c.x - z * 0.3f, c.y - h * 0.8f}, z * 0.07f), branch({c.x, c.y - h * 0.6f}, {c.x + z * 0.28f, c.y - h}, z * 0.07f);
            branch({c.x - z * 0.2f, c.y - h * 0.66f}, {c.x - z * 0.34f, c.y - h * 0.58f}, z * 0.045f);
            break;
        }
        case SceneAtlas::CACTUS: {
            const ImU32 gr = col(70, 140, 80);
            auto arm = [&](ImVec2 a, ImVec2 b, float w) { dl->AddLine(a, b, edge(gr), w * 1.4f), dl->AddLine(a, b, gr, w); dl->AddCircleFilled(b, w * 0.7f, gr, 10 * SM); };
            arm({c.x, c.y + z * 0.3f}, {c.x, c.y - z * 0.5f}, z * 0.17f);
            arm({c.x, c.y - z * 0.05f}, {c.x - z * 0.25f, c.y - z * 0.05f}, z * 0.1f), arm({c.x - z * 0.25f, c.y - z * 0.05f}, {c.x - z * 0.25f, c.y - z * 0.3f}, z * 0.1f);
            arm({c.x, c.y + z * 0.0f}, {c.x + z * 0.25f, c.y + z * 0.0f}, z * 0.1f), arm({c.x + z * 0.25f, c.y}, {c.x + z * 0.25f, c.y - z * 0.36f}, z * 0.1f);
            break;
        }
        case SceneAtlas::MUSHROOM: { // a giant toadstool: red with pale spots, or a violet one that glows
            const bool violet = pal == 1;
            const float h = z * (0.55f + n * 0.5f);
            const ImU32 stem = col(232, 224, 206), cap = violet ? col(176, 110, 214) : col(206, 62, 58);
            rect({c.x - z * 0.08f, c.y - h * 0.5f}, {c.x + z * 0.08f, c.y + z * 0.4f}, edge(stem)), rect({c.x - z * 0.06f, c.y - h * 0.5f}, {c.x + z * 0.06f, c.y + z * 0.4f}, stem);
            dl->AddEllipseFilled({c.x, c.y - h * 0.5f}, {z * 0.46f + z * 0.02f, h * 0.55f + z * 0.02f}, edge(cap), 0, 24 * SM);
            dl->AddEllipseFilled({c.x, c.y - h * 0.5f}, {z * 0.46f, h * 0.55f}, mulc(cap, 0.72f), 0, 24 * SM);
            dl->AddEllipseFilled({c.x - z * 0.02f, c.y - h * 0.55f}, {z * 0.43f, h * 0.48f}, cap, 0, 24 * SM);
            for (int k = 0; k < 4; ++k) dl->AddCircleFilled({c.x + (float(k) - 1.5f) * z * 0.2f, c.y - h * (0.55f + 0.12f * float(k % 2)) }, z * (0.05f + 0.015f * float(k % 2)), violet ? col(236, 220, 250) : col(250, 240, 226), 10 * SM);
            if (violet) dl->AddCircleFilled({c.x, c.y - h * 0.5f}, h * 0.8f, alphac(col(200, 140, 255), 30), 20 * SM);
            break;
        }
        case SceneAtlas::PEAK: {
            const float h = z * (0.9f + n * 1.2f), base = c.y + z * 0.4f, hw = z * 0.75f;
            const bool white = pal == 1;
            const ImU32 lit = white ? col(246, 248, 252) : col(154, 152, 158), dk = white ? col(184, 196, 218) : col(94, 92, 104);
            tri({c.x - hw, base}, {c.x + z * 0.04f, base}, {c.x + z * 0.02f, base - h}, lit);
            tri({c.x - z * 0.02f, base}, {c.x + hw, base}, {c.x + z * 0.02f, base - h}, dk);
            // a smaller shoulder peak behind-right for a ridge silhouette
            tri({c.x + hw * 0.1f, base}, {c.x + hw * 1.0f, base}, {c.x + hw * 0.62f, base - h * 0.58f}, mulc(dk, 0.92f));
            dl->AddLine({c.x - hw * 0.2f, base - h * 0.35f}, {c.x + hw * 0.1f, base - h * 0.15f}, alphac(mulc(dk, 0.7f), 160), z * 0.03f); // a crease
            if (pal == 2) { // snow cap
                tri({c.x - hw * 0.36f, base - h * 0.64f}, {c.x + hw * 0.36f, base - h * 0.64f}, {c.x, base - h}, col(242, 245, 250));
                dl->AddTriangleFilled({c.x + hw * 0.02f, base - h * 0.64f}, {c.x + hw * 0.3f, base - h * 0.64f}, {c.x, base - h}, col(196, 206, 224));
            }
            break;
        }
        default: break;
    }
}

std::vector<uint8_t> bakeScene(int type, int pal, int variant) {
    ImDrawListSharedData shared;
    shared.SetCircleTessellationMaxError(0.12f);
    ImDrawList dl(&shared);
    dl._ResetForNewFrame();
    dl.PushClipRect(ImVec2(0, 0), ImVec2(float(SRW), float(SRH)));
    dl.Flags = ImDrawListFlags_None;
    const float n = (float(variant) + 0.5f) / 4.f * (type == SceneAtlas::PEAK ? 0.55f : type == SceneAtlas::DEAD ? 0.45f : 1.f);
    drawSceneVector(&dl, ImVec2(SANCHOR_X * SS, SANCHOR_Y * SS), float(SceneAtlas::BAKE_Z) * SS, type, pal, n, 0.7f);
    Img im(SRW, SRH);
    rasterize(dl, im);
    paint(im);
    std::vector<uint8_t> out(size_t(SCW) * SCH * 4, 0);
    for (int y = 0; y < SCH; ++y)
        for (int x = 0; x < SCW; ++x) {
            float r = 0, g = 0, b = 0, a = 0;
            for (int sy = 0; sy < SS; ++sy)
                for (int sx = 0; sx < SS; ++sx) {
                    const size_t i = size_t(y * SS + sy) * im.w + size_t(x * SS + sx);
                    r += im.px[i * 4], g += im.px[i * 4 + 1], b += im.px[i * 4 + 2], a += im.px[i * 4 + 3];
                }
            const float k = 1.f / float(SS * SS);
            r *= k, g *= k, b *= k, a *= k;
            uint8_t* o = &out[(size_t(y) * SCW + x) * 4];
            if (a < 1e-4f) continue;
            o[0] = uint8_t(std::clamp(r / a, 0.f, 1.f) * 255.f + 0.5f), o[1] = uint8_t(std::clamp(g / a, 0.f, 1.f) * 255.f + 0.5f), o[2] = uint8_t(std::clamp(b / a, 0.f, 1.f) * 255.f + 0.5f);
            o[3] = uint8_t(std::clamp(a, 0.f, 1.f) * 255.f + 0.5f);
        }
    // let transparent texels borrow their neighbours' colour
    std::vector<uint8_t> src = out;
    for (int pass = 0; pass < 2; ++pass) {
        for (int y = 0; y < SCH; ++y)
            for (int x = 0; x < SCW; ++x) {
                uint8_t* o = &out[(size_t(y) * SCW + x) * 4];
                if (o[3] > 8) continue;
                int sr = 0, sg = 0, sb = 0, cnt = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= SCW || ny >= SCH) continue;
                        const uint8_t* q = &src[(size_t(ny) * SCW + nx) * 4];
                        if (q[3] > 40) sr += q[0], sg += q[1], sb += q[2], ++cnt;
                    }
                if (cnt) o[0] = uint8_t(sr / cnt), o[1] = uint8_t(sg / cnt), o[2] = uint8_t(sb / cnt);
            }
        src = out;
    }
    return out;
}

} // namespace

SceneAtlas& SceneAtlas::instance() {
    static SceneAtlas a;
    return a;
}

void SceneAtlas::bake() {
    const int cells = TYPE_COUNT * PALETTES * VARIANTS;
    const int rows = (cells + COLS - 1) / COLS;
    atlasW_ = COLS * CW, atlasH_ = rows * CH;
    std::vector<uint8_t> atlas(size_t(atlasW_) * atlasH_ * 4, 0);
    std::vector<std::future<std::vector<uint8_t>>> jobs;
    jobs.resize(size_t(cells));
    for (int t = 0; t < TYPE_COUNT; ++t)
        for (int p = 0; p < PALETTES; ++p)
            for (int v = 0; v < VARIANTS; ++v) jobs[size_t((t * PALETTES + p) * VARIANTS + v)] = std::async(std::launch::async, [t, p, v] { return bakeScene(t, p, v); });
    for (int idx = 0; idx < cells; ++idx) {
        const std::vector<uint8_t> c = jobs[size_t(idx)].get();
        const int cx = idx % COLS, cy = idx / COLS;
        for (int y = 0; y < CH; ++y) std::copy_n(&c[size_t(y) * CW * 4], CW * 4, &atlas[(size_t(cy * CH + y) * atlasW_ + cx * CW) * 4]);
    }
    tex_[0] = upload(atlas, atlasW_, atlasH_);
    const std::vector<uint8_t> half = halve(atlas, atlasW_, atlasH_);
    tex_[1] = upload(half, atlasW_ / 2, atlasH_ / 2), tex_[2] = upload(halve(half, atlasW_ / 2, atlasH_ / 2), atlasW_ / 4, atlasH_ / 4);
    ready_ = true;
}

void SceneAtlas::draw(ImDrawList* dl, int type, int palette, int variant, ImVec2 c, float z, float scale, ImU32 tint, float sway) const {
    const float k = z / float(BAKE_Z) * scale;
    const int idx = (type * PALETTES + std::clamp(palette, 0, PALETTES - 1)) * VARIANTS + (variant & 3), cx = idx % COLS, cy = idx / COLS;
    const ImVec2 a(c.x - SANCHOR_X * k, c.y - SANCHOR_Y * k), b(a.x + float(CW) * k, a.y + float(CH) * k);
    const float aw = float(atlasW_), ah = float(atlasH_);
    const ImVec2 uv0(float(cx * CW) / aw, float(cy * CH) / ah), uv1(float((cx + 1) * CW) / aw, float((cy + 1) * CH) / ah);
    if (sway == 0.f) return dl->AddImage(ImTextureID(tex_[k < 0.3f ? 2 : k < 0.55f ? 1 : 0]), a, b, uv0, uv1, tint);
    dl->AddImageQuad(ImTextureID(tex_[k < 0.3f ? 2 : k < 0.55f ? 1 : 0]), {a.x + sway, a.y}, {b.x + sway, a.y}, {b.x, b.y}, {a.x, b.y}, uv0, {uv1.x, uv0.y}, uv1, {uv0.x, uv1.y}, tint);
}


// ======================================================================================================================
// Buildings
namespace {

void drawHouseVector(ImDrawList* dl, ImVec2 c, float g, int kind, ImU32 kc) {
    const int SM = 3;
    auto col = [&](int r, int gg, int b) { return IM_COL32(r, gg, b, 255); };
    auto edge = [&](ImU32 c0) { return mulc(c0, 0.38f); };
    auto rect = [&](ImVec2 a, ImVec2 b, ImU32 c0, float r = 0.f) { dl->AddRectFilled({std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)}, c0, r); };
    auto box = [&](float x0, float y0, float x1, float y1, ImU32 c0, float r = 0.f) { // outlined, shaded rectangle
        const float o = g * 0.025f;
        rect({c.x + g * x0 - o, c.y + g * y0 - o}, {c.x + g * x1 + o, c.y + g * y1 + o}, edge(c0), r);
        rect({c.x + g * x0, c.y + g * y0}, {c.x + g * x1, c.y + g * y1}, mulc(c0, 0.8f), r);
        rect({c.x + g * x0, c.y + g * y0}, {c.x + g * x1 - g * 0.06f, c.y + g * y1 - g * 0.05f}, c0, r);
    };
    auto tri = [&](float x0, float y0, float x1, float y1, float x2, float y2, ImU32 c0) {
        const ImVec2 a(c.x + g * x0, c.y + g * y0), b(c.x + g * x1, c.y + g * y1), d(c.x + g * x2, c.y + g * y2);
        dl->AddTriangleFilled(a, b, d, edge(c0));
        const ImVec2 m((a.x + b.x + d.x) / 3, (a.y + b.y + d.y) / 3);
        auto in = [&](ImVec2 v) { return ImVec2(m.x + (v.x - m.x) * 0.9f, m.y + (v.y - m.y) * 0.9f); };
        dl->AddTriangleFilled(in(a), in(b), in(d), c0);
        // the shaded right half of the roof
        dl->AddTriangleFilled(in(ImVec2(m.x, std::min({a.y, b.y, d.y}))), in(b.x > a.x ? b : a), in(d), alphac(mulc(c0, 0.6f), 120));
    };
    auto line = [&](float x0, float y0, float x1, float y1, ImU32 c0, float w) { dl->AddLine({c.x + g * x0, c.y + g * y0}, {c.x + g * x1, c.y + g * y1}, c0, w); };
    const ImU32 ink = col(30, 24, 26);
    switch (kind) {
        case K_MOSSBORN: { // a hut grown into a tree
            box(-0.16f, 0.0f, 0.16f, 0.45f, col(110, 78, 50));
            const ImVec2 m(c.x, c.y - g * 0.1f);
            auto leaf = [&](ImVec2 p, float r, ImU32 c0) {
                dl->AddCircleFilled(p, r + g * 0.02f, edge(c0), 16 * SM), dl->AddCircleFilled(p, r, mulc(c0, 0.72f), 16 * SM);
                dl->AddCircleFilled({p.x - r * 0.08f, p.y - r * 0.12f}, r * 0.88f, c0, 16 * SM);
                dl->AddCircleFilled({p.x - r * 0.3f, p.y - r * 0.4f}, r * 0.36f, alphac(mixc(c0, IM_COL32(255, 255, 255, 255), 0.4f), 120), 10 * SM);
            };
            leaf({m.x - g * 0.2f, m.y + g * 0.1f}, g * 0.3f, col(86, 152, 82)), leaf({m.x + g * 0.22f, m.y + g * 0.08f}, g * 0.28f, col(92, 160, 88)), leaf(m, g * 0.4f, col(100, 170, 94));
            dl->AddCircleFilled(m, g * 0.3f, kc, 16 * SM), dl->AddCircleFilled(m, g * 0.24f, col(100, 170, 94), 16 * SM); // a ring of realm-coloured blossom
            dl->AddCircleFilled({m.x, m.y + g * 0.1f}, g * 0.07f, col(60, 44, 34), 10 * SM);                          // the doorway
            break;
        }
        case K_CINDERFOLK: { // a hide tent with crossed poles
            tri(-0.52f, 0.45f, 0.52f, 0.45f, 0.0f, -0.5f, col(150, 74, 52));
            tri(-0.46f, 0.42f, 0.0f, 0.42f, 0.0f, -0.42f, col(176, 90, 62));
            tri(-0.2f, 0.05f, 0.2f, 0.05f, 0.0f, -0.42f, kc);
            tri(-0.14f, 0.42f, 0.14f, 0.42f, 0.0f, 0.08f, col(50, 26, 22));
            line(-0.12f, -0.64f, 0.08f, -0.34f, col(110, 80, 56), g * 0.05f), line(0.12f, -0.64f, -0.08f, -0.34f, col(110, 80, 56), g * 0.05f);
            for (int i = 0; i < 3; ++i) line(-0.4f + i * 0.04f, 0.4f - i * 0.2f, -0.12f, 0.4f - i * 0.2f - 0.02f, alphac(ink, 90), g * 0.02f); // stitched seams
            break;
        }
        case K_DAWNKIN: { // a pale dome crowned in gold
            box(-0.36f, 0.0f, 0.36f, 0.45f, col(246, 240, 226));
            dl->PathArcTo({c.x, c.y}, g * 0.42f, PI, TAU, 28 * SM), dl->PathFillConvex(edge(col(252, 214, 96)));
            dl->PathArcTo({c.x, c.y}, g * 0.39f, PI, TAU, 28 * SM), dl->PathFillConvex(mulc(col(252, 214, 96), 0.78f));
            dl->PathArcTo({c.x - g * 0.02f, c.y}, g * 0.36f, PI, TAU, 28 * SM), dl->PathFillConvex(col(252, 214, 96));
            dl->AddEllipseFilled({c.x - g * 0.14f, c.y - g * 0.22f}, {g * 0.1f, g * 0.05f}, alphac(col(255, 248, 210), 150), 0, 12 * SM);
            box(-0.08f, 0.14f, 0.08f, 0.45f, kc, g * 0.08f);
            line(0.0f, -0.4f, 0.0f, -0.6f, col(210, 170, 70), g * 0.04f);
            dl->AddCircleFilled({c.x, c.y - g * 0.62f}, g * 0.045f, col(255, 226, 120), 8 * SM);
            break;
        }
        case K_TIDECALLER: { // a hut on stilts with a shell-blue roof
            for (float px : {-0.3f, 0.3f}) line(px, 0.2f, px, 0.5f, col(110, 82, 54), g * 0.1f);
            box(-0.38f, -0.1f, 0.38f, 0.25f, col(214, 196, 150));
            tri(-0.5f, -0.1f, 0.5f, -0.1f, 0.0f, -0.55f, col(70, 160, 196));
            tri(-0.22f, -0.1f, 0.22f, -0.1f, 0.0f, -0.4f, kc);
            box(-0.07f, 0.05f, 0.07f, 0.25f, col(70, 56, 44));
            for (int i = 0; i < 3; ++i) line(-0.3f + i * 0.3f, -0.08f, -0.32f + i * 0.3f, 0.22f, alphac(ink, 60), g * 0.015f);
            break;
        }
        case K_FROSTBORN: { // a dome of ice blocks
            dl->PathArcTo({c.x, c.y + g * 0.4f}, g * 0.5f, PI, TAU, 28 * SM), dl->PathFillConvex(edge(col(210, 228, 246)));
            dl->PathArcTo({c.x, c.y + g * 0.4f}, g * 0.47f, PI, TAU, 28 * SM), dl->PathFillConvex(mulc(col(210, 228, 246), 0.8f));
            dl->PathArcTo({c.x - g * 0.02f, c.y + g * 0.4f}, g * 0.44f, PI, TAU, 28 * SM), dl->PathFillConvex(col(226, 238, 252));
            for (int r = 0; r < 3; ++r) line(-0.44f + r * 0.05f, 0.34f - r * 0.17f, 0.44f - r * 0.05f, 0.34f - r * 0.17f, alphac(col(120, 150, 190), 110), g * 0.014f);
            for (int q = 0; q < 5; ++q) line(-0.3f + q * 0.15f, 0.36f - (q % 2) * 0.17f, -0.3f + q * 0.15f, 0.2f - (q % 2) * 0.17f, alphac(col(120, 150, 190), 90), g * 0.012f);
            dl->AddEllipseFilled({c.x - g * 0.14f, c.y + g * 0.0f}, {g * 0.1f, g * 0.05f}, alphac(col(255, 255, 255), 140), 0, 12 * SM);
            dl->PathArcTo({c.x, c.y + g * 0.42f}, g * 0.14f, PI, TAU, 14 * SM), dl->PathFillConvex(col(46, 56, 80)); // the doorway
            tri(-0.1f, -0.1f, 0.1f, -0.1f, 0.0f, -0.28f, kc);                                                      // a pennant
            break;
        }
        case K_SANDSTRIDER: { // a flat-roofed sandstone house with a striped awning
            box(-0.4f, -0.12f, 0.4f, 0.45f, col(226, 190, 138));
            box(-0.44f, -0.2f, 0.44f, -0.1f, col(210, 170, 118));
            for (int i = 0; i < 4; ++i) tri(-0.4f + i * 0.2f, -0.1f, -0.2f + i * 0.2f, -0.1f, -0.3f + i * 0.2f, 0.12f, i % 2 ? col(240, 230, 210) : kc); // awning stripes
            box(-0.1f, 0.14f, 0.1f, 0.45f, col(84, 58, 40), g * 0.06f);
            dl->PathArcTo({c.x + g * 0.24f, c.y - g * 0.2f}, g * 0.12f, PI, TAU, 14 * SM), dl->PathFillConvex(edge(col(236, 206, 150)));
            dl->PathArcTo({c.x + g * 0.24f, c.y - g * 0.2f}, g * 0.1f, PI, TAU, 14 * SM), dl->PathFillConvex(col(236, 206, 150));
            break;
        }
        case K_DEEPWRIGHT: { // a squat stone keep
            box(-0.44f, -0.24f, 0.44f, 0.47f, col(156, 156, 168));
            for (int r = 0; r < 3; ++r) line(-0.42f, -0.1f + r * 0.2f, 0.42f, -0.1f + r * 0.2f, alphac(ink, 70), g * 0.015f);
            for (int q = 0; q < 4; ++q) line(-0.3f + q * 0.2f, -0.1f + (q % 2) * 0.2f, -0.3f + q * 0.2f, 0.1f + (q % 2) * 0.2f, alphac(ink, 50), g * 0.015f);
            box(-0.48f, -0.36f, 0.48f, -0.18f, kc);
            box(-0.12f, 0.1f, 0.12f, 0.47f, col(52, 50, 60), g * 0.1f);
            break;
        }
        default: { // humans: a cottage with a gabled roof
            box(-0.38f, -0.05f, 0.38f, 0.45f, col(232, 220, 196));
            for (int i = 0; i < 4; ++i) line(-0.36f, 0.05f + i * 0.1f, 0.36f, 0.05f + i * 0.1f, alphac(col(150, 130, 100), 70), g * 0.012f); // plank lines
            tri(-0.5f, -0.05f, 0.5f, -0.05f, 0.0f, -0.5f, kc);
            for (int i = 0; i < 3; ++i) line(-0.3f + i * 0.1f, -0.1f - i * 0.0f, 0.0f, -0.46f + i * 0.0f, alphac(ink, 40), g * 0.012f);
            box(-0.26f, 0.18f, -0.08f, 0.45f, col(96, 62, 40), g * 0.02f);
            box(0.08f, 0.1f, 0.28f, 0.3f, col(86, 110, 140));
            line(0.18f, 0.1f, 0.18f, 0.3f, alphac(ink, 120), g * 0.015f), line(0.08f, 0.2f, 0.28f, 0.2f, alphac(ink, 120), g * 0.015f);
            break;
        }
    }
}

} // namespace

BuildingAtlas& BuildingAtlas::instance() {
    static BuildingAtlas a;
    return a;
}

void BuildingAtlas::bake() {
    atlasW_ = KINDS * CELL, atlasH_ = CELL;
    std::vector<uint8_t> base(size_t(atlasW_) * atlasH_ * 4, 0), tint(base.size(), 0);
    std::vector<std::future<Cell>> jobs;
    for (int i = 0; i < KINDS; ++i)
        jobs.push_back(std::async(std::launch::async, [i] {
            const int kind = K_HUMAN + i;
            ImDrawListSharedData shared;
            shared.SetCircleTessellationMaxError(0.12f);
            auto render = [&](ImU32 kc) {
                ImDrawList dl(&shared);
                dl._ResetForNewFrame();
                dl.PushClipRect(ImVec2(0, 0), ImVec2(float(RW), float(RW)));
                dl.Flags = ImDrawListFlags_None;
                drawHouseVector(&dl, ImVec2(64.f * SS, 80.f * SS), float(BAKE_G) * SS, kind, kc);
                Img im(RW, RW);
                rasterize(dl, im);
                return im;
            };
            Cell cell;
            Img A = render(IM_COL32(235, 235, 235, 255)), B = render(IM_COL32(0, 0, 0, 255));
            std::vector<float> num(size_t(RW) * RW), den(size_t(RW) * RW);
            for (size_t k = 0; k < num.size(); ++k) {
                const float la = 0.299f * A.px[k * 4] + 0.587f * A.px[k * 4 + 1] + 0.114f * A.px[k * 4 + 2];
                const float lb = 0.299f * B.px[k * 4] + 0.587f * B.px[k * 4 + 1] + 0.114f * B.px[k * 4 + 2];
                num[k] = std::max(0.f, la - lb), den[k] = A.px[k * 4 + 3] * 0.92f;
            }
            paint(A);
            downsample(A, cell.base, nullptr, nullptr, false);
            downsample(A, cell.tint, &num, &den, true);
            dilate(cell.base), dilate(cell.tint);
            return cell;
        }));
    for (int i = 0; i < KINDS; ++i) {
        const Cell c = jobs[size_t(i)].get();
        for (int y = 0; y < CELL; ++y) {
            std::copy_n(&c.base[size_t(y) * CELL * 4], CELL * 4, &base[(size_t(y) * atlasW_ + i * CELL) * 4]);
            std::copy_n(&c.tint[size_t(y) * CELL * 4], CELL * 4, &tint[(size_t(y) * atlasW_ + i * CELL) * 4]);
        }
    }
    tex_[0] = upload(base, atlasW_, atlasH_), texTint_[0] = upload(tint, atlasW_, atlasH_);
    const std::vector<uint8_t> hb = halve(base, atlasW_, atlasH_), ht = halve(tint, atlasW_, atlasH_);
    tex_[1] = upload(hb, atlasW_ / 2, atlasH_ / 2), texTint_[1] = upload(ht, atlasW_ / 2, atlasH_ / 2);
    tex_[2] = upload(halve(hb, atlasW_ / 2, atlasH_ / 2), atlasW_ / 4, atlasH_ / 4), texTint_[2] = upload(halve(ht, atlasW_ / 2, atlasH_ / 2), atlasW_ / 4, atlasH_ / 4);
    ready_ = true;
}

void BuildingAtlas::draw(ImDrawList* dl, int kind, ImVec2 c, float g, ImU32 night, ImU32 realm) const {
    const int i = std::clamp(kind - K_HUMAN, 0, KINDS - 1);
    const float k = g / float(BAKE_G), size = float(CELL) * k;
    const ImVec2 a(c.x - 64.f * k, c.y - 80.f * k), b(a.x + size, a.y + size);
    const int level = k < 0.3f ? 2 : k < 0.55f ? 1 : 0;
    const float aw = float(atlasW_), ah = float(atlasH_);
    const ImVec2 uv0(float(i * CELL) / aw, 0.f), uv1(float((i + 1) * CELL) / aw, 1.f);
    dl->AddImage(ImTextureID(tex_[level]), a, b, uv0, uv1, night);
    dl->AddImage(ImTextureID(texTint_[level]), a, b, uv0, uv1, realm);
}

} // namespace dm
