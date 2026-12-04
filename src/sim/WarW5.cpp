// War, armies, prisoners, spies (worker W5), adapted from the Worldbox wiki's pages on War, Armies and Alliances. Armies cap their size by adults, barracks and
// drill and hire slowly; watch towers raise the alarm; wounded soldiers mend at home (faster behind walls). A fallen enemy soldier may take the banner of a
// Join or Die culture or be held prisoner until peace brings ransom or freedom. Every war keeps a score, long wars wear a realm's loyalty down and push its
// ruler toward peace talks, and a war ends as attackers won, defenders won, or a white peace. Rulers at war send spies; defenders pour oil and shoot fire
// arrows at engines, and archers burn wooden gates. The sea hosts (transports) are in Navy.cpp.
#include <algorithm>
#include <cmath>

#include "sim/TechTree.hpp"
#include "sim/Traits.hpp"
#include "sim/World.hpp"

namespace dm {

const char* const kWarOutcomeNames[WO_COUNT] = {"Raging", "Attackers won", "Defenders won", "White peace"};

namespace {

// A repeatable 0..1 for (what, who): the sim's own rng is left alone so these passes never shift unrelated events.
float roll(const World& w, uint32_t a, uint32_t b = 0) { return cataRand(uint32_t(w.seed), uint32_t(w.tick), a * 2654435761u + b * 40503u + 7u); }

} // namespace

int World::armyCap(const Village& v) const { return v.id < ex.vs.size() ? ex.vs[v.id].cap : 0; }

int World::warScore(const War& w) const { return 10 * (w.takenA - w.takenB) + (w.lossB - w.lossA) + 2 * (w.jailA - w.jailB); }

float World::warWeariness(uint16_t realm) const {
    if (!realm || realm > kingdoms.size() || kingdoms[realm - 1].wars.empty()) return 0.f;
    float worst = 0.f;
    for (const War& w : wars) {
        if (w.end >= 0 || (w.a != realm && w.b != realm)) continue;
        const float years = float(tick - w.start) / float(YEAR);
        const int mine = w.a == realm ? warScore(w) : -warScore(w);
        worst = std::max(worst, std::clamp((years - 1.5f) * 1.5f, 0.f, 5.f) + (mine <= -10 ? 1.f : 0.f));
    }
    return std::min(6.f, worst);
}

void World::warTaken(uint16_t taker, uint16_t lost) {
    if (War* w = activeWar(taker, lost)) ++(w->a == taker ? w->takenA : w->takenB);
}

void World::freePrisoners(uint16_t a, uint16_t b, bool ransom) { // `ransom`: the losing side pays for its men; otherwise they are let go
    for (Creature& c : cr) {
        if (c.dead || !c.st[ST_CAPTIVE] || !c.village) continue;
        Village* home = village(c.village);
        Village* cap = village(c.follow);
        if (!home) continue;
        const uint16_t mine = home->kingdom, theirs = cap ? cap->kingdom : 0;
        if (!((mine == a && theirs == b) || (mine == b && theirs == a))) continue;
        const War* w = nullptr;
        for (const War& x : wars)
            if (x.end == tick && ((x.a == a && x.b == b) || (x.a == b && x.b == a))) w = &x;
        const bool aLost = w && warScore(*w) < 0, loser = w && ((mine == w->a) == aLost); // the captive's realm lost the war
        std::string note;
        if (ransom && loser && cap) {
            if (home->rare >= 0.3f) home->rare -= 0.3f, cap->rare += 0.3f, note = " ransomed for coin";
            else if (home->food >= 8.f) home->food -= 6.f, cap->food += 5.f, note = " ransomed for grain";
        }
        c.st[ST_CAPTIVE] = 0, c.job = J_HOME, c.follow = home->id;
        if (!note.empty() ? true : (c.id == kingdoms[mine - 1].king || c.kills >= 8 || c.relic)) addLog(nameOf(c) + " of " + home->name + (note.empty() ? " was freed from the cells of " + (cap ? cap->name : std::string("the enemy")) : " was" + note + " by " + (cap ? cap->name : std::string("the enemy"))), c.x, c.y);
    }
}

void World::warEnded(War& w) {
    const int score = warScore(w);
    w.outcome = std::abs(score) >= 10 ? (score > 0 ? WO_ATTACKERS : WO_DEFENDERS) : WO_PEACE;
    if (w.a && w.b && w.a <= kingdoms.size() && w.b <= kingdoms.size()) {
        const std::string& A = kingdoms[w.a - 1].name, &B = kingdoms[w.b - 1].name;
        addLog(w.name + " ended: " + (w.outcome == WO_ATTACKERS ? A + " prevailed over " + B : w.outcome == WO_DEFENDERS ? B + " held out against " + A : "a white peace between " + A + " and " + B) + " (score " + std::to_string(score) + ")", 0, 0);
        freePrisoners(w.a, w.b, w.outcome != WO_PEACE);
    }
}

bool World::hireSoldier(Village& v) {
    if (ex.vs.size() <= villages.size()) ex.vs.resize(villages.size() + 1); // a village founded this tick has no extras yet
    VStat& s = ex.vs[v.id];
    if (v.capture > 0 || tick < s.hireAt || s.soldiers >= std::max<int>(3, s.cap)) return false; // a village under attack gets no new soldiers; the host has its size
    const Kingdom& k = kingdoms[v.kingdom - 1];
    const float cool = 36.f * (s.barr ? 0.55f : 1.f) * (k.persona == 2 ? 0.75f : 1.f) * (k.creed == 1 ? 0.8f : 1.f); // barracks and a warlike ruler drill faster
    s.hireAt = tick + int64_t(cool);
    return true;
}

bool World::spareFoe(Creature& c, Creature& foe) {
    if (!rules.war || !isFolk(foe.kind) || foe.job != J_SOLDIER || foe.st[ST_OUTLAW] || foe.st[ST_CAPTIVE] || c.job != J_SOLDIER || !c.village || !foe.village) return false;
    const uint16_t ka = kingdomOf(c), kb = kingdomOf(foe);
    if (!ka || !kb || ka == kb || !atWar(ka, kb)) return false;
    Village* cv = village(c.village);
    Village* fv = village(foe.village);
    if (!cv || !fv) return false;
    if (ex.vs.size() <= villages.size()) ex.vs.resize(villages.size() + 1);
    const bool notable = foe.id == kingdoms[kb - 1].king || foe.id == ex.vs[fv->id].captain || foe.kills >= 8 || foe.relic;
    const float u = roll(*this, foe.id, c.id);
    const bool joinOrDie = cv->culture && cv->culture <= cultures.size() && (cultures[cv->culture - 1].traits >> CI_JOINORDIE & 1);
    if (joinOrDie && foe.id != kingdoms[kb - 1].king && u < 0.30f) { // the defeated take the banner
        warLoss(kb, ka);
        foe.village = cv->id, foe.follow = 0, foe.job = J_HOME, foe.hp = maxHp(foe) * 0.25f, foe.st[ST_BURN] = 0;
        bump(foe, -15);
        if (notable || u < 0.03f) addLog(nameOf(foe) + " of " + fv->name + " took the banner of " + cv->name + ": join or die", foe.x, foe.y);
        return true;
    }
    const float pCap = 0.14f + (kingdoms[ka - 1].creed == 4 ? 0.18f : 0.f) + (foe.id == kingdoms[kb - 1].king ? 0.3f : 0.f);
    if (roll(*this, foe.id, c.id + 99) >= pCap) return false;
    foe.hp = maxHp(foe) * 0.3f, foe.job = J_IDLE, foe.follow = cv->id, foe.st[ST_CAPTIVE] = 600, foe.st[ST_BURN] = 0, foe.carry = C_NONE;
    foe.tx = foe.x, foe.ty = foe.y;
    if (War* w = activeWar(ka, kb)) ++(w->a == ka ? w->jailA : w->jailB);
    if (notable) addLog(nameOf(foe) + " of " + fv->name + " was taken prisoner by " + cv->name, foe.x, foe.y);
    return true;
}

bool World::captiveThink(Creature& c) { // held in the victor's village: stands near the hall until peace, a rescue or a ransom
    Village* home = village(c.village);
    Village* cap = village(c.follow);
    if (!home || !cap || !atWar(home->kingdom, cap->kingdom)) { // the war is over, or the jail was taken back: free
        c.st[ST_CAPTIVE] = 0, c.job = J_HOME, c.follow = home ? home->id : 0;
        return true;
    }
    c.st[ST_CAPTIVE] = 600, c.job = J_IDLE;
    if (cap->d(int(c.x), int(c.y)) == 0xFFFF) c.x = c.tx = float(cap->x) + 0.5f, c.y = c.ty = float(cap->y) + 1.5f, c.follow = cap->id; // carried off over water
    else if (std::hypot(c.x - float(cap->x), c.y - float(cap->y)) < 4.f) c.follow = cap->id, c.tx = c.x, c.ty = c.y;
    return true;
}

bool World::marineThink(Creature& c, Village& v) { // a landed soldier of a sea host: on to the nearest enemy hall
    Village* t = village(c.follow);
    if (!t || !atWar(v.kingdom, t->kingdom) || t->planned) {
        t = nullptr;
        float bd = 70.f * 70.f;
        for (Village& u : villages) {
            const float d = (u.x - c.x) * (u.x - c.x) + (u.y - c.y) * (u.y - c.y);
            if (u.alive && !u.planned && atWar(v.kingdom, u.kingdom) && d < bd && u.d(int(c.x), int(c.y)) != 0xFFFF) bd = d, t = &u;
        }
    }
    if (!t) { // the campaign is over: the host settles in the nearest village of its realm, or wanders off to find a home
        c.sail = false, c.follow = 0;
        Village* home = nullptr;
        float bd = 30.f * 30.f;
        for (Village& u : villages) {
            const float d = (u.x - c.x) * (u.x - c.x) + (u.y - c.y) * (u.y - c.y);
            if (u.alive && !u.planned && u.kingdom == v.kingdom && d < bd && u.d(int(c.x), int(c.y)) != 0xFFFF) bd = d, home = &u;
        }
        if (home) c.village = home->id, c.job = J_HOME, c.follow = home->id;
        else c.village = 0, c.job = J_IDLE;
        return true;
    }
    c.follow = t->id;
    if (std::hypot(c.x - t->x, c.y - t->y) < 3.f) { // at the hall: the village's own step counts the occupation
        c.follow = t->id; // stays put; the walk ends here
        c.tx = c.x, c.ty = c.y;
        if (rng.chance(0.04f)) ignite(t->x + rng.below(9) - 4, t->y + rng.below(9) - 4);
    }
    return true;
}

bool World::sendSpy(uint16_t realm) {
    if (!realm || realm > kingdoms.size() || !kingdoms[realm - 1].alive || kingdoms[realm - 1].wars.empty()) return false;
    int abroad = 0;
    Creature* pick = nullptr;
    Village* target = nullptr;
    int bestSkill = -1;
    for (Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || !c.village || kingdomOf(c) != realm) continue;
        abroad += c.st[ST_SPY] > 0;
        if (c.id == kingdoms[realm - 1].king || c.job == J_SOLDIER || c.st[ST_SPY] || c.st[ST_CAPTIVE] || c.sail || c.age < kinds[c.kind].adultAge || has(c, TR_PACIFIST)) continue;
        const int skill = int(c.dip) + int(c.intel);
        if (skill > bestSkill) bestSkill = skill, pick = &c;
    }
    if (abroad >= 2 || !pick) return false;
    float bd = 80.f * 80.f;
    for (Village& u : villages) {
        const float d = (u.x - pick->x) * (u.x - pick->x) + (u.y - pick->y) * (u.y - pick->y);
        if (u.alive && !u.planned && atWar(realm, u.kingdom) && d < bd && u.d(int(pick->x), int(pick->y)) != 0xFFFF) bd = d, target = &u;
    }
    if (!target) return false;
    pick->st[ST_SPY] = 2400, pick->follow = target->id, pick->job = J_IDLE, pick->carry = C_NONE;
    return true;
}

bool World::spyThink(Creature& c) { // walks to an enemy village, and there counts the host, sabotages, or kills
    Village* home = village(c.village);
    if (!home) return c.st[ST_SPY] = 0, false;
    Village* t = village(c.follow);
    if (!t || t->planned || !atWar(home->kingdom, t->kingdom)) { // the mark is gone: come home
        c.st[ST_SPY] = 0, c.follow = home->id, c.job = J_HOME;
        return true;
    }
    c.job = J_IDLE;
    if (std::hypot(c.x - t->x, c.y - t->y) > 4.f) return true; // still walking (move() follows the village's field)
    const uint16_t me = home->kingdom;
    if (ex.vs.size() <= villages.size()) ex.vs.resize(villages.size() + 1);
    VStat& ts = ex.vs[t->id];
    const float caught = 0.22f + 0.05f * float(ts.tow) + (ts.soldiers >= 6 ? 0.08f : 0.f) - float(c.dip) / 500.f - float(c.intel) / 600.f;
    auto hang = [&]() {
        addLog(nameOf(c) + ", a spy of " + kingdoms[me - 1].name + ", was hanged in " + t->name, c.x, c.y);
        c.dead = true, c.hp = 0;
        warLoss(me, t->kingdom);
    };
    if (roll(*this, c.id, 17) < caught) return hang(), true;
    ts.spyUntil = tick + 2 * YEAR, ts.spyBy = me;
    const float a = roll(*this, c.id, 29);
    std::string what;
    if (a < 0.30f) { // burn a granary (or the stores in the cellars)
        int g = -1;
        for (int i : t->blds)
            if (bld[size_t(i)] == B_STOCKPILE) { g = i; break; }
        t->food *= 0.65f;
        if (g >= 0) bld[size_t(g)] = B_RUIN, ignite(g % W, g / W), what = "burned the granary of " + t->name;
        else what = "burned the stores of " + t->name;
    } else if (a < 0.50f) { // break a gate
        int g = -1;
        for (int i : t->blds)
            if (bld[size_t(i)] == B_GATE || bld[size_t(i)] == B_GATESHUT) { g = i; break; }
        if (g >= 0) bld[size_t(g)] = B_RUIN, ++ex.wallsBreached, t->distTick = tick - 100000, addFx(FX_BLAST, float(g % W) + 0.5f, float(g / W) + 0.5f, 1.2f), what = "broke a gate of " + t->name;
    } else if (a < 0.62f) { // assassinate the ruler if he is here, else the captain
        const uint32_t mark = kingdoms[t->kingdom - 1].king && std::any_of(cr.begin(), cr.end(), [&](const Creature& o) { return o.id == kingdoms[t->kingdom - 1].king && !o.dead && o.village == t->id; }) ? kingdoms[t->kingdom - 1].king : ts.captain;
        if (mark && roll(*this, c.id, 31) < 0.55f)
            for (Creature& o : cr)
                if (o.id == mark && !o.dead) {
                    addLog("A spy of " + kingdoms[me - 1].name + " killed " + nameOf(o) + " in " + t->name, o.x, o.y);
                    o.hp = 0, o.dead = true;
                    warLoss(t->kingdom, me);
                    what = "slipped away";
                    break;
                }
        if (what.empty() && mark) return hang(), true; // the knife missed
    }
    if (!what.empty() && what != "slipped away") addLog("Saboteurs of " + kingdoms[me - 1].name + " " + what, float(t->x), float(t->y));
    else if (what.empty() && roll(*this, c.id, 37) < 0.4f) addLog("A spy of " + kingdoms[me - 1].name + " counted the host of " + t->name + ": " + std::to_string(ts.soldiers) + " soldiers", float(t->x), float(t->y));
    c.st[ST_SPY] = 0, c.follow = home->id, c.job = J_HOME;
    return true;
}

int World::soldiersSeen(uint16_t realm) const {
    int n = 0;
    for (const Village& v : villages)
        if (v.alive && v.kingdom == realm && v.id < ex.vs.size() && ex.vs[v.id].spyUntil > tick) n += ex.vs[v.id].soldiers;
    return n;
}

void World::warW5Step(const std::vector<int>& adults) { // every 32 ticks (called from armiesStep)
    // 1. counts that per-creature code may read: barracks, towers, wall tiles, and the army cap (adults, barracks, drill)
    for (Village& v : villages) {
        if (!v.alive || v.planned || v.id >= ex.vs.size()) continue;
        VStat& s = ex.vs[v.id];
        int barr = 0, tow = 0, walls = 0;
        for (int i : v.blds) {
            const uint8_t b = bld[size_t(i)];
            barr += b == B_BARRACKS, tow += b == B_TOWER, walls += isWallBld(b);
        }
        s.barr = uint8_t(std::min(barr, 255)), s.tow = uint8_t(std::min(tow, 255)), s.walls = uint8_t(std::min(walls, 255));
        const Kingdom& k = kingdoms[v.kingdom - 1];
        const int pol = v.kingdom < ex.policy.size() ? ex.policy[v.kingdom] : 0;
        const int drill = (k.techs >> TC_BRONZE & 1) + 2 * (k.techs >> TC_IRON & 1) + 3 * (k.techs >> TC_TACTICS & 1);
        s.cap = int16_t((3 + adults[v.id] * 35 / 100 + 3 * std::min(barr, 3) + drill) * (4 + pol) / 4);
        if (v.alert > 0) s.morale = std::min(100.f, s.morale + 1.5f); // a warned host stands firmer
    }
    // 2. watch towers: a tower that sees raiders sounds the alarm for its own village and the realm's villages nearby
    for (Village& v : villages) {
        if (!v.alive || v.planned || v.id >= ex.vs.size() || !ex.vs[v.id].tow || kingdoms[v.kingdom - 1].wars.empty()) continue;
        int foes = 0;
        forNear(float(v.x), float(v.y), 18.f, [&](Creature& o) { foes += !o.dead && isFolk(o.kind) && o.job == J_SOLDIER && atWar(v.kingdom, kingdomOf(o)); });
        if (!foes) continue;
        if (!v.alert && roll(*this, v.id, 5) < 0.15f) addLog("The watch tower of " + v.name + " sounded the alarm: " + std::to_string(foes) + " enemy soldiers", float(v.x), float(v.y));
        v.alert = std::max(v.alert, 200);
        for (Village& u : villages)
            if (u.alive && !u.planned && u.kingdom == v.kingdom && u.id != v.id && std::hypot(float(u.x - v.x), float(u.y - v.y)) < 26.f) u.alert = std::max(u.alert, 120);
    }
    // 3. soldiers mend at home, faster behind walls and with a barracks
    for (Creature& c : cr) {
        if (c.dead || !isFolk(c.kind) || c.job != J_SOLDIER || !c.village || c.village > villages.size()) continue;
        const Village& v = villages[c.village - 1];
        if (!v.alive || v.capture > 0 || v.id >= ex.vs.size() || std::fabs(c.x - float(v.x)) > 7.f || std::fabs(c.y - float(v.y)) > 7.f) continue;
        const float mh = maxHp(c);
        if (c.hp >= mh) continue;
        const VStat& s = ex.vs[v.id];
        c.hp = std::min(mh, c.hp + mh * 0.03f * (s.walls >= 8 ? 2.f : 1.f) * (s.barr ? 1.4f : 1.f));
    }
    // 4. armies by sea: a village at war with no enemy it can walk to sends a transport
    if (rules.war && rules.armies && tick % 128 == 0)
        for (Village& v : villages) {
            if (!v.alive || v.planned || v.id >= ex.vs.size() || v.attack || kingdoms[v.kingdom - 1].wars.empty() || v.pop < 12 || adults[v.id] < 8 || armyBroken(v)) continue;
            VStat& s = ex.vs[v.id];
            if (tick < s.seaAt || roll(*this, v.id, 41) > 0.5f) continue;
            std::vector<std::pair<float, Village*>> foes;
            for (Village& u : villages)
                if (u.alive && !u.planned && atWar(v.kingdom, u.kingdom)) {
                    const float d = std::hypot(float(u.x - v.x), float(u.y - v.y));
                    if (d < 90.f) foes.push_back({d, &u});
                }
            std::sort(foes.begin(), foes.end(), [](auto& a, auto& b) { return a.first < b.first; });
            bool sent = false;
            for (size_t i = 0; i < foes.size() && i < 3 && !sent; ++i) sent = seaLanding(v, *foes[i].second);
            s.seaAt = tick + (sent ? 700 : 300);
        }
    // 5. engines: defenders shoot fire arrows and pour oil on the engines at their walls
    if (!engines.empty())
        for (Engine& e : engines) {
            Village* to = village(e.to);
            Village* from = village(e.from);
            if (!to || !from || e.hp <= 0) continue;
            int arch = 0, men = 0;
            forNear(e.x, e.y, 8.f, [&](Creature& o) {
                if (o.dead || !isFolk(o.kind) || o.job != J_SOLDIER || kingdomOf(o) != to->kingdom) return;
                ++men;
                arch += weaponRange(o.weapon) > 2.f;
            });
            const float wood = heavyEngine(e.type) ? 0.2f : 1.f; // fire and oil barely scratch a tank
            if (arch) e.hp -= 6.f * wood * float(std::min(arch, 4)), addShot(FX_ARROW, float(to->x), float(to->y), e.x, e.y, 0.f); // the shafts are fire-tipped: the engine is wood
            if (men && std::hypot(e.x - float(to->x), e.y - float(to->y)) < float(9 + 2 * to->tier) && to->food >= 4.f && (tick / 32 + e.id) % 2 == 0) { // oil from the walls on whatever stands below
                e.hp -= 22.f * wood, to->food -= 2.f;
                addFx(FX_ACID, e.x, e.y, 1.2f);
                forNear(e.x, e.y, 3.f, [&](Creature& o) { if (!o.dead && isFolk(o.kind) && kingdomOf(o) == from->kingdom) o.hp -= 5.f; });
                if (roll(*this, e.id, 3) < 0.25f) addLog("Defenders of " + to->name + " poured burning oil on a " + std::string(kEngineNames[e.type]), e.x, e.y);
            }
        }
    // 6. fire arrows against wooden gates
    if (tick % 64 == 0)
        for (Village& v : villages) {
            if (!v.alive || v.planned || v.id >= ex.vs.size() || !ex.vs[v.id].walls || kingdoms[v.kingdom - 1].wars.empty()) continue;
            int g = -1;
            for (int i : v.blds)
                if (bld[size_t(i)] == B_GATE || bld[size_t(i)] == B_GATESHUT) { g = i; break; }
            if (g < 0) continue;
            int archers = 0;
            forNear(float(g % W) + 0.5f, float(g / W) + 0.5f, 9.f, [&](Creature& o) { archers += !o.dead && isFolk(o.kind) && o.job == J_SOLDIER && weaponRange(o.weapon) > 2.f && atWar(v.kingdom, kingdomOf(o)); });
            if (archers >= 2 && roll(*this, uint32_t(g), 11) < 0.12f * float(std::min(archers, 6)) / 3.f) {
                bld[size_t(g)] = B_RUIN, ++ex.wallsBreached, v.distTick = tick - 100000;
                ignite(g % W, g / W);
                addFx(FX_BLAST, float(g % W) + 0.5f, float(g / W) + 0.5f, 1.2f);
                addLog("Fire arrows burned a gate of " + v.name, float(g % W), float(g / W));
            }
        }
    // 7. every quarter: tired rulers turn to peace talks; every year: rulers at war send spies
    if ((tick / 32) % 7 == 0)
        for (War& w : wars) {
            if (w.end >= 0 || w.type == WT_SPITE || w.type == WT_DIVINE || !rules.diplomacy || !rules.plots) continue;
            const int score = warScore(w);
            for (int side = 0; side < 2; ++side) {
                const uint16_t r = side ? w.b : w.a, o = side ? w.a : w.b;
                if (!r || r > kingdoms.size() || !kingdoms[r - 1].alive || !kingdoms[r - 1].king) continue;
                const float p = 0.04f * warWeariness(r) + ((side ? -score : score) <= -10 ? 0.25f : 0.f);
                if (p > 0.f && roll(*this, uint32_t(w.start) ^ (uint32_t(r) * 131u), 53) < p) startPlot(PL_PEACE, r, o);
            }
        }
    if (tick % YEAR < 32)
        for (Kingdom& k : kingdoms)
            if (k.alive && k.king && !k.wars.empty() && roll(*this, k.id, 61) < (k.persona == 2 ? 0.45f : k.persona == 1 ? 0.3f : 0.2f)) sendSpy(k.id);
}

} // namespace dm
