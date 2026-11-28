// Worker 5: war powers 245-249: Raise levy, Send spy, Call ceasefire, Land host, Rally host (the logic lives in WarW5.cpp and Navy.cpp).
#include <algorithm>

#include "sim/World.hpp"

namespace dm {

const char* const kPowerNamesW5[5] = {"levy", "sendspy", "ceasefire", "landhost", "rally"};

constexpr Power P_LEVY = Power(245), P_SENDSPY = Power(246), P_CEASEFIRE = Power(247), P_LANDHOST = Power(248), P_RALLY = Power(249);

void World::powersW5(Power p, int cx, int cy, int r) {
    (void)r;
    const uint16_t vid = own[size_t(idx(cx, cy))];
    Village* v = vid ? village(vid) : nullptr; // the village whose land was clicked
    if (!v || v->planned) return;
    Kingdom& k = kingdoms[v->kingdom - 1];
    if (ex.policy.size() <= kingdoms.size()) ex.policy.resize(kingdoms.size() + 1, 0);
    if (ex.vs.size() <= villages.size()) ex.vs.resize(villages.size() + 1);
    switch (p) {
        case P_LEVY: { // the call to arms goes one step up: volunteers, levy, total war; every village may hire at once
            uint8_t& pol = ex.policy[k.id];
            pol = uint8_t(std::min(2, pol + 1));
            for (Village& u : villages)
                if (u.alive && u.kingdom == k.id) ex.vs[u.id].hireAt = 0;
            addLog(std::string(k.kingName.empty() ? "The ruler" : k.kingName) + " of " + k.name + (pol == 2 ? " proclaimed total war" : " raised a levy"), float(v->x), float(v->y));
            break;
        }
        case P_SENDSPY:
            if (!sendSpy(k.id)) addLog(k.name + " has no enemy it can send a spy to", float(v->x), float(v->y));
            break;
        case P_CEASEFIRE: { // peace talks that end every war of the realm that is not forced by the gods
            int ended = 0;
            for (size_t i = k.wars.size(); i-- > 0;) {
                const uint16_t o = k.wars[i];
                if (forcedWar(k.id, o)) continue;
                setWar(k.id, o, false);
                addLog(k.name + " and " + kingdoms[o - 1].name + " called a ceasefire", float(v->x), float(v->y));
                ++ended;
            }
            if (!ended) addLog(k.name + " has no war that a ceasefire could end", float(v->x), float(v->y));
            break;
        }
        case P_LANDHOST: { // the village sends a host over the sea at the nearest enemy village it can reach by boat
            std::vector<std::pair<int, Village*>> foes;
            for (Village& u : villages)
                if (u.alive && !u.planned && atWar(v->kingdom, u.kingdom)) foes.push_back({(u.x - v->x) * (u.x - v->x) + (u.y - v->y) * (u.y - v->y), &u});
            std::sort(foes.begin(), foes.end(), [](auto& a, auto& b) { return a.first < b.first; });
            bool sent = false;
            for (size_t i = 0; i < foes.size() && i < 4 && !sent; ++i) sent = seaLanding(*v, *foes[i].second);
            if (!sent) addLog(v->name + " could not send a host over the sea", float(v->x), float(v->y));
            break;
        }
        case P_RALLY: // the realm's soldiers mend and take heart; a broken host is whole again
            for (Village& u : villages)
                if (u.alive && u.kingdom == k.id) ex.vs[u.id].morale = 100.f, ex.vs[u.id].routUntil = 0;
            for (Creature& c : cr)
                if (!c.dead && isFolk(c.kind) && c.job == J_SOLDIER && kingdomOf(c) == k.id) c.hp = maxHp(c), c.st[ST_INSPIRED] = std::max<uint16_t>(c.st[ST_INSPIRED], 400);
            addFx(FX_SPARK, float(cx), float(cy), 4.f);
            addLog("The host of " + k.name + " was rallied", float(v->x), float(v->y));
            break;
        default: break;
    }
}

} // namespace dm
