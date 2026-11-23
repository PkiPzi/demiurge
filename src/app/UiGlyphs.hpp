#pragma once
// Pixel-art UI glyphs: a font source for ImGui that answers the ICON_* code points (Icons.hpp) with the coloured icons assets/sprites/i_ui_*.png.
struct ImFontConfig;
namespace dm {
// Loads the icon pictures from <assets>/sprites; false when none were found. Call before building the fonts.
bool loadUiGlyphs(const char* spritesDir);
// A font config to merge into the text font (ImGui::GetIO().Fonts->AddFont(&cfg)); it serves only the ICON_* range.
void uiGlyphFontConfig(ImFontConfig& cfg);
} // namespace dm
