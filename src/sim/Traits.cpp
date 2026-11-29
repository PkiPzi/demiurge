// The trait catalogue tables and what traits do: effects on villages, realms, clans and their members, clan chiefs, royal houses and heirs,
// rolling traits for new things, and the god's editing (the Trait Editor window and the Whisper powers).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "sim/World.hpp"

namespace dm {

#define TABLE_X(id, name, help, cat, rar, grp, ...) {#id, name, help, cat, rar, grp, {__VA_ARGS__}},
static const TraitInfo kRealm[] = {REALM_TRAITS(TABLE_X)};
static const TraitInfo kCulture[] = {CULTURE_TRAITS(TABLE_X)};
static const TraitInfo kClan[] = {CLAN_TRAITS(TABLE_X)};
static const TraitInfo kFaith[] = {FAITH_TRAITS(TABLE_X)};
static_assert(sizeof kRealm / sizeof kRealm[0] == CUSTOMS && sizeof kCulture / sizeof kCulture[0] == CTRAITS);
static_assert(sizeof kClan / sizeof kClan[0] == KTRAITS && sizeof kFaith / sizeof kFaith[0] == FTRAITS);

const TraitInfo& traitInfo(TraitSet s, int i) {
    switch (s) {
        case TS_REALM: return kRealm[i];
        case TS_CULTURE: return kCulture[i];
        case TS_CLAN: return kClan[i];
        default: return kFaith[i];
    }
}

static const char* const kCatNames[CAT_COUNT] = {"Harmony", "Architecture", "Succession", "Knowledge", "Warfare", "Weaponry", "Happiness", "Worldview", "Fate", "Economy", "Spirit", "Kin"};
static const char* const kCatHelp[CAT_COUNT] = {"Peace, diplomacy and welcome.", "How settlements are laid out and how many houses fit.", "Who takes the crown, and how it passes.",
                                               "Learning, books and research.", "How fighters are raised and how hard they fight.", "Forges, arms and towers.", "Mood and loyalty.",
                                               "How a people sees the world and its dead.", "Luck, omens and legends.", "Food, stone, trade and cradles.", "Rites, vows and blessings.", "Blood and kin."};
const char* const* categoryNames() { return kCatNames; }
const char* const* categoryHelp() { return kCatHelp; }
const char* rarityName(int r) {
    static const char* n[R_COUNT] = {"Common", "Uncommon", "Rare", "Epic", "Legendary"};
    return n[std::clamp(r, 0, int(R_COUNT) - 1)];
}
static std::string lower(const char* s) {
    std::string o;
    for (; *s; ++s) o += char(std::tolower(static_cast<unsigned char>(*s)));
    return o;
}
std::string traitIcon(TraitSet s, int i) {
    static const char* set[TS_COUNT] = {"realm", "culture", "clan", "faith"};
    return std::string("i_trait_") + set[s] + "_" + lower(traitInfo(s, i).id);
}
std::string categoryIcon(int cat) { return "i_tcat_" + lower(kCatNames[std::clamp(cat, 0, int(CAT_COUNT) - 1)]); }

static const char* const kModLabels[MOD_N] = {"Food", "Fish", "Stone", "Learning", "Loyalty", "Mood", "Armoury", "Soldiers", "Damage dealt", "Damage taken", "War chance", "Settlers", "Houses", "Births", "Healing", "Tower fire", "Technology", "Sorcery", "Books"};
const char* modLabel(int ch) { return kModLabels[std::clamp(ch, 0, int(MOD_N) - 1)]; }

std::string traitEffects(const TraitInfo& t) {
    std::string out;
    for (const ModEff& e : t.eff) {
        if (e.v == 0.f) continue;
        char b[64];
        const bool pct = e.ch == MOD_LORE || e.ch == MOD_ARMY || e.ch == MOD_DMG || e.ch == MOD_WAR || e.ch == MOD_SETTLE || e.ch == MOD_HOUSE || e.ch == MOD_GROW || e.ch == MOD_TOWER || e.ch == MOD_BOOK;
        if (e.ch == MOD_DEF) std::snprintf(b, sizeof b, "%+.0f%% less %s", e.v * 100.f, "damage taken"), out += (out.empty() ? "" : ", ") + std::string(b);
        else {
            if (pct) std::snprintf(b, sizeof b, "%+.0f%% %s", e.v * 100.f, kModLabels[e.ch]);
            else std::snprintf(b, sizeof b, "%+.3g %s", double(e.v), kModLabels[e.ch]);
            out += (out.empty() ? "" : ", ") + std::string(b);
        }
    }
    return out;
}

Mods traitMods(TraitSet s, uint64_t bits) {
    Mods m;
    for (uint64_t b = bits; b; b &= b - 1) {
        const int i = __builtin_ctzll(b);
        if (i >= traitCount(s)) break;
        for (const ModEff& e : traitInfo(s, i).eff) m[e.ch] += e.v;
    }
    return m;
}

uint64_t traitWith(TraitSet s, uint64_t bits, int idx) {
    const int g = traitInfo(s, idx).group;
    if (g)
        for (int i = 0; i < traitCount(s); ++i)
            if (i != idx && traitInfo(s, i).group == g) bits &= ~(1ull << i);
    return bits | (1ull << idx);
}

int traitRoll(TraitSet s, uint64_t have, float u) {
    static const int weight[R_COUNT] = {40, 28, 18, 9, 4};
    int heldGroups = 0;
    for (int i = 0; i < traitCount(s); ++i)
        if (have >> i & 1 && traitInfo(s, i).group) heldGroups |= 1 << traitInfo(s, i).group;
    int total = 0;
    auto ok = [&](int i) { return !(have >> i & 1) && !(traitInfo(s, i).group && heldGroups >> traitInfo(s, i).group & 1); };
    for (int i = 0; i < traitCount(s); ++i)
        if (ok(i)) total += weight[traitInfo(s, i).rarity];
    if (!total) return -1;
    int pick = std::min(total - 1, int(u * float(total)));
    for (int i = 0; i < traitCount(s); ++i)
        if (ok(i) && (pick -= weight[traitInfo(s, i).rarity]) < 0) return i;
    return -1;
}

// ---- the world's use of traits ----------------------------------------------------------------------------------------------------------------------

uint64_t World::rollTraits(TraitSet s, int n, uint64_t have) {
    for (; n > 0; --n) {
        const int i = traitRoll(s, have, rng.uniform());
        if (i < 0) break;
        have = traitWith(s, have, i);
    }
    return have;
}

uint64_t World::rollCustoms(uint64_t inherited) {
    if (!inherited) return rollTraits(TS_REALM, 1 + rng.below(2));
    if (rng.chance(0.25f)) { // a breakaway keeps its parent's ways, now and then swapping one
        std::vector<int> held;
        for (int i = 0; i < CUSTOMS; ++i)
            if (inherited >> i & 1) held.push_back(i);
        if (held.size() > 1) inherited &= ~(1ull << held[rng.below(int(held.size()))]);
        inherited = rollTraits(TS_REALM, 1, inherited);
    }
    return inherited;
}

Mods World::modsFor(uint64_t realm, uint16_t culture, uint16_t faith) const {
    Mods m = traitMods(TS_REALM, realm);
    if (culture && culture <= cultures.size()) m += traitMods(TS_CULTURE, cultures[culture - 1].traits);
    if (faith && faith <= religions.size()) m += traitMods(TS_FAITH, religions[faith - 1].traits);
    return m;
}

void World::refreshMods() {
    for (Kingdom& k : kingdoms)
        if (k.alive) k.fx = modsFor(k.customs, realmCulture(k.id), k.faith), k.fx += realmExtraMods(k);
}

Mods World::villageMods(const Village& v) const {
    const Kingdom& realm = kingdoms[v.kingdom - 1];
    Mods fx = modsFor(realm.customs, v.culture, v.faith);
    for (const Family& f : families)
        if (f.seat == v.id && f.traits) { // a clan's traits work in the village its chief lives in (its members carry the rest)
            Mods c = traitMods(TS_CLAN, f.traits);
            c[MOD_DMG] = c[MOD_DEF] = 0.f;
            fx += c;
        }
    fx += loreMods(v); // the village's motto and innovations (Mottos.cpp)
    fx += realmExtraMods(realm); // the realm's motto and its alliances' depth (CivW1.cpp)
    if (v.culture && v.culture <= cultures.size()) fx += langMods(cultures[v.culture - 1]); // its language's gift (Lang.cpp)
    return fx;
}

void World::traitVillageStep(Village& v) {
    Kingdom& realm = kingdoms[v.kingdom - 1];
    const Mods fx = villageMods(v);
    v.fx = fx;
    const float pop = float(v.pop);
    v.food += fx[MOD_FOOD] * 0.05f * pop + fx[MOD_FISH] * float(v.docks);
    v.stone += fx[MOD_STONE] * 0.15f * (float(v.mines) + 0.5f);
    realm.lore += fx[MOD_LORE] * 0.018f * pop;
    realm.techPts += fx[MOD_TECH] * 0.3f, realm.arcPts += fx[MOD_ARC] * 0.3f;
    v.loyalty = std::clamp(v.loyalty + fx[MOD_LOYAL], 0.f, 100.f);
    v.arms = std::clamp(v.arms + fx[MOD_ARMS], 0.f, 60.f);
    if (fx[MOD_HEAL] != 0.f)
        forNear(float(v.x), float(v.y), 7.f, [&](Creature& o) {
            if (!o.dead && o.village == v.id) o.hp = std::clamp(o.hp + fx[MOD_HEAL] * 2.f, std::min(o.hp, 1.f), maxHp(o));
        });
}

// What a creature gets on one channel: its village's trait effects, plus its family's traits (a clan alone hits a tenth harder).
float World::traitMod(const Creature& c, int ch) const {
    if (!isFolk(c.kind)) return 0.f;
    float m = 0.f;
    if (c.village && c.village <= villages.size()) m += villages[c.village - 1].fx[ch];
    if (c.fam && c.fam <= families.size()) {
        const Family& f = families[c.fam - 1];
        if (ch == MOD_DMG && f.clan) m += 0.1f;
        if (f.traits) // the clan's talents on its members; the rest of its effects work in its seat village
            for (uint32_t b = f.traits; b; b &= b - 1)
                for (const ModEff& e : kClan[__builtin_ctz(b)].eff)
                    if (e.ch == ch && (ch == MOD_DMG || ch == MOD_DEF || ch == MOD_JOY || ch == MOD_HEAL)) m += e.v;
    }
    return m;
}

void World::traitCreatureStep(Creature& c) {
    if (!isFolk(c.kind)) return;
    gearHeal(c);
    if (const float h = traitMod(c, MOD_HEAL); h != 0.f) {
        const float mh = maxHp(c);
        c.hp = std::clamp(c.hp + h * mh * 0.03f, std::min(c.hp, 1.f), mh);
    }
}

void World::clanBirth(Creature& c) {
    if (!c.fam || c.fam > families.size()) return;
    const uint32_t t = families[c.fam - 1].traits;
    auto up = [&](uint8_t& s, int n) { s = uint8_t(std::min(100, int(s) + n)); };
    if (t & KT_WARRIORS) up(c.warfare, 8);
    if (t & KT_SMITHS) up(c.warfare, 4);
    if (t & KT_SCHOLARS) up(c.intel, 8);
    if (t & (KT_MERCHANTS | KT_FARMERS)) up(c.steward, 8);
    if (t & KT_DIPLOMATS) up(c.dip, 10);
    if (t & KT_GIANTS) c.traits = addTraits(c.traits, TR_GIANT);
    if (t & KT_LUCKY) c.traits = addTraits(c.traits, TR_LUCKY);
}

bool World::betterRuler(uint64_t cu, const Creature& a, const Creature& b, uint16_t royal) const {
    if ((cu & CU_ROYAL) && royal) { // the royal clan's adults come first
        const bool ra = a.fam == royal, rb = b.fam == royal;
        if (ra != rb) return ra;
    }
    if (cu & CU_DIPLOMAT) return a.dip != b.dip ? a.dip > b.dip : a.id < b.id;
    if (cu & CU_ELDER) return a.age != b.age ? a.age > b.age : a.id < b.id;
    if (cu & CU_YOUTH) return a.age != b.age ? a.age < b.age : a.id < b.id;
    if (cu & CU_SAGE) return a.intel != b.intel ? a.intel > b.intel : a.id < b.id;
    if (cu & CU_WARLORD) return a.warfare != b.warfare ? a.warfare > b.warfare : a.id < b.id;
    if (!(cu & CU_SUCCESSION)) { // no succession custom in the realm: the candidate's culture decides, with an attribute dice roll (CivW1.cpp)
        const int rule = cultureRule(a.cult);
        const float sa = leaderScore(a, rule), sb = leaderScore(b, rule);
        if (sa != sb) return sa > sb;
    }
    return a.kills != b.kills ? a.kills > b.kills : a.age > b.age;
}

// Once a year: every family with something to its name chooses a chief, and every realm names an heir.
void World::clanElections() {
    std::vector<const Creature*> chief(families.size() + 1, nullptr), heir(kingdoms.size() + 1, nullptr);
    for (const Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || c.age < kinds[c.kind].adultAge || !c.village || c.village > villages.size()) continue;
        const uint16_t kid = villages[c.village - 1].kingdom;
        if (!kid || kid > kingdoms.size()) continue;
        const Kingdom& k = kingdoms[kid - 1];
        if (c.fam && c.fam <= families.size() && (families[c.fam - 1].clan || families[c.fam - 1].traits)) {
            const Creature*& b = chief[c.fam];
            if (!b || betterRuler(k.customs, c, *b)) b = &c;
        }
        if (c.id != k.king) {
            const Creature*& h = heir[kid];
            if (!h || betterRuler(k.customs, c, *h, k.royal)) h = &c;
        }
    }
    for (size_t i = 0; i < families.size(); ++i) {
        Family& f = families[i];
        const uint32_t was = f.chief;
        f.chief = chief[i + 1] ? chief[i + 1]->id : 0, f.seat = chief[i + 1] ? chief[i + 1]->village : 0;
        if (f.chief && was && f.chief != was && f.clan && rng.chance(0.5f)) addLog(nameFor(f.chief, f.kind) + " became chief of House " + f.name, 0, 0);
    }
    for (Kingdom& k : kingdoms) k.heir = k.alive && heir[k.id] ? heir[k.id]->id : 0;
}

bool World::editTrait(TraitSet s, uint16_t id, int idx, bool on, bool announce) {
    if (idx < 0 || idx >= traitCount(s) || id == 0) return false;
    uint64_t bits = 0;
    std::string who;
    switch (s) {
        case TS_REALM: if (id > kingdoms.size()) return false; bits = kingdoms[id - 1].customs, who = kingdoms[id - 1].name; break;
        case TS_CULTURE: if (id > cultures.size()) return false; bits = cultures[id - 1].traits, who = "the " + cultures[id - 1].name; break;
        case TS_CLAN: if (id > families.size()) return false; bits = families[id - 1].traits, who = "House " + families[id - 1].name; break;
        default: if (id > religions.size()) return false; bits = religions[id - 1].traits, who = religions[id - 1].name; break;
    }
    if (bool(bits >> idx & 1) == on) return false;
    if (on) {
        const uint64_t next = traitWith(s, bits, idx);
        if (__builtin_popcountll(next) > traitCap(s)) return false;
        bits = next;
    } else
        bits &= ~(1ull << idx);
    switch (s) {
        case TS_REALM: kingdoms[id - 1].customs = bits; break;
        case TS_CULTURE: cultures[id - 1].traits = bits; break;
        case TS_CLAN: families[id - 1].traits = uint32_t(bits); break;
        default: religions[id - 1].traits = uint32_t(bits); break;
    }
    if (announce) addLog(std::string("The gods ") + (on ? "gave " : "took from ") + who + (on ? " the trait " : " the trait ") + traitInfo(s, idx).name, 0, 0);
    refreshMods();
    return true;
}

int World::whisper(TraitSet s, uint16_t id) {
    if (id == 0) return -1;
    uint64_t bits = 0;
    switch (s) {
        case TS_REALM: if (id > kingdoms.size()) return -1; bits = kingdoms[id - 1].customs; break;
        case TS_CULTURE: if (id > cultures.size()) return -1; bits = cultures[id - 1].traits; break;
        case TS_CLAN: if (id > families.size()) return -1; bits = families[id - 1].traits; break;
        default: if (id > religions.size()) return -1; bits = religions[id - 1].traits; break;
    }
    if (__builtin_popcountll(bits) >= traitCap(s)) { // a full head forgets one thing to learn another
        std::vector<int> held;
        for (int i = 0; i < traitCount(s); ++i)
            if (bits >> i & 1) held.push_back(i);
        editTrait(s, id, held[rng.below(int(held.size()))], false, false);
    }
    const uint64_t cur = s == TS_REALM ? kingdoms[id - 1].customs : s == TS_CULTURE ? cultures[id - 1].traits : s == TS_CLAN ? families[id - 1].traits : religions[id - 1].traits;
    const int pick = traitRoll(s, cur, rng.uniform());
    return pick >= 0 && editTrait(s, id, pick, true, false) ? pick : -1;
}

void World::traitPower(Power p, int cx, int cy, int r) {
    addFx(FX_SPARK, float(cx), float(cy), float(r) + 1.f);
    const TraitSet s = p == P_WHISPER_REALM ? TS_REALM : p == P_WHISPER_CULTURE ? TS_CULTURE : p == P_WHISPER_CLAN ? TS_CLAN : TS_FAITH;
    uint16_t id = 0;
    std::string who;
    if (s == TS_CLAN) { // the family of the nearest villager under the brush
        float bd = float((r + 3) * (r + 3));
        for (const Creature& c : cr) {
            const float d = (c.x - float(cx)) * (c.x - float(cx)) + (c.y - float(cy)) * (c.y - float(cy));
            if (!c.dead && isFolk(c.kind) && c.fam && c.fam <= families.size() && d <= bd) bd = d, id = c.fam;
        }
        if (id) who = "House " + families[id - 1].name;
    } else {
        int bd = (r + 8) * (r + 8);
        const Village* t = nullptr;
        for (const Village& v : villages) {
            const int d = (v.x - cx) * (v.x - cx) + (v.y - cy) * (v.y - cy);
            if (v.alive && !v.planned && d <= bd) bd = d, t = &v;
        }
        if (!t) return;
        id = s == TS_REALM ? t->kingdom : s == TS_CULTURE ? t->culture : t->faith;
        if (id) who = s == TS_REALM ? kingdoms[id - 1].name : s == TS_CULTURE ? "the " + cultures[id - 1].name : religions[id - 1].name;
    }
    const int pick = whisper(s, id);
    if (pick >= 0) addLog("A whisper reached " + who + ": " + traitInfo(s, pick).name, float(cx), float(cy));
}

} // namespace dm
