// Worker 3's self-tests (coins, materials, item modifiers and the curse, reforging, thieves): return false (after printing why) on failure.
#include <cstdio>

#include "sim/PowersW3.hpp"
#include "sim/World.hpp"

namespace dm {

bool selftestW3() {
    int bad = 0;
#define W3CHECK(x) do { if (!(x)) { std::printf("selftestW3 FAILED: %s (line %d)\n", #x, __LINE__); ++bad; } } while (0)
    // seeds: the top four bits are never random, one in fifty is cursed, legends never
    {
        World w;
        w.generate(64, 64, 3, false);
        int cursed = 0, legendCursed = 0, stray = 0;
        for (int i = 0; i < 5000; ++i) {
            const uint16_t s = w.itemSeed(Q_RARE);
            cursed += itemCursed(s), stray += itemMat(s) != 0 || (s & 0x7000) != 0;
            legendCursed += itemCursed(w.itemSeed(Q_LEGEND));
            w.tick += 1;
        }
        W3CHECK(stray == 0 && legendCursed == 0 && cursed > 50 && cursed < 160);
        W3CHECK(itemModOf(SL_WEAPON, Q_LEGEND, 5) == IM_ETERNAL && itemModOf(SL_WEAPON, Q_FINE, 5) == IM_NONE);
        int mods[IM_COUNT] = {};
        for (int s = 0; s < 4096; ++s) ++mods[itemModOf(SL_WEAPON, Q_EPIC, uint16_t(s))];
        W3CHECK(mods[IM_FLAME] && mods[IM_ICE] && mods[IM_SLOW] && mods[IM_STUN] && mods[IM_ETERNAL] && mods[IM_NONE] > 1500);
        W3CHECK(itemModOf(SL_RING, Q_EPIC, 3) != IM_FLAME);
        const uint16_t cs = seedWith(7, MT_BONE, true);
        W3CHECK(itemCursed(cs) && itemMat(cs) == MT_BONE && itemTags(SL_WEAPON, Q_COMMON, cs) == " [bone, cursed]" && itemTags(SL_WEAPON, Q_COMMON, 7).empty());
        W3CHECK(gearLabel(SL_WEAPON, 1, Q_COMMON, cs).find("[bone, cursed]") != std::string::npos && gearLabel(SL_RING, 5, Q_COMMON, seedWith(7, MT_GEM, false)).find("gem-set") != std::string::npos);
    }
    // a village: taxes, thieves, materials, curses, reforging
    World w;
    w.generate(64, 64, 9, false);
    w.rules.storms = w.rules.ages = w.rules.events = false;
    w.paint(32, 32, 20, T_GRASS);
    for (int i = 0; i < 8; ++i) w.spawn(K_HUMAN, 30.f + i % 3, 31.f + i / 3);
    for (int i = 0; i < 4000 && w.villages.empty(); ++i) w.step();
    if (w.villages.empty()) { std::printf("selftestW3 FAILED: no village founded\n"); return false; }
    Village& v = w.villages[0];
    Kingdom& k = w.kingdoms[v.kingdom - 1];
    W3CHECK(v.money > 0.f);
    float gain[3] = {};
    for (int t = 0; t < 3; ++t) { // low, normal and high tax: the more the realm takes, the more it collects
        k.tax = uint8_t(t), v.money = 0.f;
        w.econYear();
        gain[t] = v.money;
    }
    W3CHECK(gain[0] > 0.f && gain[0] < gain[1] && gain[1] < gain[2]);
    int paid = 0;
    for (auto& c : w.cr) paid += c.st[ST_PAIDTAX] > 0;
    W3CHECK(paid > 0);
    Creature* p = nullptr;
    for (auto& c : w.cr)
        if (!c.dead && c.village == v.id && c.age >= w.kinds[c.kind].adultAge) { p = &c; break; }
    if (!p) { std::printf("selftestW3 FAILED: no adult\n"); return false; }
    p->st[ST_PAIDTAX] = 100, p->weapon = 1, p->wq = Q_COMMON, p->wseed = 5, p->armor = 0;
    k.tax = 1;
    W3CHECK(w.econMood(*p) == -5.f);
    k.tax = 2;
    W3CHECK(w.econMood(*p) == -10.f);
    p->st[ST_PAIDTAX] = 0, p->wseed = 5 | 0x8000;
    W3CHECK(w.econMood(*p) == -10.f && w.econDmgMul(*p) > 1.24f);
    // a curse cannot be dropped: it goes with its bearer
    {
        const size_t loot = w.gs.loot.size();
        w.gearOnDeath(*p);
        W3CHECK(w.gs.loot.size() == loot);
    }
    // thieves: the theft, the flight, the chronicle line
    {
        v.money = 20.f;
        const float food = v.food;
        w.stealFrom(*p, v, 3.f, 1.f);
        W3CHECK(v.money == 17.f && v.food <= food && p->st[ST_SUSPICIOUS] > 0);
        const size_t lines = w.log.size();
        p->dead = true;
        w.econKill(*p);
        W3CHECK(w.log.size() == lines + 1 && w.log.back().text.find("suspected thief") != std::string::npos);
    }
    // materials from the dead, gems and coin
    {
        const float scales = v.mat[MT_SCALES - 1], leather = v.mat[MT_LEATHER - 1];
        Creature d{};
        d.kind = K_DRAGON, d.x = float(v.x), d.y = float(v.y), d.dead = true;
        w.econKill(d);
        W3CHECK(v.mat[MT_SCALES - 1] > scales);
        d.kind = K_DEER;
        w.econKill(d);
        W3CHECK(v.mat[MT_LEATHER - 1] > leather);
    }
    // armour made of scales guards better and shrugs off fire; a gem ring is stronger
    {
        Creature a{};
        a.kind = K_HUMAN, a.armor = 3, a.aq = Q_FINE, a.aseed = 9;
        const float plain = w.guardOf(a);
        a.aseed = seedWith(9, MT_SCALES, false);
        W3CHECK(w.guardOf(a) > plain && w.gearMod(a, GF_RESBURN) > 0.4f);
        a.aseed = seedWith(9, MT_LEATHER, false);
        W3CHECK(w.gearMod(a, GF_SPEED) > 0.03f);
        a.gear[2] = 2, a.gq[2] = Q_FINE, a.gseed[2] = 9;
        const float ring = w.gearMod(a, GF_CRIT);
        a.gseed[2] = seedWith(9, MT_GEM, false);
        W3CHECK(w.gearMod(a, GF_CRIT) > ring * 1.2f);
    }
    // Eternal and legendary items never wear; weapon modifiers act on a struck foe
    {
        Creature a{}, b{};
        a.kind = b.kind = K_HUMAN, a.weapon = 1, a.wq = Q_EPIC;
        uint16_t flame = 0, eternal = 0;
        for (uint16_t s = 1; s < 4096 && !(flame && eternal); ++s) {
            if (!flame && itemModOf(SL_WEAPON, Q_EPIC, s) == IM_FLAME) flame = s;
            if (!eternal && itemModOf(SL_WEAPON, Q_EPIC, s) == IM_ETERNAL) eternal = s;
        }
        W3CHECK(flame && eternal);
        a.wseed = eternal;
        w.wearItem(a, SL_WEAPON, 100);
        W3CHECK(a.weapon == 1 && a.wear[SL_WEAPON] == 0);
        a.wseed = flame;
        for (int i = 0; i < 200; ++i) w.modStrike(a, b);
        W3CHECK(b.st[ST_BURN] > 0);
        a.wq = Q_COMMON;
        w.wearItem(a, SL_WEAPON, 100);
        W3CHECK(a.weapon == 0); // an ordinary blade wears out
    }
    // powers: Divine reforge lifts a curse and lifts the quality; Mint fills treasuries; Thieves turns folk suspicious
    {
        Creature* q = nullptr;
        for (auto& c : w.cr)
            if (!c.dead && isFolk(c.kind) && &c != p) { q = &c; break; }
        if (!q) { std::printf("selftestW3 FAILED: no second person\n"); return false; }
        q->weapon = 1, q->wq = Q_COMMON, q->wseed = 0x8000 | 11, q->armor = 0;
        w.power(P_DIVINEREFORGE, int(q->x), int(q->y), 1);
        W3CHECK(!itemCursed(q->wseed) && q->wq >= Q_RARE);
        q->wq = Q_COMMON;
        w.power(P_TRANSMUTE, int(q->x), int(q->y), 1);
        W3CHECK(q->wq >= Q_COMMON && q->wq < Q_COUNT);
        v.money = 0.f;
        w.power(P_MINT, v.x, v.y, 2);
        W3CHECK(v.money >= 60.f);
        p->st[ST_SUSPICIOUS] = 0, p->dead = false, p->village = v.id, p->age = 30.f, v.money = 20.f;
        w.power(P_THIEVES, int(p->x), int(p->y), 1);
        W3CHECK(p->st[ST_SUSPICIOUS] > 0 && v.money < 20.f);
    }
    W3CHECK(w.gearValid());
#undef W3CHECK
    if (bad) std::printf("selftestW3: %d checks failed\n", bad);
    return bad == 0;
}

} // namespace dm
