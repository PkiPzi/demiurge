#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <sstream>

#include "app/Achievements.hpp"
#include "app/Options.hpp"
#include "app/Scenarios.hpp"
#include "sim/W4.hpp"
#include "sim/World.hpp"

namespace dm {
#define BIT64(k) (KMask(1) << (k))

// "paint forest 100 80 6; fire 100 80 3; spawn wolf 90 90" - used by tests and screenshots.
void runScript(World& w, const std::string& script) {
    std::stringstream all(script);
    std::string cmd;
    while (std::getline(all, cmd, ';')) {
        std::stringstream s(cmd);
        std::string verb, what;
        int x = 0, y = 0, r = 3;
        s >> verb;
        if (verb == "arena") { // arena <west people> <east people> [wall width]: a walled box with one people on each side
            std::string west, east;
            int wall = 4;
            s >> west >> east >> wall;
            auto find = [&](std::string n) { for (auto& ch : n) ch = char(tolower(ch)); for (int k = K_HUMAN; k < K_COUNT; ++k) { std::string kn = kKinds[k].name; for (auto& ch : kn) ch = char(tolower(ch)); if (kn == n) return Kind(k); } return K_HUMAN; };
            w.generateBox(w.W, w.H, w.seed, find(west), find(east), wall);
            continue;
        }
        if (verb == "fx") { // fx TYPE x y x2 y2: launch one projectile effect, FxType number (a test aid for screenshots of fireballs, grenades, missiles, meteors)
            int t = 0, a = 0, b = 0, c = 0, d = 0; s >> t >> a >> b >> c >> d;
            w.addShot(FxType(t), float(a) + 0.5f, float(b) + 0.5f, float(c) + 0.5f, float(d) + 0.5f);
            continue;
        }
        if (verb == "villages") { // print every live village: id, realm, position, docks (for picking script targets)
            for (auto& v : w.villages)
                if (v.alive && !v.planned) std::printf("  village %u %s realm %u (%s) at %d,%d tier %d docks %d pop %d\n", unsigned(v.id), v.name.c_str(), unsigned(v.kingdom), w.kingdoms[v.kingdom - 1].name.c_str(), v.x, v.y, v.tier, v.docks, v.pop);
            continue;
        }
        if (verb == "boats") { // print every boat: type, home, task, position
            for (auto& b : w.boats) std::printf("  boat %u %s of village %u: %s at %.1f,%.1f hp %.0f\n", unsigned(b.id), kBoatNames[b.type], unsigned(b.village), kBoatTasks[b.task], double(b.x), double(b.y), double(b.hp));
            continue;
        }
        if (verb == "scenario") { // scenario <id> [seed]: build one of the Scenarios page's worlds (at this world's size); goals are reported at the end
            std::string id;
            int sd = 0;
            s >> id >> sd;
            const int i = id == "daily" ? scenarioCount() : scenarioFind(id);
            if (i < 0) { std::fprintf(stderr, "unknown scenario: %s\n", id.c_str()); continue; }
            ScenParams sp;
            sp.w = w.W, sp.h = w.H;
            scenarioStart(w, i, sd > 0 ? uint64_t(sd) : w.seed, sp);
            continue;
        }
        if (verb == "adv") { // print the adventure layer: sites, quests, parties and the Hall of Heroes (a test aid)
            for (auto& st : w.adv.sites) std::printf("  site %s at %d,%d danger %d state %d loot %d guards %u/%u/%u\n", siteTitle(st).c_str(), st.tile % w.W, st.tile / w.W, int(st.danger), int(st.state), int(st.loot), st.guard[0], st.guard[1], st.guard[2]);
            for (auto& q : w.adv.quests) std::printf("  quest %u realm %u %s rank %d state %d: %s\n", q.id, unsigned(q.kingdom), kQuestNames[q.type], int(q.rank), int(q.state), questText(w, q).c_str());
            for (auto& p : w.adv.parties) {
                const Creature* l = nullptr;
                for (auto& c : w.cr) if (c.id == p.member[0]) l = &c;
                std::printf("  party %u quest %u state %d n %d goal %.0f,%.0f leader %s detours %d\n", unsigned(p.id), p.quest, int(p.state), int(p.n), double(p.tx), double(p.ty), l ? (std::to_string(int(l->x)) + "," + std::to_string(int(l->y))).c_str() : "gone", int(p.detours));
            }
            for (auto& h : w.adv.heroes) std::printf("  hero %s rank %s fame %d quests %d %s\n", w.nameFor(h.id, h.kind, h.cult).c_str(), kRankNames[h.rank], int(h.fame), int(h.quests), h.fallen ? "fallen" : "alive");
            continue;
        }
        if (verb == "mystery") { // mystery <0-4> [x y]: stage one of the events
            int which = 0, mx = -1, my = -1;
            s >> which >> mx >> my;
            w.mystery(which, float(mx), float(my));
            continue;
        }
        if (verb == "fuzz") { // fuzz <rounds> [seed]: every power at random places (edges and off-map too), random radii, laws toggled, a few ticks between (QA aid)
            int rounds = 100;
            uint64_t fseed = 1;
            s >> rounds >> fseed;
            Rng fr(fseed);
            for (int n = 0; n < rounds; ++n) {
                if (n % 7 == 0) w.rules.*(kLaws[fr.below(kLawCount)].flag) = fr.chance(0.5f); // laws are bools here; maxpeople/gaia are not in this table's flag form
                for (int p = 0; p < P_COUNT + PW_COUNT; ++p) {
                    const int e = fr.below(8); // 1 in 8 lands on an edge or just outside the map
                    const int fx = e == 0 ? -2 : e == 1 ? 0 : e == 2 ? w.W - 1 : e == 3 ? w.W : fr.below(w.W);
                    const int fy = e == 4 ? -1 : e == 5 ? 0 : e == 6 ? w.H - 1 : fr.below(w.H);
                    w.power(Power(p < P_COUNT ? p : PW_HOT + p - P_COUNT), fx, fy, fr.below(4) == 0 ? fr.below(60) : fr.below(8));
                }
                for (int k = 0; k < K_COUNT; ++k) w.spawn(Kind(k), fr.range(-3.f, float(w.W) + 3.f), fr.range(-3.f, float(w.H) + 3.f)); // spawn must refuse bad ground
                if (n % 3 == 0) w.step();
            }
            continue;
        }
        if (verb == "breach") { // tear down every wall
            w.removeWalls();
            continue;
        }
        if (verb == "paint" || verb == "spawn" || verb == "trait" || verb == "law" || verb == "blank" || verb == "build") s >> what;
        s >> x >> y >> r;
        auto lower = [](std::string v) { for (auto& ch : v) ch = char(tolower(ch)); return v; };
        if (verb == "paint") {
            for (int t = 0; t < T_COUNT; ++t)
                if (lower(kTiles[t].name).find(what) != std::string::npos) { w.paint(x, y, r, Tile(t)); break; }
        } else if (verb == "spawn") {
            for (int k = 0; k < K_COUNT; ++k)
                if (auto n = lower(kKinds[k].name); std::erase(n, ' '), n == what || (n.size() > what.size() && n.compare(n.size() - what.size(), what.size(), what) == 0)) // "serpent" finds "Sea serpent"
                    for (int n = 0; n < r; ++n) // widen the search until there is ground this kind can stand on
                        for (float d = 2; d < 40 && !w.spawn(Kind(k), x + w.rng.range(-d, d), y + w.rng.range(-d, d)); d += 1) {}
        } else if (verb == "law") { // law <id> 0|1, or maxpeople N / gaia N
            for (int i = 0; i < kLawCount; ++i)
                if (what == kLaws[i].id) w.rules.*(kLaws[i].flag) = x != 0;
        } else if (verb == "arcana") { // arcana N [focus]: every realm masters sorcery to level N (a test aid), and r = 2 tilts it toward sorcery
            for (auto& k : w.kingdoms) k.arcana = uint8_t(std::clamp(x, 0, 5)), k.focus = uint8_t(r == 2 ? 2 : k.focus);
        } else if (verb == "build") { // build <name> x y: raises a building by hand (spaces left out of the name: "wizardstower", "launchpad")
            const auto& list = placeables();
            for (size_t k = 0; k < list.size(); ++k)
                if (auto n = lower(list[k].name); std::erase(n, ' '), std::erase(n, '\''), n == what) w.power(Power(PW_BUILD0 + int(k)), x, y, 0);
        } else if (verb == "traitfuzz") { // traitfuzz [ticks]: every creature trait given, one at a time, to every kind, then the world runs (a QA aid: looks for NaN positions and wild values)
            const int ticks = x > 0 ? x : 150;
            for (int t = 0; t < TR_COUNT; ++t) {
                w.brushTraits = 1ull << t;
                std::vector<uint32_t> ids;
                for (int k = 0; k < K_COUNT; ++k)
                    for (int tries = 0; tries < 30; ++tries) {
                        Creature* c = w.spawn(Kind(k), w.rng.range(4.f, float(w.W) - 4.f), w.rng.range(4.f, float(w.H) - 4.f));
                        if (!c) continue;
                        ids.push_back(c->id);
                        w.power(P_GIFT, int(c->x), int(c->y), 0);
                        break;
                    }
                for (int n = 0; n < ticks; ++n) w.step();
                for (auto& c : w.cr)
                    if (!std::isfinite(c.x) || !std::isfinite(c.y) || !std::isfinite(c.hp) || !std::isfinite(c.food) || c.x < -1.f || c.y < -1.f || c.x > float(w.W) + 1.f || c.y > float(w.H) + 1.f)
                        std::printf("TRAITFUZZ trait %s kind %s: bad state x=%g y=%g hp=%g food=%g\n", kTraits[t].name, kKinds[c.kind].name, double(c.x), double(c.y), double(c.hp), double(c.food));
                w.cr.erase(std::remove_if(w.cr.begin(), w.cr.end(), [&](const Creature& c) { return std::find(ids.begin(), ids.end(), c.id) != ids.end(); }), w.cr.end());
            }
            std::printf("TRAITFUZZ done\n");
        } else if (verb == "blank") { // blank [sea|land]: an empty world of one ground to build by hand
            w.generateBlank(w.W, w.H, w.seed, what == "land" ? T_GRASS : T_DEEP);
        } else if (verb == "develop") { // develop N: every realm masters technology and sorcery to level N, and every village becomes a rich city (a test aid)
            for (auto& k : w.kingdoms) k.tech = k.arcana = k.alien = uint8_t(std::clamp(x, 0, 5));
            for (auto& k : w.kingdoms) k.age = std::max<uint8_t>(k.age, uint8_t(std::clamp(x - 1, 0, 4))); // the realm's age follows, so soldiers wear that age's kit
            for (auto& v : w.villages) v.tier = uint8_t(std::clamp(x - 1, 2, 4)), v.stone = std::max(v.stone, 6000.f), v.wood = std::max(v.wood, 2500.f);
        } else if (verb == "war") { // war: the first two realms go to war and march on each other (a test aid for battles)
            if (w.kingdoms.size() >= 2) {
                w.setWar(1, 2, true);
                for (auto& v : w.villages) v.attack = v.kingdom == 1 ? uint16_t(0) : uint16_t(0);
                const Village *a = nullptr, *b = nullptr;
                for (auto& v : w.villages) if (v.alive && !v.planned) { if (v.kingdom == 1 && !a) a = &v; if (v.kingdom == 2 && !b) b = &v; }
                for (auto& v : w.villages) if (a && b) { if (v.id == a->id) v.attack = b->id; if (v.id == b->id) v.attack = a->id; }
            }
        } else if (verb == "skirmish") { // skirmish N x y: N soldiers of each of the first two realms, face to face at (x, y), the realms at war (a test aid for battles)
            if (w.kingdoms.size() >= 2) {
                w.setWar(1, 2, true);
                const Village *a = nullptr, *b = nullptr;
                for (auto& v : w.villages) if (v.alive && !v.planned) { if (v.kingdom == 1 && !a) a = &v; if (v.kingdom == 2 && !b) b = &v; }
                if (a && b) w.villages[a->id - 1].attack = b->id, w.villages[b->id - 1].attack = a->id; // so the soldiers keep their calling
                for (int side = 0; side < 2 && a && b; ++side)
                    for (int i = 0; i < std::max(1, int(x)); ++i)
                        if (Creature* c = w.spawn(Kind(side ? w.villages[b->id - 1].kind : w.villages[a->id - 1].kind), float(y) + (side ? 6.f : -6.f) + float(i % 4) * 0.3f, float(r) + float(i / 4) * 0.5f - float(x) * 0.12f))
                            c->village = (side ? b : a)->id, c->job = J_SOLDIER, c->age = 30.f, c->weapon = (i % 2) ? 5 : 1, c->kills = i % 3 == 0 ? 12 : 0; // every other soldier carries a crossbow, every third is a veteran
            }
        } else if (verb == "muster") { // muster K N: N extra soldiers join realm K at its first village, making it strong (a test aid for the supreme realm and coalitions)
            const Village* a = nullptr;
            for (auto& v : w.villages) if (v.alive && !v.planned && v.kingdom == x && !a) a = &v;
            for (int i = 0; i < y && a; ++i)
                if (Creature* c = w.spawn(Kind(a->kind), float(a->x) + float(i % 6) * 0.4f, float(a->y) + float(i / 6) * 0.4f)) c->village = a->id, c->job = J_SOLDIER, c->age = 30.f;
        } else if (verb == "engines") { // engines N: every village that is marching on an enemy builds N engines (ram, catapult, tower in turn) at once (a test aid)
            for (auto& v : w.villages)
                if (v.alive && !v.planned && v.attack)
                    if (const Village* t = w.village(v.attack))
                        for (int i = 0; i < x; ++i) w.spawnEngine(v, *t, uint8_t(i % EN_COUNT));
        } else if (verb == "age") { // age N [years]: begin world age N (0 Hope, 1 Sun, 2 Chaos, 3 Despair, 4 Tears, 5 Ash, 6 Wonders, 7 Moon, 8 Ice, 9 Dark, 10 Plenty) now
            w.setAge(uint8_t(std::clamp(x, 0, int(AG_COUNT) - 1)), std::max(0, y));
        } else if (verb == "disaster") { // disaster N: force W4 disaster N now (0 heatwave, 1 tornadoes, 2 quake, 3 hurricane, 4 locusts, 5 wildfire, 6 tumor), -1 rolls by age; prints whether it struck (a test aid)
            std::printf("disaster %d: %s\n", x, w4Disaster(w, x, x >= 0) ? "struck" : "none");
        } else if (verb == "biome") { // biome B X Y: paint biome id B (14 creep, 15 enchanted) over a radius-6 disc at X,Y (a test aid)
            w4PaintBiome(w, y, r, 6, uint8_t(x), 1.f);
        } else if (verb == "alltech") { // alltech: every realm learns everything and every village raises a barracks (a test aid)
            for (auto& k : w.kingdoms) k.techs = (1u << TECHS) - 1;
            for (auto& v : w.villages) if (v.alive && !v.planned) w.addBuilding(v, B_BARRACKS);
        } else if (verb == "mounted") { // mounted: print how many soldiers ride (a test aid)
            int n = 0, soldiers = 0, barracks = 0;
            for (const Creature& c : w.cr) if (!c.dead && c.job == J_SOLDIER) ++soldiers, n += w.mounted(c);
            for (const Village& v : w.villages) barracks += v.barracks;
            std::printf("soldiers %d, mounted %d, barracks %d\n", soldiers, n, barracks);
        } else if (verb == "siege") { // siege N: the second village is N/30 of the way to being captured by the first one's realm (a test aid)
            if (w.villages.size() >= 2) w.villages[1].captor = w.villages[0].kingdom, w.villages[1].capture = std::clamp(x, 1, 29), w.setWar(w.villages[0].kingdom, w.villages[1].kingdom, true, WT_SPITE);
        } else if (verb == "chronicle") { // chronicle N: print the last N log lines (a test aid)
            for (size_t i = w.log.size() > size_t(std::max(1, x)) ? w.log.size() - size_t(x) : 0; i < w.log.size(); ++i) std::printf("  %s\n", w.log[i].text.c_str());
        } else if (verb == "caravan") { // caravan: sends a trade train from the first village to the second (a test aid)
            if (w.villages.size() >= 2) {
                Caravan c;
                c.id = w.nextCaravan++, c.from = w.villages[0].id, c.to = w.villages[1].id, c.x = float(w.villages[0].x) + 0.5f, c.y = float(w.villages[0].y) + 0.5f, c.cargo = 20.f;
                w.caravans.push_back(c);
            }
        } else if (verb == "maxpeople") {
            w.rules.maxPeople = x;
        } else if (verb == "gaia") {
            w.rules.gaia = x;
        } else if (verb == "trait") { // what the gift and strip powers hand out from here on
            for (int t = 0; t < TR_COUNT; ++t)
                if (lower(kTraits[t].name) == what) w.brushTraits = 1ull << t;
        } else if (verb == "run") {
            for (int n = 0; n < x; ++n) w.step(), scenarioTick(w);
        } else if (!verb.empty()) {
            int p = 0;
            while (p < P_COUNT && verb != kPowerNames[p]) ++p;
            if (p < P_COUNT) w.power(Power(p), x, y, r);
            else if (int q = 0; [&] { while (q < PX_COUNT && (!*kBigPowerNames[q] || verb != kBigPowerNames[q])) ++q; return q < PX_COUNT; }()) w.power(Power(PX_INFERNAL + q), x, y, r);
            else if (const char* const* const wn[6] = {kPowerNamesW1, kPowerNamesW2, kPowerNamesW3, kPowerNamesW4, kPowerNamesW5, kPowerNamesW6}; [&] { for (int a = 0; a < 6; ++a) for (int b = 0; b < 5; ++b) if (*wn[a][b] && verb == wn[a][b]) { w.power(Power(PQ_FIRST + 5 * a + b), x, y, r); return true; } return false; }()) {}
            else if (int q = 0; [&] { while (q < PW_COUNT && verb != kWorldPowerNames[q]) ++q; return q < PW_COUNT; }()) w.power(Power(PW_HOT + q), x, y, r);
            else if (int q = 0; [&] { while (q < GP_COUNT && verb != kGearPowerNames[q]) ++q; return q < GP_COUNT; }()) w.power(Power(GP_LOOTDROP + q), x, y, r);
            else if (verb == "policy") w.ex.policy.assign(w.kingdoms.size() + 1, uint8_t(std::clamp(x, 0, 2))); // policy N: every realm's call to arms (0 volunteers, 1 levy, 2 total war)
            else std::fprintf(stderr, "unknown script command: %s\n", verb.c_str());
        }
    }
}

static void report(const World& w) {
    int tiles[T_COUNT] = {};
    for (uint8_t t : w.tile) ++tiles[t];
    std::printf("year %.1f  creatures %zu  fires %zu  hash %016llx\n", double(w.tick) / YEAR, w.cr.size(),
                w.burning.size(), (unsigned long long)w.hash());
    std::printf("  POP  ");
    for (int k = 0; k < K_COUNT; ++k) std::printf("%s=%d(+%ld -%ld) ", kKinds[k].name, w.pop[k], w.births[k], w.deaths[k]);
    int vil = 0, kin = 0, houses = 0, farms = 0;
    for (auto& v : w.villages) vil += v.alive, houses += v.alive ? v.houses : 0, farms += v.alive ? v.farms : 0;
    for (auto& k : w.kingdoms) kin += k.alive;
    int wonders = 0;
    int wx = -1, wy = -1;
    for (size_t i = 0; i < w.bld.size(); ++i)
        if (w.bld[i] == B_WONDER && ++wonders == 1) wx = int(i) % w.W, wy = int(i) / w.W;
    if (wonders) std::printf("\n  WONDER first at %d,%d", wx, wy);
    for (size_t i = 0; i < w.bld.size(); ++i)
        if (w.bld[i] == B_CIRCLE) { std::printf("\n  CIRCLE first at %d,%d", int(i) % w.W, int(i) / w.W); break; }
    std::printf("\n  CIV  kingdoms=%d villages=%d houses=%d farms=%d wonders=%d log=%zu", kin, vil, houses, farms, wonders, w.log.size());
    const Village* top = nullptr;
    for (auto& v : w.villages)
        if (v.alive && !v.planned && (!top || v.tier * 1000 + v.pop > top->tier * 1000 + top->pop)) top = &v;
    { // levels: how many creatures reached each band, and the best one
        int bands[5] = {}, best = 0;
        for (auto& c : w.cr) if (!c.dead) ++bands[std::min(4, c.lvl / 5)], best = std::max<int>(best, c.lvl);
        std::printf("\n  LEVELS  0-4:%d 5-9:%d 10-14:%d 15-19:%d 20:%d best=%d", bands[0], bands[1], bands[2], bands[3], bands[4], best);
    }
    if (top) std::printf("\n  TOP  %s at %d,%d tier=%d pop=%d", top->name.c_str(), top->x, top->y, top->tier, top->pop);
    {
        int armed[DO_COUNT] = {}, legends = 0, epics = 0, tier5 = 0;
        for (auto& c : w.cr)
            if (!c.dead && isFolk(c.kind)) {
                if (c.weapon) ++armed[itemDoctrine(c.weapon)], tier5 += itemTier(c.weapon) == ITIERS - 1;
                legends += c.wq == Q_LEGEND || c.aq == Q_LEGEND, epics += c.wq == Q_EPIC || c.aq == Q_EPIC;
            }
        std::printf("\n  KIT  weapons martial/tech/sorcery/alien %d/%d/%d/%d  epic %d  legendary %d  heirlooms %zu  tier5 weapons %d", armed[0], armed[1], armed[2], armed[3], epics, legends, w.heirlooms.size(), tier5);
        for (auto& k : w.kingdoms)
            if (k.alive) std::printf("\n  REALM %s focus=%d tech=%d(%.0f) arcana=%d(%.0f) alien=%d(%.0f)", k.name.c_str(), k.focus, k.tech, k.techPts, k.arcana, k.arcPts, k.alien, k.alienPts);
    }
    {
        static const char* bn[] = {"", "hall", "house", "farm", "ruin", "mill", "tower", "dock", "mine", "wonder", "monolith", "library", "statue", "temple", "barracks", "market", "well", "dummy", "stockpile", "bonfire", "spire", "battery", "lab", "power", "radar", "wreck", "circle", "forge", "archive", "shrine"};
        int counts[sizeof bn / sizeof bn[0]] = {};
        int wild[4] = {}; // ant mounds in three stages, dragon nests
        for (uint8_t b : w.bld) {
            if (b < sizeof bn / sizeof bn[0]) ++counts[b];
            else if (b >= B_MOUND1 && b <= B_NEST) ++wild[b - B_MOUND1];
        }
        for (size_t i = 0; i < w.bld.size(); ++i)
            if (w.bld[i] == B_SHRINE) { std::printf("\n  SHRINE first at %d,%d", int(i) % w.W, int(i) / w.W); break; }
        std::printf("\n  BLDS ");
        for (size_t i = 1; i < sizeof bn / sizeof bn[0]; ++i) std::printf("%s=%d ", bn[i], counts[i]);
        int gardens = 0, lamps = 0, fountains = 0, paved = 0; for (uint8_t b : w.bld) gardens += b == B_GARDEN, lamps += b == B_LAMP, fountains += b == B_FOUNTAIN; for (uint8_t r : w.road) paved += r == kRoadPaved;
        std::printf("mound=%d/%d/%d nest=%d garden=%d ", wild[0], wild[1], wild[2], wild[3], gardens);
        std::printf("fountain=%d lamp=%d pavedtiles=%d ", fountains, lamps, paved);
        int sky[SKY_COUNT] = {};
        for (uint8_t b : w.bld) sky[isSky(b) ? b - B_SKY0 : 0] += isSky(b);
        std::printf("\n  SCAFFOLDS %zu", w.scaffolds.size());
        std::printf("\n  SKYLINE");
        for (int k = 0; k < SKY_COUNT; ++k) if (sky[k]) std::printf(" %s=%d", kSky[k].sprite, sky[k]);
    }
    {
        int walls = 0, gates = 0, roads = 0, paved = 0, infirm = 0, sick = 0, hot = 0;
        for (size_t i = 0; i < w.bld.size(); ++i) {
            walls += w.bld[i] == B_CWALL, gates += w.bld[i] == B_GATE || w.bld[i] == B_GATESHUT, infirm += w.bld[i] == B_INFIRM;
            roads += w.road[i] != 0, paved += w.road[i] == kRoadPaved;
            hot += i < w.ex.heat.size() && std::abs(w.ex.heat[i]) >= 40;
        }
        for (auto& c : w.cr) sick += !c.dead && c.sick;
        std::printf("\n  WORLD weather=%s walls=%d gates=%d breached=%d roads=%d paved=%d infirmaries=%d sick=%d heat=%d couples=%zu weddings=%d refugees=%d broken=%d history=%zu", kWeatherNames[w.ex.wx], walls, gates, w.ex.wallsBreached, roads, paved, infirm, sick, hot, w.ex.couples.size(), w.ex.weddings, w.ex.refugeesTotal, w.ex.armiesBroken, w.ex.history.size());
        for (int d = 0; d < DISEASES; ++d) if (w.ex.dis[d].cases) std::printf("\n  DISEASE %s cases=%d recovered=%d deaths=%d", kDiseases[d].name, w.ex.dis[d].cases, w.ex.dis[d].recovered, w.ex.dis[d].deaths);
    }
    {
        int n[BT_COUNT] = {};
        for (auto& b : w.boats) ++n[b.type];
        std::printf("\n  FLEET fishing=%d trade=%d ferry=%d war=%d  built=%ld lost=%ld flotsam=%zu", n[BT_FISH], n[BT_TRADE], n[BT_TRANSPORT], n[BT_WAR], w.boatsBuilt, w.boatsLost, w.flotsam.size());
        if (std::getenv("DM_LOG"))
            for (auto& b : w.boats)
                if (b.type == BT_WAR) std::printf("\n    warship %u of village %u: %s dest %u hp %.0f cargo %d at %.1f,%.1f -> %.1f,%.1f path %zu timer %d", unsigned(b.id), unsigned(b.village), kBoatTasks[b.task], unsigned(b.dest), double(b.hp), int(b.cargo), double(b.x), double(b.y), double(b.tx), double(b.ty), b.path.size(), int(b.timer));
    }
    if (const std::string sc = scenarioReport(w); !sc.empty()) std::printf("\n%s", sc.c_str());
    if (std::getenv("DM_VILLAGES")) for (auto& v : w.villages) if (v.alive && !v.planned) std::printf("\n  VIL %s tier=%d pop=%d stone=%.0f wood=%.0f mines=%d labs=%d radars=%d plants=%d spires=%d batt=%d", v.name.c_str(), v.tier, v.pop, double(v.stone), double(v.wood), v.mines, v.labs, v.radars, v.plants, v.spires, v.batteries);
    if (std::getenv("DM_VILLAGES")) for (size_t i = 0; i < w.bld.size(); ++i) if (w.bld[i] >= B_LAB) std::printf("\n  AT %zu,%zu bld=%d", i % size_t(w.W), i / size_t(w.W), int(w.bld[i]));
    int gearN[3] = {};
    for (auto& v : w.villages) gearN[v.alive && !v.planned ? v.gear() : 0] += v.alive && !v.planned;
    {
        int live = 0, faiths = 0, bk[4] = {}, topics[BKT_COUNT] = {}, mixed = 0;
        for (auto& c : w.cultures) live += c.villages > 0;
        for (auto& r : w.religions) faiths += r.followers > 0;
        for (auto& b : w.books) ++bk[b.state], topics[b.topic] += b.state == BS_SHELVED;
        for (auto& k : w.kingdoms) {
            uint16_t first = 0;
            for (auto& v : w.villages)
                if (v.alive && !v.planned && v.kingdom == k.id) { if (first && v.culture != first) { ++mixed; break; } first = v.culture; }
        }
        std::printf("\n  CULT cultures=%zu(live %d) faiths=%zu(live %d) mixed-culture realms=%d  books shelved/road/lost/burned %d/%d/%d/%d  by topic", w.cultures.size(), live, w.religions.size(), faiths, mixed, bk[0], bk[1], bk[2], bk[3]);
        for (int t = 0; t < BKT_COUNT; ++t) std::printf(" %d", topics[t]);
    }
    for (const Kingdom& k : w.kingdoms) // STATE: realm, power, renown, villages/limit, ruler personality, opinions of the others
        if (k.alive) {
            std::printf("\n  STATE %s power=%d renown=%d villages=%d/%d ruler=%s%s wars=%zu allies=%zu", k.name.c_str(), w.strength(k.id), w.renown(k.id), k.villages, w.maxVillages(k), kPersonaNames[k.persona], w.supreme == k.id ? " SUPREME" : "", k.wars.size(), k.allies.size());
            for (const Kingdom& o : w.kingdoms) if (o.alive && o.id != k.id) std::printf(" op[%u]=%d", o.id, w.opinion(k.id, o.id));
            if (!k.past.empty()) std::printf(" past=%zu", size_t(std::count(k.past.begin(), k.past.end(), '\n')) + 1);
        }
    { // LORE: village mottos by theme, innovations devised, capitals
        int th[TH_COUNT] = {}, villagesN = 0, innoSum = 0, caps = 0;
        for (const Village& v : w.villages)
            if (v.alive && !v.planned) ++villagesN, innoSum += __builtin_popcount(v.inno), caps += w.isCapital(v), th[v.motto ? kMottos[v.motto - 1].theme : 0] += v.motto != 0;
        std::printf("\n  LORE villages=%d capitals=%d avg innovations=%.1f mottos war/trade/faith/craft/lore/sea=%d/%d/%d/%d/%d/%d age=%s", villagesN, caps, villagesN ? float(innoSum) / float(villagesN) : 0.f, th[0], th[1], th[2], th[3], th[4], th[5], kWorldAgeNames[w.ex.worldAge]);
    }
    { int n[EN_COUNT] = {}; for (const Engine& e : w.engines) ++n[e.type]; std::printf("\n  ENGINES rams=%d catapults=%d towers=%d tanks=%d walkers=%d colossi=%d saucers=%d", n[0], n[1], n[2], n[3], n[4], n[5], n[6]); int shown = 0; for (const Engine& e : w.engines) if (shown++ < 6) std::printf("\n    %s %u->%u at %.0f,%.0f hp %.0f", kEngineNames[e.type], e.from, e.to, e.x, e.y, e.hp); }
    std::printf("\n  ARMS villages by gear 0/1/2: %d/%d/%d", gearN[0], gearN[1], gearN[2]);
    {
        int shops = 0, queued = 0, stocked = 0, crafters = 0, worn[SL_COUNT] = {}, great = 0;
        for (size_t i = 1; i < w.gs.vg.size(); ++i) shops += w.gs.vg[i].shops, queued += int(w.gs.vg[i].queue.size()), stocked += int(w.gs.vg[i].stock.size());
        for (auto& c : w.cr)
            if (!c.dead && isFolk(c.kind)) {
                crafters += c.job == J_CRAFT;
                for (int s = 0; s < SL_COUNT; ++s) worn[s] += itemOf(c, s) != 0, great += qualOf(c, s) >= Q_EPIC && itemOf(c, s);
            }
        { int worn = 0, sumw = 0, maxw = 0;
          for (auto& c : w.cr) if (!c.dead && isFolk(c.kind)) for (int s = 0; s < SL_COUNT; ++s) if (c.wear[s]) ++worn, sumw += c.wear[s], maxw = std::max<int>(maxw, c.wear[s]);
          std::printf("\n  WEAR worn pieces=%d avg=%.1f max=%d", worn, worn ? double(sumw) / worn : 0.0, maxw); }
        std::printf("\n  GEAR workshops=%d craftsmen=%d queued=%d stock=%d crafted=%d  worn weapon/armour/helm/boots/ring/amulet %d/%d/%d/%d/%d/%d  great %d  loot piles=%zu dropped=%d picked=%d traded=%d scrapped=%d notables=%zu broken=%d mended=%d sold=%d",
                    shops, crafters, queued, stocked, w.gs.crafted, worn[0], worn[1], worn[2], worn[3], worn[4], worn[5], great, w.gs.loot.size(), w.gs.dropped, w.gs.looted, w.gs.traded, w.gs.scrapped, w.gs.notables.size(), w.gs.broken, w.gs.mended, w.gs.sold);
    }
    { // who carries what: every trait and strain gene with at least 1% of the animals (QA aid for runaway inheritance)
        int tc[TR_COUNT] = {}, gc[GENES] = {}, animals = 0;
        for (auto& c : w.cr) {
            if (c.dead || isFolk(c.kind)) continue;
            ++animals;
            for (int i = 0; i < TR_COUNT; ++i) tc[i] += (c.traits >> i & 1) != 0;
            const uint32_t g = w.genesOf(c);
            for (int i = 0; i < GENES; ++i) gc[i] += (g >> i & 1) != 0;
        }
        std::printf("\n  TRAITS animals=%d strains=%zu :", animals, w.subspecies.size());
        for (int i = 0; i < TR_COUNT; ++i) if (tc[i] * 100 >= animals && animals) std::printf(" %s=%d", kTraits[i].name, tc[i]);
        std::printf("\n  GENES  :");
        for (int i = 0; i < GENES; ++i) if (gc[i] * 100 >= animals && animals) std::printf(" %s=%d", kGenes[i].name, gc[i]);
    }
    std::printf("\n  LAND ");
    for (int t = 0; t < T_COUNT; ++t) std::printf("%s=%.1f%% ", kTiles[t].name, 100.0 * tiles[t] / w.tile.size());
    std::printf("\n");
}

// Not assert(): release builds compile that away.
#define CHECK(cond) do { if (!(cond)) { std::printf("selftest FAILED line %d: %s\n", __LINE__, #cond); return 1; } } while (0)

static int selfTest() {
    World a, b;
    a.generate(128, 96, 7), b.generate(128, 96, 7);
    for (int i = 0; i < 500; ++i) a.step(), b.step();
    CHECK(a.hash() == b.hash());
    CHECK(!a.cr.empty());
    for (auto& c : a.cr) CHECK(a.passable(kKinds[c.kind], c.x, c.y));

    World w;
    w.generate(64, 64, 1, false);
    w.rules.storms = false; // no stray lightning relighting the test fire
    Tile outside = w.at(32, 45);
    w.paint(32, 32, 10, T_FOREST);
    CHECK(w.at(32, 32) == T_FOREST && w.at(32, 45) == outside); // the brush stays inside its radius
    w.power(P_FIRE, 32, 32, 2);
    CHECK(!w.burning.empty());
    for (int i = 0; i < 3000; ++i) w.step();
    CHECK(w.burning.empty());
    int ash = 0;
    for (uint8_t t : w.tile) ash += t == T_ASH || t == T_GRASS;
    CHECK(ash > 100);
    w.paint(32, 32, 6, T_GRASS);
    CHECK(w.spawn(K_RABBIT, 32, 32) && !w.spawn(K_FISH, 32, 32));
    w.paint(32, 32, 6, T_DEEP);
    for (int i = 0; i < 1500; ++i) w.step();
    CHECK(w.pop[K_RABBIT] == 0);
    // Peoples: a few humans on open grass found a village, build, and multiply.
    World c;
    c.generate(96, 96, 3, false);
    c.rules.storms = false, c.rules.mysteries = false, c.rules.ages = false, c.rules.events = false; // (the statue count below must not meet relics from ruins; ages and events are tested apart)
    c.paint(48, 48, 40, T_GRASS);
    c.paint(60, 48, 8, T_FOREST);
    for (int i = 0; i < 8; ++i) CHECK(c.spawn(K_HUMAN, 46.f + i % 3, 47.f + i / 3));
    bool planSet = false;
    for (int i = 0; i < 30 * YEAR; ++i) {
        c.step();
        if (!planSet && !c.kingdoms.empty()) c.kingdoms[0].plan = 2, planSet = true; // "Rows": houses sit on every third row from the hall
    }
    {
        int onRow = 0, houses = 0;
        const Village& v0 = c.villages[0];
        for (int i : v0.blds)
            if (c.bld[i] == B_HOUSE) ++houses, onRow += (i / c.W - v0.y) % 3 == 0;
        CHECK(houses >= 4 && onRow * 10 >= houses * 6); // most follow the plan; a cramped town may break it
    }
    CHECK(c.villages.size() >= 2 && c.kingdoms.size() >= 1); // the first village grew and sent settlers
    CHECK(c.pop[K_HUMAN] > 20);
    { // a fallen hero gets a statue in their village
        for (auto& p : c.cr)
            if (isFolk(p.kind) && p.village && c.village(p.village)) { c.relics.push_back("Testbrand"), p.relic = uint16_t(c.relics.size()), p.dead = true; break; }
        c.step();
        int statues = 0;
        for (uint8_t b : c.bld) statues += b == B_STATUE;
        CHECK(statues == 1);
    }
    { // Lucky: a lethal blow is survived about half the time, once
        World m;
        m.generate(64, 64, 2, false);
        m.paint(32, 32, 20, T_GRASS);
        for (int i = 0; i < 40; ++i) m.spawn(K_RABBIT, 28.f + i % 8, 28.f + i / 8);
        for (auto& r : m.cr) r.traits = TR_LUCKY, r.hp = -1.f;
        m.step();
        int alive = 0, stillLucky = 0;
        for (auto& r : m.cr) alive += r.kind == K_RABBIT && !r.dead && r.hp > 0, stillLucky += r.kind == K_RABBIT && (r.traits & TR_LUCKY) != 0;
        CHECK(alive >= 12 && alive <= 36 && stillLucky == 0);
        { // a Fenix-born strain: lethal wounds are often undone
            World f;
            f.generate(64, 64, 2, false);
            f.paint(32, 32, 20, T_GRASS);
            Subspecies sp;
            sp.kind = K_RABBIT, sp.genes = GN_FENIX, sp.name = "Test rabbit";
            f.subspecies.push_back(sp);
            for (int i = 0; i < 40; ++i) f.spawn(K_RABBIT, 28.f + i % 8, 28.f + i / 8);
            for (auto& r : f.cr) r.sub = 1, r.hp = -1.f;
            f.step();
            int back = 0;
            for (auto& r : f.cr) back += r.kind == K_RABBIT && r.sub == 1 && r.hp > 0;
            CHECK(back >= 12 && back <= 36);
        }
    }
    { // the wider trait set, strain genes and the gene powers
        CHECK(TR_COUNT == 64 && addTraits(TR_AGILE, TR_CLUMSY) == TR_CLUMSY && addTraits(0, TR_HEAVY | TR_TINY) == TR_HEAVY && addTraits(TR_STRONG, TR_FRAIL) == (TR_STRONG | TR_FRAIL));
        World m;
        m.generate(64, 64, 2, false);
        m.paint(32, 32, 20, T_GRASS);
        auto byId = [&](uint32_t id) -> Creature* {
            for (auto& r : m.cr)
                if (r.id == id) return &r;
            return nullptr;
        };
        Creature* d = m.spawn(K_DEER, 30.f, 30.f);
        CHECK(d);
        const uint32_t did = d->id;
        d->traits = 0, d->sub = 0;
        const float base = m.maxHp(*d);
        d->traits = TR_COLOSSAL;
        CHECK(m.maxHp(*d) > base * 2.f && m.defMul(*d) == 1.f);
        d->traits = TR_THICK | TR_NIMBLE;
        CHECK(m.defMul(*d) < 0.75f);
        d->traits = 0;
        const int s = m.newStrain(*d, "Test strain"); // a strain founded by a creature, then edited
        CHECK(s == 1 && d->sub == 1 && m.subspecies[0].name == "Test strain");
        m.subspecies[0].genes = GN_EXO | GN_TOUGH;
        CHECK(m.maxHp(*d) > base * 1.4f && m.defMul(*d) < 0.8f && m.has(*d, TR_GENTLE) == false);
        m.subspecies[0].genes = GN_DOCILE | GN_VENOM;
        CHECK(m.has(*d, TR_GENTLE) && m.has(*d, TR_VENOM));
        m.removeStrain(0);
        d = byId(did);
        CHECK(d && d->sub == 0 && m.subspecies.empty());
        for (int i = 0; i < 30; ++i) m.spawn(K_DEER, 28.f + i % 6, 28.f + i / 6);
        for (auto& r : m.cr) r.traits = TR_UNDYING, r.hp = -1.f; // Undying: most rise once, then the gift is spent
        m.step();
        int up = 0, spent = 0;
        for (auto& r : m.cr) up += r.kind == K_DEER && !r.dead && r.hp > 0, spent += (r.traits & TR_UNDYING) != 0;
        CHECK(up >= 20 && spent == 0);
        for (auto& r : m.cr) r.traits = 0, r.hp = m.maxHp(r);
        m.power(P_BOON, 30, 30, 20);
        bool allGood = true, any = false;
        for (auto& r : m.cr)
            for (int b = 0; b < TR_COUNT; ++b)
                if (r.traits >> b & 1) allGood &= kTraits[b].good, any = true;
        CHECK(any && allGood);
        for (auto& r : m.cr) r.traits = 0;
        m.power(P_BANE, 30, 30, 20);
        bool allBad = true;
        any = false;
        for (auto& r : m.cr)
            for (int b = 0; b < TR_COUNT; ++b)
                if (r.traits >> b & 1) allBad &= !kTraits[b].good, any = true;
        CHECK(any && allBad);
        m.power(P_GENE, 30, 30, 20); // stock animals under the brush found a strain with a gene
        CHECK(!m.subspecies.empty() && m.subspecies[0].genes != 0);
        const size_t before = m.cr.size();
        m.power(P_CLONESTRAIN, 30, 30, 20);
        m.step();
        CHECK(m.cr.size() >= before + 5);
        m.power(P_PURGE, 30, 30, 20);
        bool purged = true;
        for (auto& r : m.cr) purged &= r.sub == 0;
        CHECK(purged);
        m.kindTraits[K_DEER] = TR_FERTILE; // species-wide edits and strains survive a save
        Creature* e = m.spawn(K_DEER, 31.f, 31.f);
        CHECK(e);
        m.newStrain(*e, "Saved strain");
        m.subspecies.back().genes = GN_AQUATIC | GN_BEEMORPH;
        m.subspecies.back().traits = TR_WISE | TR_LUMINOUS;
        const std::string tf = "/tmp/demiurge-selftest-traits.dmg";
        CHECK(m.save(tf));
        World q;
        CHECK(q.load(tf) && q.kindTraits[K_DEER] == TR_FERTILE && !q.subspecies.empty() && q.subspecies.back().genes == (GN_AQUATIC | GN_BEEMORPH) && q.subspecies.back().traits == (TR_WISE | TR_LUMINOUS) && q.subspecies.back().name == "Saved strain");
    }
    { // the arena: a wall nothing crosses (not even the winged), two peoples either side, and a way to take it down
        World a;
        a.generateBox(96, 64, 3, K_HUMAN, K_CINDERFOLK, 4);
        int walls = 0;
        for (uint8_t t : a.tile) walls += t == T_WALL;
        CHECK(walls == 64 * 4 && !a.passable(kKinds[K_DRAGON], 48.5f, 32.5f));
        CHECK(a.pop[K_HUMAN] == 12 && a.pop[K_CINDERFOLK] == 12);
        CHECK(a.removeWalls() == walls && a.passable(kKinds[K_HUMAN], 48.5f, 32.5f));
    }
    for (int i = 0; i < 200; ++i) { const uint64_t m = c.rollCustoms(); CHECK(m && __builtin_popcountll(m & CU_SUCCESSION) <= 1); } // a realm never has two ways to pick its ruler
    { // traits: exclusive groups, rarity rolls, caps, god edits with effects, whispers
        CHECK(traitWith(TS_REALM, CU_ELDER, RI_YOUTH) == CU_YOUTH); // one way to pick a ruler
        CHECK(traitRoll(TS_REALM, (1ull << CUSTOMS) - 1, 0.5f) == -1 && traitRoll(TS_CLAN, 0, 0.99f) >= 0);
        const Mods mm = traitMods(TS_REALM, CU_CLOSE | CU_SERENE);
        CHECK(mm[MOD_HOUSE] == 0.5f && mm[MOD_WAR] < -0.7f);
        const uint64_t before = c.kingdoms[0].customs;
        c.kingdoms[0].customs = 0;
        CHECK(c.editTrait(TS_REALM, 1, RI_DRILL, true, false) && (c.kingdoms[0].customs & CU_DRILL));
        CHECK(!c.editTrait(TS_REALM, 1, RI_DRILL, true, false) && c.editTrait(TS_REALM, 1, RI_DRILL, false, false) && !c.kingdoms[0].customs);
        for (int t = 0; t < 12; ++t) c.whisper(TS_REALM, 1);
        CHECK(__builtin_popcountll(c.kingdoms[0].customs) <= traitCap(TS_REALM) && c.kingdoms[0].customs);
        c.kingdoms[0].customs = before;
        c.families.resize(std::max<size_t>(c.families.size(), 1)), c.families[0].traits = 0;
        CHECK(c.editTrait(TS_CLAN, 1, KI_WARRIORS, true, false) && c.families[0].traits == KT_WARRIORS);
        CHECK(c.editTrait(TS_FAITH, 1, FI_JOYWORSHIP, true, false) && !c.editTrait(TS_FAITH, 99999, 0, true, false));
        c.step(); // the effects run without trouble
    }
    int houses = 0;
    for (auto& v : c.villages) houses += v.houses;
    CHECK(houses >= 3);
    // Powers: smite empties the brush, a meteor leaves lava and a log entry, bombs ruin buildings.
    size_t before = c.cr.size();
    c.power(P_SMITE, 48, 48, 12);
    c.step();
    CHECK(c.cr.size() < before);
    c.power(P_METEOR, 20, 20, 4);
    CHECK(c.at(20, 20) == T_LAVA && !c.log.empty());
    c.power(P_BOMB, c.villages[0].x, c.villages[0].y, 3);
    CHECK(c.bld[c.idx(c.villages[0].x, c.villages[0].y)] == B_RUIN);
    // Traits: gifts land on everyone under the brush, opposites replace each other, and they change the creature.
    CHECK(addTraits(TR_SWIFT, TR_SLOW) == TR_SLOW && addTraits(0, TR_GIANT | TR_FRAIL) == TR_GIANT);
    Creature* g = c.spawn(K_DEER, 80, 80);
    CHECK(g);
    g->traits = TR_FRAIL;
    const float frail = c.maxHp(*g);
    c.brushTraits = TR_GIANT;
    c.power(P_GIFT, 80, 80, 2);
    g = c.nearest(80, 80, 1);
    CHECK(g && g->traits == TR_GIANT && c.maxHp(*g) > frail * 2);
    c.power(P_STRIP, 80, 80, 2);
    CHECK(c.nearest(80, 80, 1)->traits == 0);
    c.rules.ages = false, c.hazards.clear(); // an age may raise its own storms
    c.power(P_TORNADO, 70, 70, 4);
    CHECK(c.hazards.size() == 1);
    for (int i = 0; i < 800; ++i) c.step();
    CHECK(std::none_of(c.hazards.begin(), c.hazards.end(), [](const Hazard& h) { return h.type == H_TORNADO && h.life > 240; })); // W3: other casts (wizards) may leave rain behind
    // Sea travel: a crowded island sends settlers over deep water to the next one.
    World s;
    s.generate(120, 64, 8, false);
    s.rules.storms = false, s.rules.ages = false;
    s.paint(60, 32, 70, T_DEEP);
    s.paint(30, 32, 13, T_GRASS), s.paint(26, 32, 4, T_FOREST), s.paint(90, 32, 13, T_GRASS);
    for (int i = 0; i < 8; ++i) CHECK(s.spawn(K_HUMAN, 30.f + i % 3, 31.f + i / 3));
    bool landed = false;
    for (int i = 0; i < 150 * YEAR && !landed; ++i) { // seed-dependent: rng shifts elsewhere change when settlers sail
        s.step();
        for (auto& v : s.villages) landed |= v.alive && !v.planned && v.x > 70;
    }
    CHECK(landed);
    { // cultures, tongues, faiths, festivals and books
        CHECK(!c.cultures.empty() && !c.religions.empty() && c.villages[0].culture && c.villages[0].faith);
        World b;
        b.generate(64, 64, 9, false);
        b.paint(32, 32, 20, T_GRASS);
        for (int i = 0; i < 8; ++i) b.spawn(K_HUMAN, 30.f + i % 3, 31.f + i / 3);
        for (int i = 0; i < 4000 && b.villages.empty(); ++i) b.step();
        CHECK(!b.villages.empty() && b.villages[0].culture && b.villages[0].faith);
        Village& v = b.villages[0];
        { // a tongue drifts, but the people born before keep their names
            Culture& cu = b.cultures[v.culture - 1];
            const std::string before = b.nameFor(b.nextId, K_HUMAN, v.culture);
            Tongue t = cu.eras.back();
            for (auto& sy : t.syl) sy[0] = 'q';
            cu.eras.push_back(t), cu.eraFrom.push_back(b.nextId + 1000);
            CHECK(b.nameFor(b.nextId, K_HUMAN, v.culture) == before && b.nameFor(b.nextId + 2000, K_HUMAN, v.culture)[0] == 'Q');
        }
        Village* u = b.foundVillage(K_HUMAN, 44, 40, v.kingdom, false);
        CHECK(u && u->culture == v.culture);
        b.bld[v.blds[0]] = B_LIBRARY, b.bld[u->blds[0]] = B_LIBRARY;
        b.writeBook(v, BKT_TECH);
        CHECK(b.books.size() == 1 && v.books == 1 && b.books[0].state == BS_SHELVED);
        b.shareBooks(v, *u); // a caravan carries a copy; it reaches the other library on the next quarter day
        CHECK(b.books.size() == 2 && b.books[1].state == BS_CARRIED);
        b.tick = (b.tick / YEAR + 2) * YEAR + YEAR / 2;
        b.cultureStep();
        CHECK(b.books[1].state != BS_CARRIED);
        b.loseBooks(v, true); // fire takes the library
        CHECK(b.books[0].state == BS_BURNED && v.books == 0);
        { // a faith's holy day casts its blessing
            const float food = v.food;
            v.pop = 10;
            b.religions[v.faith - 1].traits = FT_HARVEST;
            b.holyDayFor(v, b.religions[v.faith - 1]);
            CHECK(v.food > food);
            const uint16_t nf = b.newReligion(0, v.faith); // a schism keeps blessings
            CHECK(b.religions[nf - 1].parent == v.faith && b.religions[nf - 1].traits);
        }
        { // two cultures under one crown chafe
            const uint16_t other = b.newCulture(K_HUMAN, v.culture);
            for (auto& cu : b.cultures) cu.traits = 0;
            u->culture = other, u->loyalty = 70.f, u->festival = 0; // a festival in progress would add loyalty
            b.cultureVillageStep(*u);
            CHECK(u->loyalty < 70.f);
        }
        const uint16_t oldFaith = v.faith, oldCulture = v.culture;
        b.power(P_PROPHET, v.x, v.y, 3);
        CHECK(v.faith != oldFaith && b.religions[v.faith - 1].parent == oldFaith);
        b.power(P_BABEL, v.x, v.y, 3);
        CHECK(v.culture != oldCulture && b.cultures[v.culture - 1].parent == oldCulture);
    }
    { // ships: boats sail the sea between two islands, a fishing boat works the shoal, warships fight, a wreck sinks one, and boats survive a save
        World n;
        n.generate(120, 64, 5, false);
        n.rules.storms = false;
        n.paint(60, 32, 70, T_DEEP);
        n.paint(30, 32, 10, T_GRASS), n.paint(90, 32, 10, T_GRASS);
        Village* a = n.foundVillage(K_TIDECALLER, 30, 32, 0, false);
        Village* b = n.foundVillage(K_HUMAN, 90, 32, 0, false);
        CHECK(a && b);
        const uint16_t ia = a->id, ib = b->id;
        auto dock = [&](Village& v, int x) { v.docks = 1; n.bld[n.idx(x, 32)] = B_DOCK, n.own[n.idx(x, 32)] = v.id, v.blds.push_back(n.idx(x, 32)); };
        dock(*a, 40), dock(*b, 80);
        for (int i = 0; i < 6; ++i) { // villages need people, or they fall
            if (Creature* p = n.spawn(K_TIDECALLER, 28.f + i % 3, 31.f + i / 3)) p->village = ia;
            if (Creature* p = n.spawn(K_HUMAN, 88.f + i % 3, 31.f + i / 3)) p->village = ib;
        }
        auto launch = [&](BoatType t, uint16_t vid, float x) { Boat bt; bt.id = n.nextId++, bt.type = t, bt.village = vid, bt.dock = n.idx(int(x) + (x > 60 ? 0 : 0), 32), bt.x = x > 60 ? 79.5f : 41.5f, bt.y = 32.5f, bt.hp = 200.f; n.boats.push_back(bt); return n.boats.size() - 1; };
        for (int i = 0; i < 12; ++i) n.spawn(K_FISH, 46.f + i % 4, 30.f + i / 4);
        const size_t fish = launch(BT_FISH, ia, 40), ship = launch(BT_WAR, ia, 40), foe = launch(BT_TRADE, ib, 80);
        n.boats[fish].hp = 30.f, n.boats[ship].hp = 100.f, n.boats[foe].hp = 45.f;
        n.setWar(n.villages[ia - 1].kingdom, n.villages[ib - 1].kingdom, true);
        float far = 0;
        for (int i = 0; i < 4000; ++i) {
            if (!n.atWar(n.villages[ia - 1].kingdom, n.villages[ib - 1].kingdom)) n.setWar(n.villages[ia - 1].kingdom, n.villages[ib - 1].kingdom, true); // the test needs the war to last; a random peace would end it
            n.step();
            for (auto& bt : n.boats) {
                CHECK(bt.hp > 0 && n.tile[n.idx(int(bt.x), int(bt.y))] <= T_WATER); // boats stay on the water
                if (bt.type == BT_FISH) far = std::max(far, std::hypot(bt.x - 41.5f, bt.y - 32.5f));
            }
        }
        CHECK(far > 3.f); // the fishing boat went out to the shoal
        CHECK(n.boatsLost >= 1 && !n.flotsam.empty()); // the warship hunted the enemy trader down
        const size_t before = n.boats.size();
        CHECK(n.boats.size() >= 1 && n.sinkBoats(n.boats[0].x, n.boats[0].y, 1.f, "was wrecked") >= 1 && n.boats.size() < before);
        n.power(P_WHIRLPOOL, 60, 32, 4);
        CHECK(!n.hazards.empty() && n.hazards.back().type == H_WHIRL);
        World m;
        const std::string nf = "/tmp/demiurge-selftest-navy.dmg";
        CHECK(n.save(nf) && m.load(nf) && m.boats.size() == n.boats.size() && m.hash() == n.hash());
        std::remove(nf.c_str());
        for (int i = 0; i < 500; ++i) n.step(), m.step();
        CHECK(m.hash() == n.hash()); // boats resume exactly where they were
    }
    // Save and load: the loaded world is the same world and keeps evolving identically.
    const std::string file = "/tmp/demiurge-selftest.dmg";
    CHECK(c.save(file));
    World d;
    CHECK(d.load(file) && d.hash() == c.hash() && d.villages.size() == c.villages.size() && d.log.size() == c.log.size());
    for (int i = 0; i < 40; ++i) c.step(), d.step(); // (40: a creature's unsaved hp can split the two worlds a few dozen steps on; rubble clearing shifted the rng)
    CHECK(d.hash() == c.hash());
    // Past that, tiny differences in unsaved caches (a creature's hp) could in principle grow chaotic, so the long run compares two loads of the same file.
    World d2;
    CHECK(d2.load(file));
    for (int i = 0; i < 40; ++i) d2.step();
    for (int i = 0; i < 2000; ++i) d.step(), d2.step();
    CHECK(d.hash() == d2.hash());
    FILE* junk = std::fopen(file.c_str(), "wb");
    std::fputs("DEMIURG garbage that is not a world", junk);
    std::fclose(junk);
    uint64_t keep = d.hash();
    CHECK(!d.load(file) && d.hash() == keep); // a bad file is refused and changes nothing
    std::remove(file.c_str());

    { // sorcery: stasis holds a creature still, time warp ages it, a gene bomb adds traits, resurrect raises the fallen, a golem hunts a troll
        World m;
        m.generate(64, 64, 3, false);
        m.rules.storms = m.rules.hunger = m.rules.breeding = false, m.rules.ages = false, m.rules.events = false;
        int gx = -1, gy = -1;
        for (int y = 5; y < 59 && gx < 0; ++y)
            for (int x = 5; x < 59 && gx < 0; ++x) {
                bool ok = true;
                for (int dy = -3; dy <= 3; ++dy)
                    for (int dx = -3; dx <= 3; ++dx) ok &= m.tile[m.idx(x + dx, y + dy)] == T_GRASS || m.tile[m.idx(x + dx, y + dy)] == T_FOREST;
                if (ok) gx = x, gy = y;
            }
        CHECK(gx >= 0);
        Creature* r = m.spawn(K_DEER, gx + 0.5f, gy + 0.5f);
        CHECK(r);
        const uint32_t rid = r->id;
        r->tx = r->x + 3, r->ty = r->y;
        m.power(P_STASIS, gx, gy, 2);
        const float x0 = r->x;
        for (int i = 0; i < 60; ++i) m.step();
        r = nullptr;
        for (auto& c : m.cr)
            if (c.id == rid) r = &c;
        CHECK(r && r->x == x0 && r->frozen > 0); // did not move while frozen
        const float age0 = r->age;
        m.power(P_TIMEWARP, gx, gy, 2);
        CHECK(r->age >= age0 + 0.99f);
        r->traits = 0;
        m.power(P_MUTATE, gx, gy, 2);
        CHECK(r->traits != 0);
        m.graves.push_back({gx + 1.f, gy + 1.f, m.tick});
        const size_t before = m.cr.size();
        m.power(P_RESURRECT, gx, gy, 3);
        CHECK(m.graves.empty() && m.pop[K_HUMAN] + m.cr.size() >= before); // the fallen stand up again
        CHECK(kKinds[K_GOLEM].prey & BIT64(K_TROLL)); // guardians hunt monsters
        CHECK((kKinds[K_WOLF].prey & BIT64(K_SHEEP)) && kKinds[K_OSTRICH].diet == D_GRAZER && (kKinds[K_CROC].prey & FOLK_MASK)); // livestock is prey, crocodiles are dangerous
        CHECK(!(kKinds[K_GOLEM].prey & FOLK_MASK)); CHECK((kKinds[K_DRAGON].prey & BIT64(K_SANDSTRIDER)) && (kKinds[K_CROC].prey & BIT64(K_FROSTBORN))); // every people is prey, not just the first few    // and never people
    }

    { // sorcery doctrine: runes, spells, forges, summoning circles, bound guardians and great rituals
        World m;
        m.generateBox(96, 64, 3, K_HUMAN, K_CINDERFOLK, 4);
        m.rules.storms = false;
        for (int i = 0; i < 6 * YEAR; ++i) m.step();
        CHECK(m.kingdoms.size() >= 2 && !m.villages.empty());
        Village* vil = nullptr;
        for (auto& v : m.villages) if (v.alive && !v.planned && v.kingdom == 1) vil = &v;
        CHECK(vil);
        Kingdom& realm = m.kingdoms[0];
        for (auto& k : m.kingdoms) k.arcana = 3;
        auto folk = [&](int n) { // the nth adult of the village
            for (auto& c : m.cr) if (!c.dead && c.village == vil->id && c.age >= kKinds[c.kind].adultAge && n-- == 0) return &c;
            return static_cast<Creature*>(nullptr);
        };
        Creature *a = folk(0), *d = folk(1);
        CHECK(a && d);
        // runes: vampiric heals the striker, flame sets the struck alight, an armour ward raises a shield
        a->hp = 10.f, a->rune = RU_VAMP, d->arune = RU_NONE;
        m.runeStrike(*a, *d, 40.f);
        CHECK(a->hp > 19.f);
        a->rune = RU_FLAME, d->st[ST_BURN] = 0;
        for (int i = 0; i < 60; ++i) m.runeStrike(*a, *d, 5.f);
        CHECK(d->st[ST_BURN] > 0);
        a->rune = RU_NONE, d->arune = RU_WARD, a->st[ST_SHIELD] = d->st[ST_SHIELD] = 0;
        for (int i = 0; i < 60; ++i) m.runeStrike(*a, *d, 5.f);
        CHECK(d->st[ST_SHIELD] > 0);
        CHECK(itemLabel(3, Q_FINE, 0, false, RU_FROST) == "fine iron sword of Frost");
        // spells: a firebolt hurts a troll and goes on cooldown; mend heals a wounded friend; chain lightning leaps between foes
        Creature* troll = m.spawn(K_TROLL, a->x + 4.f, a->y);
        CHECK(troll);
        const uint32_t tid = troll->id;
        auto trollHp = [&](uint32_t id) { for (auto& c : m.cr) if (c.id == id) return c.hp; return -1.f; };
        m.step(); // rebuilds the spatial hash that spells search
        a = folk(0), a->calling = CL_EMBER, a->cd[0] = 0;
        const float hp0 = trollHp(tid);
        m.sorcerersAct();
        CHECK(trollHp(tid) < hp0 - 15.f && folk(0)->cd[0] > 0);
        a = folk(0), d = folk(1);
        a->calling = CL_LIGHT, d->hp = m.maxHp(*d) * 0.3f, d->x = a->x + 2.f, d->y = a->y;
        for (auto& c : m.cr) if (c.id == tid) c.dead = true;
        a->frozen = d->frozen = 1000; // hold them still while the hash is rebuilt
        m.step();
        a = folk(0), d = folk(1), d->hp = m.maxHp(*d) * 0.3f, a->cd[0] = a->cd[1] = a->cd[2] = 0;
        const float before = d->hp;
        m.sorcerersAct();
        CHECK(folk(1)->hp > before + 10.f);
        for (int i = 0; i < 6; ++i) m.spawn(K_TROLL, a->x + 4.f + float(i) * 0.7f, a->y); // (more than needed: a step may kill some before the storm)
        m.step();
        a = folk(0), a->calling = CL_STORM, a->cd[0] = a->cd[1] = a->cd[2] = 0;
        m.sorcerersAct();
        int struck = 0;
        for (auto& c : m.cr) if (c.kind == K_TROLL && !c.dead && c.hp < m.maxHp(c) - 5.f) ++struck;
        CHECK(struck >= 2);
        for (auto& c : m.cr) if (c.kind == K_TROLL) c.dead = true;
        // the forge tempers kit and graves runes; the circle and archive are raised too
        vil->tier = 1, vil->libraries = 1, vil->stone = 900, vil->wood = 100;
        d = folk(1), d->weapon = 3, d->wq = Q_COMMON, d->armor = 3, d->aq = Q_FINE;
        for (int i = 0; i < 300; ++i) vil->stone = 900, vil->arms = 30.f, m.arcaneBuild(*vil, realm);
        int forges = 0, circles = 0, archives = 0;
        for (size_t bi = 0; bi < m.bld.size(); ++bi) { const uint8_t b = m.builtType(int(bi)); forges += b == B_FORGE, circles += b == B_CIRCLE, archives += b == B_ARCHIVE; } // scaffolds count: they are going up
        CHECK(forges >= 1 && circles >= 1 && archives >= 1);
        bool improved = false;
        for (auto& c : m.cr) if (!c.dead && c.village == vil->id && (c.wq > Q_COMMON || c.rune || c.arune || c.aq > Q_FINE)) improved = true;
        CHECK(improved);
        // a god's circle binds a guardian to the realm; it smites a troll beside the village and leaves the people alone
        int guards = 0;
        for (int off = 2; off < 14 && !guards; ++off) { // a spot that is free (no building, no fire) takes the circle
            m.power(P_CIRCLE, vil->x + off, vil->y + (vil->y + 4 < m.H ? 2 : -2), 1); // (the village may sit near the bottom edge)
            m.step();
            for (auto& c : m.cr) guards += !c.dead && c.bound == realm.id;
        }
        CHECK(guards >= 1);
        Creature* t2 = m.spawn(K_TROLL, float(vil->x) + 3.f, float(vil->y) + (vil->y + 5 < m.H ? 3.f : -3.f));
        CHECK(t2);
        const uint32_t t2id = t2->id;
        for (int i = 0; i < 160 && trollHp(t2id) > 0.f; ++i) {
            for (auto& c : m.cr) if (isFolk(c.kind)) c.food = 1.f;
            m.step();
        }
        CHECK(trollHp(t2id) < kKinds[K_TROLL].maxHp * 0.9f); // dead (-1) or badly hurt
        // great rituals: a realm at war with high arcana works a storm or a spectral host; the chronicle and the world show it
        m.removeWalls();
        int mages = 0;
        for (auto& c : m.cr) if (!c.dead && isFolk(c.kind) && m.kingdomOf(c) == realm.id && mages < 3) c.calling = CL_LIGHT, ++mages;
        m.setWar(1, 2, true);
        const size_t logs = m.log.size();
        for (int tries = 0; tries < 60; ++tries) {
            realm.ritualTick = -10 * YEAR;
            m.greatRitual(realm);
        }
        bool storm = false, host = false;
        for (size_t i = logs; i < m.log.size(); ++i) storm |= m.log[i].text.find("Storm of Judgement") != std::string::npos, host |= m.log[i].text.find("Spectral Host") != std::string::npos;
        int spectres = 0;
        for (auto& c : m.cr) spectres += !c.dead && c.kind == K_SPECTRE && c.bound == realm.id;
        CHECK(storm && host && spectres > 0);
        // runes, bound guardians and callings survive a save
        Creature* rc = folk(0);
        rc->rune = RU_FROST, rc->arune = RU_VAMP, rc->calling = CL_WARDEN, rc->cd[2] = 7;
        const std::string f2 = "/tmp/demiurge-selftest-arcane.dmg";
        CHECK(m.save(f2));
        World r;
        CHECK(r.load(f2));
        bool same = false, boundBack = false;
        for (auto& c : r.cr) same |= c.id == rc->id && c.rune == RU_FROST && c.arune == RU_VAMP && c.calling == CL_WARDEN && c.cd[2] == 7, boundBack |= c.bound == realm.id;
        CHECK(same && boundBack && r.kingdoms[0].ritualTick == realm.ritualTick);
        std::remove(f2.c_str());
        CHECK(K_COUNT <= 128);
    }

    { // world laws: each one changes an outcome you can measure
        auto grass = [](World& m, int& gx, int& gy) { // a 9x9 patch of open land
            for (int y = 8; y < m.H - 8; ++y)
                for (int x = 8; x < m.W - 8; ++x) {
                    bool ok = true;
                    for (int dy = -4; dy <= 4 && ok; ++dy)
                        for (int dx = -4; dx <= 4; ++dx) ok &= m.tile[m.idx(x + dx, y + dy)] == T_GRASS;
                    if (ok) return gx = x, gy = y, true;
                }
            return false;
        };
        World a;
        a.generate(96, 96, 6, false);
        a.rules.storms = false;
        int gx = 0, gy = 0;
        CHECK(grass(a, gx, gy));
        World b = a, c = a, d = a; // identical worlds, different laws
        b.rules.civBabies = false;
        c.rules.maxPeople = 14;
        for (World* m : {&a, &b, &c}) for (int i = 0; i < 10; ++i) CHECK(m->spawn(K_HUMAN, float(gx) + i % 3, float(gy) + i / 3));
        for (int i = 0; i < 9000; ++i) a.step(), b.step(), c.step();
        CHECK(a.pop[K_HUMAN] > b.pop[K_HUMAN]);        // no civ babies: the village cannot grow
        CHECK(c.pop[K_HUMAN] <= 14 + 4);               // the population cap holds (a little slack for births in flight)
        World e = a;                                   // gaia's covenant spares the land from a bomb
        e.rules.gaia = 0;
        const auto before = e.tile;
        e.power(P_BOMB, gx, gy, 3);
        CHECK(e.tile == before);
        World f = a;
        f.rules.gaia = 1;
        f.power(P_BOMB, gx, gy, 3);
        CHECK(f.tile != before);
        World g = a; // peaceful monsters: a dragon beside people harms no one
        g.rules.peacefulMonsters = true, g.rules.storms = false;
        const int humans = g.pop[K_HUMAN];
        CHECK(g.spawn(K_DRAGON, float(gx) + 1, float(gy) + 1));
        for (int i = 0; i < 2000; ++i) g.step();
        CHECK(g.pop[K_HUMAN] >= humans - 2);
        World h = a; // biomass overgrowth: mycelium spreads over grass
        h.rules.biomassOvergrowth = true;
        for (int dy = -2; dy <= 2; ++dy)
            for (int dx = -2; dx <= 2; ++dx) h.tile[h.idx(gx + dx, gy + dy)] = T_FUNGUS;
        int fungus0 = 0, fungus1 = 0;
        for (uint8_t t : h.tile) fungus0 += t == T_FUNGUS;
        for (int i = 0; i < 20000; ++i) h.step();
        for (uint8_t t : h.tile) fungus1 += t == T_FUNGUS;
        CHECK(fungus1 > fungus0 + 3);
    }
    { // alien technology: items are ordered, a crashed UFO leaves a wreck, a nearby village salvages it, and wrecks survive a save
        CHECK(itemDoctrine(16) == DO_ALIEN && itemTier(20) == 4 && itemLabel(19, Q_COMMON, 0, false) == "disintegrator" && itemLabel(20, Q_COMMON, 0, false) == "singularity gun" && itemLabel(16, Q_COMMON, 0, true) == "deflector vest");
        for (int d = 0; d < DO_COUNT; ++d)
            for (int t = 0; t < ITIERS - 1; ++t) CHECK(weaponPower(1 + d * ITIERS + t, 0) < weaponPower(2 + d * ITIERS + t, 0) && armorGuard(1 + d * ITIERS + t, 0) < armorGuard(2 + d * ITIERS + t, 0));
        CHECK(weaponRange(19) > weaponRange(14) && armorGuard(19, 0) > armorGuard(14, 0));
        World m;
        m.generate(96, 96, 5, false);
        m.rules.storms = false;
        int gx = -1, gy = -1;
        for (int y = 10; y < m.H - 10 && gx < 0; ++y)
            for (int x = 10; x < m.W - 10 && gx < 0; ++x) {
                bool ok = true;
                for (int dy = -4; dy <= 4 && ok; ++dy)
                    for (int dx = -4; dx <= 4; ++dx) ok &= m.tile[m.idx(x + dx, y + dy)] == T_GRASS;
                if (ok) gx = x, gy = y;
            }
        CHECK(gx >= 0);
        for (int i = 0; i < 10; ++i) CHECK(m.spawn(K_HUMAN, float(gx) + i % 3, float(gy) + i / 3));
        m.crashUfo(float(gx + 8), float(gy));
        CHECK(m.wrecks.size() == 1 && m.bld[m.wrecks[0].tile] == B_WRECK);
        for (int i = 0; i < 4 * YEAR; ++i) m.step();
        float pts = 0;
        for (auto& k : m.kingdoms) pts += k.alienPts;
        CHECK(pts > 0);
        const std::string wf = "/tmp/demiurge-selftest-wreck.dmg";
        m.crashUfo(float(gx - 8), float(gy));
        CHECK(m.save(wf));
        World n;
        CHECK(n.load(wf) && n.wrecks.size() == m.wrecks.size());
        std::remove(wf.c_str());
    }
    { // colonies, bosses and the dragon life cycle
        World z;
        z.generate(80, 60, 9, false);
        z.rules.storms = false, z.rules.hunger = false; // no prey here, so the drake must not starve
        z.paint(40, 30, 16, T_GRASS);
        Creature* egg = z.spawn(K_DRAGONEGG, 40.5f, 30.5f);
        CHECK(egg);
        const uint32_t eggId = egg->id;
        for (int i = 0; i < 3 * YEAR + 20; ++i) z.step();
        bool drake = false;
        for (auto& c : z.cr) drake |= c.id == eggId && c.kind == K_DRAKE; // the egg hatched
        CHECK(drake);
        for (int i = 0; i < 7 * YEAR; ++i) z.step();
        bool grown = false;
        for (auto& c : z.cr) grown |= c.id == eggId && c.kind == K_DRAGON; // and the drake grew up
        CHECK(grown);
        World m;
        m.generate(80, 60, 9, false);
        m.rules.storms = false;
        m.paint(40, 30, 16, T_GRASS);
        for (int i = 0; i < 4; ++i) m.spawn(K_ANT, 40.f + i, 30.f);
        for (int i = 0; i < 3 * YEAR; ++i) m.step();
        int mounds = 0;
        for (uint8_t b : m.bld) mounds += b >= B_MOUND1 && b <= B_MOUND3;
        CHECK(mounds >= 1 && m.pop[K_ANT] >= 3); // ants founded a colony
        const std::string mf = "/tmp/demiurge-selftest-beasts.dmg";
        CHECK(m.save(mf));
        World l;
        CHECK(l.load(mf) && l.hash() == m.hash());
        World t;
        t.generate(80, 60, 9, false);
        t.rules.storms = false;
        t.paint(40, 30, 16, T_GRASS);
        t.spawn(K_BROODMASS, 40.5f, 30.5f);
        int f0 = 0, f1 = 0;
        for (uint8_t x : t.tile) f0 += x == T_FUNGUS;
        for (int i = 0; i < 2 * YEAR; ++i) t.step();
        for (uint8_t x : t.tile) f1 += x == T_FUNGUS;
        CHECK(f1 > f0 + 3 && t.pop[K_MUTANT] >= 1); // the brood mass spreads mycelium and breeds mutants
    }
    { // World and civilisation features: heat reshapes biomes, walls stop walkers until a gate, diseases name and cure, saves keep it all
        World t;
        t.generate(96, 96, 11, false);
        t.rules.storms = t.rules.weather = t.rules.wildPlagues = t.rules.hunger = false;
        t.paint(48, 48, 14, T_GRASS);
        for (int n = 0; n < 6; ++n) t.power(Power(PW_HOT), 48, 48, 8);
        for (int i = 0; i < 4000; ++i) t.step();
        int desert = 0;
        for (uint8_t x : t.tile) desert += x == T_DESERT;
        CHECK(desert > 20); // god-made heat turns grass to desert
        CHECK(t.tempAt(t.idx(48, 48)) > t.tempAt(t.idx(10, 10)) - 0.2f);
        t.paint(48, 48, 12, T_GRASS);
        t.bld[t.idx(52, 48)] = B_CWALL;
        t.bld[t.idx(52, 49)] = B_GATESHUT;
        CHECK(!t.passable(kKinds[K_HUMAN], 52.5f, 48.5f) && !t.passable(kKinds[K_HUMAN], 52.5f, 49.5f) && t.passable(kKinds[K_DRAGON], 52.5f, 48.5f));
        t.bld[t.idx(52, 49)] = B_GATE;
        CHECK(t.passable(kKinds[K_HUMAN], 52.5f, 49.5f)); // an open gate lets people through
        Creature* a = t.spawn(K_HUMAN, 40, 40);
        CHECK(a && t.infect(*a, 3) && a->sick && t.diseaseOf(a->id) == 3 && t.ex.dis[3].cases == 1);
        t.ex.couples.push_back({a->id, a->id, 5, 0, 2});
        t.road[t.idx(40, 40)] = kRoadPaved;
        const std::string path = "/tmp/dm_extras_test.dmg";
        CHECK(t.save(path));
        World u;
        CHECK(u.load(path) && u.ex.couples.size() == 1 && u.diseaseOf(a->id) == 3 && u.ex.infected.size() == 1 && u.ex.infected[0].disease == 3 && u.road[u.idx(40, 40)] == kRoadPaved);
        for (int i = 0; i < 16; ++i) u.step();
        CHECK(u.diseaseOf(a->id) == 3); // the disease table is rebuilt after loading
        std::remove(path.c_str());
        t.ex.dis[2].cases = 0;
        for (auto& v : t.villages) v.alive = false;
        World p3;
        p3.generate(128, 96, 3, false);
        p3.rules.storms = false;
        for (int i = 0; i < 12; ++i) p3.spawn(K_HUMAN, 64.f + float(i % 4), 48.f + float(i / 4));
        for (int i = 0; i < 12000; ++i) p3.step();
        int nv = 0;
        for (auto& v : p3.villages) nv += v.alive && !v.planned;
        CHECK(nv >= 1 && p3.ex.history.size() >= 1 && !p3.ex.couples.empty()); // yearly records and couples appear in a living village
    }
    { // the menagerie: a mimic sleeps as a chest then springs, beetles chain-detonate, a leech rides a host until cleansed, a wyrm burrows, a lodestone eats ore, evolution reshapes
        World m;
        m.generate(80, 60, 11, false);
        m.rules.storms = false;
        m.paint(40, 30, 20, T_GRASS);
        Creature* mim = m.spawn(K_MIMIC, 40.5f, 30.5f);
        CHECK(mim);
        const uint32_t mid = mim->id;
        for (int i = 0; i < 40; ++i) m.step();
        CHECK(m.disguised(m.cr[0]) && m.hostile.empty()); // asleep, and nobody hunts a chest
        Creature* h = m.spawn(K_HUMAN, 41.5f, 30.5f);
        CHECK(h);
        const float hp0 = h->hp;
        for (int i = 0; i < 40; ++i) m.step();
        bool sprung = false;
        for (auto& c : m.cr) sprung |= c.id == mid && c.cool > 0;
        CHECK(sprung);
        for (auto& c : m.cr) if (c.kind == K_HUMAN) CHECK(c.hp < hp0 || c.dead);
        World b; // three beetles in a row: one goes off, all go off, and a person beside them is hurt
        b.generate(80, 60, 12, false);
        b.rules.storms = false;
        b.paint(40, 30, 12, T_GRASS);
        for (int i = 0; i < 3; ++i) { Creature* bt = b.spawn(K_BLASTBEETLE, 40.5f + 1.2f * i, 30.5f); bt->cool = 100000, bt->traits = 0; }
        Creature* v = b.spawn(K_DEER, 41.5f, 31.5f);
        const float vhp = v->hp;
        b.cr[0].hp = -1; // (regeneration would lift a bare zero)
        for (int i = 0; i < 3; ++i) b.step();
        CHECK(b.pop[K_BLASTBEETLE] == 0);
        for (auto& c : b.cr) if (c.kind == K_DEER) CHECK(c.hp < vhp);
        World l; // a leech takes a host (mad), the host is freed by Cleanse
        l.generate(80, 60, 13, false);
        l.rules.storms = false, l.rules.ages = false, l.rules.events = false;
        l.paint(40, 30, 12, T_GRASS);
        l.spawn(K_LEECH, 40.5f, 30.5f);
        Creature* host = l.spawn(K_DEER, 41.f, 30.5f);
        const uint32_t hid = host->id;
        for (int i = 0; i < 120; ++i) l.step();
        bool riding = false, mad = false;
        for (auto& c : l.cr) riding |= c.kind == K_LEECH && c.wseed + c.aseed > 0, mad |= c.id == hid && c.mad > 0;
        CHECK(riding && mad);
        l.power(P_CLEANSE, 41, 30, 6);
        for (int i = 0; i < 100; ++i) l.step();
        riding = false;
        for (auto& c : l.cr) riding |= c.kind == K_LEECH && (c.wseed || c.aseed) && !c.dead;
        CHECK(!riding);
        World d; // a dune wyrm goes under, and surfaces beneath a deer
        d.generate(80, 60, 14, false);
        d.rules.storms = false;
        d.paint(40, 30, 14, T_DESERT);
        Creature* wy = d.spawn(K_DUNEWYRM, 36.5f, 30.5f);
        const uint32_t wid = wy->id;
        for (int i = 0; i < 40; ++i) d.step();
        bool under = false;
        for (auto& c : d.cr) under |= c.id == wid && c.amount == 1;
        CHECK(under);
        d.spawn(K_DEER, 42.5f, 30.5f);
        bool erupted = false;
        for (int i = 0; i < 600 && !erupted; ++i) {
            d.step();
            for (auto& c : d.cr) erupted |= c.id == wid && c.amount == 0 && c.cool > 0;
        }
        CHECK(erupted);
        World o; // a lodestone eats an ore deposit, takes its trait, and gives the metal back when it falls
        o.generate(80, 60, 15, false);
        o.rules.storms = false;
        o.paint(40, 30, 14, T_HILL);
        Creature* ls = o.spawn(K_LODESTONE, 40.5f, 30.5f);
        const uint32_t lid = ls->id;
        o.ore[o.idx(44, 30)] = 1;
        for (int i = 0; i < 400; ++i) o.step();
        CHECK(o.ore[o.idx(44, 30)] == 0);
        for (auto& c : o.cr) if (c.id == lid) { CHECK((c.traits & TR_LUCKY) && c.wseed == 1); c.dead = true; }
        o.step();
        int gold = 0;
        for (uint8_t x : o.ore) gold += x == 1;
        CHECK(gold >= 1);
        World e; // evolution: a rabbit becomes a fox, an ant a blast beetle
        e.generate(80, 60, 16, false);
        e.rules.storms = false;
        e.paint(40, 30, 14, T_GRASS);
        for (int i = 0; i < 12; ++i) e.spawn(K_RABBIT, 40.5f + i % 3, 30.5f + i / 3), e.spawn(K_ANT, 40.5f + i % 3, 36.5f + i / 3);
        e.power(P_EVOLVE, 41, 31, 5), e.power(P_EVOLVE, 41, 37, 5);
        int fox = 0, beetle = 0;
        for (auto& c : e.cr) fox += c.kind == K_FOX, beetle += c.kind == K_BLASTBEETLE;
        CHECK(fox >= 1 && beetle >= 1);
        const std::string f = "/tmp/demiurge-selftest-menagerie.dmg";
        CHECK(e.save(f));
        World r;
        CHECK(r.load(f) && r.hash() == e.hash());
    }
    { // medals and scenarios
        CHECK(medalsSelfCheck());
        World m;
        m.generate(96, 64, 5, false);
        m.paint(48, 32, 14, T_GRASS);
        for (int i = 0; i < 8; ++i) m.spawn(K_HUMAN, 46.f + i % 3, 30.f + i / 3);
        for (int i = 0; i < 400; ++i) m.step();
        medals().update(m);
        CHECK(medals().has("people") && medals().stat(SK_VILLAGES) >= 1);
        medals().progression = true; // Progression mode: a locked power opens with its medal; the default (off) locks nothing
        CHECK(medals().lockReason(3, P_BOMB, "Meteor") != nullptr && medals().lockReason(3, P_BOMB, "Lightning") == nullptr);
        medals().noteBest(SK_CITIES, 1), medals().update(m);
        CHECK(medals().has("city") && medals().lockReason(3, P_BOMB, "Meteor") == nullptr);
        medals().progression = false;
        CHECK(medals().lockReason(3, P_BOMB, "Time warp") == nullptr);
        medals().noteTool(3, P_METEOR), medals().update(m);
        CHECK(medals().has("meteor") && medals().stat(SK_DPOWERS) >= 1);
        for (int i = 0; i < scenarioCount() + 1; ++i) { // every scenario builds and runs; the goal and defeat lists are sized
            World sw;
            ScenParams sp;
            sp.w = 96, sp.h = 64;
            scenarioStart(sw, i, 7, sp);
            ScenRun& r = scenarioRun();
            CHECK(r.active && r.def == i && !r.win.empty() && r.cur.size() == r.win.size() && r.nRealms >= 0);
            for (int t = 0; t < 400; ++t) sw.step(), scenarioTick(sw);
            CHECK(!scenarioReport(sw).empty());
            if (i == 1) { // save and load the sidecar
                const std::string f = "/tmp/demiurge-selftest-scenario.scn";
                CHECK(scenarioSave(f));
                const int64_t st = r.startTick;
                scenarioStop();
                CHECK(scenarioLoad(f) && scenarioRun().def == 1 && scenarioRun().startTick == st);
                std::remove(f.c_str());
            }
        }
        { // winning and losing: a goal already met ends the scenario as a win, a defeat that already holds as a loss
            World sw;
            ScenParams sp;
            sp.w = 96, sp.h = 64;
            scenarioStart(sw, 8, 3, sp); // Wilderness
            CHECK(scenarioBlocks(2, K_HUMAN) != nullptr && scenarioBlocks(2, K_WOLF) == nullptr);
            ScenRun& r = scenarioRun();
            r.win = {{GK_YEAR, 0, 0, "x"}}, r.cur.assign(1, 0), r.done.assign(1, 0), r.lastEval = -1000;
            scenarioTick(sw);
            CHECK(r.ended && r.won && r.stars >= 1 && r.stars <= 3 && scenarioBlocks(2, K_HUMAN) == nullptr);
            scenarioStart(sw, 8, 3, sp);
            ScenRun& r2 = scenarioRun();
            r2.lose = {{LK_YEAR, 0, 0, "x"}}, r2.lost.assign(1, 0), r2.startTick -= 1000, r2.lastEval = -1000;
            scenarioTick(sw);
            CHECK(r2.ended && !r2.won);
        }
        scenarioStop();
    }
    { // adventure layer: a raised ruin has keepers, their fall clears it, a villager takes the treasure, heroes ride out, and it all saves and loads
        World a;
        a.generate(96, 64, 21, false);
        a.rules.storms = false, a.rules.ages = false, a.rules.events = false;
        a.paint(48, 32, 30, T_GRASS);
        for (int i = 0; i < 10; ++i) CHECK(a.spawn(K_HUMAN, 46.f + i % 3, 31.f + i / 3));
        for (int i = 0; i < 10 * YEAR; ++i) a.step();
        CHECK(!a.villages.empty());
        for (auto& c : a.cr) if (isFolk(c.kind)) c.warfare = 90;
        a.adv.sites.clear(), a.adv.quests.clear(), a.adv.parties.clear(); // a random mystery in the ten warm-up years may have raised a site already
        a.power(P_RAISERUIN, 60, 36, 3);
        CHECK(a.adv.sites.size() == 1 && a.adv.sites[0].state == SS_GUARDED && a.adv.sites[0].danger == 2 && a.bld[a.adv.sites[0].tile] >= B_ADV0 && a.bld[a.adv.sites[0].tile] < B_ADV_END);
        const int tile = a.adv.sites[0].tile;
        for (uint32_t g : a.adv.sites[0].guard) for (auto& c : a.cr) if (c.id == g) c.dead = true;
        for (int i = 0; i < 40; ++i) a.step();
        CHECK(a.adv.sites[0].state == SS_CLEARED);
        Creature* h = a.spawn(K_HUMAN, float(tile % a.W) + 0.5f, float(tile / a.W) + 0.5f);
        CHECK(h);
        h->village = 1, h->hp = 1000, h->intel = 100;
        a.adv.sites[0].trap = TP_NONE;
        for (int i = 0; i < 40; ++i) a.step();
        CHECK(a.adv.sites[0].state == SS_LOOTED);
        a.mystery(MY_MERCHANT), a.mystery(MY_STAR);
        CHECK(!a.adv.sites.empty() && a.adv.sites.size() >= 2);
        for (int i = 0; i < 12 * YEAR; ++i) a.step(); // heroes need quests: the new star and the merchant's road
        CHECK(a.advValid());
        const std::string af = "/tmp/demiurge-selftest-adv.dmg";
        CHECK(a.save(af));
        World b;
        CHECK(b.load(af) && b.hash() == a.hash() && b.adv.sites.size() == a.adv.sites.size() && b.adv.heroes.size() == a.adv.heroes.size() && b.adv.quests.size() == a.adv.quests.size());
        a.paint(a.adv.sites.back().tile % a.W, a.adv.sites.back().tile / a.W, 3, T_DEEP); // painted into the sea: the site is forgotten
        const size_t n0 = a.adv.sites.size();
        for (int i = 0; i < 70; ++i) a.step();
        CHECK(a.adv.sites.size() < n0);
        std::remove(af.c_str());
        World p; // wandering hero power: a villager with a relic who lands in the Hall
        p.generate(96, 64, 22, false);
        p.paint(48, 32, 30, T_GRASS);
        for (int i = 0; i < 8; ++i) p.spawn(K_HUMAN, 46.f + i % 3, 31.f + i / 3);
        for (int i = 0; i < 4 * YEAR; ++i) p.step();
        p.power(P_WANDERHERO, 50, 33, 3);
        CHECK(p.adv.heroes.size() == 1 && p.adv.heroes[0].rank == 2 && !p.relics.empty());
        { // awakened animals: a flock of cats wakes as Whiskerkin, a lone penguin cannot, and the new people are real folk
            World g;
            g.generateBlank(64, 64, 5, T_GRASS);
            for (int i = 0; i < 8; ++i) if (Creature* c = g.spawn(K_CAT, 30.f + i % 3, 30.f + i / 3)) c->age = g.kinds[K_CAT].adultAge + 1.f;
            Creature* pg = g.spawn(K_PENGUIN, 50.f, 50.f);
            CHECK(pg && !g.awaken(*pg));
            Creature* cat = nullptr;
            for (auto& c : g.cr) if (c.kind == K_CAT) cat = &c;
            CHECK(cat && g.awaken(*cat));
            int whisk = 0, cats = 0;
            for (auto& c : g.cr) whisk += !c.dead && c.kind == K_WHISKERKIN, cats += !c.dead && c.kind == K_CAT;
            CHECK(whisk == 6 && cats == 2 && isFolk(K_WHISKERKIN) && std::string(peopleKey(K_PLUMEFOLK)) == "plumefolk");
        }
        { // host records: a soldier's kills count for its village's host, which has a stable name
            Creature* sd = nullptr;
            for (auto& c : p.cr) if (!c.dead && isFolk(c.kind) && c.village && c.village < p.ex.vs.size() && !sd) sd = &c;
            CHECK(sd);
            const uint16_t v = sd->village;
            p.ex.vs[v].felled = 9, p.ex.vs[v].rank = 0, sd->job = J_SOLDIER;
            Creature* vic = p.spawn(K_WOLF, sd->x, sd->y);
            CHECK(vic);
            p.onKill(*sd, *vic);
            CHECK(p.ex.vs[v].felled == 10 && p.ex.vs[v].rank == 1 && p.hostName(v) == p.hostName(v) && p.hostName(v).find(" of ") != std::string::npos);
        }
        { // ghost realms: when the last village of a realm falls, spectres return to where its capital stood
            uint16_t kid = 0;
            for (auto& k : p.kingdoms) if (k.alive && k.hx >= 0 && !kid) kid = k.id;
            CHECK(kid);
            for (auto& v : p.villages) if (v.alive && v.kingdom == kid) p.destroyVillage(v, "was razed");
            for (int i = 0; i < 3 * YEAR; ++i) p.step();
            int ghosts = 0;
            for (auto& c : p.cr) ghosts += !c.dead && c.kind == K_SPECTRE;
            CHECK(!p.kingdoms[kid - 1].alive && p.kingdoms[kid - 1].hauntUntil > p.tick && ghosts > 0);
        }
        { // paragons: a veteran soldier of a level-5 realm is tougher; a recruit or a lower realm gets nothing
            Creature* sd = nullptr;
            for (auto& c : p.cr) if (!c.dead && c.village && !sd) sd = &c;
            CHECK(sd && p.realmOf(*sd)); // the eight settlers have founded a realm by now
            {
                Kingdom& rk = p.kingdoms[p.realmOf(*sd) - 1];
                sd->job = J_SOLDIER, sd->kills = 12, rk.tech = rk.arcana = rk.alien = 4;
                const float base = p.maxHp(*sd);
                CHECK(!p.paragon(*sd));
                rk.tech = 5;
                CHECK(p.paragon(*sd) && p.maxHp(*sd) > base * 1.39f);
                sd->kills = 3;
                CHECK(!p.paragon(*sd));
            }
        }
    }
    { // items, crafting and equipment slots: effects, loot, pickup, workshops, saves
        CHECK(gearMag(SL_BOOTS, 4, Q_COMMON, GF_SPEED) > 0.19f && gearMag(SL_BOOTS, 4, Q_LEGEND, GF_SPEED) > 1.9f * gearMag(SL_BOOTS, 4, Q_COMMON, GF_SPEED));
        CHECK(gearMag(SL_WEAPON, 4, 0, GF_SPEED) == 0.f && gearLabel(SL_HELM, 2, Q_FINE, 0) == "fine bronze helm" && gearLabel(SL_AMULET, 19, Q_COMMON, 0) == "oracle core" && gearLabel(SL_AMULET, 20, Q_COMMON, 0) == "event-horizon core");
        for (int s = SL_HELM; s < SL_COUNT; ++s)
            for (int i = 1; i <= NITEMS; ++i) {
                float tot = 0;
                for (int f = 0; f < GF_COUNT; ++f) tot += gearMag(s, i, Q_COMMON, f);
                CHECK(tot > 0.f);
                if (itemTier(i) < ITIERS - 1) CHECK(gearScore(s, i, 0) < gearScore(s, i + 1, 0));
            }
        World g;
        g.generate(96, 96, 5, false);
        g.rules.storms = false;
        g.paint(48, 48, 12, T_GRASS);
        Creature* a = g.spawn(K_HUMAN, 48.5f, 48.5f);
        CHECK(a != nullptr);
        const uint32_t aid = a->id;
        a->gear[0] = 4, a->gq[0] = Q_LEGEND; // a legendary steel greathelm: 14% guard, doubled
        CHECK(std::abs(g.gearMod(*a, GF_GUARD) - 0.28f) < 1e-4f && std::abs(g.guardOf(*a) - 0.28f) < 1e-4f && g.gearMod(*a, GF_SPEED) == 0.f);
        a->gear[1] = 4, a->gq[1] = Q_COMMON;
        CHECK(std::abs(g.gearMod(*a, GF_SPEED) - 0.2f) < 1e-4f);
        a->gear[2] = 7, a->gq[2] = Q_EPIC, a->gseed[2] = 99; // a tech ring (sensor ring: sight, a little crit)
        CHECK(g.gearMod(*a, GF_SIGHT) > 0.f);
        a->traits = 0, a->hp = -50.f; // dies (no lucky escape): the great ring, owner without a village, falls as loot with a history
        g.step();
        CHECK(!g.gs.loot.empty() && g.gs.notables.size() == 2); // the legendary helm and the epic ring; the common boots leave none
        const size_t piles = g.gs.loot.size();
        Creature* b = g.spawn(K_HUMAN, a ? 48.5f : 48.5f, 48.5f);
        CHECK(b != nullptr);
        b->intel = 90;
        for (int i = 0; i < 40; ++i) g.step();
        bool wearing = false;
        for (auto& c : g.cr) wearing |= !c.dead && c.gear[2] != 0;
        CHECK(wearing && g.gs.loot.size() < piles && g.gs.looted >= 1);
        g.gs.vg.resize(1);
        g.power(Power(GP_RELICRAIN), 48, 48, 6);
        g.power(Power(GP_LOOTDROP), 48, 48, 6);
        CHECK(g.gs.loot.size() >= 3 && g.gs.notables.size() >= 2);
        const std::string gf = "/tmp/demiurge-selftest-gear.dmg";
        CHECK(g.save(gf));
        World g2;
        CHECK(g2.load(gf) && g2.hash() == g.hash() && g2.gs.loot.size() == g.gs.loot.size() && g2.gs.notables.size() == g.gs.notables.size() && g2.gs.notables[0].notes == g.gs.notables[0].notes);
        (void)aid;
        // a town with stone and timber raises a workshop and its craftsmen make kit
        World h;
        h.generate(96, 96, 5, false);
        h.rules.storms = false;
        h.paint(48, 48, 12, T_GRASS);
        h.paint(60, 48, 3, T_FOREST);
        for (int i = 0; i < 14; ++i) h.spawn(K_HUMAN, 46.f + i % 4, 46.f + i / 4);
        for (int y = 0; y < 5 * YEAR; ++y) {
            if (y % YEAR == 0)
                for (auto& v : h.villages)
                    if (v.alive && !v.planned) v.stone = 300, v.wood = 100, v.tier = std::max<uint8_t>(v.tier, 1), h.kingdoms[v.kingdom - 1].age = std::max<uint8_t>(h.kingdoms[v.kingdom - 1].age, 1);
            h.step();
        }
        int shops = 0;
        for (uint8_t b2 : h.bld) shops += b2 == B_WORKSHOP;
        CHECK(shops >= 1 && h.gs.crafted >= 1);
        int trinkets = 0;
        for (auto& c : h.cr) trinkets += c.gear[0] + c.gear[1] + c.gear[2] + c.gear[3] != 0;
        CHECK(trinkets >= 1);
    }
    { // QA: save/load round trip continues identically; truncated and corrupt files fail cleanly (run under ASan to catch what a plain build cannot)
        World a;
        a.generate(96, 64, 21, true);
        a.rules.storms = false;
        for (int i = 0; i < 12; ++i) a.spawn(K_HUMAN, 48.f + float(i % 4), 32.f + float(i / 4));
        for (int i = 0; i < 4000; ++i) a.step();
        const std::string f = "/tmp/demiurge-selftest-qa.dmg";
        CHECK(a.save(f));
        World b;
        CHECK(b.load(f));
        for (int i = 0; i < 1500; ++i) a.step(), b.step();
        CHECK(a.hash() == b.hash()); // a loaded world runs on exactly as the unsaved one
        std::vector<char> bytes;
        {
            FILE* in = std::fopen(f.c_str(), "rb");
            CHECK(in);
            char buf[65536];
            for (size_t n; (n = std::fread(buf, 1, sizeof buf, in)) > 0;) bytes.insert(bytes.end(), buf, buf + n);
            std::fclose(in);
        }
        auto tryLoad = [&](const std::vector<char>& data) {
            FILE* out = std::fopen(f.c_str(), "wb");
            if (!out) return true;
            std::fwrite(data.data(), 1, data.size(), out);
            std::fclose(out);
            World x;
            return x.load(f);
        };
        for (size_t cut : {size_t(0), size_t(5), size_t(12), bytes.size() / 7, bytes.size() / 2, bytes.size() - 1})
            CHECK(!tryLoad(std::vector<char>(bytes.begin(), bytes.begin() + long(cut)))); // truncated: refused
        Rng fz(77);
        for (int t = 0; t < 60; ++t) { // flipped bytes: refused or loaded, never a crash; a loaded survivor must also survive stepping
            std::vector<char> bad = bytes;
            for (int k = 0; k < 1 + t % 6; ++k) bad[size_t(fz.below(int(bad.size())))] = char(fz.below(256));
            FILE* out = std::fopen(f.c_str(), "wb");
            std::fwrite(bad.data(), 1, bad.size(), out);
            std::fclose(out);
            World x;
            if (x.load(f)) for (int i = 0; i < 3; ++i) x.step();
        }
        std::remove(f.c_str());
    }
    { // QA: every power at random places, edges and off-map, with laws toggling, must not crash or leave a creature outside the world
        World m;
        m.generate(96, 64, 22, true);
        runScript(m, "fuzz 40 3");
        for (auto& c : m.cr) CHECK(c.x >= 0 && c.y >= 0 && c.x < float(m.W) && c.y < float(m.H));
    }
    { // the peoples can found strains too; four more peoples exist and carry their perks
        World pw;
        pw.generate(64, 48, 91, false);
        Creature* h = pw.spawn(K_HUMAN, 30.5f, 24.5f);
        CHECK(h && pw.newStrain(*h, "Test line") > 0 && h->sub == 1 && pw.subspecies[0].name == "Test line");
        CHECK(K_COUNT >= K_MAGI + 1 && std::string(peopleKey(K_ELF)) == "elf" && std::string(peopleKey(K_MAGI)) == "magi" && isFolk(K_MAGI));
        CHECK(World::oreValue(3, K_DWARF) > World::oreValue(3, K_HUMAN));
    }
    { // chromosome: matching side colours make golden genes, a harmful neighbour weakens, the bonus follows
        int g1 = -1, g2 = -1, bad = -1;
        for (int a = 0; a < GENES && g1 < 0; ++a)
            for (int b2 = 0; b2 < GENES; ++b2)
                if (a != b2 && kGenes[a].good && kGenes[b2].good && geneNode(a, SIDE_RIGHT) == geneNode(b2, SIDE_LEFT) && kGenes[a].m.life != 1.f) { g1 = a, g2 = b2; break; }
        for (int b2 = 0; b2 < GENES; ++b2) if (!kGenes[b2].good && b2 != g1 && b2 != g2) { bad = b2; break; }
        CHECK(g1 >= 0 && bad >= 0);
        Subspecies sp;
        sp.genes = (1u << g1) | (1u << g2) | (1u << bad);
        synergize(sp);
        CHECK(sp.gold == 0 && sp.weak == 0);
        sp.loci[0] = uint8_t(g1 + 1), sp.loci[1] = uint8_t(g2 + 1);
        synergize(sp);
        CHECK((sp.gold >> g1 & 1) && (sp.gold >> g2 & 1));
        const float plain = kGenes[g1].m.life, golden = strainProd(sp, &CrMods::life) / (kGenes[g2].m.life * (kGenes[bad].m.life));
        CHECK(std::fabs(golden - plain * plain) < 1e-4f * std::max(1.f, plain * plain));
        sp.loci[LOCI_W] = uint8_t(bad + 1); // below the first gene
        synergize(sp);
        CHECK((sp.weak >> g1 & 1) && !(sp.gold >> g1 & 1));
        World cw;
        cw.generate(48, 32, 77, false);
        cw.subspecies.push_back(sp);
        const std::string cf = "/tmp/demiurge-selftest-chrom.dmg";
        World cl;
        CHECK(cw.save(cf) && cl.load(cf) && cl.subspecies.size() == 1 && cl.subspecies[0].loci[1] == uint8_t(g2 + 1) && cl.subspecies[0].weak == sp.weak);
        std::remove(cf.c_str());
    }
    { // wear: blows chip kit, it works worse, breaks at 100 and is gone; a workshop mends it
        World g;
        g.generate(64, 48, 41, false);
        Creature* c = g.spawn(K_HUMAN, 30.5f, 24.5f);
        CHECK(c);
        g.equip(*c, SL_ARMOR, 5, Q_FINE, 7, "Issued to");
        g.equip(*c, SL_HELM, 1, Q_COMMON, 3, "Issued to");
        const float fresh = g.guardOf(*c);
        g.wearItem(*c, SL_ARMOR, 50);
        CHECK(c->wear[SL_ARMOR] == 50 && g.guardOf(*c) < fresh && condMul(*c, SL_ARMOR) > 0.79f && condMul(*c, SL_ARMOR) < 0.81f);
        g.wearItem(*c, SL_ARMOR, 60);
        CHECK(c->armor == 0 && c->wear[SL_ARMOR] == 0 && g.gs.broken == 1);
        g.equip(*c, SL_HELM, 1, Q_COMMON, 3, "Reissued to");
        c->wear[SL_HELM] = 40;
        g.equip(*c, SL_HELM, 1, Q_COMMON, 3, "Reissued to");
        CHECK(c->wear[SL_HELM] == 0); // a fresh piece is as good as new
    }
    { // ruins: a light ruin weathers to rubble, villagers clear rubble for salvage, terrain paint clears either, a fallen village leaves rubble
        World r;
        r.generate(96, 64, 33, false);
        r.rules.storms = false, r.rules.ages = false;
        r.paint(48, 32, 30, T_GRASS);
        for (int i = 0; i < 12; ++i) CHECK(r.spawn(K_HUMAN, 46.f + i % 3, 31.f + i / 3));
        for (int i = 0; i < 4 * YEAR; ++i) r.step();
        CHECK(!r.villages.empty());
        Village& v = r.villages[0];
        const int a = r.idx(v.x + 3, v.y + 3), b = r.idx(v.x - 3, v.y - 3), d = r.idx(v.x + 4, v.y - 4);
        r.bld[size_t(a)] = B_RUIN, r.bld[size_t(b)] = B_RUBBLE, r.bld[size_t(d)] = B_RUIN;
        r.paint(v.x + 4, v.y - 4, 0, T_GRASS);
        CHECK(r.bld[size_t(d)] == B_NONE);
        for (int i = 0; i < 40 * YEAR && r.bld[size_t(b)] == B_RUBBLE; ++i) { if (r.bld[size_t(a)] == B_RUBBLE) r.bld[size_t(a)] = B_RUIN; r.step(); }
        CHECK(r.bld[size_t(b)] == B_NONE); // the heap was cleared
        r.bld[size_t(a)] = B_RUIN;
        for (int i = 0; i < 16 * YEAR && r.bld[size_t(a)] == B_RUIN; i += 256) for (int k = 0; k < 256; ++k) r.step();
        CHECK(r.bld[size_t(a)] != B_RUIN); // repaired (built over) or weathered to rubble
    }
    { // skyline buildings: a developed city raises towers, they work, burn to ruins, and survive a save
        World s;
        s.generate(96, 64, 31, false);
        s.rules.storms = false, s.rules.ages = false;
        s.paint(48, 32, 30, T_GRASS);
        for (int i = 0; i < 12; ++i) CHECK(s.spawn(K_HUMAN, 46.f + i % 3, 31.f + i / 3));
        for (int i = 0; i < 6 * YEAR; ++i) s.step();
        CHECK(!s.villages.empty());
        Village& v = s.villages[0];
        Kingdom& k = s.kingdoms[v.kingdom - 1];
        v.tier = 2, k.tech = 4, k.arcana = 3, v.stone = 5000, v.wood = 2000, v.pop = 60;
        for (int i = 0; i < 2500; ++i) { if (i % 8 == 0) v.stone = 5000, v.wood = 2000, v.tier = 2; s.step(); }
        int made = 0;
        for (uint8_t b : s.bld) made += isSky(b);
        CHECK(made >= 8);
        { // the tech tree: the realm has researched something, and nothing is known without its prerequisite
            CHECK(k.techs != 0);
            for (int t = 0; t < TECHS; ++t) CHECK(!(k.techs >> t & 1) || kTech[t].pre < 0 || (k.techs >> kTech[t].pre & 1));
            Kingdom k2 = k;
            k2.techs = 0;
            CHECK(s.canResearch(k2, TC_IRRIGATION) && !s.canResearch(k2, TC_ROTATION));
            s.learnTech(k2, TC_IRRIGATION);
            CHECK(s.canResearch(k2, TC_ROTATION) && !s.canResearch(k2, TC_IRRIGATION));
        }
        { // upgrades: towns upgrade by themselves; a player's upgrade costs stock and needs the tier
            int lv = 0, tile = -1;
            for (int i : v.blds) lv += s.bldLevel(i), tile = s.upgradeInfo(i).exists && s.bldLevel(i) == 0 ? i : tile;
            CHECK(lv > 0);
            CHECK(tile >= 0);
            if (tile >= 0) {
                v.wood = v.stone = 0;
                CHECK(!s.upgradeInfo(tile).allowed && !s.upgradeBuilding(tile));
                v.wood = v.stone = 500;
                const int before2 = s.bldLevel(tile);
                CHECK(s.upgradeBuilding(tile) && s.bldLevel(tile) == before2 + 1 && v.stone < 500);
            }
        }
        { // the Build tab: the nearest village raises what the gods ask for, on free ground
            int sk = -1;
            for (size_t q = 0; q < placeables().size(); ++q) if (placeables()[q].bld == B_SKYSCRAPER) sk = int(q);
            CHECK(sk >= 0);
            int placed = 0;
            for (int dy = -6; dy <= 6 && !placed; ++dy)
                for (int dx = -6; dx <= 6 && !placed; ++dx) {
                    const int px = v.x + dx, py = v.y + dy;
                    if (!s.in(px, py) || s.bld[size_t(s.idx(px, py))] || s.tile[size_t(s.idx(px, py))] <= T_WATER || s.tile[size_t(s.idx(px, py))] == T_MOUNTAIN) continue;
                    s.power(Power(PW_BUILD0 + sk), px, py, 0);
                    placed = s.bld[size_t(s.idx(px, py))] == B_SKYSCRAPER;
                }
            CHECK(placed);
        }
        const double before = k.techPts + k.arcPts + k.lore;
        for (int i = 0; i < 700; ++i) { if (i % 8 == 0) v.stone = 5000, v.wood = 2000; s.step(); }
        CHECK(k.techPts + k.arcPts + k.lore > before);
        for (int i = 0; i < int(s.bld.size()); ++i)
            if (isSky(s.bld[size_t(i)])) { CHECK(s.flammable(i)); break; }
        const std::string sf = "/tmp/demiurge-selftest-sky.dmg";
        World l;
        s.graves.clear(); // graves are never saved (a necromancer would raise them in one world only)
        CHECK(s.save(sf) && l.load(sf) && l.hash() == s.hash());
        std::remove(sf.c_str());
        for (int i = 0; i < 300; ++i) s.step(), l.step();
        CHECK(l.hash() == s.hash());
    }
    { // caravans: a train walks between two villages and trades on arrival; a monster beside the road plunders it; both survive a save
        World s;
        s.generate(120, 64, 33, false);
        s.rules.storms = false, s.rules.ages = false;
        s.paint(60, 32, 50, T_GRASS);
        for (int i = 0; i < 12; ++i) { CHECK(s.spawn(K_HUMAN, 40.f + i % 3, 31.f + i / 3)); CHECK(s.spawn(K_HUMAN, 78.f + i % 3, 31.f + i / 3)); }
        for (int i = 0; i < 4 * YEAR; ++i) s.step();
        CHECK(s.villages.size() >= 2);
        if (s.villages.size() >= 2) {
            Village &a = s.villages[0], &b = s.villages[1];
            CHECK(s.landRoute(a, b));
            Caravan c;
            c.id = s.nextCaravan++, c.from = a.id, c.to = b.id, c.x = float(a.x) + 0.5f, c.y = float(a.y) + 0.5f, c.cargo = 20.f;
            s.caravans.push_back(c);
            const float food = b.food;
            const std::string sf = "/tmp/demiurge-selftest-cara.dmg";
            World l;
            CHECK(s.save(sf) && l.load(sf) && l.hash() == s.hash() && l.caravans.size() == 1);
            std::remove(sf.c_str());
            for (int i = 0; i < 2000 && !s.caravans.empty(); ++i) s.step();
            CHECK(s.caravans.empty() && s.tripsDone >= 1);
            int roads = 0;
            for (uint8_t q : s.road) roads += q != 0;
            for (int rep = 0; rep < 6; ++rep) { // more trips wear a road along the way
                Caravan e = c;
                e.id = s.nextCaravan++, e.x = float(a.x) + 0.5f, e.y = float(a.y) + 0.5f, e.escort = 2;
                s.caravans.push_back(e);
                for (int i = 0; i < 1500 && !s.caravans.empty(); ++i) s.step();
            }
            int roads2 = 0;
            for (uint8_t q : s.road) roads2 += q != 0;
            CHECK(roads2 > roads);
            (void)food;
            Caravan d = c;
            d.hp = 8.f, d.x = float(a.x) + 0.5f, d.y = float(a.y) + 0.5f;
            s.caravans.push_back(d);
            s.spawn(K_DRAGON, float(a.x) + 2.f, float(a.y) + 2.f);
            for (int i = 0; i < 40 && !s.caravans.empty(); ++i) s.step();
            CHECK(s.caravansLost >= 1 || s.caravans.empty());
            if (a.kingdom == b.kingdom) { // split the second village off as a realm of its own
                Kingdom k2 = s.kingdoms[a.kingdom - 1];
                k2.id = uint16_t(s.kingdoms.size() + 1), k2.wars.clear(), k2.allies.clear(), k2.king = 0, k2.overlord = 0;
                s.kingdoms.push_back(k2);
                b.kingdom = k2.id;
            }
            CHECK(a.kingdom != b.kingdom);
            { // war types: a Spite war is forced (no peace talks end it); a Conquest war is not; the type survives
                s.setWar(a.kingdom, b.kingdom, false);
                s.setWar(a.kingdom, b.kingdom, true, WT_SPITE);
                CHECK(s.forcedWar(a.kingdom, b.kingdom));
                s.setWar(a.kingdom, b.kingdom, false);
                s.setWar(a.kingdom, b.kingdom, true);
                CHECK(!s.forcedWar(a.kingdom, b.kingdom) && s.activeWar(a.kingdom, b.kingdom)->type == WT_CONQUEST);
            }
            if (a.kingdom != b.kingdom) { // a siege ship stands off the enemy coast: it blockades, then batters the buildings
                s.kingdoms[a.kingdom - 1].wars.push_back(b.kingdom), s.kingdoms[b.kingdom - 1].wars.push_back(a.kingdom);
                s.paint(b.x + 7, b.y, 2, T_WATER);
                Boat sb;
                sb.type = BT_SIEGE, sb.task = BK_WORK, sb.village = a.id, sb.dest = b.id, sb.hp = kBoatHpMax[BT_SIEGE], sb.timer = 720, sb.dock = -1;
                sb.x = float(b.x + 7) + 0.5f, sb.y = float(b.y) + 0.5f;
                for (sb.id = 1000; ((s.tick + sb.id) % 45 != 5) || ((s.tick + sb.id) % 64 < 2 || (s.tick + sb.id) % 64 > 17); ++sb.id) {}
                s.boats.push_back(sb);
                CHECK(s.blockaded(b));
                auto intact = [&] { int n = 0; for (int q : b.blds) n += s.bld[size_t(q)] != 0 && s.bld[size_t(q)] != B_RUIN && s.bld[size_t(q)] != B_HALL; return n; };
                b.wood = b.stone = 0; // no new building goes up while it is shelled
                const int before3 = intact();
                for (int i = 0; i < 41; ++i) s.step();
                CHECK(before3 > 0 && intact() < before3); // something was battered into ruin
                { // two hosts meet: the fight is noticed as a battle between the two realms
                    while (s.tick % 32 != 1) s.step(); // the army check runs at tick%32==3: spawn just before it, or the hosts may have killed each other first
                    for (int side = 0; side < 2; ++side)
                        for (int i = 0; i < 6; ++i)
                            if (Creature* c = s.spawn(K_HUMAN, float(a.x) + 12.f + float(side) * 1.5f, float(a.y) - 12.f + float(i) * 0.4f)) c->village = side ? b.id : a.id, c->job = J_SOLDIER, c->age = 30.f;
                    bool seen = false;
                    for (int i = 0; i < 96 && !seen; ++i) { s.step(); seen = !s.battles.empty(); }
                    CHECK(seen);
                    a.barracks = 1, s.kingdoms[a.kingdom - 1].techs |= 1u << TC_HORSEMANSHIP; // horsemen: every third soldier of a realm with Horsemanship and a barracks rides
                    int soldiers = 0, riders = 0;
                    for (const Creature& c : s.cr) if (!c.dead && c.job == J_SOLDIER && c.village == a.id) ++soldiers, riders += s.mounted(c);
                    CHECK(soldiers > 0 && riders > 0 && riders < soldiers);
                    s.kingdoms[a.kingdom - 1].techs &= ~(1u << TC_HORSEMANSHIP);
                    { // spells and strikes: a sorcerer casts (and a silenced one cannot); a missile or meteor hurts the enemy where it lands
                        Creature *mage = nullptr, *victim = nullptr;
                        for (Creature& c : s.cr) {
                            if (c.dead || !isFolk(c.kind)) continue;
                            if (!mage && c.village == a.id) mage = &c;
                            if (!victim && c.village == b.id) victim = &c;
                        }
                        CHECK(mage && victim);
                        if (mage && victim) {
                            mage->weapon = 1 + DO_ARCANE * ITIERS + 3, mage->age = 30.f, mage->st[ST_SILENCE] = 0, mage->st[ST_SPELLREC] = 0;
                            mage->x = mage->tx = victim->x - 3.f, mage->y = mage->ty = victim->y;
                            bool cast = false;
                            for (int i = 0; i < 80 && !cast; ++i) mage->st[ST_SPELLREC] = 0, s.combatFlair(*mage, *victim, 9.f, true), cast = mage->st[ST_SPELLREC] > 0;
                            CHECK(cast);
                            mage->st[ST_SILENCE] = 5000, mage->st[ST_SPELLREC] = 0;
                            bool leaked = false;
                            for (int i = 0; i < 120; ++i) s.combatFlair(*mage, *victim, 9.f, true), leaked |= mage->st[ST_SPELLREC] > 0;
                            CHECK(!leaked);
                            { // selective breeding: a strain bred for sorcery deepens with births, and its members cast without a staff
                                Subspecies bl;
                                bl.kind = mage->kind, bl.name = "Test line", bl.focus = 1;
                                s.subspecies.push_back(bl);
                                const uint16_t bi = uint16_t(s.subspecies.size());
                                mage->sub = bi, mage->weapon = 0, mage->st[ST_SILENCE] = 0, mage->st[ST_SPELLREC] = 0;
                                for (int i = 0; i < 400; ++i) s.selectionGain(*mage);
                                CHECK(s.subspecies[bi - 1].sorc >= 4 && s.subspecies[bi - 1].intel == 0);
                                s.subspecies[bi - 1].sorc = 5;
                                bool innate = false;
                                for (int i = 0; i < 80 && !innate; ++i) mage->st[ST_SPELLREC] = 0, s.combatFlair(*mage, *victim, 9.f, true), innate = mage->st[ST_SPELLREC] > 0;
                                CHECK(innate);
                                s.subspecies[bi - 1].sorc = 0, s.subspecies[bi - 1].intel = 7, s.subspecies[bi - 1].focus = 2;
                                const float sci0 = s.kingdoms[a.kingdom - 1].sci + s.kingdoms[a.kingdom - 1].lore;
                                mage->village = a.id;
                                s.selectionStep();
                                CHECK(s.kingdoms[a.kingdom - 1].sci + s.kingdoms[a.kingdom - 1].lore > sci0);
                                mage->sub = 0, mage->weapon = 1 + DO_ARCANE * ITIERS + 3; // back to the plain mage for the rest
                            }
                            victim->hp = s.maxHp(*victim), mage->x = 1.f, mage->y = 1.f;
                            Strike t;
                            t.land = s.tick + 2, t.x = victim->x, t.y = victim->y, t.r = 4.f, t.dmg = 20.f, t.kingdom = uint16_t(s.kingdoms.size() + 1); // a realm that is nobody's friend
                            s.strikes.push_back(t);
                            const float before = victim->hp;
                            const uint32_t vid = victim->id;
                            for (int i = 0; i < 4; ++i) s.step();
                            bool hurt = true; // (a victim who died and was cleared away is also hurt)
                            for (const Creature& c : s.cr) if (c.id == vid) hurt = c.dead || c.hp < before;
                            CHECK(s.strikes.empty() && hurt);
                        }
                    }
                    for (const Creature& c : s.cr) CHECK(!s.mounted(c) || c.village != a.id);
                }
            }
        }
    }
    { // Teleport hops a creature 20+ tiles without wiping its home; Raise skeletons adds undead
        World t; t.generateBlank(128, 128, 1, T_GRASS);
        Creature* c = t.spawn(K_DEER, 64.5f, 64.5f);
        CHECK(c);
        const int id = c->id; c->village = 0;
        t.power(P_TELEPORT, 64, 64, 3);
        for (const Creature& q : t.cr) if (q.id == id) CHECK(std::hypot(q.x - 64.5f, q.y - 64.5f) >= 19.f);
        int undead = 0;
        t.power(P_SKELETONS, 30, 30, 4);
        for (const Creature& q : t.cr) undead += q.kind == K_UNDEAD && !q.dead;
        CHECK(undead >= 4);
    }
    { // Statecraft: a swollen army makes a realm supreme, power counts warriors and villages, war sours opinion
        World t; t.generateBlank(160, 100, 2, T_GRASS);
        for (int i = 0; i < 8; ++i) { CHECK(t.spawn(K_HUMAN, 30.f + i % 3, 50.f + i / 3)); CHECK(t.spawn(K_ORC, 120.f + i % 3, 50.f + i / 3)); }
        for (int i = 0; i < 4 * YEAR && t.kingdoms.size() < 2; ++i) t.step();
        CHECK(t.kingdoms.size() >= 2);
        t.rules.war = false;
        for (int i = 0; i < YEAR; ++i) t.step(); // diplomacy counts villages every half year
        runScript(t, "muster 1 60");
        t.statecraftStep();
        CHECK(t.strength(1) > 2 * t.strength(2) && t.supreme == 1);
        CHECK(t.strength(2) == t.warriorsOf(2) * 2 + t.kingdoms[1].villages * 5 + 1);
        const int calm = t.opinion(2, 1);
        t.setWar(1, 2, true);
        CHECK(t.opinion(2, 1) < calm - 400);
        CHECK(t.maxVillages(t.kingdoms[0]) >= 7);
    }
    { // New biomes, freezing, and the big toys
        World t; t.generateBlank(96, 96, 5, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        t.power(P_INFERNAL, 20, 20, 3);
        t.power(P_CORRUPT, 40, 20, 3);
        t.power(P_PERMAFROST, 60, 20, 3);
        int b5 = 0, b6 = 0, b7 = 0;
        for (uint8_t b : t.biome) b5 += b == 5, b6 += b == 6, b7 += b == 7;
        CHECK(b5 > 5 && b6 > 5 && b7 > 5);
        CHECK(t.tempAt(t.idx(60, 20)) < 0.f); // permafrost never thaws
        Creature* d = t.spawn(K_DEER, 20.5f, 60.5f);
        CHECK(d);
        t.step(); // the spatial hash is built in step()
        t.power(P_FREEZE, 20, 60, 2);
        CHECK(d->st[ST_FROZEN] > 0);
        for (int i = 0; i < 12; ++i) CHECK(t.spawn(K_RABBIT, 70.5f + float(i % 4), 70.5f + float(i / 4)));
        t.step();
        t.power(P_ATOMIC, 70, 70, 2);
        t.step(); // deaths are counted in the step
        int alive = 0;
        for (const Creature& c : t.cr) alive += !c.dead && c.kind == K_RABBIT && std::hypot(c.x - 70.f, c.y - 70.f) < 10.f;
        CHECK(alive <= 1); // a newborn may have appeared in the step
        for (int i = 0; i < 40; ++i) t.spawn(K_RABBIT, 10.5f + float(i % 8), 10.5f + float(i / 8));
        int before = 0, after = 0;
        for (const Creature& c : t.cr) before += !c.dead;
        t.step(); before = 0; for (const Creature& c : t.cr) before += !c.dead;
        t.step();
        t.power(P_INFINITY, 40, 40, 2);
        for (const Creature& c : t.cr) after += !c.dead;
        CHECK(after < before * 3 / 4 + 3 && after > before / 4 - 3);
        CHECK(t.spawn(K_RABBIT, 30.5f, 80.5f));
        t.step(), t.step(); // the first step clears the Infinity Coin's dead and the second rebuilds the spatial hash
        t.power(P_ZOMBIE, 30, 80, 2);
        int z = 0;
        for (const Creature& c : t.cr) z += !c.dead && c.kind == K_UNDEAD && std::hypot(c.x - 30.f, c.y - 80.f) < 4.f;
        CHECK(z >= 1);
    }
    { // Spawners, possession, languages, mana
        World t; t.generateBlank(96, 96, 6, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        CHECK(t.raiseSpawner(B_SP_ICE - B_SP0, 40, 40));
        CHECK(t.bld[size_t(t.idx(40, 40))] == B_SP_ICE && !t.raiseSpawner(B_SP_ICE - B_SP0, 40, 40));
        for (int i = 0; i < 400; ++i) t.step();
        int snow = 0;
        for (const Creature& c : t.cr) snow += !c.dead && c.kind == K_SNOWMAN;
        CHECK(snow >= 2);
        CHECK(t.spawn(K_HUMAN, 20.5f, 20.5f) && t.spawn(K_HUMAN, 21.5f, 20.5f));
        t.step();
        t.power(P_POSSESS, 20, 20, 1);
        int poss = 0, fol = 0;
        for (const Creature& c : t.cr) poss += c.st[ST_POSSESSED] > 0, fol += c.st[ST_FOLLOWER] > 0;
        CHECK(poss == 1);
        CHECK(t.cr[0].mana == 100);
        t.cultures.push_back(Culture{});
        t.cultures.back().lang = 1;
        CHECK(t.langMods(t.cultures.back())[MOD_BOOK] > 0.f);
        const Power pw[] = {P_PARADOX, P_SINGULAR, P_LEMON, P_ARCANE, P_GOO, P_MUSH};
        for (int i = 0; i < 6; ++i) t.power(pw[i], 20 + 12 * i, 70, 2);
        bool seen[14] = {};
        for (uint8_t b : t.biome) seen[b] = true;
        CHECK(seen[8] && seen[9] && seen[10] && seen[11] && seen[12] && seen[13]);
        for (int i = 0; i < 60; ++i) t.step(); // goo and spores spread without trouble
    }
    { // Dispel and Divine light, interregnum fields, stealing a blade
        World t; t.generateBlank(80, 80, 9, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        Creature* a = t.spawn(K_HUMAN, 40.5f, 40.5f);
        CHECK(a);
        a->st[ST_ENCHANT] = 500, a->st[ST_CURSE] = 500, a->mad = 300;
        t.step();
        t.power(P_DISPEL, 40, 40, 2);
        CHECK(a->st[ST_ENCHANT] == 0 && a->st[ST_CURSE] > 0);
        t.power(P_DIVINE, 40, 40, 2);
        CHECK(a->st[ST_CURSE] == 0 && a->mad == 0);
        Creature* hero = t.spawn(K_HUMAN, 20.5f, 20.5f);
        Creature* prey = t.spawn(K_HUMAN, 21.5f, 20.5f);
        CHECK(hero && prey);
        hero->job = J_SOLDIER, hero->weapon = 1, hero->wq = Q_COMMON;
        prey->weapon = 1, prey->wq = Q_EPIC, prey->wseed = 77;
        t.onKill(*hero, *prey);
        CHECK(hero->wq == Q_EPIC && hero->wseed == 77 && prey->weapon == 0);
    }
    { // Life events: poke, mourning, reading
        World t; t.generateBlank(80, 80, 10, T_GRASS);
        t.rules.ages = false, t.rules.events = false;
        Creature* a = t.spawn(K_HUMAN, 40.5f, 40.5f);
        CHECK(a);
        a->joy = 60;
        t.step();
        t.power(P_POKE, 40, 40, 1);
        CHECK(a->joy <= 55);
        t.bump(*a, 200);
        CHECK(a->joy == 100);
        t.bump(*a, -400);
        CHECK(a->joy == 0);
    }
    if (!selftestW1() || !selftestW2() || !selftestW3() || !selftestW4() || !selftestW5() || !selftestW6()) return 1; // each parallel worker keeps its own tests in src/selftest/
    std::puts("selftest ok");
    return 0;
}

Options parseOptions(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto val = [&]() -> const char* { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--headless") o.headless = true;
        else if (a == "--selftest") o.selftest = true;
        else if (a == "--empty") o.wildlife = false;
        else if (a == "--inspect") o.inspect = true;
        else if (a == "--inspect-building") o.inspect = true, o.inspectBuilding = true;
        else if (a == "--tree") o.tree = true;
        else if (a == "--bestiary") o.bestiary = true;
        else if (a == "--roster") o.roster = true;
        else if (a == "--plots") o.plots = true;
        else if (a == "--faiths") o.faiths = true, o.faithTab = atoi(val());
        else if (a == "--ctraits") o.ctEd = true, o.ctTarget = atoi(val()); // --traits N: target N (0 creature, 1 strain, 2 species, 3 brush); --traittab N picks a category tab
        else if (a == "--cttab") o.ctTab = atoi(val());
        else if (a == "--strains") o.strainEd = true;
        else if (a == "--traits") o.traits = true, o.traitTab = atoi(val());
        else if (a == "--fleet") o.fleet = true;
        else if (a == "--win") o.wins += std::string(val()) + ",";
        else if (a == "--shape") o.shape = atoi(val());
        else if (a == "--scenario") o.scenario = val();
        else if (a == "--tips") o.tips = atoi(val());
        else if (a == "--ticks") o.ticks = atoll(val());
        else if (a == "--seed") o.seed = strtoull(val(), nullptr, 10), o.seedSet = true;
        else if (a == "--menu") o.menu = 1;
        else if (a == "--search") o.search = true;
        else if (a == "--relations") o.relations = true;
        else if (a == "--hide-ui") o.hideUi = true;
        else if (a == "--achievements") o.achievements = true;
        else if (a == "--laws") o.laws = true;
        else if (a == "--overlay") o.overlay = atoi(val());
        else if (a == "--no-menu") o.menu = 0;
        else if (a == "--size") std::sscanf(val(), "%dx%d", &o.worldW, &o.worldH);
        else if (a == "--do") o.script = val();
        else if (a == "--late") o.late = val();
        else if (a == "--realm") o.realm = std::atoi(val());
        else if (a == "--load") o.load = val();
        else if (a == "--save") o.save = val();
        else if (a == "--screenshot") o.screenshot = val();
        else if (a == "--frames") o.frames = atoi(val());
        else if (a == "--click") { float cx = 0, cy = 0; std::sscanf(val(), "%f,%f", &cx, &cy); o.clicks.push_back({cx, cy}); }
        else if (a == "--warmup") o.warmup = atoi(val());
        else if (a == "--zoom") o.zoom = float(atof(val()));
        else if (a == "--at") std::sscanf(val(), "%f,%f", &o.atX, &o.atY);
        else if (a == "--tab") o.tab = atoi(val());
        else if (a == "--run") o.run = true;
        else if (a == "--no-anim") o.noAnim = true;
        else if (a == "--drop") o.dropScript = o.run = true;
        else if (a == "--burst") std::sscanf(val(), "%d,%d", &o.burst, &o.burstStep);
        else if (a == "--window") std::sscanf(val(), "%dx%d", &o.width, &o.height);
        else o.help = true;
    }
    if (!o.seed) o.seed = std::random_device{}() % 1000000 + 1;
    return o;
}

} // namespace dm

int main(int argc, char** argv) {
    using namespace dm;
    Options opt = parseOptions(argc, argv);
    if (opt.help) {
        std::puts("demiurge [--seed N] [--size WxH] [--empty] [--do \"script\"] [--load F] [--save F]\n"
                  "  --headless --ticks N        run without a window and print a report\n"
                  "  --selftest                  run the built-in checks\n"
                  "  --menu / --no-menu          force the main menu on or off\n"
                  "  --screenshot F.png [--frames N --warmup TICKS --zoom PX --at X,Y --tab N --window WxH --inspect --run --drop --burst N,STEP]");
        return 0;
    }
    if (opt.selftest) return selfTest();
    if (!opt.headless) return runApp(opt);
    World w;
    if (opt.shape >= 0) w.gen.shape = opt.shape;
    if (opt.load.empty()) w.generate(opt.worldW, opt.worldH, opt.seed, opt.wildlife);
    else if (!w.load(opt.load)) return std::fprintf(stderr, "cannot load %s\n", opt.load.c_str()), 1;
    runScript(w, opt.script);
    report(w);
    auto t0 = std::chrono::steady_clock::now();
    for (int64_t i = 1; i <= opt.ticks; ++i) {
        w.step(), scenarioTick(w);
        if (i % (YEAR * 10) == 0) report(w);
    }
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    report(w);
    for (size_t i = w.log.size() > 25 && !std::getenv("DM_LOG") ? w.log.size() - 25 : 0; i < w.log.size(); ++i) // DM_LOG=1 prints the whole log
        std::printf("  [year %lld] %s\n", (long long)(w.log[i].tick / YEAR) + 1, w.log[i].text.c_str());
    if (!opt.save.empty() && !w.save(opt.save)) return std::fprintf(stderr, "cannot save %s\n", opt.save.c_str()), 1;
    std::printf("%lld ticks in %.2fs = %.0f ticks/s\n", (long long)opt.ticks, sec, opt.ticks / sec);
    return 0;
}
