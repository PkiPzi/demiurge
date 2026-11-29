// Coins, strategic materials, item modifiers (and the curse), and thieves. Adapted from the wiki's Equipment, Crafting, Happiness and Kingdom Traits pages.
// Villages hold a treasury (Village::money) and four stores of material (leather, bones, dragon scales, gems). Taxes, markets, mines and caravans fill the
// treasury; crafting, mending, walls and army pay drain it. Items carry a material and a curse flag in their seed (Gear.hpp) and a modifier rolled from it.
#include <algorithm>
#include <cmath>

#include "sim/PowersW3.hpp"
#include "sim/World.hpp"

namespace dm {

const char* const kMatNames[MT_COUNT] = {"", "leather", "bone", "dragon-scale", "gem-set"};
const char* const kModNames[IM_COUNT] = {"", "Flame", "Ice", "Slowness", "Stun", "Eternal"};
const char* const kModHelp[IM_COUNT] = {"", "Sets whoever it strikes alight now and then.", "A fifth of its blows freeze the target.", "Chills the target: slower and weaker.",
                                        "A fifth of its blows stun the target.", "Never wears out."};

int itemModOf(int slot, int q, uint16_t seed) {
    if (q >= Q_LEGEND) return IM_ETERNAL;
    if (q < Q_RARE) return IM_NONE;
    uint32_t h = (uint32_t(seed & 0x0FFF) + 0x9E37u) * 2654435761u + uint32_t(slot) * 40503u;
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    static const int chance[4] = {0, 0, 64, 115}; // of 256: rare a quarter, epic nearly half
    if (int((h >> 8) & 255) >= chance[std::min(q, 3)]) return IM_NONE;
    return slot == SL_WEAPON ? 1 + int((h >> 20) % 5) : IM_ETERNAL;
}

std::string itemTags(int slot, int q, uint16_t seed) {
    std::string t;
    auto add = [&](const std::string& s) { t += (t.empty() ? " [" : ", ") + s; };
    if (const int m = itemMat(seed)) add(kMatNames[m]);
    if (const int m = itemModOf(slot, q, seed)) add(kModNames[m]);
    if (itemCursed(seed)) add("cursed");
    return t.empty() ? t : t + "]";
}

uint16_t World::itemSeed(int q) {
    const uint16_t s = uint16_t(rng.below(4096));
    return q < Q_LEGEND && cataRand(0x7E57u, uint32_t(tick), s) < 0.02f ? uint16_t(s | 0x8000) : s;
}

float World::econDmgMul(const Creature& c) const {
    if (!c.weapon || !isFolk(c.kind)) return 1.f;
    return (itemCursed(c.wseed) ? 1.25f : 1.f) * (itemMat(c.wseed) == MT_BONE ? 1.08f : 1.f);
}

float World::econMood(const Creature& c) const {
    float m = 0.f;
    if (c.st[ST_PAIDTAX] && c.village && c.village <= villages.size()) {
        const uint16_t k = villages[c.village - 1].kingdom;
        m -= k && k <= kingdoms.size() && kingdoms[k - 1].tax == 2 ? 10.f : 5.f; // wiki: Paid taxes
    }
    for (int s = 0; s < SL_COUNT; ++s)
        if (itemOf(c, s) && itemCursed(seedOf(c, s))) { m -= 10.f; break; }
    return m;
}

void World::modStrike(Creature& att, Creature& def) {
    if (!att.weapon || !isFolk(att.kind)) return;
    switch (itemModOf(SL_WEAPON, att.wq, att.wseed)) {
        case IM_FLAME: if (rng.chance(0.2f)) def.st[ST_BURN] = std::max<uint16_t>(def.st[ST_BURN], 90), addFx(FX_BLAST, def.x, def.y, 0.5f); break;
        case IM_ICE: if (rng.chance(0.2f)) def.st[ST_FROZEN] = std::max<uint16_t>(def.st[ST_FROZEN], 60), addFx(FX_FROST, def.x, def.y, 0.8f); break;
        case IM_SLOW: if (rng.chance(0.35f)) def.st[ST_CURSE] = std::max<uint16_t>(def.st[ST_CURSE], 150), addFx(FX_FROST, def.x, def.y, 0.6f); break;
        case IM_STUN: if (rng.chance(0.2f)) def.st[ST_STUN] = std::max<uint16_t>(def.st[ST_STUN], 30), addFx(FX_HIT, def.x, def.y, 0); break;
        default: break;
    }
}

float World::realmMoney(uint16_t kid) const {
    float s = 0.f;
    for (const Village& v : villages)
        if (v.alive && !v.planned && v.kingdom == kid) s += v.money;
    return s;
}

// ---- materials from the dead ---------------------------------------------------------------------------------------------------------------

void World::econKill(const Creature& d) {
    if (isFolk(d.kind)) {
        if (d.st[ST_SUSPICIOUS]) { // a thief on the run is cut down
            const Village* v = d.village && d.village <= villages.size() ? &villages[d.village - 1] : nullptr;
            addLog(nameOf(d) + (v ? " of " + v->name : std::string()) + ", a suspected thief, was killed", d.x, d.y);
        }
        return;
    }
    if (isMonster(d.kind) && d.kind != K_DRAGON) return;
    const bool dragon = d.kind == K_DRAGON;
    Village* best = nullptr;
    float bd = dragon ? 45.f * 45.f : 14.f * 14.f;
    for (Village& v : villages) {
        if (!v.alive || v.planned) continue;
        const float dd = (v.x - d.x) * (v.x - d.x) + (v.y - d.y) * (v.y - d.y);
        if (dd < bd) bd = dd, best = &v;
    }
    if (!best) return;
    if (dragon) {
        best->mat[MT_SCALES - 1] += 3.f, best->mat[MT_GEM - 1] += 2.f, best->money += 20.f;
        addLog("The people of " + best->name + " gathered scales and gems from the dragon's hoard", d.x, d.y);
    } else
        best->mat[MT_LEATHER - 1] = std::min(60.f, best->mat[MT_LEATHER - 1] + 0.6f), best->mat[MT_BONE - 1] = std::min(60.f, best->mat[MT_BONE - 1] + 0.5f);
}

// ---- thieves ---------------------------------------------------------------------------------------------------------------------------------

void World::stealFrom(Creature& thief, Village& v, float coin, float food) {
    coin = std::min(coin, v.money), food = std::min(food, v.food);
    v.money -= coin, v.food -= food, v.loyalty = std::max(0.f, v.loyalty - 0.5f);
    thief.food = std::min(1.f, thief.food + 0.15f * food);
    thief.st[ST_SUSPICIOUS] = 900;
}

bool World::thiefFlee(Creature& c) {
    if (((tick + c.id) & 7) != 0) return true; // keep running toward the last target
    const Creature* guard = nullptr;
    float bd = 8.f * 8.f;
    forNear(c.x, c.y, 8.f, [&](Creature& o) {
        if (o.dead || !isFolk(o.kind) || o.job != J_SOLDIER || o.st[ST_OUTLAW] || &o == &c) return;
        const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
        if (d < bd) bd = d, guard = &o;
    });
    if (!guard) return false; // nobody near: carry on as usual
    const float dx = c.x - guard->x, dy = c.y - guard->y, n = std::max(0.5f, std::hypot(dx, dy));
    for (int t = 0; t < 4; ++t) {
        const float x = c.x + dx / n * 6.f + rng.range(-2.f, 2.f), y = c.y + dy / n * 6.f + rng.range(-2.f, 2.f);
        if (in(int(x), int(y)) && passable(kinds[c.kind], x, y)) { c.tx = x, c.ty = y, c.follow = 0; break; }
    }
    return true;
}

// ---- the yearly pass -------------------------------------------------------------------------------------------------------------------------

void World::econYear() {
    std::vector<int> adults(villages.size() + 1, 0), soldiers(villages.size() + 1, 0);
    std::vector<Creature*> thief(villages.size() + 1, nullptr);
    for (Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || !c.village || c.village > villages.size() || c.age < kinds[c.kind].adultAge || c.st[ST_OUTLAW]) continue;
        ++adults[c.village], soldiers[c.village] += c.job == J_SOLDIER;
        const Village& v = villages[c.village - 1];
        if (v.alive && !v.planned && kingdoms[v.kingdom - 1].tax >= 1) c.st[ST_PAIDTAX] = YEAR / 4; // handed over the coin: sour for a season
        if (c.food < 0.25f && c.job != J_SOLDIER && !c.st[ST_SUSPICIOUS] && !thief[c.village] && cataRand(0xC0FFEEu, uint32_t(tick), c.id) < 0.25f) thief[c.village] = &c; // desperate
    }
    for (Village& v : villages) {
        if (!v.alive || v.planned) continue;
        Kingdom& k = kingdoms[v.kingdom - 1];
        const float rate = k.tax == 2 ? 0.6f : k.tax == 1 ? 0.3f : 0.12f; // wiki: kingdom tax; high tax collects most
        float tax = float(adults[v.id]) * rate, trade = 0.f;
        int markets = 0, mines = 0;
        for (int i : v.blds) markets += bld[i] == B_MARKET, mines += bld[i] == B_MINE;
        trade += float(markets) * (1.5f + 0.05f * float(adults[v.id])) + float(mines) * (1.2f + (v.metal[0] ? 0.5f : 0.f));
        if (k.tax == 2 && !isCapital(v) && k.id < capitals.size() && capitals[k.id] && capitals[k.id] <= villages.size()) { // high tax: a third goes up to the capital
            villages[capitals[k.id] - 1].money += tax * 0.33f;
            tax *= 0.67f;
        }
        v.money += tax + trade;
        const float pay = 0.1f * float(soldiers[v.id]); // army pay
        if (v.money >= pay) v.money -= pay;
        else { // unpaid soldiers grumble
            v.money = 0.f;
            for (Creature& c : cr)
                if (!c.dead && c.village == v.id && c.job == J_SOLDIER) bump(c, -4);
        }
        v.money = std::min(v.money, 400.f);
        if (Creature* t = thief[v.id]) { // a hungry villager helps themselves to the stores
            stealFrom(*t, v, 3.f, 1.f);
            bump(*t, -5);
        }
    }
}

// ---- powers --------------------------------------------------------------------------------------------------------------------------------

void World::powersW3Reforge(int cx, int cy, int r, int rolls) {
    const bool divine = rolls >= 30;
    for (auto& c : cr) {
        if (c.dead || !isFolk(c.kind) || std::hypot(c.x - float(cx), c.y - float(cy)) > float(r) + 1.f) continue;
        uint8_t best = 0;
        for (int i = 0; i < rolls; ++i) {
            const float roll = rng.uniform();
            best = std::max<uint8_t>(best, roll < 0.02f ? uint8_t(Q_LEGEND) : roll < 0.1f ? uint8_t(Q_EPIC) : roll < 0.3f ? uint8_t(Q_RARE) : roll < 0.6f ? uint8_t(Q_FINE) : uint8_t(Q_COMMON));
        }
        for (int s : {int(SL_WEAPON), int(SL_ARMOR)}) {
            if (!itemOf(c, s)) continue;
            qualRef(c, s) = best, c.wear[s] = 0;
            if (divine) seedRef(c, s) = uint16_t(seedRef(c, s) & 0x7FFF); // a divine hand lifts any curse
        }
        addFx(FX_SPARK, c.x, c.y, 0.8f);
    }
    addFx(FX_SIGIL, float(cx), float(cy), float(r));
}

} // namespace dm
