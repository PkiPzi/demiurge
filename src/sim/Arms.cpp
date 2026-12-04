// Arms and arcana: individual skills, the kit each villager carries, and the yearly research that unlocks better kit.
#include <algorithm>

#include "sim/World.hpp"

namespace dm {

const char* const kDoctrineNames[DO_COUNT] = {"Martial", "Technology", "Sorcery", "Alien"};
const char* const kQualityNames[Q_COUNT] = {"Common", "Fine", "Rare", "Epic", "Legendary"};
const char* const kTechNames[6] = {"None", "Clockwork crossbows", "Black powder", "Rifling", "Repeating arms", "Guided munitions"};
const char* const kArcanaNames[6] = {"None", "Hedge sorcery", "Rune-craft", "Stormcalling", "High arcana", "Worldweaving"};
// What each breakthrough means, for the chronicle (index = level reached).
static const char* const kTechLore[6] = {"", "gearwrights built the first crossbows", "powder mills opened and muskets followed", "rifled barrels let marksmen strike from afar", "repeating mechanisms put a hundred shots in every hand", "guided shells found their targets on their own: the realm's gunners hit a fifth harder"};
static const char* const kAlienLore[6] = {"", "scavenged circuitry began to hum in the workshops", "plasma tooling lit the forges blue", "deflector fields now shimmer on the vests of the guard", "phase engineering lets armour step out of the way of harm", "singularity craft folds space around every blow: alien arms hit a fifth harder"};
const char* const kAlienNames[6] = {"None", "Salvaged circuitry", "Plasma tooling", "Deflector fields", "Phase engineering", "Singularity craft"};

namespace {
// Indexed by item - 1 (martial tiers 0-4, then technology, then sorcery, then alien).
const char* const kWeapons[NITEMS] = {"club", "bronze sword", "iron sword", "steel blade", "starsteel greatblade",
                                  "clockwork crossbow", "powder musket", "rifled carbine", "repeating rifle", "guided launcher",
                                  "hedge staff", "runeblade", "stormstaff", "archmage's staff", "worldloom staff",
                                  "plasma pistol", "shock carbine", "pulse rifle", "disintegrator", "singularity gun"};
const char* const kArmors[NITEMS] = {"hide jerkin", "bronze mail", "iron plate", "steel harness", "starsteel bulwark",
                                 "padded vest", "plated coat", "composite armour", "powered frame", "servo exosuit",
                                 "charmed cloak", "warded robe", "runed mantle", "aegis vestments", "loomwoven regalia",
                                 "deflector vest", "shield harness", "reflector suit", "phase armour", "void carapace"};
const float kPower[NITEMS] = {1.0f, 1.25f, 1.5f, 1.8f, 2.2f, 1.15f, 1.6f, 2.0f, 2.5f, 3.1f, 1.0f, 1.35f, 1.7f, 2.2f, 2.7f, 1.5f, 1.9f, 2.5f, 3.2f, 4.0f};
const float kRange[NITEMS] = {1.5f, 1.5f, 1.5f, 1.5f, 1.8f, 4.f, 5.5f, 7.f, 8.5f, 10.f, 2.5f, 3.f, 4.f, 5.f, 6.f, 4.5f, 5.5f, 9.f, 10.5f, 12.f};
const float kGuard[NITEMS] = {0.08f, 0.18f, 0.28f, 0.38f, 0.48f, 0.12f, 0.22f, 0.34f, 0.45f, 0.55f, 0.08f, 0.16f, 0.26f, 0.36f, 0.46f, 0.16f, 0.28f, 0.40f, 0.52f, 0.64f};
const float kQual[Q_COUNT] = {1.f, 1.15f, 1.35f, 1.6f, 2.0f};
}

float weaponPower(int item, int q) { return item >= 1 && item <= NITEMS ? kPower[item - 1] * kQual[std::clamp(q, 0, Q_COUNT - 1)] : 1.f; }
float weaponRange(int item) { return item >= 1 && item <= NITEMS ? kRange[item - 1] : 1.5f; }
float armorGuard(int item, int q) { return item >= 1 && item <= NITEMS ? std::min(0.8f, kGuard[item - 1] * kQual[std::clamp(q, 0, Q_COUNT - 1)]) : 0.f; }

std::string itemLabel(int item, int q, uint16_t seed, bool armor, int rune) {
    const std::string of = rune > 0 && rune < RU_COUNT ? std::string(" of ") + kRuneNames[rune] : std::string();
    if (item < 1 || item > NITEMS) return "nothing";
    const std::string base = armor ? kArmors[item - 1] : kWeapons[item - 1];
    if (q >= Q_LEGEND) {
        static const char* pre[] = {"Ember", "Dawn", "Storm", "Grave", "Iron", "Silver", "Wolf", "Night", "Sun", "Frost", "Oath", "Gale"};
        static const char* postW[DO_COUNT][5] = {{"fang", "brand", "bane", "edge", "reaver"}, {"thunder", "spark", "whisper", "reaper", "star"}, {"song", "spire", "flame", "oath", "bloom"}, {"nova", "flare", "lance", "ray", "pulse"}};
        static const char* postA[5] = {"ward", "shroud", "bastion", "aegis", "mantle"};
        const uint32_t h = uint32_t(seed) * 2654435761u + (armor ? 977u : 0u);
        std::string n = std::string(pre[(h >> 6) % 12]) + (armor ? postA[(h >> 14) % 5] : postW[itemDoctrine(item)][(h >> 14) % 5]);
        return n + " (" + base + ")" + of + itemTags(armor ? SL_ARMOR : SL_WEAPON, q, seed);
    }
    static const char* qn[] = {"", "fine ", "rare ", "epic "};
    return std::string(qn[std::clamp(q, 0, 3)]) + base + of + itemTags(armor ? SL_ARMOR : SL_WEAPON, q, seed);
}

void World::rollStats(Creature& c) {
    c.intel = uint8_t(20 + rng.below(61)), c.warfare = uint8_t(20 + rng.below(61)), c.steward = uint8_t(20 + rng.below(61));
}

// Villagers pick up the best kit their realm can make: martial from its age, plus technology or sorcery once those are mastered.
// Arcane kit goes to those who can use it (a calling, or a quick mind). Great items are rare, and sometimes outlive their owners as heirlooms.
void World::outfit(Creature& c, Village& v) {
    const Kingdom& k = kingdoms[v.kingdom - 1];
    const bool canArc = k.arcana > 0 && (c.calling || c.intel >= 55);
    const bool canAlien = k.alien > 0 && c.intel >= 40;
    for (int slot = 0; slot < 2; ++slot) { // 0 weapon, 1 armour
        uint8_t& have = slot ? c.armor : c.weapon;
        uint8_t& haveQ = slot ? c.aq : c.wq;
        uint16_t& haveSeed = slot ? c.aseed : c.wseed;
        if (have && itemCursed(haveSeed)) continue; // a cursed piece cannot be swapped away
        // heirlooms: a great item left behind goes to a capable fighter of the same village
        if (c.warfare >= 50 && (!have || haveQ < Q_EPIC))
            for (size_t i = 0; i < heirlooms.size(); ++i)
                if (heirlooms[i].village == v.id && heirlooms[i].armor == slot && rng.chance(0.3f)) {
                    have = heirlooms[i].item, haveQ = heirlooms[i].q, haveSeed = heirlooms[i].seed;
                    heirlooms.erase(heirlooms.begin() + long(i));
                    addLog(nameOf(c) + " of " + v.name + " took up " + itemLabel(have, haveQ, haveSeed, slot), c.x, c.y);
                    noteEvent(slot, have, haveQ, haveSeed, "Taken up as an heirloom by " + nameOf(c), 0, c.id);
                    return;
                }
        const float wT = k.tech ? 1.5f * float(k.tech) * (k.focus == 1 ? 1.5f : 1.f) : 0.f;
        const float wA = canArc ? 1.5f * float(k.arcana) * (k.focus == 2 ? 1.5f : 1.f) : 0.f;
        const float wL = canAlien ? 1.2f * float(k.alien) : 0.f; // alien kit: a quick mind and salvaged know-how
        float r = rng.range(0.f, 1.f + wT + wA + wL);
        const int doc = r < 1.f ? DO_MARTIAL : r < 1.f + wT ? DO_TECH : r < 1.f + wT + wA ? DO_ARCANE : DO_ALIEN;
        const int tier = std::min(ITIERS - 1, doc == DO_MARTIAL ? int(k.age) : doc == DO_TECH ? k.tech - 1 : doc == DO_ARCANE ? k.arcana - 1 : k.alien - 1); // five tiers a doctrine: level 5 brings the top kit, and mastery (masteryMul)
        const int item = 1 + doc * ITIERS + tier;
        const float cost = (0.5f + 0.5f * float(tier)) * (doc == DO_ALIEN ? 1.6f : 1.f); // alien parts are scarce
        if (item == have && haveQ >= Q_FINE) continue;
        const bool better = !have || (slot ? armorGuard(item, 0) > armorGuard(have, haveQ) * 1.02f : weaponPower(item, 0) > weaponPower(have, haveQ) * 1.02f);
        if (!better || v.arms < cost) continue;
        v.arms -= cost;
        const float lk = 1.f + float(v.gear() + v.forges + (v.id < gs.vg.size() ? gs.vg[v.id].shops : 0)) + float(c.warfare) / 100.f + std::min(3.f, v.rare / 15.f); // forges, fighters and rare metals all help the odds
        v.rare = std::max(0.f, v.rare - 1.f);
        const float roll = rng.range(0.f, 1.f);
        const uint8_t q = roll < 0.0006f * lk ? Q_LEGEND : roll < 0.006f * lk ? Q_EPIC : roll < 0.04f * lk ? Q_RARE : roll < 0.18f * lk ? Q_FINE : Q_COMMON;
        have = uint8_t(item), haveQ = q, haveSeed = itemSeed(q);
        (slot ? c.arune : c.rune) = uint8_t(k.arcana >= 2 && q >= Q_RARE && rng.chance(0.3f) ? 1 + rng.below(RU_COUNT - 1) : 0); // fine kit from a realm of rune-craft may come graved
        if (q >= Q_EPIC) noteMake(slot, item, q, haveSeed, 0, v.id, "Forged in " + v.name + " and given to " + nameOf(c));
        if (q >= Q_EPIC) addLog(nameOf(c) + " of " + v.name + " was given " + itemLabel(have, haveQ, haveSeed, slot), c.x, c.y);
    }
}

// Research: each realm gathers points for technology (mines, mills, towers, learned minds) and sorcery (sorcerers, libraries, learned minds);
// a breakthrough needs both the points and a stroke of luck. A realm's focus tilts it toward one or the other.
void World::researchAll() {
    std::vector<float> intelSum(kingdoms.size() + 1, 0.f);
    std::vector<int> sorcerers(kingdoms.size() + 1, 0);
    for (auto& c : cr) {
        if (c.dead || !isFolk(c.kind) || c.age < kinds[c.kind].adultAge) continue;
        const uint16_t kid = kingdomOf(c);
        if (!kid) continue;
        intelSum[kid] += float(c.intel) + gearMod(c, GF_INTEL), sorcerers[kid] += c.calling != 0;
    }
    std::vector<float> machinery(kingdoms.size() + 1, 0.f), lore(kingdoms.size() + 1, 0.f);
    for (auto& v : villages) {
        if (!v.alive || v.planned) continue;
        machinery[v.kingdom] += 0.6f * float(v.mines) + 0.3f * float(v.mills) + 0.15f * float(v.towers) + 0.01f * v.arms + 1.5f * float(v.labs) * (v.plants ? 1.5f : 1.f);
        lore[v.kingdom] += 0.4f * float(v.libraries) + 1.0f * float(v.labs) * (v.plants ? 1.5f : 1.f) + 0.3f * float(v.radars) + 0.3f * float(v.archives); // laboratories feed both schools; stargazers add a little lore
    }
    static const float need[5] = {120.f, 700.f, 3000.f, 10000.f, 30000.f};
    for (auto& k : kingdoms) {
        if (!k.alive) continue;
        const float ft = k.focus == 1 ? 1.6f : k.focus == 2 ? 0.4f : 1.f, fa = k.focus == 2 ? 1.6f : k.focus == 1 ? 0.4f : 1.f;
        const float reader = k.customs & CU_READERS ? 1.25f : 1.f, scholars = k.creed == 3 ? 1.2f : 1.f;
        k.techPts += (machinery[k.id] + 0.0015f * intelSum[k.id]) * ft * reader * scholars;
        k.arcPts += (0.6f * float(sorcerers[k.id]) + lore[k.id] + 0.0012f * intelSum[k.id]) * fa * reader * scholars;
        if (k.tech < 5 && k.techPts >= need[k.tech] && rng.chance(0.4f)) {
            ++k.tech;
            addLog(k.name + " mastered " + kTechNames[k.tech] + ": " + kTechLore[k.tech], 0, 0);
            announceMethods(k, 0, k.tech);
        }
        static const float needAlien[5] = {80.f, 200.f, 400.f, 700.f, 1200.f};
        if (k.alien < 5 && k.alienPts >= needAlien[k.alien] && (k.alien < 2 || k.tech >= k.alien) && rng.chance(0.5f)) { // the upper tiers need earthly engineering to make sense of them
            ++k.alien;
            addLog(k.name + " unlocked " + kAlienNames[k.alien] + ": " + kAlienLore[k.alien], 0, 0);
            announceMethods(k, 2, k.alien);
        }
        if (k.arcana < 5 && k.arcPts >= need[k.arcana] && rng.chance(0.4f)) {
            ++k.arcana;
            addLog("The mages of " + k.name + " mastered " + kArcanaNames[k.arcana] + (k.arcana >= 5 ? ": their battle-mages cast a fifth harder" : ""), 0, 0);
            announceMethods(k, 1, k.arcana);
        }
    }
}

} // namespace dm
