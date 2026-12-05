// Save and load: one archive type walks the world in the same order for both directions.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>

#include "sim/World.hpp"

namespace dm {

static const char kMagic[8] = "DEMIURG";
constexpr uint32_t kSaveVersion = 70; // bump when any saved struct changes; old files are then refused

struct Archive {
    FILE* f;
    bool saving, ok = true;
    void raw(void* p, size_t n) {
        if (n && ok) ok = (saving ? std::fwrite(p, 1, n, f) : std::fread(p, 1, n, f)) == n;
    }
    template <class T> void pod(T& v) {
        static_assert(std::is_trivially_copyable_v<T>);
        raw(&v, sizeof v);
    }
    uint32_t count(size_t n) {
        uint32_t c = uint32_t(n);
        pod(c);
        if (!saving && c > (64u << 20)) ok = false, c = 0; // a corrupt length must not allocate gigabytes
        return ok ? c : 0;
    }
    template <class T> void vec(std::vector<T>& v) {
        v.resize(count(v.size()));
        raw(v.data(), v.size() * sizeof(T));
    }
    void str(std::string& s) {
        s.resize(count(s.size()));
        raw(s.data(), s.size());
    }
    template <class C, class F> void each(C& c, F&& f) {
        c.resize(count(c.size()));
        for (auto& e : c) f(e);
    }
};

static bool archive(World& w, Archive& a) {
    char magic[8];
    std::memcpy(magic, kMagic, 8);
    uint32_t version = kSaveVersion;
    a.pod(magic), a.pod(version);
    if (!a.ok || std::memcmp(magic, kMagic, 8) || version != kSaveVersion) return false;
    a.pod(w.W), a.pod(w.H), a.pod(w.seed), a.pod(w.tick), a.pod(w.rules), a.pod(w.rng), a.pod(w.nextId), a.pod(w.seenKinds);
    a.pod(w.pop), a.pod(w.births), a.pod(w.deaths);
    for (KindDef& k : w.kinds) { // the editable genes; names and the rest stay as built in
        for (float* g : {&k.size, &k.speed, &k.maxHp, &k.maxAge, &k.attack, &k.sight}) {
            a.pod(*g);
            a.ok = a.ok && *g >= 0.f && *g <= 100000.f; // also refuses NaN (boss beasts have thousands of health)
        }
        a.ok = a.ok && k.sight <= 40.f && k.speed <= 2.f;
    }
    a.pod(w.aggression), a.pod(w.kindTraits);
    for (float g : w.aggression) a.ok = a.ok && g >= 0.f && g <= 1.f;
    a.vec(w.tile), a.vec(w.elev), a.vec(w.veg), a.vec(w.fire), a.vec(w.bld), a.vec(w.own), a.vec(w.road), a.vec(w.ore), a.vec(w.biome), a.vec(w.burning);
    a.vec(w.cr), a.vec(w.hazards);
    a.each(w.boats, [&](Boat& b) { a.pod(b.id), a.pod(b.type), a.pod(b.task), a.pod(b.village), a.pod(b.dest), a.pod(b.dock), a.pod(b.x), a.pod(b.y), a.pod(b.tx), a.pod(b.ty), a.pod(b.hp), a.pod(b.timer), a.pod(b.cargo), a.pod(b.face), a.vec(b.path); });
    a.each(w.villages, [&](Village& v) {
        a.pod(v.id), a.pod(v.kingdom), a.pod(v.kind), a.pod(v.alive), a.pod(v.planned), a.pod(v.overseas), a.pod(v.tier), a.pod(v.x), a.pod(v.y);
        a.pod(v.pop), a.pod(v.adults), a.pod(v.houses), a.pod(v.farms), a.pod(v.food), a.pod(v.wood), a.pod(v.stone);
        a.str(v.name), a.pod(v.founded), a.pod(v.lastBirth), a.pod(v.lastSettle), a.pod(v.lastMigrant), a.pod(v.loyalty), a.pod(v.books), a.pod(v.arms);
        a.pod(v.culture), a.pod(v.faith), a.pod(v.motto), a.pod(v.mottoTier), a.pod(v.inno), a.pod(v.festival), a.pod(v.rare), a.pod(v.money), a.pod(v.mat), a.pod(v.alert), a.pod(v.metal), a.pod(v.parent), a.pod(v.attack), a.pod(v.captor), a.pod(v.capture), a.vec(v.blds), a.vec(v.dist), a.pod(v.distTick);
    });
    a.each(w.kingdoms, [&](Kingdom& k) {
        a.pod(k.id), a.pod(k.kind), a.pod(k.alive), a.pod(k.r), a.pod(k.g), a.pod(k.b);
        a.str(k.name), a.vec(k.wars), a.pod(k.founded), a.pod(k.pop), a.pod(k.villages), a.pod(k.king), a.str(k.kingName), a.pod(k.lore), a.pod(k.age), a.vec(k.allies), a.pod(k.creed), a.pod(k.dip), a.pod(k.faith), a.pod(k.overlord), a.pod(k.customs), a.pod(k.plan), a.pod(k.tech), a.pod(k.arcana), a.pod(k.focus), a.pod(k.techPts), a.pod(k.arcPts), a.pod(k.techs), a.pod(k.researching), a.pod(k.sci), a.pod(k.warTick), a.pod(k.alien), a.pod(k.alienPts), a.pod(k.ritualTick), a.pod(k.royal), a.pod(k.heir), a.pod(k.persona), a.pod(k.steward), a.pod(k.crownAt), a.pod(k.tax), a.pod(k.tribute), a.pod(k.seenKing), a.pod(k.seenAt), a.str(k.seenName), a.str(k.past), a.pod(k.hx), a.pod(k.hy), a.pod(k.hauntUntil);
    });
    a.each(w.subspecies, [&](Subspecies& sp) { a.pod(sp.kind), a.pod(sp.r), a.pod(sp.g), a.pod(sp.b), a.pod(sp.traits), a.pod(sp.genes), a.str(sp.name), a.pod(sp.loci), a.pod(sp.sorc), a.pod(sp.intel), a.pod(sp.focus); });
    a.each(w.wars, [&](War& x) { a.pod(x.type), a.pod(x.a), a.pod(x.b), a.pod(x.start), a.pod(x.end), a.pod(x.lossA), a.pod(x.lossB), a.str(x.name), a.pod(x.takenA), a.pod(x.takenB), a.pod(x.jailA), a.pod(x.jailB), a.pod(x.outcome); });
    a.vec(w.scaffolds), a.vec(w.blvl), a.vec(w.caravans), a.vec(w.kWarriors), a.vec(w.capitals), a.pod(w.supreme), a.vec(w.engines), a.pod(w.nextEngine), a.vec(w.strikes), a.pod(w.nextCaravan), a.pod(w.tripsDone), a.pod(w.caravansLost), a.vec(w.lineage), a.vec(w.heirlooms), a.vec(w.plots), a.vec(w.wrecks);
    a.each(w.families, [&](Family& f) { a.str(f.name), a.pod(f.kind), a.pod(f.members), a.pod(f.clan), a.pod(f.traits), a.pod(f.chief), a.pod(f.seat); });
    a.each(w.religions, [&](Religion& r) { a.str(r.name), a.pod(r.creed), a.pod(r.followers), a.pod(r.traits), a.pod(r.holy), a.pod(r.parent); });
    a.each(w.cultures, [&](Culture& c) { a.str(c.name), a.pod(c.kind), a.pod(c.traits), a.pod(c.festSeason), a.pod(c.lang), a.pod(c.parent), a.pod(c.founded), a.vec(c.eras), a.vec(c.eraFrom), a.pod(c.villages), a.pod(c.people); });
    a.each(w.books, [&](Book& b) { a.str(b.title), a.pod(b.author), a.pod(b.home), a.pod(b.at), a.pod(b.culture), a.pod(b.topic), a.pod(b.state), a.pod(b.kind), a.pod(b.written), a.pod(b.arrive); });
    a.each(w.relics, [&](std::string& n) { a.str(n); });
    a.each(w.log, [&](LogEntry& e) { a.pod(e.tick), a.str(e.text), a.pod(e.x), a.pod(e.y); });
    archiveExtras(a, w.ex); // Extras.hpp
    archiveGear(a, w.gs);   // Gear.hpp
    archiveAdventure(a, w.adv); // Adventure.hpp
    return a.ok;
}

void World::syncCaches() {
    syncPactsW1(); // alliance records first: the realms' effects read the pacts' levels
    allyReliefW1(true);
    refreshMods(); // realm effects are not saved
    for (Village& v : villages) if (v.alive && v.kingdom >= 1 && v.kingdom <= kingdoms.size()) v.fx = villageMods(v);
    spawners.clear();
    for (size_t i = 0; i < bld.size(); ++i) if (isSpawner(bld[i])) spawners.push_back(int(i)); // the spawner list is rebuilt, never saved
}

bool World::save(const std::string& path) {
    syncCaches(); // the cached trait effects are rebuilt now, exactly as a load rebuilds them, so a saved world and its loaded twin decide alike
    FILE* f = std::fopen((path + ".tmp").c_str(), "wb");
    if (!f) return false;
    Archive a{f, true};
    bool ok = archive(*this, a);
    ok = std::fclose(f) == 0 && ok;
    // Write to a temp file first so a failed save never destroys the previous one.
    return ok && std::rename((path + ".tmp").c_str(), path.c_str()) == 0;
}

bool World::load(const std::string& path) {
    monolithsKnown_ = false;
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    World w; // load into a scratch world: a bad file leaves the current one untouched
    Archive a{f, false};
    bool ok = archive(w, a);
    std::fclose(f);
    const size_t n = size_t(w.W) * size_t(w.H);
    ok = ok && w.W > 0 && w.H > 0 && w.tile.size() == n && w.elev.size() == n && w.veg.size() == n && w.fire.size() == n &&
         w.bld.size() == n && w.own.size() == n && w.road.size() == n && w.ore.size() == n && w.biome.size() == n;
    if (!ok) return false;
    // The file is trusted only as far as it is checked: every index it holds must be in range.
    for (uint8_t t : w.tile) ok &= t < T_COUNT;
    if (!ok) std::fprintf(stderr, "save check: bad tile\n");
    for (uint16_t o : w.own) ok &= o <= w.villages.size();
    for (const Scaffold& s : w.scaffolds) ok &= s.tile >= 0 && size_t(s.tile) < n && s.type < 255;
    for (uint8_t b : w.bld) ok &= b < B_COUNT || (b >= B_MOUND1 && b <= B_LAMP) || (b >= B_CWALL && b < B_BLD_END) || b == B_WORKSHOP || isSky(b) || isSpawner(b) || isXBuilding(b) || (b >= B_ADV0 && b < B_ADV_END); // building ids, then the wild block (mounds and nests)
    for (const Caravan& c : w.caravans) ok &= c.from >= 1 && c.from <= w.villages.size() && c.to >= 1 && c.to <= w.villages.size() && c.x >= 0 && c.y >= 0 && c.x < float(w.W) && c.y < float(w.H);
    for (const Engine& e : w.engines) ok &= e.from >= 1 && e.from <= w.villages.size() && e.to >= 1 && e.to <= w.villages.size() && e.type < EN_COUNT && e.x >= 0 && e.y >= 0 && e.x < float(w.W) && e.y < float(w.H);
    for (const Strike& t : w.strikes) ok &= t.x >= 0 && t.y >= 0 && t.x < float(w.W) && t.y < float(w.H) && t.kingdom <= w.kingdoms.size();
    ok &= w.blvl.empty() || w.blvl.size() == n;
    for (uint8_t l : w.blvl) ok &= l <= 2;
    for (int i : w.burning) ok &= i >= 0 && size_t(i) < n;
    for (auto& c : w.cr) {
        const bool good = c.kind < K_COUNT && c.rune < RU_COUNT && c.arune < RU_COUNT && c.calling < CL_COUNT && c.lvl <= 20 && c.bound <= w.kingdoms.size() && c.x >= 0 && c.y >= 0 && c.x < w.W && c.y < w.H && c.village <= w.villages.size() && c.follow <= w.villages.size();
        if (!good && ok) std::fprintf(stderr, "save check: creature %u kind %d at %.2f,%.2f village %u follow %u\n", c.id, int(c.kind), double(c.x), double(c.y), unsigned(c.village), unsigned(c.follow));
        ok &= good && c.weapon <= NITEMS && c.armor <= NITEMS && c.wq < Q_COUNT && c.aq < Q_COUNT; // kit ids index the item tables
    }
    for (size_t i = 0; i < w.villages.size(); ++i) {
        const Village& v = w.villages[i];
        ok &= v.id == i + 1 && v.kingdom >= 1 && v.kingdom <= w.kingdoms.size() && isFolk(v.kind) && v.kind < K_COUNT && w.in(v.x, v.y) &&
              v.attack <= w.villages.size() && v.parent <= w.villages.size() && v.captor <= w.kingdoms.size() && (v.dist.empty() || v.dist.size() == size_t(Village::FIELD) * Village::FIELD);
        ok &= v.tier <= 4;
        for (int b : v.blds) ok &= b >= 0 && size_t(b) < n;
    }
    for (size_t i = 0; i < w.kingdoms.size(); ++i) {
        ok &= w.kingdoms[i].id == i + 1 && isFolk(w.kingdoms[i].kind) && w.kingdoms[i].kind < K_COUNT;
        ok &= w.kingdoms[i].age <= 4 && w.kingdoms[i].overlord <= w.kingdoms.size() && w.kingdoms[i].tech <= 5 && w.kingdoms[i].arcana <= 5 && w.kingdoms[i].alien <= 5;
        for (uint16_t o : w.kingdoms[i].wars) ok &= o >= 1 && o <= w.kingdoms.size();
        for (uint16_t o : w.kingdoms[i].allies) ok &= o >= 1 && o <= w.kingdoms.size();
    }
    for (auto& v : w.villages) ok &= v.culture <= w.cultures.size() && v.faith <= w.religions.size();
    for (auto& c : w.cr) ok &= c.cult <= w.cultures.size() && c.sub <= w.subspecies.size();
    for (auto& sp : w.subspecies) {
        ok &= sp.kind < K_COUNT && !(sp.genes >> GENES);
        for (uint8_t l : sp.loci) ok &= l <= GENES;
    }
    for (auto& r : w.religions) ok &= r.parent <= w.religions.size() && r.creed < CREEDS && r.traits < (1u << FTRAITS);
    for (auto& f : w.families) ok &= f.traits < (1u << KTRAITS) && f.seat <= w.villages.size() && f.kind < K_COUNT;
    for (auto& k : w.kingdoms) ok &= k.customs < (1ull << CUSTOMS) && k.royal <= w.families.size() && k.plan < PLANS;
    for (auto& c : w.cultures) ok &= isFolk(c.kind) && c.kind < K_COUNT && !c.eras.empty() && c.eras.size() == c.eraFrom.size() && c.parent <= w.cultures.size() && c.traits < (1ull << CTRAITS);
    for (auto& b : w.books) ok &= b.topic < BKT_COUNT && b.state <= BS_BURNED && b.at <= w.villages.size() && b.home <= w.villages.size() && b.kind < K_COUNT;
    for (const Boat& b : w.boats) {
        ok &= b.type < BT_COUNT && b.task < BK_COUNT && b.village >= 1 && b.village <= w.villages.size() && b.dest <= w.villages.size() && b.dock >= -1 && b.dock < int(n) &&
              b.x >= 0 && b.y >= 0 && b.x < float(w.W) && b.y < float(w.H) && b.tx >= 0 && b.ty >= 0 && b.tx < float(w.W) && b.ty < float(w.H) && b.hp == b.hp && (b.face == 1 || b.face == -1);
        for (int i : b.path) ok &= i >= 0 && size_t(i) < n;
    }
    for (const Hazard& h : w.hazards) ok &= h.type <= H_WHIRL && h.r >= 0 && h.r <= 400 && std::isfinite(h.x) && std::isfinite(h.y) && std::isfinite(h.vx) && std::isfinite(h.vy); // a huge radius would loop for ages (found by the corrupt-save fuzz)
    for (const Heirloom& h : w.heirlooms) ok &= h.item <= NITEMS;
    for (const Wreck& wr : w.wrecks) ok &= wr.tile >= 0 && size_t(wr.tile) < n;
    for (const Plot& p : w.plots) ok &= p.kingdom >= 1 && p.kingdom <= w.kingdoms.size() && p.target >= 1 && p.target <= w.kingdoms.size() && p.type < PL_COUNT;
    ok &= w.extrasValid() && w.gearValid() && w.advValid();
    if (!ok) { std::fprintf(stderr, "save check: village or realm table is out of range\n"); return false; }
    w.gw = (w.W + CS - 1) / CS, w.gh = (w.H + CS - 1) / CS;
    w.cellStart.assign(size_t(w.gw) * w.gh + 1, 0);
    *this = std::move(w);
    for (const Infection& f : ex.infected) ex.dmap[f.id] = f.disease; // the lookups that are not saved
    for (Subspecies& sp : subspecies) synergize(sp);
    syncCaches();
    for (size_t i = 0; i < ex.heat.size(); ++i) if (std::abs(ex.heat[i]) >= 40) ex.active.push_back(int(i));
    return true;
}

} // namespace dm
