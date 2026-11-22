// Arms and arcana: individual skills, the kit each villager carries, and the yearly research that unlocks better kit.
#include <algorithm>

#include "sim/World.hpp"

namespace dm {

const char* const kDoctrineNames[DO_COUNT] = {"Martial", "Technology", "Sorcery"};
const char* const kQualityNames[Q_COUNT] = {"Common", "Fine", "Rare", "Epic", "Legendary"};
const char* const kTechNames[5] = {"None", "Clockwork crossbows", "Black powder", "Rifling", "Repeating arms"};
const char* const kArcanaNames[5] = {"None", "Hedge sorcery", "Rune-craft", "Stormcalling", "High arcana"};

namespace {
// Indexed by item - 1 (martial tiers 0-3, then technology, then sorcery).
const char* const kWeapons[12] = {"club", "bronze sword", "iron sword", "steel blade", "clockwork crossbow", "powder musket", "rifled carbine", "repeating rifle",
                                  "hedge staff", "runeblade", "stormstaff", "archmage's staff"};
const char* const kArmors[12] = {"hide jerkin", "bronze mail", "iron plate", "steel harness", "padded vest", "plated coat", "composite armour", "powered frame",
                                 "charmed cloak", "warded robe", "runed mantle", "aegis vestments"};
const float kPower[12] = {1.0f, 1.25f, 1.5f, 1.8f, 1.15f, 1.6f, 2.0f, 2.5f, 1.0f, 1.35f, 1.7f, 2.2f};
const float kRange[12] = {1.5f, 1.5f, 1.5f, 1.5f, 4.f, 5.5f, 7.f, 8.5f, 2.5f, 3.f, 4.f, 5.f};
const float kGuard[12] = {0.08f, 0.18f, 0.28f, 0.38f, 0.12f, 0.22f, 0.34f, 0.45f, 0.08f, 0.16f, 0.26f, 0.36f};
const float kQual[Q_COUNT] = {1.f, 1.15f, 1.35f, 1.6f, 2.0f};
}

float weaponPower(int item, int q) { return item >= 1 && item <= 12 ? kPower[item - 1] * kQual[std::clamp(q, 0, Q_COUNT - 1)] : 1.f; }
float weaponRange(int item) { return item >= 1 && item <= 12 ? kRange[item - 1] : 1.5f; }
float armorGuard(int item, int q) { return item >= 1 && item <= 12 ? std::min(0.8f, kGuard[item - 1] * kQual[std::clamp(q, 0, Q_COUNT - 1)]) : 0.f; }

std::string itemLabel(int item, int q, uint16_t seed, bool armor, int rune) {
    const std::string of = rune > 0 && rune < RU_COUNT ? std::string(" of ") + kRuneNames[rune] : std::string();
    if (item < 1 || item > 12) return "nothing";
    const std::string base = armor ? kArmors[item - 1] : kWeapons[item - 1];
    if (q >= Q_LEGEND) {
        static const char* pre[] = {"Ember", "Dawn", "Storm", "Grave", "Iron", "Silver", "Wolf", "Night", "Sun", "Frost", "Oath", "Gale"};
        static const char* postW[3][5] = {{"fang", "brand", "bane", "edge", "reaver"}, {"thunder", "spark", "whisper", "reaper", "star"}, {"song", "spire", "flame", "oath", "bloom"}};
        static const char* postA[5] = {"ward", "shroud", "bastion", "aegis", "mantle"};
        const uint32_t h = uint32_t(seed) * 2654435761u + (armor ? 977u : 0u);
        std::string n = std::string(pre[(h >> 6) % 12]) + (armor ? postA[(h >> 14) % 5] : postW[itemDoctrine(item)][(h >> 14) % 5]);
        return n + " (" + base + ")" + of;
    }
    static const char* qn[] = {"", "fine ", "rare ", "epic "};
    return std::string(qn[std::clamp(q, 0, 3)]) + base + of;
}

void World::rollStats(Creature& c) {
    c.intel = uint8_t(20 + rng.below(61)), c.warfare = uint8_t(20 + rng.below(61)), c.steward = uint8_t(20 + rng.below(61));
}

// Villagers pick up the best kit their realm can make: martial from its age, plus technology or sorcery once those are mastered.
// Arcane kit goes to those who can use it (a calling, or a quick mind). Great items are rare, and sometimes outlive their owners as heirlooms.
void World::outfit(Creature& c, Village& v) {
    const Kingdom& k = kingdoms[v.kingdom - 1];
    const bool canArc = k.arcana > 0 && (c.calling || c.intel >= 55);
    for (int slot = 0; slot < 2; ++slot) { // 0 weapon, 1 armour
        uint8_t& have = slot ? c.armor : c.weapon;
        uint8_t& haveQ = slot ? c.aq : c.wq;
        uint16_t& haveSeed = slot ? c.aseed : c.wseed;
        // heirlooms: a great item left behind goes to a capable fighter of the same village
        if (c.warfare >= 50 && (!have || haveQ < Q_EPIC))
            for (size_t i = 0; i < heirlooms.size(); ++i)
                if (heirlooms[i].village == v.id && heirlooms[i].armor == slot && rng.chance(0.3f)) {
                    have = heirlooms[i].item, haveQ = heirlooms[i].q, haveSeed = heirlooms[i].seed;
                    heirlooms.erase(heirlooms.begin() + long(i));
                    addLog(nameOf(c) + " of " + v.name + " took up " + itemLabel(have, haveQ, haveSeed, slot), c.x, c.y);
                    return;
                }
        const float wT = k.tech ? 1.5f * float(k.tech) * (k.focus == 1 ? 1.5f : 1.f) : 0.f;
        const float wA = canArc ? 1.5f * float(k.arcana) * (k.focus == 2 ? 1.5f : 1.f) : 0.f;
        float r = rng.range(0.f, 1.f + wT + wA);
        const int doc = r < 1.f ? DO_MARTIAL : r < 1.f + wT ? DO_TECH : DO_ARCANE;
        const int tier = doc == DO_MARTIAL ? std::min<int>(3, k.age) : doc == DO_TECH ? k.tech - 1 : k.arcana - 1;
        const int item = 1 + doc * 4 + tier;
        const float cost = 0.5f + 0.5f * float(tier);
        if (item == have && haveQ >= Q_FINE) continue;
        const bool better = !have || (slot ? armorGuard(item, 0) > armorGuard(have, haveQ) * 1.02f : weaponPower(item, 0) > weaponPower(have, haveQ) * 1.02f);
        if (!better || v.arms < cost) continue;
        v.arms -= cost;
        const float lk = 1.f + float(v.gear() + v.forges) + float(c.warfare) / 100.f + std::min(3.f, v.rare / 15.f); // forges, fighters and rare metals all help the odds
        v.rare = std::max(0.f, v.rare - 1.f);
        const float roll = rng.range(0.f, 1.f);
        const uint8_t q = roll < 0.0006f * lk ? Q_LEGEND : roll < 0.006f * lk ? Q_EPIC : roll < 0.04f * lk ? Q_RARE : roll < 0.18f * lk ? Q_FINE : Q_COMMON;
        have = uint8_t(item), haveQ = q, haveSeed = uint16_t(rng.below(65536));
        (slot ? c.arune : c.rune) = uint8_t(k.arcana >= 2 && q >= Q_RARE && rng.chance(0.3f) ? 1 + rng.below(RU_COUNT - 1) : 0); // fine kit from a realm of rune-craft may come graved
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
        intelSum[kid] += float(c.intel), sorcerers[kid] += c.calling != 0;
    }
    std::vector<float> machinery(kingdoms.size() + 1, 0.f), lore(kingdoms.size() + 1, 0.f);
    for (auto& v : villages) {
        if (!v.alive || v.planned) continue;
        machinery[v.kingdom] += 0.6f * float(v.mines) + 0.3f * float(v.mills) + 0.15f * float(v.towers) + 0.01f * v.arms;
        lore[v.kingdom] += 0.4f * float(v.libraries) + 0.3f * float(v.archives);
    }
    static const float need[4] = {120.f, 700.f, 3000.f, 10000.f};
    for (auto& k : kingdoms) {
        if (!k.alive) continue;
        const float ft = k.focus == 1 ? 1.6f : k.focus == 2 ? 0.4f : 1.f, fa = k.focus == 2 ? 1.6f : k.focus == 1 ? 0.4f : 1.f;
        const float reader = k.customs & CU_READERS ? 1.25f : 1.f, scholars = k.creed == 3 ? 1.2f : 1.f;
        k.techPts += (machinery[k.id] + 0.0015f * intelSum[k.id]) * ft * reader * scholars;
        k.arcPts += (0.6f * float(sorcerers[k.id]) + lore[k.id] + 0.0012f * intelSum[k.id]) * fa * reader * scholars;
        if (k.tech < 4 && k.techPts >= need[k.tech] && rng.chance(0.4f)) {
            ++k.tech;
            addLog(k.name + " mastered " + kTechNames[k.tech], 0, 0);
        }
        if (k.arcana < 4 && k.arcPts >= need[k.arcana] && rng.chance(0.4f)) {
            ++k.arcana;
            addLog("The mages of " + k.name + " mastered " + kArcanaNames[k.arcana], 0, 0);
        }
    }
}

} // namespace dm
