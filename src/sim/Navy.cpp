// Ships: boats launched from docks. Fishing boats bring food, traders carry goods between friendly realms (and ease relations), ferries carry overseas
// settlers, warships hunt enemy boats, shoot the coast and land marines. Storms, sea monsters, shore batteries and whirlpools sink them.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

const char* const kBoatNames[BT_COUNT] = {"Fishing boat", "Trader", "Ferry", "Warship", "Siege ship"};
const char* const kBoatTasks[BK_COUNT] = {"Moored", "Sailing out", "At work", "Homeward", "Ferrying settlers"};

namespace {
constexpr float kSpeed[BT_COUNT] = {0.065f, 0.075f, 0.07f, 0.095f, 0.06f};
constexpr size_t kBoatCap = 500;

bool wet(const World& w, int x, int y) { return w.in(x, y) && w.tile[size_t(w.idx(x, y))] <= T_WATER; }
float tcx(const World& w, int i) { return float(i % w.W) + 0.5f; }
float tcy(const World& w, int i) { return float(i / w.W) + 0.5f; }

// The water tile beside a dock (where its boats tie up), or -1.
int berthOf(const World& w, int dock) {
    const int x = dock % w.W, y = dock / w.W;
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; ++d)
        if (wet(w, x + dx[d], y + dy[d])) return w.idx(x + dx[d], y + dy[d]);
    return -1;
}
int dockOf(const World& w, const Village& v) {
    for (int i : v.blds)
        if (w.bld[size_t(i)] == B_DOCK && w.own[size_t(i)] == v.id && berthOf(w, i) >= 0) return i;
    return -1;
}

// Breadth-first search over water: 8 moves, no cutting corners across land. `out` ends with the next tile last; false if there is no way.
template <class F> bool seaPathIf(const World& w, int from, F&& isGoal, std::vector<int>& out, int cap) {
    static std::vector<int> prev, q;
    static std::vector<uint32_t> mark;
    static uint32_t stamp = 0;
    const size_t n = size_t(w.W) * size_t(w.H);
    if (mark.size() != n) mark.assign(n, 0), prev.assign(n, -1), stamp = 0;
    if (++stamp == 0) std::fill(mark.begin(), mark.end(), 0), stamp = 1;
    out.clear();
    if (isGoal(from)) return true;
    q.clear(), q.push_back(from), mark[size_t(from)] = stamp, prev[size_t(from)] = -1;
    for (size_t head = 0; head < q.size() && int(q.size()) < cap; ++head) {
        const int cur = q[head], x = cur % w.W, y = cur / w.W;
        for (int d = 0; d < 8; ++d) {
            static const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
            const int nx = x + dx[d], ny = y + dy[d];
            if (!wet(w, nx, ny) || (d >= 4 && (!wet(w, x + dx[d], y) || !wet(w, x, y + dy[d])))) continue;
            const int ni = w.idx(nx, ny);
            if (mark[size_t(ni)] == stamp) continue;
            mark[size_t(ni)] = stamp, prev[size_t(ni)] = cur, q.push_back(ni);
            if (isGoal(ni)) {
                for (int i = ni; i != from; i = prev[size_t(i)]) out.push_back(i);
                return true;
            }
        }
    }
    return false;
}

bool seaPath(const World& w, int from, int to, std::vector<int>& out, int cap) {
    return seaPathIf(w, from, [to](int i) { return i == to; }, out, cap);
}

// Sail to the nearest water within `r` tiles of (x, y): the sea off an enemy coast, whatever lakes lie nearer.
bool planNear(const World& w, Boat& b, float x, float y, float r, int cap = 120000) {
    if (!wet(w, int(b.x), int(b.y))) return false;
    int found = -1;
    const bool ok = seaPathIf(w, w.idx(int(b.x), int(b.y)), [&](int i) {
        const float dx = tcx(w, i) - x, dy = tcy(w, i) - y;
        return dx * dx + dy * dy <= r * r && (found = i, true);
    }, b.path, cap);
    if (ok) b.tx = tcx(w, found >= 0 ? found : w.idx(int(b.x), int(b.y))), b.ty = tcy(w, found >= 0 ? found : w.idx(int(b.x), int(b.y)));
    return ok;
}

bool plan(const World& w, Boat& b, int goal, int cap = 120000) {
    if (!w.in(int(b.x), int(b.y)) || !wet(w, int(b.x), int(b.y)) || !wet(w, goal % w.W, goal / w.W)) return false;
    return seaPath(w, w.idx(int(b.x), int(b.y)), goal, b.path, cap);
}

void setGoal(const World& w, Boat& b, int tile, uint8_t task) {
    b.tx = tcx(w, tile), b.ty = tcy(w, tile), b.task = task, b.path.clear();
}

const char* lower(int type) {
    static const char* n[BT_COUNT] = {"fishing boat", "trading ship", "ferry", "warship", "siege ship"};
    return n[type % BT_COUNT];
}

// Sails toward (tx, ty) along the stored route. 0 = under way, 1 = arrived, -1 = no sea route.
int sail(World& w, Boat& b) {
    const int goal = w.idx(std::clamp(int(b.tx), 0, w.W - 1), std::clamp(int(b.ty), 0, w.H - 1));
    if (b.path.empty()) {
        if (std::hypot(b.tx - b.x, b.ty - b.y) < 0.9f) return 1;
        if (!plan(w, b, goal)) return -1;
        if (b.path.empty()) return 1;
    }
    const int next = b.path.back();
    const float nx = tcx(w, next), ny = tcy(w, next), dx = nx - b.x, dy = ny - b.y, d = std::hypot(dx, dy), sp = kSpeed[b.type];
    if (std::fabs(dx) > 0.02f) b.face = dx > 0 ? 1 : -1;
    if (d <= sp) b.x = nx, b.y = ny, b.path.pop_back();
    else b.x += dx / d * sp, b.y += dy / d * sp;
    return b.path.empty() && std::hypot(b.tx - b.x, b.ty - b.y) < 0.9f ? 1 : 0;
}

void sinkBoat(World& w, Boat& b, const char* why) { // why == nullptr: the boat is simply retired
    if (b.hp <= -500.f) return;
    if (why) {
        w.flotsam.push_back({b.x, b.y, w.tick});
        w.addFx(FX_DUST, b.x, b.y, 1.5f);
        w.addFx(FX_RAIN, b.x, b.y, 1.5f);
        ++w.boatsLost;
        if (const Village* v = w.village(b.village))
            if (b.type != BT_FISH || w.rng.chance(0.4f)) w.addLog(std::string("A ") + lower(b.type) + " of " + v->name + " " + why, b.x, b.y);
        if (b.task == BK_FERRY)
            for (auto& c : w.cr) // the settlers aboard drown with it
                if (c.sail && !c.dead && c.village == b.dest && std::hypot(c.x - b.x, c.y - b.y) < 4.f) c.hp = 0;
    }
    b.hp = -1000.f;
}

float shipPower(World& w, const Boat& b) {
    const Village* v = w.village(b.village);
    if (!v) return 1.f;
    const Kingdom& k = w.kingdoms[v->kingdom - 1];
    return 1.f + 0.1f * float(k.age) + 0.08f * float(k.tech) + 0.15f * float(k.techs >> TC_SHIPWRIGHTS & 1) + 0.15f * float(k.techs >> TC_NAVALDOCTRINE & 1);
}

// One volley from a warship: the nearest enemy boat, else a sea monster, else an enemy on the coast.
void volley(World& w, Boat& b, Village& home) {
    const uint16_t mine = home.kingdom;
    Boat* tgt = nullptr;
    float bd = 6.5f * 6.5f;
    for (auto& o : w.boats) {
        if (&o == &b || o.hp <= 0 || o.village == 0) continue;
        const Village* ov = w.village(o.village);
        if (!ov || !w.atWar(mine, ov->kingdom)) continue;
        const float d = (o.x - b.x) * (o.x - b.x) + (o.y - b.y) * (o.y - b.y);
        if (d < bd) bd = d, tgt = &o;
    }
    if (tgt) {
        tgt->hp -= 9.f * shipPower(w, b);
        w.addShot(FX_STONE, b.x, b.y, tgt->x, tgt->y);
        w.addFx(FX_HIT, tgt->x, tgt->y, 0);
        if (tgt->hp <= 0) {
            const Village* ov = w.village(tgt->village);
            sinkBoat(w, *tgt, (std::string("was sunk by ") + w.kingdoms[mine - 1].name).c_str());
            if (ov && b.dest == 0) b.task = BK_HOME, b.path.clear(), b.timer = 0;
        }
        return;
    }
    Creature* foe = nullptr;
    bd = 8.f * 8.f;
    w.forNear(b.x, b.y, 8.f, [&](Creature& o) {
        if (o.dead) return;
        const float d = (o.x - b.x) * (o.x - b.x) + (o.y - b.y) * (o.y - b.y);
        if (d >= bd) return;
        const bool monster = (o.kind == K_SERPENT || o.kind == K_CRABZILLA || o.kind == K_DRAGON) && d < 7.f * 7.f;
        if (monster || (isFolk(o.kind) && !o.sail && w.atWar(mine, w.kingdomOf(o)))) bd = d, foe = &o;
    });
    if (!foe) return;
    w.addFx(FX_HIT, foe->x, foe->y, 0);
    foe->hp -= (isFolk(foe->kind) ? 5.f : 7.f) * shipPower(w, b);
    if (foe->hp <= 0 && isFolk(foe->kind)) foe->dead = true, w.warLoss(w.kingdomOf(*foe), mine);
}

bool friendlyRealms(World& w, uint16_t a, uint16_t b) {
    if (a == b) return true;
    return !w.atWar(a, b) && (w.allied(a, b) || w.kingdoms[a - 1].creed == w.kingdoms[b - 1].creed);
}

void depart(World& w, Boat& b, Village& home) {
    const Kingdom& kd = w.kingdoms[home.kingdom - 1];
    if (b.hp < kBoatHpMax[b.type] * 0.8f) return; // still being repaired
    switch (b.type) {
        case BT_FISH: { // head for the nearest shoal near the dock, else open water
            int spot = -1;
            float bd = 1e9f;
            w.forNear(home.x + 0.5f, home.y + 0.5f, 16.f, [&](Creature& o) {
                if (o.dead || o.kind != K_FISH) return;
                const float d = (o.x - b.x) * (o.x - b.x) + (o.y - b.y) * (o.y - b.y) + w.rng.range(0.f, 60.f); // a little noise so the boats do not all choose the same fish
                if (d < bd && wet(w, int(o.x), int(o.y))) bd = d, spot = w.idx(int(o.x), int(o.y));
            });
            for (int n = 0; spot < 0 && n < 10; ++n) {
                const float a = w.rng.range(0.f, 6.2831f), r = w.rng.range(5.f, 12.f);
                if (wet(w, int(b.x + std::cos(a) * r), int(b.y + std::sin(a) * r))) spot = w.idx(int(b.x + std::cos(a) * r), int(b.y + std::sin(a) * r));
            }
            if (spot < 0) return void(b.timer = 300);
            setGoal(w, b, spot, BK_SAIL);
            if (!plan(w, b, spot, 6000)) b.task = BK_MOORED, b.timer = 300;
            return;
        }
        case BT_TRADE: {
            if (home.food < 25.f) return void(b.timer = 300);
            std::vector<std::pair<float, Village*>> cand;
            for (auto& u : w.villages) {
                if (!u.alive || u.planned || u.id == home.id || !friendlyRealms(w, home.kingdom, u.kingdom)) continue;
                const float d = std::hypot(float(u.x - home.x), float(u.y - home.y));
                if (d > 18.f && d < 170.f) cand.push_back({d + w.rng.range(0.f, 40.f), &u});
            }
            std::sort(cand.begin(), cand.end(), [](auto& a, auto& c) { return a.first < c.first; });
            for (size_t n = 0; n < cand.size() && n < 3; ++n) {
                const int dd = dockOf(w, *cand[n].second), br = dd >= 0 ? berthOf(w, dd) : -1; // (counts like v.docks are not saved, so ask the buildings)
                if (br < 0) continue;
                setGoal(w, b, br, BK_SAIL);
                if (!plan(w, b, br)) continue;
                b.dest = cand[n].second->id, b.cargo = uint8_t(std::min(14.f, home.food * 0.25f));
                home.food -= b.cargo;
                return;
            }
            b.task = BK_MOORED, b.timer = 1500; // no friendly port within reach
            return;
        }
        case BT_SIEGE:
        case BT_WAR: {
            if (kd.wars.empty()) return;
            std::vector<std::pair<float, Boat*>> prey; // enemy boats within reach, nearest first
            for (auto& o : w.boats) {
                if (b.type == BT_SIEGE) break; // siege ships go straight for a coast
                const Village* ov = o.hp > 0 ? w.village(o.village) : nullptr;
                if (!ov || !w.atWar(home.kingdom, ov->kingdom) || !wet(w, int(o.x), int(o.y))) continue;
                const float d = (o.x - b.x) * (o.x - b.x) + (o.y - b.y) * (o.y - b.y);
                if (d < 45.f * 45.f) prey.push_back({d, &o});
            }
            std::sort(prey.begin(), prey.end(), [](auto& a, auto& c) { return a.first < c.first; });
            for (size_t n = 0; n < prey.size() && n < 3; ++n) { // hunt
                b.tx = prey[n].second->x, b.ty = prey[n].second->y, b.dest = 0, b.task = BK_SAIL, b.path.clear();
                if (plan(w, b, w.idx(int(b.tx), int(b.ty)), 30000)) return;
            }
            b.task = BK_MOORED, b.path.clear();
            std::vector<std::pair<float, Village*>> cand; // else the nearest enemy village with a coast
            for (auto& u : w.villages) {
                if (!u.alive || u.planned || !w.atWar(home.kingdom, u.kingdom)) continue;
                const float d = std::hypot(float(u.x - home.x), float(u.y - home.y));
                if (d < 160.f) cand.push_back({d, &u});
            }
            std::sort(cand.begin(), cand.end(), [](auto& a, auto& c) { return a.first < c.first; });
            for (size_t n = 0; n < cand.size() && n < 5; ++n) {
                b.task = BK_SAIL, b.path.clear();
                if (!planNear(w, b, float(cand[n].second->x) + 0.5f, float(cand[n].second->y) + 0.5f, 7.f)) continue;
                b.dest = cand[n].second->id, b.cargo = b.type == BT_SIEGE ? 0 : uint8_t(std::min(3, home.adults / 8));
                return;
            }
            b.task = BK_MOORED, b.timer = 900; // nobody reachable by sea
            return;
        }
        default: return;
    }
}

void arrive(World& w, Boat& b, Village& home) {
    Village* u = w.village(b.dest);
    if (b.task == BK_HOME) { // back at the dock: unload
        const bool tides = home.kind == K_TIDECALLER;
        if (b.type == BT_FISH) home.food += float(b.cargo) * (tides ? 2.f : 1.f) * (w.kingdoms[home.kingdom - 1].creed == 2 ? 1.5f : 1.f);
        if (b.type == BT_TRADE) home.wood += 3.f;
        b.cargo = 0, b.dest = 0, b.task = BK_MOORED, b.timer = uint16_t(b.type == BT_TRADE ? 500 + w.rng.below(500) : b.type == BT_WAR || b.type == BT_SIEGE ? 300 : 120 + w.rng.below(120));
        if (const int br = b.dock >= 0 ? berthOf(w, b.dock) : -1; br >= 0) b.x = tcx(w, br), b.y = tcy(w, br);
        return;
    }
    if (b.type == BT_FISH) { // at the shoal: cast the nets
        b.task = BK_WORK, b.timer = 200;
    } else if (b.type == BT_TRADE) {
        if (u && u->alive && b.cargo) {
            u->food += float(b.cargo) * 0.9f, u->stone += 3.f, home.stone += 2.f;
            Kingdom &a = w.kingdoms[home.kingdom - 1], &c = w.kingdoms[u->kingdom - 1];
            a.lore += 5.f, c.lore += 5.f;
            if (a.id != c.id && !w.allied(a.id, c.id) && a.allies.size() < 3 && c.allies.size() < 3 && w.rng.chance(0.15f)) { // trade breeds friendship
                w.setAlly(a.id, c.id, true);
                w.addLog("Trade ties between " + a.name + " and " + c.name + " grew into an alliance", float(u->x), float(u->y));
            } else if (w.rng.chance(0.15f))
                w.addLog("A trading ship from " + home.name + " reached " + u->name, float(u->x), float(u->y));
        }
        b.cargo = 0, b.task = BK_WORK, b.timer = 120;
    } else if (b.type == BT_WAR || b.type == BT_SIEGE) {
        b.task = BK_WORK, b.timer = b.dest ? 720 : 200;
        if (b.dest && u) w.addLog(std::string("A ") + lower(b.type) + " of " + home.name + (b.type == BT_SIEGE ? " opens fire on " : " blockades ") + u->name, float(u->x), float(u->y));
    }
}

void stepBoat(World& w, Boat& b) {
    Village* hv = w.village(b.village);
    if (!hv) return sinkBoat(w, b, nullptr);
    const int mi = w.in(int(b.x), int(b.y)) ? w.idx(int(b.x), int(b.y)) : -1;
    if (b.task != BK_FERRY && (mi < 0 || w.tile[size_t(mi)] > T_WATER)) { // the sea went away under it
        if ((b.hp -= 1.5f) <= 0) sinkBoat(w, b, "ran aground");
        return;
    }
    if (((w.tick + b.id) & 63) == 0 && b.task != BK_FERRY && (b.dock < 0 || w.bld[size_t(b.dock)] != B_DOCK || w.own[size_t(b.dock)] != b.village)) {
        b.dock = dockOf(w, *hv); // the dock was lost: try another, else the boat is abandoned
        if (b.dock < 0) return sinkBoat(w, b, "was abandoned");
    }
    if (((w.tick + b.id) & 15) == 0) { // the elements
        float dmg = 0.f;
        for (const Hazard& h : w.hazards) {
            const float d = std::hypot(h.x - b.x, h.y - b.y);
            if (h.type == H_RAIN && d < float(h.r) + 1.f) dmg += 0.7f;
            else if (h.type == H_TORNADO && d < float(h.r) + 2.f) dmg += 6.f;
        }
        w.forNear(b.x, b.y, 2.6f, [&](Creature& o) {
            if (o.dead) return;
            if (o.kind == K_SERPENT) dmg += 3.f;
            else if (o.kind == K_CRABZILLA) dmg += 12.f;
            else if (o.kind == K_DRAGON) dmg += 8.f;
        });
        if (dmg > 0 && (b.hp -= dmg) <= 0) return sinkBoat(w, b, dmg >= 6.f ? "was destroyed by a monster of the deep" : "foundered in the storm");
    }
    if (((w.tick + b.id) & 31) == 0) // shore batteries and towers of enemy realms fire on ships in range
        for (auto& u : w.villages) {
            if (!u.alive || u.planned || !(u.towers + u.batteries) || !w.atWar(u.kingdom, hv->kingdom)) continue;
            if (std::hypot(float(u.x) - b.x, float(u.y) - b.y) < 11.f && (b.hp -= std::min(12.f, 3.f * float(u.towers + u.batteries))) <= 0) return sinkBoat(w, b, ("was shot down by " + u.name).c_str());
        }
    if (b.type == BT_SIEGE && b.task == BK_WORK && ((w.tick + b.id) % 45) == 0) { // the siege engine hurls stone at the coast
        Village* t = w.village(b.dest);
        if (t && t->alive && w.atWar(hv->kingdom, t->kingdom)) {
            std::vector<int> mark;
            for (int i : t->blds) {
                const uint8_t bl = w.bld[size_t(i)];
                if (bl && bl != B_HALL && bl != B_RUIN && bl != B_MONOLITH && (World::razable(bl) || bl == B_SCAFFOLD) && std::hypot(float(i % w.W) - b.x, float(i / w.W) - b.y) < 12.f) mark.push_back(i);
            }
            if (!mark.empty()) {
                const int i = mark[size_t(w.rng.below(int(mark.size())))];
                w.bld[size_t(i)] = w.bld[size_t(i)] == B_FARM ? B_NONE : B_RUIN;
                w.addShot(FX_STONE, b.x, b.y, float(i % w.W) + 0.5f, float(i / w.W) + 0.5f);
                w.addFx(FX_BLAST, float(i % w.W) + 0.5f, float(i / w.W) + 0.5f, 1.2f);
                w.ignite(i % w.W, i / w.W);
                if (w.rng.chance(0.25f)) w.addLog("The siege ships of " + hv->name + " are battering " + t->name, float(t->x), float(t->y));
            }
            w.forNear(float(t->x), float(t->y), 3.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && w.kingdomOf(o) == t->kingdom) o.hp -= 6.f; });
        }
    }
    if (b.type == BT_WAR && b.task != BK_MOORED && ((w.tick + b.id) % 20) == 0) {
        volley(w, b, *hv);
        if (b.hp <= 0) return;
        Village* t = w.village(b.dest); // marines land while no defenders stand near the hall
        if (b.task == BK_WORK && t && b.cargo && w.atWar(hv->kingdom, t->kingdom) && std::hypot(float(t->x) - b.x, float(t->y) - b.y) < 13.f) {
            int defenders = 0;
            w.forNear(float(t->x), float(t->y), 5.f, [&](Creature& o) { defenders += !o.dead && isFolk(o.kind) && o.age >= w.kinds[o.kind].adultAge && w.kingdomOf(o) == t->kingdom; });
            if (!defenders) {
                if (t->captor != hv->kingdom && t->capture == 0) w.addLog("Marines of " + hv->name + " landed at " + t->name, float(t->x), float(t->y));
                t->capture += 2 + b.cargo, t->captor = hv->kingdom;
            }
        }
    }
    switch (b.task) {
        case BK_MOORED:
            b.hp = std::min(kBoatHpMax[b.type], b.hp + 0.25f); // the dockyard mends her
            if (b.timer) --b.timer;
            else if (b.type != BT_TRANSPORT && ((w.tick + b.id) & 15) == 0) {
                if (b.type != BT_WAR && b.type != BT_SIEGE && w.blockaded(*hv)) b.timer = 60; // the enemy fleet keeps them in port
                else depart(w, b, *hv);
            }
            break;
        case BK_SAIL:
        case BK_HOME: {
            if (b.type == BT_WAR && b.task == BK_SAIL && b.dest == 0 && ((w.tick + b.id) % 40) == 0) { // hunting: keep after the prey
                Boat* prey = nullptr;
                float bd = 45.f * 45.f;
                for (auto& o : w.boats) {
                    const Village* ov = o.hp > 0 ? w.village(o.village) : nullptr;
                    if (!ov || !w.atWar(hv->kingdom, ov->kingdom) || !wet(w, int(o.x), int(o.y))) continue;
                    const float d = (o.x - b.x) * (o.x - b.x) + (o.y - b.y) * (o.y - b.y);
                    if (d < bd) bd = d, prey = &o;
                }
                if (prey) b.tx = prey->x, b.ty = prey->y, b.path.clear();
                else if (const int br = b.dock >= 0 ? berthOf(w, b.dock) : -1; br >= 0) setGoal(w, b, br, BK_HOME);
            }
            if ((b.type == BT_WAR || b.type == BT_SIEGE) && b.dest && !w.atWar(hv->kingdom, w.village(b.dest) ? w.village(b.dest)->kingdom : 0))
                if (const int br = b.dock >= 0 ? berthOf(w, b.dock) : -1; br >= 0) setGoal(w, b, br, BK_HOME); // the war is over
            const int r = sail(w, b);
            if (r == 1) arrive(w, b, *hv);
            else if (r < 0) { // no way through: go home, or tie up where she is
                if (b.task == BK_HOME || b.dock < 0 || berthOf(w, b.dock) < 0) b.task = BK_MOORED, b.timer = 200, b.path.clear();
                else setGoal(w, b, berthOf(w, b.dock), BK_HOME);
            }
            break;
        }
        case BK_WORK:
            if (b.timer) {
                --b.timer;
                break;
            }
            if (b.type == BT_FISH) { // haul in the nets: up to two fish from the shoal
                int caught = 0;
                w.forNear(b.x, b.y, 4.5f, [&](Creature& o) {
                    if (!o.dead && o.kind == K_FISH && caught < 2) o.dead = true, ++caught;
                });
                b.cargo = uint8_t(caught ? 3 * caught : 1);
            }
            if (const int br = b.dock >= 0 ? berthOf(w, b.dock) : -1; br >= 0) setGoal(w, b, br, BK_HOME);
            else b.task = BK_MOORED, b.timer = 100;
            break;
        case BK_FERRY: { // follows the settlers it carries; when they have all landed, it goes home
            float sx = 0, sy = 0;
            int n = 0;
            if (((w.tick + b.id) & 3) == 0 || b.timer == 0)
                for (const auto& c : w.cr)
                    if (c.sail && !c.dead && c.village == b.dest) sx += c.x, sy += c.y, ++n;
            if (n) {
                const float nx = sx / float(n), ny = sy / float(n);
                if (std::fabs(nx - b.x) > 0.02f) b.face = nx > b.x ? 1 : -1;
                b.x = nx, b.y = ny, b.timer = 20;
            } else if (b.timer) --b.timer;
            else if (const int br = b.dock >= 0 ? berthOf(w, b.dock) : -1; br >= 0 && wet(w, int(b.x), int(b.y))) setGoal(w, b, br, BK_HOME);
            else sinkBoat(w, b, nullptr); // beached at the new colony with no dock to return to
            break;
        }
        default: break;
    }
}

// Docks launch boats: fishing boats for the pop, a trader or two, and warships when the realm is at war (and a ferry on the quay in the bigger ports).
void dockPass(World& w) {
    if (w.boats.size() >= kBoatCap) return;
    for (auto& v : w.villages) {
        if (!v.alive || v.planned || (w.tick / 150 + v.id) % 2) continue;
        int have[BT_COUNT] = {};
        int total = 0;
        for (const Boat& b : w.boats)
            if (b.village == v.id && b.hp > 0) ++have[b.type], ++total;
        if (total >= 10) continue;
        const int dock = dockOf(w, v);
        const int br = dock >= 0 ? berthOf(w, dock) : -1;
        if (br < 0) continue;
        int docks = 0;
        for (int i : v.blds) docks += w.bld[size_t(i)] == B_DOCK;
        const Kingdom& kd = w.kingdoms[v.kingdom - 1];
        BoatType want = BT_COUNT;
        float wood = 0, stone = 0;
        if (have[BT_FISH] < std::min(docks * 2 + (v.kind == K_TIDECALLER ? 1 : 0), 1 + v.pop / 12) && v.wood >= 14) want = BT_FISH, wood = 6;
        else if (!kd.wars.empty() && v.tier >= 1 && have[BT_WAR] < std::min(2, v.tier + 1) && v.wood >= 24 && v.stone >= 6) want = BT_WAR, wood = 12, stone = 4;
        else if (!kd.wars.empty() && v.tier >= 2 && (kd.techs >> TC_ENGINEERING & 1) && have[BT_SIEGE] < 1 && have[BT_WAR] >= 1 && v.wood >= 34 && v.stone >= 16) want = BT_SIEGE, wood = 18, stone = 8;
        else if (have[BT_TRADE] < (v.tier >= 2 ? 2 : 1) && v.pop >= 12 && v.wood >= 22) want = BT_TRADE, wood = 10;
        else if (have[BT_TRANSPORT] < 1 && v.pop >= 16 && v.wood >= 26) want = BT_TRANSPORT, wood = 8;
        if (want == BT_COUNT) continue;
        Boat b;
        b.id = w.nextId++, b.type = want, b.task = BK_MOORED, b.village = v.id, b.dock = dock;
        b.x = tcx(w, br) + float(int(b.id % 5) - 2) * 0.08f, b.y = tcy(w, br) + float(int(b.id % 3) - 1) * 0.08f;
        b.hp = kBoatHpMax[want] * 0.5f, b.timer = 60;
        b.face = (dock % w.W) > (br % w.W) ? 1 : -1; // bow away from the quay
        w.boats.push_back(std::move(b));
        v.wood -= wood, v.stone -= stone, ++w.boatsBuilt;
        if (w.boats.size() >= kBoatCap) return;
    }
}

} // namespace

// Settlers bound across the sea: a ferry (from the home port's quay if one is free, else newly built) follows them to the new shore.
void World::ferry(const Village& from, const Village& to) {
    if (boats.size() >= kBoatCap) return;
    Boat* b = nullptr;
    for (auto& o : boats)
        if (o.village == from.id && o.type == BT_TRANSPORT && o.task == BK_MOORED && o.hp > 0) b = &o;
    if (!b) {
        boats.emplace_back();
        b = &boats.back();
        b->id = nextId++, b->type = BT_TRANSPORT, b->village = from.id, b->dock = dockOf(*this, from), b->hp = kBoatHpMax[BT_TRANSPORT];
        ++boatsBuilt;
    }
    b->task = BK_FERRY, b->dest = to.id, b->timer = 90, b->path.clear();
    b->x = float(from.x) + 0.5f, b->y = float(from.y) + 0.5f; // the first step snaps it onto the settlers
}

// Armies by sea (W5): a village at war with no enemy it can walk to loads soldiers on a transport, sails for the enemy coast and lands them. The riders are real
// soldiers (sail = true, job soldier) carried along by the boat; ashore they march on the nearest enemy hall (World::marineThink, WarW5.cpp).
bool World::seaReach(const Village& a, const Village& b) {
    const int d = dockOf(*this, a), br = d >= 0 ? berthOf(*this, d) : -1;
    if (br < 0) return false;
    Boat t;
    t.x = tcx(*this, br), t.y = tcy(*this, br);
    return planNear(*this, t, float(b.x) + 0.5f, float(b.y) + 0.5f, 12.f, 60000);
}

bool World::seaLanding(Village& from, Village& to) {
    if (boats.size() >= kBoatCap || !from.alive || !to.alive || !atWar(from.kingdom, to.kingdom)) return false;
    int active = 0;
    for (const Boat& o : boats) active += o.village == from.id && o.type == BT_TRANSPORT && o.task == BK_SAIL && o.hp > 0;
    const int dock = dockOf(*this, from), br = dock >= 0 ? berthOf(*this, dock) : -1;
    if (active >= 2 || br < 0) return false;
    // the soldiers: those already under arms first, then willing adults
    if (ex.vs.size() <= villages.size()) ex.vs.resize(villages.size() + 1);
    const int want = std::min(10, 6 + (ex.vs[from.id].barr ? 2 : 0) + from.tier);
    std::vector<Creature*> crew;
    for (int pass = 0; pass < 2 && int(crew.size()) < want; ++pass)
        for (Creature& c : cr) {
            if (int(crew.size()) >= want) break;
            if (c.dead || !isFolk(c.kind) || c.village != from.id || c.sail || c.st[ST_SPY] || c.st[ST_CAPTIVE] || c.age < kinds[c.kind].adultAge || c.hp < maxHp(c) * 0.6f || has(c, TR_GENTLE | TR_PEACEFUL | TR_PACIFIST)) continue;
            if ((pass == 0) != (c.job == J_SOLDIER)) continue;
            if (std::hypot(c.x - float(from.x), c.y - float(from.y)) > 14.f) continue;
            crew.push_back(&c);
        }
    if (crew.size() < 3) return false;
    Boat* b = nullptr;
    for (auto& o : boats)
        if (o.village == from.id && o.type == BT_TRANSPORT && o.task == BK_MOORED && o.hp > 0) b = &o;
    const bool fresh = !b;
    if (fresh) {
        if (from.wood < 12.f) return false;
        boats.emplace_back();
        b = &boats.back();
        b->id = nextId++, b->type = BT_TRANSPORT, b->village = from.id, b->dock = dock, b->hp = kBoatHpMax[BT_TRANSPORT], b->x = tcx(*this, br), b->y = tcy(*this, br);
    }
    b->task = BK_SAIL, b->path.clear();
    if (!planNear(*this, *b, float(to.x) + 0.5f, float(to.y) + 0.5f, 12.f)) {
        b->task = BK_MOORED;
        if (fresh) boats.pop_back();
        return false;
    }
    if (fresh) from.wood -= 8.f, ++boatsBuilt;
    b->dest = to.id, b->cargo = uint8_t(crew.size()), b->timer = 0;
    for (Creature* c : crew) { // aboard
        c->sail = true, c->job = J_SOLDIER, c->follow = 0, c->carry = C_NONE;
        c->x = c->tx = b->x + (float(c->id % 5) - 2.f) * 0.1f, c->y = c->ty = b->y;
    }
    addLog("A transport of " + from.name + " sailed with " + std::to_string(crew.size()) + " soldiers against " + to.name, b->x, b->y);
    return true;
}

bool World::seaAboard(Creature& c) { // on water: a rider on a boat stays where the boat puts it
    if (!in(int(c.x), int(c.y)) || tile[size_t(idx(int(c.x), int(c.y)))] > T_WATER) return false;
    c.tx = c.x, c.ty = c.y, c.follow = 0;
    return true;
}

void World::seaLandingStep() {
    bool any = false;
    for (Boat& b : boats) {
        if (b.hp <= 0 || b.type != BT_TRANSPORT || b.task != BK_SAIL || !b.dest) continue;
        any = true;
        Village* hv = village(b.village);
        Village* t = village(b.dest);
        const bool over = !hv || !t || t->planned || !atWar(hv->kingdom, t->kingdom);
        if (over) { // the war ended on the way: back to the dock with the host
            const int br = hv && b.dock >= 0 ? berthOf(*this, b.dock) : -1;
            b.dest = 0;
            if (br >= 0) setGoal(*this, b, br, BK_HOME);
            else b.task = BK_MOORED, b.timer = 200;
            continue;
        }
        if (!b.path.empty() || std::hypot(b.tx - b.x, b.ty - b.y) >= 1.2f) continue; // still at sea
        int best = -1;
        float bd = 1e9f;
        for (int oy = -10; oy <= 10; ++oy)
            for (int ox = -10; ox <= 10; ++ox) {
                const int x = int(b.x) + ox, y = int(b.y) + oy;
                if (!in(x, y)) continue;
                const int i = idx(x, y);
                const uint8_t tl = tile[size_t(i)];
                if (tl <= T_WATER || tl == T_MOUNTAIN || tl == T_LAVA || tl == T_WALL || isWallBld(bld[size_t(i)]) || t->d(x, y) == 0xFFFF) continue;
                const float d = float(ox * ox + oy * oy);
                if (d < bd) bd = d, best = i;
            }
        int landed = 0;
        if (best >= 0)
            for (Creature& c : cr)
                if (!c.dead && c.sail && c.job == J_SOLDIER && c.village == b.village && std::hypot(c.x - b.x, c.y - b.y) < 6.f && in(int(c.x), int(c.y)) && tile[size_t(idx(int(c.x), int(c.y)))] <= T_WATER) {
                    c.x = c.tx = float(best % W) + 0.5f + (float(c.id % 5) - 2.f) * 0.12f, c.y = c.ty = float(best / W) + 0.5f + (float(c.id % 3) - 1.f) * 0.12f;
                    c.follow = t->id, ++landed;
                }
        if (landed) addLog("The host of " + hv->name + " landed at " + t->name + " (" + std::to_string(landed) + " soldiers)", float(best % W), float(best / W));
        b.cargo = 0, b.dest = 0;
        const int br = b.dock >= 0 ? berthOf(*this, b.dock) : -1;
        if (br >= 0) setGoal(*this, b, br, BK_HOME);
        else b.task = BK_MOORED, b.timer = 200;
    }
    if (!any && (tick & 31) != 0) return;
    if ((tick & 3) != 0) return;
    for (Creature& c : cr) { // riders follow their boat; with no boat under them they drown; home again they step ashore
        if (c.dead || !c.sail || c.job != J_SOLDIER || !in(int(c.x), int(c.y)) || tile[size_t(idx(int(c.x), int(c.y)))] > T_WATER) continue;
        Boat* ride = nullptr;
        float bd = 36.f;
        for (Boat& b : boats) {
            if (b.hp <= 0 || b.type != BT_TRANSPORT || b.village != c.village) continue;
            const float d = (b.x - c.x) * (b.x - c.x) + (b.y - c.y) * (b.y - c.y);
            if (d < bd) bd = d, ride = &b;
        }
        if (!ride) { c.dead = true, c.hp = 0; continue; }
        Village* hv = village(c.village);
        if (ride->task == BK_MOORED && hv) { // the host came home: ashore at the hall
            c.sail = false, c.job = J_HOME, c.x = c.tx = float(hv->x) + 0.5f + (float(c.id % 5) - 2.f) * 0.3f, c.y = c.ty = float(hv->y) + 1.5f;
            continue;
        }
        c.x = c.tx = ride->x + (float(c.id % 5) - 2.f) * 0.1f, c.y = c.ty = ride->y;
    }
}

int World::sinkBoats(float x, float y, float r, const char* why) {
    int n = 0;
    for (auto& b : boats)
        if (b.hp > 0 && std::hypot(b.x - x, b.y - y) <= r) sinkBoat(*this, b, why), ++n;
    std::erase_if(boats, [](const Boat& b) { return b.hp <= 0; });
    return n;
}

void World::whirlpool(float x, float y, int r) {
    if (!in(int(x), int(y)) || tile[size_t(idx(int(x), int(y)))] > T_WATER) return;
    hazards.push_back({H_WHIRL, x, y, 0, 0, 1800, std::max(3, r)});
    addFx(FX_RAIN, x, y, 3.f);
    addLog("A whirlpool opened in the sea", x, y);
}

void World::boatsStep() {
    if (tick % 150 == 0) dockPass(*this);
    seaLandingStep();
    for (size_t i = 0; i < boats.size(); ++i)
        if (boats[i].hp > 0) stepBoat(*this, boats[i]);
    for (const Hazard& h : hazards) { // whirlpools drag boats in and crush them at the eye
        if (h.type != H_WHIRL) continue;
        for (auto& b : boats) {
            const float dx = h.x - b.x, dy = h.y - b.y, d = std::hypot(dx, dy);
            if (b.hp <= 0 || d > float(h.r) + 3.f || d < 0.01f) continue;
            const float pull = 0.045f * (1.f - d / (float(h.r) + 3.f)) + 0.01f;
            const float nx = b.x + dx / d * pull - dy / d * pull * 0.8f, ny = b.y + dy / d * pull + dx / d * pull * 0.8f; // inward and round
            if (wet(*this, int(nx), int(ny))) b.x = nx, b.y = ny, b.path.clear();
            if (d < float(h.r) * 0.55f && (b.hp -= 0.8f) <= 0) sinkBoat(*this, b, "was swallowed by a whirlpool");
        }
    }
    if (std::any_of(boats.begin(), boats.end(), [](const Boat& b) { return b.hp <= 0; })) std::erase_if(boats, [](const Boat& b) { return b.hp <= 0; });
    if (flotsam.size() > 300) flotsam.erase(flotsam.begin(), flotsam.begin() + 150);
}

} // namespace dm

namespace dm {

bool World::landRoute(const Village& a, const Village& b) const { // sampled once a tile along the straight line
    const float dx = float(b.x - a.x), dy = float(b.y - a.y), len = std::hypot(dx, dy);
    if (len > 90.f) return false;
    for (int s = 0; s <= int(len); ++s) {
        const float f = len > 0 ? float(s) / len : 0.f;
        const int x = a.x + int(std::lround(dx * f)), y = a.y + int(std::lround(dy * f));
        if (!in(x, y)) return false;
        const uint8_t t = tile[size_t(idx(x, y))];
        if (t <= T_WATER || t == T_LAVA || t == T_MOUNTAIN || t == T_SNOW) return false;
    }
    return true;
}

void World::caravanStep() { // walk, get plundered, or arrive and trade
    for (size_t k = 0; k < caravans.size();) {
        Caravan& c = caravans[k];
        Village* from = c.from <= villages.size() ? &villages[c.from - 1] : nullptr;
        Village* to = c.to <= villages.size() ? &villages[c.to - 1] : nullptr;
        if (!from || !to || !to->alive || !from->alive || to->planned) { // a village fell: the load is lost
            caravans.erase(caravans.begin() + long(k));
            continue;
        }
        const float tx = float(to->x) + 0.5f, ty = float(to->y) + 0.5f, dx = tx - c.x, dy = ty - c.y, d = std::hypot(dx, dy);
        if (d < 0.8f) { // arrived
            to->food += c.cargo * 0.9f, from->stone += 3, to->wood += 3, from->rare += 0.1f, to->rare += 0.1f, from->money += 3.f + 0.05f * c.cargo, to->money += 1.f; // the sellers are paid
            shareBooks(*from, *to);
            shareInno(*from, *to);
            pilgrims(*from, *to);
            ++tripsDone;
            if (c.disease) // an infected traveller walks into the village
                for (Creature& p : cr)
                    if (!p.dead && !p.sick && p.village == to->id && isFolk(p.kind) && std::hypot(p.x - tx, p.y - ty) < 6.f) {
                        if (infect(p, c.disease - 1)) addLog("Sickness came to " + to->name + " with a caravan from " + from->name, tx, ty);
                        break;
                    }
            if (rng.chance(0.25f)) addLog("A caravan from " + from->name + " reached " + to->name, tx, ty);
            caravans.erase(caravans.begin() + long(k));
            continue;
        }
        const int ti = in(int(c.x), int(c.y)) ? idx(int(c.x), int(c.y)) : -1;
        const bool paved = kingdoms[from->kingdom - 1].techs >> TC_PAVING & 1;
        float sp = (paved ? 1.3f : 1.f) * (ti >= 0 && road[size_t(ti)] ? (road[size_t(ti)] == kRoadPaved ? 0.16f : 0.12f) : 0.09f); // roads are faster
        bool storm = false;
        for (const Hazard& h : hazards) {
            const float hd = std::hypot(h.x - c.x, h.y - c.y);
            if (h.type == H_RAIN && hd < float(h.r) + 1.f) sp *= 0.6f, storm = true; // mud
            else if (h.type == H_TORNADO && hd < float(h.r) + 2.f && (tick & 15) == 0) c.hp -= 6.f;
        }
        (void)storm;
        c.x += dx / d * sp, c.y += dy / d * sp, c.face = dx >= 0 ? 1 : -1;
        if (ti >= 0 && rules.roads && !bld[size_t(ti)] && tile[size_t(ti)] > T_WATER && tile[size_t(ti)] != T_MOUNTAIN && tile[size_t(ti)] != T_LAVA) { // feet wear a road
            if (!road[size_t(ti)] && rng.chance(paved ? 0.04f : 0.02f)) road[size_t(ti)] = kRoadDirt;
            else if (road[size_t(ti)] == kRoadDirt && rng.chance(0.002f)) road[size_t(ti)] = kRoadPaved;
        }
        if ((tick & 3) == 0) // raiders: monsters, outlaws and soldiers of a realm at war with the owner
            for (int i : hostile) {
                Creature& o = cr[size_t(i)];
                if (o.dead || std::fabs(o.x - c.x) > 3.5f || std::fabs(o.y - c.y) > 3.5f) continue;
                if (!(isMonster(o.kind) || o.st[ST_OUTLAW] || (isFolk(o.kind) && atWar(from->kingdom, kingdomOf(o))))) continue;
                c.hp -= 6.f / (1.f + 0.7f * float(c.escort));
                if (c.escort) o.hp -= 5.f * float(c.escort); // the guards fight back
                addFx(FX_BLAST, c.x, c.y, 0.6f);
                break;
            }
        if (c.hp <= 0) {
            ++caravansLost;
            addLog("Raiders plundered a caravan of " + from->name + " bound for " + to->name, c.x, c.y);
            caravans.erase(caravans.begin() + long(k));
            continue;
        }
        ++k;
    }
}

} // namespace dm

namespace dm {

bool World::blockaded(const Village& v) const { // an enemy warship or siege ship stands off the coast
    for (const Boat& b : boats) {
        if ((b.type != BT_WAR && b.type != BT_SIEGE) || b.hp <= 0 || b.task != BK_WORK || b.dest != v.id) continue;
        const Village* hv = b.village && b.village <= villages.size() ? &villages[b.village - 1] : nullptr;
        if (hv && atWar(hv->kingdom, v.kingdom) && std::hypot(float(v.x) - b.x, float(v.y) - b.y) < 16.f) return true;
    }
    return false;
}

} // namespace dm
