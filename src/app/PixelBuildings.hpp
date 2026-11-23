#pragma once
// Hand-drawn pixel-art buildings (assets/sprites/b_*.png, made by tools/pixel_buildings.py). One source pixel is 1/16 of a tile.
// Each sprite is uploaded at 4x, 2x and 1x (nearest-neighbour) so it stays crisp whatever the zoom; roofs, banners and awnings sit on a
// tint layer that takes the realm's colour.
#include <string>
#include <unordered_map>

#include "imgui.h"

namespace dm {

class PixelBuildings {
public:
    static PixelBuildings& instance();
    void load(); // needs a GL context
    bool has(const std::string& name) const { return sprites_.count(name) != 0; }
    // foot = bottom-centre of the building on screen, z = pixels per tile. Returns false if there is no such sprite.
    bool draw(ImDrawList* dl, const std::string& name, ImVec2 foot, float z, ImU32 night, ImU32 realm) const;
    // Any sprite drawn with its bottom-centre at `foot`, one source pixel being k screen pixels (not necessarily whole). sway leans the top sideways (wind). The tint multiplies; the realm tint layer is left out.
    bool drawAt(ImDrawList* dl, const std::string& name, ImVec2 foot, float k, ImU32 tint, float sway = 0.f) const;
    // The same, centred on `centre` and `width` screen pixels wide (height keeps the sprite's shape).
    bool drawBox(ImDrawList* dl, const std::string& name, ImVec2 centre, float width, ImU32 tint) const;
    // A pixel icon (i_*) centred in a square box of `box` screen pixels, scaled by a whole number where it can be.
    bool drawIcon(ImDrawList* dl, const std::string& name, ImVec2 centre, float box, ImU32 tint = IM_COL32_WHITE) const; // tint multiplies the colours (a dark one makes a silhouette)

private:
    struct Sprite {
        int w = 0, h = 0;
        unsigned tex[3] = {0, 0, 0}, tint[3] = {0, 0, 0};
        bool hasTint = false;
    };
    std::unordered_map<std::string, Sprite> sprites_;
};

} // namespace dm
