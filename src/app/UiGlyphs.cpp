#include "app/UiGlyphs.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "app/Icons.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace dm {
namespace {
struct Img {
    int w = 0, h = 0;
    std::vector<uint8_t> px; // RGBA
};
std::vector<Img> gImgs = std::vector<Img>(size_t(kUiGlyphCount));

const Img* imgOf(ImWchar cp) {
    if (cp < ICON_MIN || cp >= ICON_MIN + kUiGlyphCount) return nullptr;
    const Img& im = gImgs[size_t(cp - ICON_MIN)];
    return im.w ? &im : nullptr;
}

bool srcInit(ImFontAtlas*, ImFontConfig*) { return true; }
bool srcContains(ImFontAtlas*, ImFontConfig*, ImWchar cp) { return imgOf(cp) != nullptr; }
bool bakedInit(ImFontAtlas*, ImFontConfig*, ImFontBaked*, void*) { return true; }

// How many logical pixels the icon fills: a little under the line's height, so it sits beside the text like a letter would.
float boxFor(const ImFontBaked* baked) { return std::max(8.f, std::round(baked->Size * 0.98f)); }

bool bakedLoad(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void*, ImWchar cp, ImFontGlyph* out, float* outAdvance) {
    const Img* im = imgOf(cp);
    if (!im) return false;
    const float box = boxFor(baked);
    const float advance = box + std::round(baked->Size * 0.12f);
    if (outAdvance) { // only the width was asked for
        *outAdvance = advance;
        return true;
    }
    const float density = std::max(0.5f, src->RasterizerDensity * baked->RasterizerDensity);
    const int side = std::max(4, int(std::lround(box * density))); // texture pixels
    const float aspect = float(im->w) / float(im->h);
    const int tw = std::max(1, int(std::lround(float(side) * std::min(1.f, aspect)))), th = std::max(1, int(std::lround(float(side) / std::max(1.f, aspect))));
    out->Codepoint = cp;
    out->AdvanceX = advance;
    ImFontAtlasRectId pack = ImFontAtlasPackAddRect(atlas, tw, th);
    if (pack == ImFontAtlasRectId_Invalid) return false;
    ImTextureRect* r = ImFontAtlasPackGetRect(atlas, pack);
    ImFontAtlasBuilder* b = atlas->Builder;
    b->TempBuffer.resize(tw * th * 4);
    unsigned char* o = b->TempBuffer.Data;
    for (int y = 0; y < th; ++y) // nearest neighbour keeps the pixel-art edges hard
        for (int x = 0; x < tw; ++x) {
            const int sx = std::min(im->w - 1, x * im->w / tw), sy = std::min(im->h - 1, y * im->h / th);
            std::copy_n(&im->px[(size_t(sy) * size_t(im->w) + size_t(sx)) * 4], 4, &o[(y * tw + x) * 4]);
        }
    const float x0 = std::round(baked->Size * 0.04f), lw = float(tw) / density, lh = float(th) / density;
    const float y0 = std::round(baked->Ascent - 0.37f * baked->Size - lh * 0.5f); // centred on the lower-case height
    out->X0 = x0, out->X1 = x0 + lw, out->Y0 = y0, out->Y1 = y0 + lh;
    out->Visible = true, out->Colored = true, out->PackId = pack;
    ImFontAtlasBakedSetFontGlyphBitmap(atlas, baked, src, out, r, o, ImTextureFormat_RGBA32, tw * 4);
    return true;
}

const ImFontLoader* loader() {
    static ImFontLoader l;
    l.Name = "pixel ui glyphs";
    l.FontSrcInit = srcInit;
    l.FontSrcContainsGlyph = srcContains;
    l.FontBakedInit = bakedInit;
    l.FontBakedLoadGlyph = bakedLoad;
    return &l;
}
} // namespace

bool loadUiGlyphs(const char* dir) {
    int found = 0;
    for (int i = 0; i < kUiGlyphCount; ++i) {
        const std::string path = std::string(dir) + "i_ui_" + kUiGlyphNames[i] + ".png";
        SDL_Surface* raw = SDL_LoadPNG(path.c_str());
        if (!raw) continue;
        SDL_Surface* sf = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(raw);
        if (!sf) continue;
        Img& im = gImgs[size_t(i)];
        im.w = sf->w, im.h = sf->h, im.px.resize(size_t(im.w) * size_t(im.h) * 4);
        for (int y = 0; y < im.h; ++y) std::copy_n(static_cast<uint8_t*>(sf->pixels) + size_t(y) * size_t(sf->pitch), size_t(im.w) * 4, &im.px[size_t(y) * size_t(im.w) * 4]);
        SDL_DestroySurface(sf);
        ++found;
    }
    return found > 0;
}

void uiGlyphFontConfig(ImFontConfig& cfg) {
    static const ImWchar range[] = {ICON_MIN, ICON_MIN + ImWchar(kUiGlyphCount - 1), 0};
    cfg.MergeMode = true;
    cfg.FontLoader = loader();
    cfg.GlyphRanges = range;
}
} // namespace dm
