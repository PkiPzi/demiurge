// Clan justice and ascension (wiki, Clans): a Deathbound clan's chief kills kin who side with an enemy kingdom, a Blood Pact clan banishes them; and a great
// ruler may perform the Rite of Ascension.
#include <algorithm>
#include <cmath>
#include <unordered_map>

#include "sim/World.hpp"

namespace dm {

void World::clanJudge() { // each year
    std::unordered_map<uint32_t, Creature*> byId;
    for (Creature& c : cr) if (!c.dead && isFolk(c.kind)) byId[c.id] = &c;
    int events = 0;
    for (size_t fi = 0; fi < families.size() && events < 3; ++fi) {
        const Family& f = families[fi];
        if (!(f.traits & (1u << KI_DEATHBOUND | 1u << KI_BLOODPACT)) || !f.chief) continue;
        const auto it = byId.find(f.chief);
        if (it == byId.end()) continue;
        Creature& chief = *it->second;
        const uint16_t ck = kingdomOf(chief);
        if (!ck) continue;
        for (Creature& c : cr) {
            if (c.dead || !isFolk(c.kind) || c.fam != fi + 1 || c.id == chief.id) continue;
            const uint16_t kk = kingdomOf(c);
            if (!kk || kk == ck || !atWar(ck, kk)) continue;
            if (f.traits & (1u << KI_DEATHBOUND)) c.hp = -1, c.dead = true, addLog(nameOf(chief) + " of House " + f.name + " judged " + nameOf(c) + " a traitor: the Deathbound clan keeps its word", c.x, c.y);
            else c.fam = 0, addLog(nameOf(c) + " was banished from House " + f.name + " by the Blood Pact", c.x, c.y);
            if (++events >= 3) break;
        }
    }
    for (Kingdom& k : kingdoms) { // a ruler decides the taxes and tribute by their way; a king gains experience for every year on the throne (wiki: +20 a year)
        if (!k.alive) continue;
        k.tax = uint8_t(k.persona == 2 ? 2 : k.persona == 1 ? 0 : !k.wars.empty() ? 2 : 1);
        k.tribute = uint8_t(k.persona == 2 || k.persona == 4 ? 2 : k.persona == 1 ? 0 : 1);
        if (const auto it = byId.find(k.king); it != byId.end())
            it->second->dip = uint8_t(std::min(100, it->second->dip + 1)), it->second->steward = uint8_t(std::min(100, it->second->steward + 1)), k.dip = it->second->dip;
    }
    giftStep();
    for (Kingdom& k : kingdoms) { // the Rite of Ascension: a great, warlike ruler of a big realm becomes something more
        if (!k.alive || !k.king || k.pop < 150 || !(k.persona == 2 || k.persona == 4) || !rng.chance(0.006f)) continue;
        const auto it = byId.find(k.king);
        if (it == byId.end() || it->second->relic) continue;
        Creature& c = *it->second;
        c.traits |= TR_GIANT | TR_HEROIC, c.hp = maxHp(c), c.warfare = 100, c.st[ST_ENCHANT] = 60000, c.st[ST_INSPIRED] = 60000;
        relics.push_back("Crown of Ascension"), c.relic = uint16_t(relics.size());
        addLog(k.kingName + " of " + k.name + " performed the Rite of Ascension and rose above mortals", c.x, c.y);
        addFx(FX_BLAST, c.x, c.y, 3.f);
    }
}

} // namespace dm
