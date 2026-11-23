#include "sim/CreatureTraits.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>

namespace dm {

const char* const kTraitCatNames[TC_COUNT] = {"Body", "Combat", "Mind", "Life", "Element", "Fortune", "Look"};
const char* const kGeneCatNames[GC_COUNT] = {"Diet", "Habitat", "Body", "Life", "Metamorphosis"};

// Order matters: index = bit number. The multipliers here are the whole of the simple effects; specials (auras, on-hit effects, second lives)
// are bit tests next to the code they change: grep for the TR_ name.
const TraitDef kTraits[TR_COUNT] = {
    {"Strong", "Hits much harder.", true, TC_COMBAT, R_COMMON, {.atk = 1.4f}},
    {"Swift", "Moves a quarter faster.", true, TC_BODY, R_COMMON, {.speed = 1.25f}},
    {"Hardy", "Wounds heal three times as fast.", true, TC_LIFE, R_COMMON, {}},
    {"Giant", "Half again as much health, and looks it.", true, TC_BODY, R_RARE, {.hp = 1.5f, .size = 1.3f}},
    {"Ancient", "Lives half again as long.", true, TC_LIFE, R_RARE, {.life = 1.5f}},
    {"Fireproof", "Fire does not hurt. Lava still does.", true, TC_ELEMENT, R_COMMON, {}},
    {"Immune", "Never catches the plague.", true, TC_LIFE, R_COMMON, {}},
    {"Fierce", "People always answer the call to war. Hunters kill even when fed.", true, TC_COMBAT, R_COMMON, {}},
    {"Gentle", "Never fights or hunts.", false, TC_MIND, R_COMMON, {}},
    {"Frail", "Much less health.", false, TC_BODY, R_COMMON, {.hp = 0.6f, .size = 0.85f}},
    {"Slow", "Moves a quarter slower.", false, TC_BODY, R_COMMON, {.speed = 0.75f}},
    {"Glutton", "Gets hungry much faster.", false, TC_LIFE, R_COMMON, {.metab = 1.6f}},
    {"Cursed", "Storms aim their lightning here.", false, TC_FORTUNE, R_COMMON, {}},
    {"Regenerating", "Wounds close on their own, fast.", true, TC_LIFE, R_RARE, {}},
    {"Venomous", "Its blows poison whatever they hit.", true, TC_COMBAT, R_RARE, {}},
    {"Lucky", "Shrugs off one killing blow, once, and loses the luck.", true, TC_FORTUNE, R_RARE, {}},
    // body
    {"Agile", "Quick on its feet: an eighth faster.", true, TC_BODY, R_COMMON, {.speed = 1.12f}},
    {"Nimble", "Slips blows: takes an eighth less damage in a fight.", true, TC_BODY, R_COMMON, {.def = 0.88f}},
    {"Heavy", "Thick-boned: a quarter more health, a tenth slower.", true, TC_BODY, R_COMMON, {.hp = 1.25f, .speed = 0.9f, .size = 1.1f}},
    {"Tiny", "Small and quick, but fragile and light on food.", false, TC_BODY, R_COMMON, {.hp = 0.65f, .speed = 1.1f, .metab = 0.7f, .size = 0.7f}},
    {"Colossal", "A mountain of a creature: more than twice the health, hits harder, eats like a horse.", true, TC_BODY, R_LEGEND, {.hp = 2.2f, .speed = 0.85f, .atk = 1.2f, .metab = 1.4f, .size = 1.6f}},
    {"Clumsy", "Slower, easier to hit, and trips over its own feet now and then.", false, TC_BODY, R_COMMON, {.speed = 0.92f, .def = 1.1f}},
    {"Weightless", "Floats over forest, swamp and shallows without slowing down.", true, TC_BODY, R_EPIC, {.speed = 1.08f}},
    {"Thick-skinned", "Takes a fifth less damage in a fight, and a little slower for it.", true, TC_BODY, R_COMMON, {.speed = 0.97f, .def = 0.8f}},
    {"Thorny", "Whatever is fighting it bleeds on its spines.", true, TC_BODY, R_RARE, {.def = 0.95f}},
    // combat
    {"Bloodlust", "Hits a quarter harder, hunts even when fed, and heals on every kill.", true, TC_COMBAT, R_RARE, {.atk = 1.25f}},
    {"Berserker", "Hits sixty percent harder once below half health.", true, TC_COMBAT, R_EPIC, {}},
    {"Vampiric", "Heals by a third of the damage it deals.", true, TC_COMBAT, R_EPIC, {.atk = 1.05f}},
    {"Crushing", "Heavy blows that sometimes stun the target.", true, TC_COMBAT, R_RARE, {.atk = 1.1f}},
    {"Carrier", "Its bites spread the plague.", true, TC_COMBAT, R_RARE, {}},
    // mind
    {"Wise", "A sharp mind: always learned, and a tenth longer lived.", true, TC_MIND, R_RARE, {.life = 1.1f, .joy = 2}},
    {"Ambitious", "Driven: a fighter and a steward, if never quite content.", true, TC_MIND, R_RARE, {.atk = 1.05f, .joy = -3}},
    {"Heroic", "Hits harder, takes less and keeps heart. Eight kills make a hero, not fifteen.", true, TC_MIND, R_EPIC, {.atk = 1.15f, .def = 0.9f, .joy = 3}},
    {"Charismatic", "A silver tongue: always a skilled diplomat, and cheerful.", true, TC_MIND, R_RARE, {.joy = 4}},
    {"Eagle-eyed", "Sees half again as far.", true, TC_MIND, R_COMMON, {.sight = 1.5f}},
    {"Short-sighted", "Sees only half as far as its kind.", false, TC_MIND, R_COMMON, {.sight = 0.6f}},
    {"Light-sleeper", "Wakes quickly: sleep spells wear off twice as fast.", true, TC_MIND, R_COMMON, {}},
    {"Madness-proof", "Cannot be driven mad.", true, TC_MIND, R_COMMON, {}},
    {"Peaceful", "Never goes hunting or to war, though it will fight back. Happier for it.", true, TC_MIND, R_COMMON, {.joy = 8}},
    {"Pacifist", "Will not raise a hand to anything, ever; hard to hurt and serene.", false, TC_MIND, R_RARE, {.def = 0.8f, .joy = 6}},
    {"Mender", "Everyone of its own sort nearby slowly heals.", true, TC_MIND, R_RARE, {}},
    // life
    {"Long-lived", "Lives a quarter longer.", true, TC_LIFE, R_COMMON, {.life = 1.25f}},
    {"Short-lived", "Lives only seven tenths as long.", false, TC_LIFE, R_COMMON, {.life = 0.7f}},
    {"Timeless", "Lives three times as long and has a little more health.", true, TC_LIFE, R_LEGEND, {.hp = 1.1f, .life = 3.f}},
    {"Fertile", "Breeds a third faster (animals).", true, TC_LIFE, R_COMMON, {.breed = 0.7f}},
    {"Infertile", "Breeds much more slowly (animals).", false, TC_LIFE, R_COMMON, {.breed = 1.7f}},
    {"Frugal", "Gets by on a little over half the food.", true, TC_LIFE, R_COMMON, {.metab = 0.65f}},
    {"Venom immunity", "Poison does nothing.", true, TC_LIFE, R_COMMON, {}},
    {"Trollblood", "Heals at a visible pace, but eats a third more.", true, TC_LIFE, R_EPIC, {.hp = 1.1f, .metab = 1.3f}},
    {"Cold-blooded", "Eats less, but a third slower in winter and brisk in summer.", false, TC_LIFE, R_COMMON, {.metab = 0.8f}},
    {"Undying", "Rises from a killing blow with most of its health, once.", true, TC_LIFE, R_LEGEND, {}},
    {"Volatile", "Bursts in flame and shrapnel when it dies.", false, TC_LIFE, R_EPIC, {.hp = 0.9f}},
    // element
    {"Pyromaniac", "Cannot burn, and cannot stop setting things alight.", false, TC_ELEMENT, R_RARE, {}},
    {"Fire-breath", "Every blow sets the target alight.", true, TC_ELEMENT, R_EPIC, {.atk = 1.1f}},
    {"Frost-hardy", "Immune to the frost power; eats less and heals in winter.", true, TC_ELEMENT, R_COMMON, {}},
    {"Lava-walker", "Wades through lava without a scratch, and does not burn.", true, TC_ELEMENT, R_LEGEND, {}},
    // fortune
    {"Charmed", "Fate nudges blows aside: an eighth less damage taken.", true, TC_FORTUNE, R_RARE, {.def = 0.85f, .joy = 4}},
    {"Fortune's favourite", "A tenth less damage taken, and a killing blow is often shrugged off again and again.", true, TC_FORTUNE, R_LEGEND, {.def = 0.9f, .joy = 6}},
    {"Jinxed", "Everything goes wrong: a fifth more damage taken, and gloomy.", false, TC_FORTUNE, R_COMMON, {.def = 1.2f, .joy = -8}},
    {"Hexproof", "Curses slide off it.", true, TC_FORTUNE, R_COMMON, {}},
    // look
    {"Eyepatch", "A seasoned scrapper: hits a little harder, sees a little less.", true, TC_LOOK, R_COMMON, {.atk = 1.06f, .sight = 0.85f}},
    {"Scarred", "Old wounds toughened it: a tenth more health, a little harder blows.", true, TC_LOOK, R_COMMON, {.hp = 1.1f, .atk = 1.04f}},
    {"Albino", "Pale and delicate: sees less well and bruises easily.", false, TC_LOOK, R_RARE, {.def = 1.05f, .sight = 0.85f}},
    {"Luminous", "Glows softly in the dark and cheers whoever is near.", true, TC_LOOK, R_RARE, {.joy = 5}},
};

const GeneDef kGenes[GENES] = {
    {"High fecundity", "Breeds a third faster.", true, GC_LIFE, R_COMMON, {.breed = 0.67f}, 0},
    {"Long lifespan", "Lives forty percent longer.", true, GC_LIFE, R_COMMON, {.life = 1.4f}, 0},
    {"Accelerated healing", "Wounds heal three times faster.", true, GC_LIFE, R_RARE, {}, 0},
    {"Fenix born", "Often rises again from death, hale and young.", true, GC_LIFE, R_EPIC, {}, 0},
    {"Butterfly metamorphosis", "After death, often reborn as a butterfly.", true, GC_MORPH, R_RARE, {}, 0},
    {"Small population", "The strain never grows beyond sixty members.", false, GC_HABITAT, R_COMMON, {}, 0},
    {"Low fecundity", "Breeds two thirds more slowly.", false, GC_LIFE, R_COMMON, {.breed = 1.6f}, 0},
    {"Short lifespan", "Lives only two thirds as long.", false, GC_LIFE, R_COMMON, {.life = 0.65f}, 0},
    {"Herbivore", "Grazes twice as well and never hunts.", true, GC_DIET, R_COMMON, {}, 0},
    {"Carnivore", "Hunts animals well under its own weight; grazes only half as well.", true, GC_DIET, R_RARE, {.metab = 1.1f}, 0},
    {"Omnivore", "Grazes as usual and will also hunt the small.", true, GC_DIET, R_COMMON, {}, 0},
    {"Scavenger", "Feeds on headstones and carrion near battlefields and villages.", true, GC_DIET, R_RARE, {}, 0},
    {"Pollinator", "Greens the ground where it wanders.", true, GC_DIET, R_RARE, {}, 0},
    {"Aquatic", "Swims the deep ocean as easily as it walks.", true, GC_HABITAT, R_RARE, {}, 0},
    {"Hovering", "Drifts over water, mountains and forest alike.", true, GC_HABITAT, R_EPIC, {}, 0},
    {"Fins", "A third faster in water, and not slowed by shallows.", true, GC_HABITAT, R_COMMON, {}, 0},
    {"Cold-resistant", "Unbothered by winter, tundra or the frost power.", true, GC_HABITAT, R_COMMON, {}, 0},
    {"Heat-resistant", "Takes half the damage from fire and burning.", true, GC_HABITAT, R_COMMON, {}, 0},
    {"Herd animal", "Tolerates crowds twice as dense: breeds on in packed ranges.", true, GC_HABITAT, R_COMMON, {.crowd = 2.f}, 0},
    {"Solitary", "Tolerates only half the usual crowding: breeding stops sooner.", false, GC_HABITAT, R_COMMON, {.crowd = 0.5f}, 0},
    {"Exoskeleton", "A hard shell: a quarter less damage and a seventh more health, a little slower.", true, GC_BODY, R_RARE, {.hp = 1.15f, .speed = 0.92f, .def = 0.75f}, 0},
    {"Tough hide", "Thirty percent more health.", true, GC_BODY, R_COMMON, {.hp = 1.3f, .size = 1.1f}, 0},
    {"Fleet", "A fifth faster.", true, GC_BODY, R_COMMON, {.speed = 1.2f}, 0},
    {"Keen senses", "Sees two fifths farther.", true, GC_BODY, R_COMMON, {.sight = 1.4f}, 0},
    {"Venom gland", "The whole strain bites with poison.", true, GC_BODY, R_RARE, {}, TR_VENOM},
    {"Aggressive", "Hits a third harder and hunts even when fed.", true, GC_BODY, R_COMMON, {.atk = 1.3f}, TR_FIERCE},
    {"Docile", "Never fights or hunts.", false, GC_BODY, R_COMMON, {}, TR_GENTLE},
    {"Bioluminescence", "Glows in the dark; the whole strain is a little happier for it.", true, GC_BODY, R_RARE, {.joy = 5}, 0},
    {"Bee metamorphosis", "After death, often reborn as a bee.", true, GC_MORPH, R_RARE, {}, 0},
    {"Frog metamorphosis", "After death, often reborn as a frog.", true, GC_MORPH, R_RARE, {}, 0},
    {"Crab metamorphosis", "After death, often reborn as a crab.", true, GC_MORPH, R_RARE, {}, 0},
};
uint64_t impliedTraits(uint32_t genes) {
    uint64_t t = 0;
    while (genes) t |= kGenes[__builtin_ctz(genes)].implies, genes &= genes - 1;
    return t;
}

uint32_t addGenes(uint32_t have, uint32_t add) {
    static const uint32_t pairs[][2] = {{GN_FECUND, GN_LOWFERT}, {GN_LONG, GN_SHORT}, {GN_HERB, GN_CARN}, {GN_HERB, GN_OMNI}, {GN_CARN, GN_OMNI}, {GN_AGGRO, GN_DOCILE}, {GN_HERD, GN_SOLITARY}};
    uint32_t g = have | add;
    for (auto& p : pairs)
        if ((g & p[0]) && (g & p[1])) g &= ~((add & p[0]) ? p[1] : (add & p[1]) ? p[0] : p[1]);
    return g;
}

CTraits addTraits(CTraits have, CTraits add) {
    // Contradictions: where both are present the newly added one wins (or, if neither is new, the second of the pair goes).
    static const CTraits pairs[][2] = {
        {TR_SWIFT, TR_SLOW}, {TR_GIANT, TR_FRAIL}, {TR_FIERCE, TR_GENTLE}, {TR_AGILE, TR_CLUMSY}, {TR_HEAVY, TR_TINY}, {TR_COLOSSAL, TR_TINY}, {TR_GIANT, TR_TINY},
        {TR_COLOSSAL, TR_FRAIL}, {TR_HEAVY, TR_WEIGHTLESS}, {TR_LONGLIVED, TR_SHORTLIVED}, {TR_TIMELESS, TR_SHORTLIVED}, {TR_FERTILE, TR_BARREN}, {TR_EAGLE, TR_MYOPIC},
        {TR_BLOODLUST, TR_PEACEFUL}, {TR_BLOODLUST, TR_GENTLE}, {TR_BERSERK, TR_PEACEFUL}, {TR_BERSERK, TR_GENTLE}, {TR_PACIFIST, TR_FIERCE}, {TR_PACIFIST, TR_BLOODLUST},
        {TR_PACIFIST, TR_BERSERK}, {TR_PACIFIST, TR_HEROIC}, {TR_GENTLE, TR_HEROIC}, {TR_CHARMED, TR_JINXED}, {TR_FAVOURITE, TR_JINXED}, {TR_LUCKY, TR_JINXED},
        {TR_VAMPIRIC, TR_PACIFIST}, {TR_CRUSHING, TR_PACIFIST}, {TR_CARRIER, TR_PACIFIST}, {TR_FIREBREATH, TR_PACIFIST}, {TR_VENOM, TR_PACIFIST},
        {TR_UNDYING, TR_VOLATILE}, {TR_PYRO, TR_FROSTHARDY}};
    CTraits t = have | add;
    for (auto& p : pairs)
        if ((t & p[0]) && (t & p[1])) t &= ~((add & p[0]) ? p[1] : (add & p[1]) ? p[0] : p[1]);
    return t;
}

// Weights by rarity; mode 1 / 2 keep only the good / bad ones.
CTraits randomTrait(Rng& rng, int mode) {
    static const float w[R_COUNT] = {10.f, 6.f, 4.f, 1.5f, 0.4f};
    float total = 0.f;
    for (int i = 0; i < TR_COUNT; ++i)
        if (!mode || (mode == 1) == kTraits[i].good) total += w[kTraits[i].rarity];
    float r = rng.range(0.f, total);
    for (int i = 0; i < TR_COUNT; ++i) {
        if (mode && (mode == 1) != kTraits[i].good) continue;
        r -= w[kTraits[i].rarity];
        if (r <= 0.f) return 1ull << i;
    }
    return 1ull << (mode == 2 ? 9 : 0);
}

uint32_t randomGene(Rng& rng, uint32_t notHave) {
    static const float w[R_COUNT] = {10.f, 6.f, 4.f, 1.5f, 0.4f};
    float total = 0.f;
    for (int i = 0; i < GENES; ++i)
        if (!(notHave >> i & 1)) total += w[kGenes[i].rarity];
    if (total <= 0.f) return 0;
    float r = rng.range(0.f, total);
    for (int i = 0; i < GENES; ++i) {
        if (notHave >> i & 1) continue;
        r -= w[kGenes[i].rarity];
        if (r <= 0.f) return 1u << i;
    }
    return 1u;
}

const char* describeMods(const CrMods& m, char* buf, int n) {
    int at = 0;
    auto add = [&](float v, const char* what, bool invert) {
        if (std::fabs(v - 1.f) < 0.005f || at >= n - 24) return;
        const float pct = (invert ? 1.f / v : v) * 100.f - 100.f;
        at += std::snprintf(buf + at, size_t(n - at), "%s%+.0f%% %s", at ? ", " : "", double(pct), what);
    };
    buf[0] = 0;
    add(m.hp, "health", false), add(m.speed, "speed", false), add(m.atk, "damage dealt", false), add(m.def, "damage taken", false), add(m.life, "lifespan", false);
    add(m.breed, "breeding", true), add(m.metab, "hunger", false), add(m.sight, "sight", false), add(m.size, "size", false), add(m.crowd, "crowding allowed", false);
    if (m.joy != 0 && at < n - 24) std::snprintf(buf + at, size_t(n - at), "%smood %+.0f", at ? ", " : "", double(m.joy));
    return buf;
}

static const char* slug(const char* name, const char* prefix, char* buf, int n) {
    int at = std::snprintf(buf, size_t(n), "%s", prefix);
    for (const char* p = name; *p && at < n - 1; ++p)
        if (*p != '\'') buf[at++] = (*p == ' ' || *p == '-') ? '_' : char(std::tolower(static_cast<unsigned char>(*p)));
    buf[at] = 0;
    return buf;
}
const char* traitIconName(int i, char* buf, int n) { return slug(kTraits[i].name, "i_t_", buf, n); }
const char* geneIconName(int i, char* buf, int n) { return slug(kGenes[i].name, "i_g_", buf, n); }

} // namespace dm
