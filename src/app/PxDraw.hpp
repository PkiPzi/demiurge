#pragma once
// Pixel-grid drawing: the shapes the game used to draw as smooth vectors (discs, rings, ellipses, triangles, polygons, lines) are rasterised here onto a
// grid of square "pixels" and drawn as hard-edged rectangles, so glows, rings, shadows, flames, flags and graph lines all share the look of the sprites.
// `cell` is the size of one pixel in screen units: the world draw sets it to one sprite pixel (zoom / 16) and the interface to a small fixed size.
// Big shapes coarsen their pixels (at most about 48 rows) so a screen-wide glow stays cheap.
#include <algorithm>
#include <cmath>

#include "imgui.h"

namespace px {

inline float cell = 1.f;

inline float cellFor(float extent) { return std::max(cell, std::floor(extent / 48.f)); }

inline void box(ImDrawList* dl, float i0, float j0, float i1, float j1, float c, ImU32 col) { // cells i0..i1, j0..j1 inclusive
    dl->AddRectFilled({i0 * c, j0 * c}, {(i1 + 1) * c, (j1 + 1) * c}, col);
}

// Filled convex region given by a half-width at each row: f(y) returns false when the row is empty.
template <class F> inline void rows(ImDrawList* dl, float y0, float y1, float c, ImU32 col, F&& span) {
    if ((col >> IM_COL32_A_SHIFT) == 0) return;
    const int j0 = int(std::floor(y0 / c)), j1 = int(std::floor(y1 / c));
    int runStart = j0;
    float runA = 0, runB = 0;
    bool open = false;
    auto flush = [&](int endJ) {
        if (open) box(dl, runA, float(runStart), runB, float(endJ), c, col);
        open = false;
    };
    for (int j = j0; j <= j1; ++j) { // merge equal consecutive rows into one rectangle
        float a, b;
        if (!span((float(j) + 0.5f) * c, a, b)) { flush(j - 1); continue; }
        const float ia = std::floor(a / c), ib = std::floor(b / c);
        if (open && ia == runA && ib == runB) continue;
        flush(j - 1);
        runStart = j, runA = ia, runB = ib, open = true;
    }
    flush(j1);
}

inline void disc(ImDrawList* dl, ImVec2 m, float r, ImU32 col, int = 0) {
    if (r <= 0.f) return;
    const float c = cellFor(r);
    rows(dl, m.y - r, m.y + r, c, col, [&](float y, float& a, float& b) {
        const float dy = y - m.y, d = r * r - dy * dy;
        if (d < 0) return false;
        const float h = std::sqrt(d);
        a = m.x - h, b = m.x + h - 1e-3f;
        return true;
    });
}

inline void ellipse(ImDrawList* dl, ImVec2 m, ImVec2 r, ImU32 col, float = 0, int = 0) {
    if (r.x <= 0.f || r.y <= 0.f) return;
    const float c = cellFor(std::max(r.x, r.y) * 0.6f);
    rows(dl, m.y - r.y, m.y + r.y, c, col, [&](float y, float& a, float& b) {
        const float t = (y - m.y) / r.y, d = 1.f - t * t;
        if (d < 0) return false;
        const float h = r.x * std::sqrt(d);
        a = m.x - h, b = m.x + h - 1e-3f;
        return true;
    });
}

inline void dot(ImDrawList* dl, float x, float y, float c, float size, ImU32 col) { // one pixel (or a block of them) on the grid
    const float i = std::floor(x / c), j = std::floor(y / c);
    const float n = std::max(1.f, std::round(size / c));
    dl->AddRectFilled({i * c, j * c}, {(i + n) * c, (j + n) * c}, col);
}

inline void line(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col, float thick = 1.f) {
    if ((col >> IM_COL32_A_SHIFT) == 0) return;
    const float len = std::hypot(b.x - a.x, b.y - a.y);
    const float c = cellFor(len * 0.5f);
    const float t = std::max(c, std::round(thick / c) * c);
    const int n = std::max(1, int(std::ceil(len / c)));
    float lx = 1e30f, ly = 1e30f;
    for (int k = 0; k <= n; ++k) {
        const float x = a.x + (b.x - a.x) * float(k) / float(n), y = a.y + (b.y - a.y) * float(k) / float(n);
        const float i = std::floor(x / c), j = std::floor(y / c);
        if (i == lx && j == ly) continue;
        lx = i, ly = j;
        dl->AddRectFilled({i * c, j * c}, {i * c + t, j * c + t}, col);
    }
}

inline void ring(ImDrawList* dl, ImVec2 m, float r, ImU32 col, int = 0, float thick = 1.f) {
    if (r <= 0.f || (col >> IM_COL32_A_SHIFT) == 0) return;
    const float c = cellFor(r);
    const float t = std::max(c, std::round(thick / c) * c);
    const int n = std::max(8, int(std::ceil(6.2832f * r / c)));
    float li = 1e30f, lj = 1e30f;
    for (int k = 0; k < n; ++k) {
        const float a = 6.2831853f * float(k) / float(n);
        const float i = std::floor((m.x + std::cos(a) * r) / c), j = std::floor((m.y + std::sin(a) * r) / c);
        if (i == li && j == lj) continue;
        li = i, lj = j;
        dl->AddRectFilled({i * c - t * 0.5f + c * 0.5f, j * c - t * 0.5f + c * 0.5f}, {i * c + t * 0.5f + c * 0.5f, j * c + t * 0.5f + c * 0.5f}, col);
    }
}

inline void ellipseRing(ImDrawList* dl, ImVec2 m, ImVec2 r, ImU32 col, float = 0, int = 0, float thick = 1.f) {
    if (r.x <= 0.f || r.y <= 0.f || (col >> IM_COL32_A_SHIFT) == 0) return;
    const float c = cellFor(std::max(r.x, r.y));
    const float t = std::max(c, std::round(thick / c) * c);
    const int n = std::max(8, int(std::ceil(6.2832f * std::max(r.x, r.y) / c)));
    float li = 1e30f, lj = 1e30f;
    for (int k = 0; k < n; ++k) {
        const float a = 6.2831853f * float(k) / float(n);
        const float i = std::floor((m.x + std::cos(a) * r.x) / c), j = std::floor((m.y + std::sin(a) * r.y) / c);
        if (i == li && j == lj) continue;
        li = i, lj = j;
        dl->AddRectFilled({i * c, j * c}, {i * c + t, j * c + t}, col);
    }
}

// Filled convex polygon (triangles, regular polygons).
inline void poly(ImDrawList* dl, const ImVec2* p, int n, ImU32 col) {
    float lo = p[0].y, hi = p[0].y, w = 0;
    for (int i = 0; i < n; ++i) lo = std::min(lo, p[i].y), hi = std::max(hi, p[i].y), w = std::max(w, std::abs(p[i].x - p[0].x));
    const float c = cellFor(std::max(hi - lo, w) * 0.7f);
    rows(dl, lo, hi, c, col, [&](float y, float& a, float& b) {
        float xa = 1e30f, xb = -1e30f;
        for (int i = 0; i < n; ++i) {
            const ImVec2 u = p[i], v = p[(i + 1) % n];
            if ((u.y <= y && v.y > y) || (v.y <= y && u.y > y)) {
                const float x = u.x + (v.x - u.x) * (y - u.y) / (v.y - u.y);
                xa = std::min(xa, x), xb = std::max(xb, x);
            }
        }
        if (xa > xb) return false;
        a = xa, b = xb - 1e-3f;
        return true;
    });
}

inline void polyline(ImDrawList* dl, const ImVec2* p, int n, ImU32 col, float thick = 1.f) { // open path
    for (int i = 0; i + 1 < n; ++i) line(dl, p[i], p[i + 1], col, thick);
}

inline void polyLine(ImDrawList* dl, const ImVec2* p, int n, ImU32 col, float thick = 1.f) {
    for (int i = 0; i < n; ++i) line(dl, p[i], p[(i + 1) % n], col, thick);
}

// An arc of a circle (angles in radians, as PathArcTo): filled as the segment it cuts off, or stroked as a line.
inline void arcPoints(ImVec2 m, float r, float a0, float a1, ImVec2* out, int n) {
    for (int i = 0; i < n; ++i) { const float a = a0 + (a1 - a0) * float(i) / float(n - 1); out[i] = {m.x + std::cos(a) * r, m.y + std::sin(a) * r}; }
}
inline void arcFill(ImDrawList* dl, ImVec2 m, float r, float a0, float a1, ImU32 col) {
    ImVec2 pts[40];
    arcPoints(m, r, a0, a1, pts, 40);
    float lo = pts[0].y, hi = pts[0].y;
    for (int i = 1; i < 40; ++i) lo = std::min(lo, pts[i].y), hi = std::max(hi, pts[i].y);
    const float c = cellFor(std::max(hi - lo, r) * 0.7f);
    rows(dl, lo, hi, c, col, [&](float y, float& a, float& b) { // convex: the arc and its chord
        float xa = 1e30f, xb = -1e30f;
        for (int i = 0; i < 40; ++i) {
            const ImVec2 u = pts[i], v = pts[(i + 1) % 40];
            if ((u.y <= y && v.y > y) || (v.y <= y && u.y > y)) { const float x = u.x + (v.x - u.x) * (y - u.y) / (v.y - u.y); xa = std::min(xa, x), xb = std::max(xb, x); }
        }
        if (xa > xb) return false;
        a = xa, b = xb - 1e-3f;
        return true;
    });
}
inline void arcStroke(ImDrawList* dl, ImVec2 m, float r, float a0, float a1, ImU32 col, float thick = 1.f) {
    ImVec2 pts[24];
    arcPoints(m, r, a0, a1, pts, 24);
    polyline(dl, pts, 24, col, thick);
}

inline void tri(ImDrawList* dl, ImVec2 a, ImVec2 b, ImVec2 c, ImU32 col) { const ImVec2 p[3] = {a, b, c}; poly(dl, p, 3, col); }
inline void triRing(ImDrawList* dl, ImVec2 a, ImVec2 b, ImVec2 c, ImU32 col, float thick = 1.f) { const ImVec2 p[3] = {a, b, c}; polyLine(dl, p, 3, col, thick); }

inline void ngon(ImDrawList* dl, ImVec2 m, float r, ImU32 col, int n) {
    n = std::clamp(n, 3, 24);
    ImVec2 p[24];
    for (int i = 0; i < n; ++i) {
        const float a = 6.2831853f * float(i) / float(n) - 1.5707963f + (n == 4 ? 0.7853982f : 0.f); // squares sit flat
        p[i] = {m.x + std::cos(a) * r, m.y + std::sin(a) * r};
    }
    poly(dl, p, n, col);
}
inline void ngonRing(ImDrawList* dl, ImVec2 m, float r, ImU32 col, int n, float thick = 1.f) {
    n = std::clamp(n, 3, 24);
    ImVec2 p[24];
    for (int i = 0; i < n; ++i) {
        const float a = 6.2831853f * float(i) / float(n) - 1.5707963f + (n == 4 ? 0.7853982f : 0.f);
        p[i] = {m.x + std::cos(a) * r, m.y + std::sin(a) * r};
    }
    polyLine(dl, p, n, col, thick);
}

} // namespace px
