// Statecraft: the politics of realms, adapted from the Worldbox wiki's pages on kingdoms, kings, alliances and war. Each realm has a power
// (warriors x 2 + villages x 5 + 1), a renown, a ruler with a personality, a limit to how many villages it can keep, and opinions of every other realm.
// The strongest realm, when it towers over the rest, is the supreme kingdom: it cannot form alliances and the others may rise together against it.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kPersonaNames[5] = {"Balanced", "Diplomat", "Militarist", "Administrator", "Wildcard"};
const char* const kPersonaHelp[5] = {
    "Even-handed: no strong leaning.",
    "Charming: allies come easily, other courts think well of the realm, war is rarer.",
    "Warlike: declares wars sooner and the host fights with more nerve.",
    "Orderly: the realm holds two more villages and its villages are more loyal.",
    "Unpredictable: sometimes rash, sometimes meek, and prone to betrayal."};

std::string World::pactName(uint16_t a, uint16_t b) const { // from the pair's ids only, so it never changes and is never saved
    static const char* first[] = {"Great", "Steel", "Holy", "Eternal", "Strong", "Mighty", "Divine", "Brave", "True", "Wise", "Ancient", "Wild", "Golden", "Silver", "Ashen", "Iron"};
    static const char* second[] = {"Alliance", "Unity", "Friendship", "Union", "League", "Treaty", "Coalition", "Accord", "Pact", "Shield", "Bond", "Conclave", "Order", "Assembly"};
    static const char* folk[] = {"Bears", "Dragons", "Turtles", "Crabs", "Flames", "Roots", "Stars", "Keepers", "Spirits", "Thunder", "Ice", "Bones"};
    uint32_t h = uint32_t(std::min(a, b)) * 2654435761u ^ uint32_t(std::max(a, b)) * 40503u;
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    return std::string("the ") + first[h % 16] + " " + second[(h >> 5) % 14] + " of " + folk[(h >> 10) % 12];
}

int World::strength(uint16_t k) const {
    if (!k || k > kingdoms.size() || !kingdoms[k - 1].alive) return 0;
    return warriorsOf(k) * 2 + kingdoms[k - 1].villages * 5 + 1;
}

int World::allyStrength(uint16_t k) const {
    int s = strength(k);
    if (k && k <= kingdoms.size())
        for (uint16_t o : kingdoms[k - 1].allies) s += strength(o);
    return s;
}

int64_t World::sinceWar(uint16_t k) const {
    if (k && k <= kingdoms.size() && !kingdoms[k - 1].wars.empty()) return 0;
    int64_t last = -(1ll << 40);
    for (const War& w : wars)
        if ((w.a == k || w.b == k) && w.end >= 0) last = std::max(last, w.end);
    return tick - last;
}

int World::renown(uint16_t k) const {
    if (!k || k > kingdoms.size()) return 0;
    const Kingdom& r = kingdoms[k - 1];
    int won = 0;
    for (const War& w : wars) { // a war is won by the side that lost clearly fewer people
        if (w.end < 0 || (w.a != k && w.b != k)) continue;
        const int mine = w.a == k ? w.lossA : w.lossB, theirs = w.a == k ? w.lossB : w.lossA;
        won += theirs >= 4 && float(theirs) > 1.2f * float(mine);
    }
    return std::min(100, std::min(30, int((tick - r.founded) / YEAR) * 2) + r.villages * 7 + won * 8 + warriorsOf(k) / 2);
}

int World::opinion(uint16_t a, uint16_t b) const {
    if (!a || !b || a == b || a > kingdoms.size() || b > kingdoms.size()) return 0;
    const Kingdom &A = kingdoms[a - 1], &B = kingdoms[b - 1];
    int o = (int(B.dip) - 50) / 2 + renown(b) / 10; // a charming, famous court is liked
    if (atWar(a, b)) o -= 500;
    if (allied(a, b)) o += 30;
    o += A.kind == B.kind ? 10 : -6;                // kin trust kin
    if (A.faith && B.faith) o += A.faith == B.faith ? 8 : -8;
    o += A.creed == B.creed ? 4 : -4;
    if (A.persona == 1) o += 4;
    for (const War& w : wars)                       // old wounds fade over twenty years
        if (w.end >= 0 && tick - w.end < 20 * YEAR && ((w.a == a && w.b == b) || (w.a == b && w.b == a))) o -= 12;
    return o;
}

int World::maxVillages(const Kingdom& k) const {
    const int base = k.kind == K_HUMAN ? 8 : k.kind == K_ORC ? 7 : 6;
    return base + 1 + k.steward / 8 + (k.persona == 3 ? 2 : 0) + k.age;
}

float World::warLust(const Kingdom& k) {
    switch (k.persona) {
        case 2: return 1.5f;
        case 1: return 0.6f;
        case 3: return 0.8f;
        case 4: return 0.3f + rng.uniform() * 1.9f;
        default: return 1.f;
    }
}

void World::shatterCrown(Kingdom& k) { // the king is dead and no heir of the royal house stands: a restless village breaks away
    if (!rules.rebellions || !rules.diplomacy || k.villages < 4) return;
    Village* rebel = nullptr;
    for (Village& v : villages)
        if (v.alive && !v.planned && v.kingdom == k.id && !isCapital(v) && (!rebel || v.loyalty < rebel->loyalty)) rebel = &v;
    if (!rebel || rebel->loyalty > 70.f) return;
    const uint16_t old = k.id;
    if (Kingdom* nk = secede(*rebel, 25)) {
        for (auto& u : villages)
            if (u.alive && u.kingdom == nk->id) u.loyalty = 55.f;
        addLog("The crown of " + kingdoms[old - 1].name + " passed to no heir and the realm shattered", float(rebel->x), float(rebel->y));
        setWar(old, nk->id, true, WT_REBELLION);
    }
}

void World::fractureRealm(Kingdom& k) { // the royal house is gone: the villages go their own ways, and no war follows (wiki: Fracturing)
    if (!rules.rebellions || !rules.diplomacy) return;
    const std::string name = k.name;
    const uint16_t old = k.id;
    int cut = 0;
    for (size_t i = 0; i < villages.size() && cut < 3; ++i) {
        Village& v = villages[i];
        if (!v.alive || v.planned || v.kingdom != old || isCapital(v)) continue;
        if (secede(v, 0)) ++cut;
    }
    if (cut) {
        for (auto& u : villages)
            if (u.alive && u.kingdom > old) u.loyalty = std::max(u.loyalty, 55.f);
        addLog("With no heir of the royal house, the realm of " + name + " fell apart", 0, 0);
    }
}

void World::statecraftStep() { // every half year, before diplomacy decides anything
    kWarriors.assign(kingdoms.size() + 1, 0);
    std::vector<const Creature*> ruler(kingdoms.size() + 1, nullptr);
    for (const Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || !c.village) continue;
        const uint16_t kid = kingdomOf(c);
        if (!kid || kid > kingdoms.size()) continue;
        if (c.job == J_SOLDIER) ++kWarriors[kid];
        if (kingdoms[kid - 1].king == c.id) ruler[kid] = &c;
    }
    for (Kingdom& k : kingdoms) {
        const Creature* c = ruler[k.id];
        k.persona = 0, k.steward = 0;
        if (!k.alive || !c) continue;
        k.steward = c->steward;
        const int w = c->warfare, d = c->dip, s = c->steward;
        const int hi = std::max({w, d, s}), mid = w + d + s - hi - std::min({w, d, s});
        if (c->id % 11 == 0) k.persona = 4;           // some rulers just cannot be read
        else if (hi - mid < 6) k.persona = 0;
        else k.persona = w == hi ? 2 : d == hi ? 1 : 3;
    }
    capitals.assign(kingdoms.size() + 1, 0); // each realm's capital: its biggest, most built-up village
    {
        std::vector<int> best(kingdoms.size() + 1, -1);
        for (const Village& v : villages) {
            if (!v.alive || v.planned || v.kingdom >= capitals.size()) continue;
            const int score = v.tier * 1000 + int(v.blds.size()) * 2 + v.pop;
            if (score > best[v.kingdom]) best[v.kingdom] = score, capitals[v.kingdom] = v.id;
        }
    }
    supreme = 0;
    int top = 0, second = 0;
    uint16_t topId = 0;
    for (const Kingdom& k : kingdoms) {
        if (!k.alive) continue;
        const int s = strength(k.id);
        if (s > top) second = top, top = s, topId = k.id;
        else if (s > second) second = s;
    }
    if (topId && top >= 14 && float(top) >= 1.5f * float(std::max(1, second))) supreme = topId;
    if (!supreme || !rules.war || !rules.diplomacy || !rng.chance(0.22f)) return;
    // The balance of power: the lesser realms band together against a realm no one can face alone.
    Kingdom& s = kingdoms[supreme - 1];
    if (s.wars.size() >= 2) return;
    auto reach = [&](uint16_t k) { // can a village of k walk to one of the supreme realm's?
        for (const Village& v : villages)
            for (const Village& u : villages)
                if (v.alive && u.alive && !u.planned && v.kingdom == k && u.kingdom == supreme && u.d(v.x, v.y) != 0xFFFF) return true;
        return false;
    };
    std::vector<uint16_t> pool;
    for (const Kingdom& k : kingdoms)
        if (k.alive && k.id != supreme && k.villages > 0 && !atWar(k.id, supreme) && !allied(k.id, supreme) && k.overlord != supreme && reach(k.id)) pool.push_back(k.id);
    std::sort(pool.begin(), pool.end(), [&](uint16_t a, uint16_t b) { return strength(a) > strength(b); });
    for (size_t i = 0; i + 1 < pool.size(); ++i)
        for (size_t j = i + 1; j < pool.size(); ++j) {
            const uint16_t a = pool[i], b = pool[j];
            if (atWar(a, b) || strength(a) + strength(b) < strength(supreme) * 6 / 10) continue;
            if (!allied(a, b)) setAlly(a, b, true);
            setWar(a, supreme, true, WT_CONQUEST), setWar(b, supreme, true, WT_CONQUEST);
            addLog(kingdoms[a - 1].name + " and " + kingdoms[b - 1].name + " rose together as " + pactName(a, b) + " against the overmighty " + s.name, 0, 0);
            marchingOrders();
            return;
        }
}

} // namespace dm
