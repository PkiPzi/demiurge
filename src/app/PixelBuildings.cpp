#include "app/PixelBuildings.hpp"

#include <SDL3/SDL.h>
#include <epoxy/gl.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

namespace dm {
namespace {
constexpr float kTilePx = 16.f; // source pixels per tile

bool loadPng(const std::string& path, int& w, int& h, std::vector<uint8_t>& px) {
    SDL_Surface* raw = SDL_LoadPNG(path.c_str());
    if (!raw) return false;
    SDL_Surface* sf = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    if (!sf) return false;
    w = sf->w, h = sf->h;
    px.resize(size_t(w) * h * 4);
    for (int y = 0; y < h; ++y) std::copy_n(static_cast<uint8_t*>(sf->pixels) + size_t(y) * sf->pitch, size_t(w) * 4, &px[size_t(y) * w * 4]);
    SDL_DestroySurface(sf);
    return true;
}

unsigned uploadScaled(const std::vector<uint8_t>& src, int w, int h, int f) { // nearest-neighbour enlargement by an integer factor
    std::vector<uint8_t> out(size_t(w * f) * size_t(h * f) * 4);
    for (int y = 0; y < h * f; ++y)
        for (int x = 0; x < w * f; ++x) std::copy_n(&src[(size_t(y / f) * w + size_t(x / f)) * 4], 4, &out[(size_t(y) * size_t(w * f) + size_t(x)) * 4]);
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w * f, h * f, 0, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
    return t;
}
} // namespace

PixelBuildings& PixelBuildings::instance() {
    static PixelBuildings p;
    return p;
}

void PixelBuildings::load() {
    const std::string dir = std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "./") + "assets/sprites/";
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
        const std::string stem = e.path().stem().string();
        if ((stem.rfind("b_", 0) != 0 && stem.rfind("i_", 0) != 0) || (stem.size() > 5 && stem.compare(stem.size() - 5, 5, "_tint") == 0)) continue;
        Sprite s;
        std::vector<uint8_t> px, tp;
        if (!loadPng(e.path().string(), s.w, s.h, px)) continue;
        int tw = 0, th = 0;
        s.hasTint = loadPng(dir + stem + "_tint.png", tw, th, tp) && tw == s.w && th == s.h;
        static const int factors[3] = {4, 2, 1};
        for (int l = 0; l < 3; ++l) {
            s.tex[l] = uploadScaled(px, s.w, s.h, factors[l]);
            if (s.hasTint) s.tint[l] = uploadScaled(tp, s.w, s.h, factors[l]);
        }
        sprites_[stem] = s;
    }
}

bool PixelBuildings::draw(ImDrawList* dl, const std::string& name, ImVec2 foot, float z, ImU32 night, ImU32 realm) const {
    const auto it = sprites_.find(name);
    if (it == sprites_.end()) return false;
    const Sprite& s = it->second;
    const float k = z / kTilePx; // screen pixels per source pixel
    const int level = k >= 2.5f ? 0 : k >= 1.2f ? 1 : 2;
    const ImVec2 a(foot.x - float(s.w) * k * 0.5f, foot.y - float(s.h) * k), b(a.x + float(s.w) * k, foot.y);
    dl->AddImage(ImTextureID(s.tex[level]), a, b, ImVec2(0, 0), ImVec2(1, 1), night);
    if (s.hasTint) dl->AddImage(ImTextureID(s.tint[level]), a, b, ImVec2(0, 0), ImVec2(1, 1), realm);
    return true;
}

bool PixelBuildings::drawAt(ImDrawList* dl, const std::string& name, ImVec2 foot, float k, ImU32 tint, float sway) const {
    const auto it = sprites_.find(name);
    if (it == sprites_.end()) return false;
    const Sprite& s = it->second;
    const int level = k >= 2.5f ? 0 : k >= 1.2f ? 1 : 2;
    const ImVec2 a(foot.x - float(s.w) * k * 0.5f, foot.y - float(s.h) * k), b(a.x + float(s.w) * k, foot.y);
    if (sway == 0.f) dl->AddImage(ImTextureID(s.tex[level]), a, b, ImVec2(0, 0), ImVec2(1, 1), tint);
    else dl->AddImageQuad(ImTextureID(s.tex[level]), {a.x + sway, a.y}, {b.x + sway, a.y}, {b.x, b.y}, {a.x, b.y}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, tint);
    return true;
}

bool PixelBuildings::drawBox(ImDrawList* dl, const std::string& name, ImVec2 centre, float width, ImU32 tint) const {
    const auto it = sprites_.find(name);
    if (it == sprites_.end()) return false;
    const Sprite& s = it->second;
    const float k = width / float(s.w);
    const int level = k >= 2.5f ? 0 : k >= 1.2f ? 1 : 2;
    const ImVec2 a(centre.x - width * 0.5f, centre.y - float(s.h) * k * 0.5f), b(a.x + width, a.y + float(s.h) * k);
    dl->AddImage(ImTextureID(s.tex[level]), a, b, ImVec2(0, 0), ImVec2(1, 1), tint);
    return true;
}

bool PixelBuildings::drawIcon(ImDrawList* dl, const std::string& name, ImVec2 centre, float box, ImU32 tint) const {
    const auto it = sprites_.find(name);
    if (it == sprites_.end()) return false;
    const Sprite& s = it->second;
    float k = box / float(std::max(s.w, s.h));
    if (k >= 1.f) k = std::floor(k); // whole pixels stay crisp
    const int level = k >= 2.5f ? 0 : k >= 1.2f ? 1 : 2;
    const ImVec2 a(centre.x - float(s.w) * k * 0.5f, centre.y - float(s.h) * k * 0.5f), b(a.x + float(s.w) * k, a.y + float(s.h) * k);
    dl->AddImage(ImTextureID(s.tex[level]), a, b, ImVec2(0, 0), ImVec2(1, 1), tint);
    return true;
}

} // namespace dm
