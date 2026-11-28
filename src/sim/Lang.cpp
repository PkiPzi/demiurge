// Languages (wiki, Languages): every culture's language has a quality that gives its speakers something, and now and then a language divides.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

struct LangDef { const char* name; const char* help; ModEff eff[2]; };
static const LangDef kLangs[9] = {
    {"Plain Speech", "Nothing remarkable.", {{MOD_LOYAL, 0.f}, {MOD_LOYAL, 0.f}}},
    {"Stylish Writing", "Beautiful script: more books, more learning.", {{MOD_BOOK, 0.4f}, {MOD_LORE, 0.2f}}},
    {"Doomed Glyphs", "Powerful but cursed letters: learning, and now and then a meteor.", {{MOD_LORE, 0.4f}, {MOD_ARC, 0.2f}}},
    {"Confusing Semantics", "Words that mean too much: poor learning and shaky loyalty.", {{MOD_LORE, -0.2f}, {MOD_LOYAL, -0.05f}}},
    {"Harsh Tongue", "Barked orders: harder hits and a taste for war.", {{MOD_DMG, 0.04f}, {MOD_WAR, 0.15f}}},
    {"Sing-Song", "Everything is a song: merrier people.", {{MOD_JOY, 0.6f}, {MOD_LOYAL, 0.f}}},
    {"Runic Script", "Letters that hold spells: sorcery research.", {{MOD_ARC, 0.3f}, {MOD_LORE, 0.1f}}},
    {"Trade Cant", "A language of bargains: food and settlers.", {{MOD_FOOD, 0.15f}, {MOD_SETTLE, 0.1f}}},
    {"Poetic Tongue", "Poems that bind: calm, loyal people.", {{MOD_JOY, 0.3f}, {MOD_LOYAL, 0.08f}}},
};
const char* langName(int i) { return kLangs[std::clamp(i, 0, 8)].name; }
const char* langHelp(int i) { return kLangs[std::clamp(i, 0, 8)].help; }

Mods World::langMods(const Culture& c) const {
    Mods m;
    for (const ModEff& e : kLangs[std::min<int>(c.lang, 8)].eff) m[e.ch] += e.v;
    return m;
}

void World::languageStep() { // each year
    for (size_t ci = 0; ci < cultures.size(); ++ci) {
        const uint16_t cid = uint16_t(ci + 1);
        int n = 0;
        Village* first = nullptr;
        for (Village& v : villages)
            if (v.alive && !v.planned && v.culture == cid) ++n, first = first ? first : &v;
        if (!n) continue;
        if (cultures[ci].lang == 2 && rng.chance(0.03f) && first) { // Doomed Glyphs: a reader is struck by a meteor
            power(P_METEOR, first->x + rng.below(9) - 4, first->y + rng.below(9) - 4, 2);
            addLog("The doomed glyphs of the " + cultures[ci].name + " brought a meteor down near " + first->name, float(first->x), float(first->y));
        }
        if (n < 3 || !rng.chance(0.05f) || cultures.size() >= 380 || !first) continue;
        Village* far = first; // Linguistic Divergence: the village farthest from the first one starts speaking differently
        float bd = 0;
        for (Village& v : villages) {
            const float d = float((v.x - first->x) * (v.x - first->x) + (v.y - first->y) * (v.y - first->y));
            if (v.alive && !v.planned && v.culture == cid && d > bd) bd = d, far = &v;
        }
        const uint16_t nc = newCulture(far->kind, cid);
        if (nc == cid) continue;
        far->culture = nc;
        cultures[nc - 1].lang = uint8_t(1 + rng.below(8));
        addLog("The tongue of the " + cultures[ci].name + " divided: " + far->name + " now speaks the " + cultures[nc - 1].name + " (" + kLangs[cultures[nc - 1].lang].name + ")", float(far->x), float(far->y));
    }
}

} // namespace dm
