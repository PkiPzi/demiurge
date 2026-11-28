// Random world events (wiki, Disasters): now and then something rises, arrives or snaps. Each has a minimum world size and, for some, an age it likes.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::eventsStep() {
    if (!rules.events || tick % 128 != 64 || !rng.chance(0.04f)) return;
    int people = 0, towns = 0;
    std::vector<const Village*> homes;
    for (const Village& v : villages)
        if (v.alive && !v.planned) people += v.pop, ++towns, homes.push_back(&v);
    if (homes.empty() || people < 60) return;
    const Village& v = *homes[size_t(rng.below(int(homes.size())))];
    const uint8_t age = ex.worldAge;
    auto ring = [&](float dmin, float dmax, Kind k, int n, float cx, float cy) { // n creatures in a ring round (cx, cy)
        int placed = 0;
        for (int t = 0; t < n * 12 && placed < n; ++t) {
            const float a = rng.range(0.f, 6.2831853f), d = rng.range(dmin, dmax);
            if (spawn(k, cx + std::cos(a) * d, cy + std::sin(a) * d)) ++placed;
        }
        return placed;
    };
    const float vx = float(v.x), vy = float(v.y);
    switch (rng.below(12)) {
        case 0: // ash bandits: a gang hidden in the ash fall
            if (age != AG_ASH && !rng.chance(0.25f)) return;
            if (towns >= 2 && ring(14.f, 24.f, K_BANDITLORD, 1, vx, vy)) addLog("Hidden behind the acrid fog, bandits came for " + v.name, vx, vy);
            break;
        case 1: // a dragon from far lands, drawn by the smell of civilisation
            if (people < 300) return;
            if (ring(24.f, 34.f, K_DRAGON, 1, vx, vy)) addLog("The scent of civilisation drew a dragon from distant lands to " + v.name, vx, vy);
            break;
        case 2: // a wild mage
            if (ring(18.f, 30.f, K_EVILMAGE, 1, vx, vy)) addLog("A wild mage appeared to bring chaos near " + v.name, vx, vy);
            break;
        case 3: // an underground necromancer with his legion
            if (towns < 2) return;
            if (ring(0.5f, 2.f, K_NECROMANCER, 1, vx, vy)) ring(1.f, 5.f, K_UNDEAD, 10, vx, vy), addLog("A necromancer and his undead legion climbed out of a mine in " + v.name, vx, vy);
            break;
        case 4: // sudden snowmen: the snow grew tired of being walked on
            if (age != AG_DESPAIR && !rng.chance(0.2f)) return;
            if (ring(10.f, 20.f, K_SNOWMAN, 12 + rng.below(10), vx, vy)) addLog("The snow came to life near " + v.name, vx, vy);
            break;
        case 5: // alien invasion
            if (people < 400) return;
            if (ring(20.f, 34.f, K_UFO, 3 + rng.below(4), vx, vy)) addLog("Something is flashing in the skies over " + v.name, vx, vy);
            break;
        case 6: // hellspawn: fire elementals and spectres from another realm
            if (age != AG_CHAOS && !rng.chance(0.3f)) return;
            if (ring(14.f, 26.f, K_FIREEL, 2 + rng.below(3), vx, vy)) ring(14.f, 26.f, K_SPECTRE, 2, vx, vy), addLog("Demons from another realm invaded the land near " + v.name, vx, vy);
            break;
        case 7: // moon horrors
            if (age != AG_MOON) return;
            if (ring(8.f, 22.f, K_MUTANT, 6 + rng.below(6), vx, vy)) addLog("The moonlight woke horrors of the flesh near " + v.name, vx, vy);
            break;
        case 8: { // mad thoughts: the people of a village fall into madness
            int n = 0;
            for (Creature& c : cr)
                if (!c.dead && c.village == v.id && isFolk(c.kind) && rng.chance(0.2f)) c.mad = 900, c.st[ST_CONFUSED] = 300, ++n;
            if (n) addLog("Thoughts of living in a box drove " + std::to_string(n) + " people of " + v.name + " mad", vx, vy);
            break;
        }
        case 9: { // a tower or mound rises in the wild, far from any village
            const int type = age == AG_DESPAIR ? B_SP_ICE - B_SP0 : age == AG_CHAOS ? B_SP_FLAME - B_SP0 : age == AG_WONDERS || age == AG_HOPE ? B_SP_ANGLE - B_SP0 : rng.below(6);
            for (int t = 0; t < 40; ++t) {
                const int x = rng.below(W), y = rng.below(H);
                bool far = true;
                for (const Village* h : homes) far &= std::hypot(float(h->x - x), float(h->y - y)) > 22.f;
                if (far && raiseSpawner(type, x, y)) { addLog(std::string("A ") + kSpawners[type].name + " rose in the wilds", float(x), float(y)); break; }
            }
            break;
        }
        case 10: { // a cult: one person is possessed and the village follows
            Creature* pick = nullptr;
            int seen = 0;
            for (Creature& c : cr) if (!c.dead && c.village == v.id && isFolk(c.kind) && c.age >= kinds[c.kind].adultAge && rng.below(++seen) == 0) pick = &c;
            if (pick && towns >= 2) power(P_POSSESS, int(pick->x), int(pick->y), 1);
            break;
        }
        default: // an unlucky meteorite finds a village
            if (towns < 3 || !rng.chance(0.3f)) return;
            power(P_METEOR, v.x + rng.below(7) - 3, v.y + rng.below(7) - 3, 2);
            addLog("With a screaming noise something fell from the sky onto " + v.name, vx, vy);
            break;
    }
}

} // namespace dm
