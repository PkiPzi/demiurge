// What traits and strain genes do beyond their plain multipliers (Traits.cpp): rolling and inheriting them, strains, on-hit and per-tick specials.
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

CTraits World::rollTraits() {
    CTraits t = 0;
    for (int b = 0; b < 16; ++b) // the original sixteen, as always
        if (rng.below(16) == 0) t |= 1ull << b;
    if (rng.chance(0.12f)) t |= randomTrait(rng); // the wider set is rarer, and the rare ones rarer still
    return addTraits(0, t);
}

CTraits World::inherit(CTraits a, CTraits b) {
    const uint64_t mask = rng.next64();
    CTraits t = (a & mask) | (b & ~mask);
    if (rng.chance(mutationRate)) t ^= randomTrait(rng); // mutation: a trait appears, or the one it hit disappears
    if (rules.mutantBox && rng.chance(0.3f)) t = addTraits(t, randomTrait(rng)); // a new strain: one extra random trait
    if (rules.geneSpaghetti && rng.chance(0.12f)) { // a tangle: several random traits at once, good and bad
        t = 0;
        for (int n = 3 + rng.below(3); n > 0; --n) t = addTraits(t, randomTrait(rng));
    }
    // Drift pulls every trait toward 50% when nothing selects against it (a toggled mutation is symmetric): after a hundred years of short-lived
    // generations Volatile, Pyromaniac and the rest sat in a tenth of all animals and burnt the world. A little loss per trait per birth makes
    // the equilibrium share about gain/(gain+loss): common traits ~20%, rare ones a few percent. (shortcut: flat 1%, not per-trait.)
    for (CTraits b = t; b; b &= b - 1)
        if (rng.chance(0.01f)) t &= ~(b & -b);
    return addTraits(0, t);
}

void synergize(Subspecies& s) {
    s.gold = s.weak = 0;
    for (uint8_t& l : s.loci)
        if (l && (l > GENES || !(s.genes >> (l - 1) & 1))) l = 0; // a gene the strain lost leaves its cell
    for (int y = 0; y < LOCI_H; ++y)
        for (int x = 0; x < LOCI_W; ++x) {
            const int g = s.loci[y * LOCI_W + x] - 1;
            if (g < 0 || !kGenes[g].good) continue;
            static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
            int neighbours = 0, matching = 0;
            bool weakened = false;
            for (int side = 0; side < 4; ++side) {
                const int nx = x + dx[side], ny = y + dy[side];
                if (nx < 0 || ny < 0 || nx >= LOCI_W || ny >= LOCI_H) continue; // the edge of the chromosome asks for nothing
                const int n = s.loci[ny * LOCI_W + nx] - 1;
                if (n < 0) continue;
                ++neighbours;
                weakened |= !kGenes[n].good;
                matching += geneNode(g, side) == geneNode(n, (side + 2) & 3);
            }
            if (weakened) s.weak |= 1u << g;
            else if (neighbours && matching == neighbours) s.gold |= 1u << g;
        }
}

int World::strainFrom(const Creature& parent, uint32_t genes, CTraits traits) {
    if (subspecies.size() >= 200 || parent.kind >= K_COUNT) return 0;
    static const struct { const char* name; uint8_t r, g, b; } looks[] = {
        {"Crimson", 255, 140, 140}, {"Amber", 255, 200, 110}, {"Verdant", 170, 240, 150}, {"Azure", 150, 190, 255},
        {"Violet", 214, 160, 255}, {"Ashen", 190, 190, 200}, {"Golden", 255, 236, 140}, {"Midnight", 110, 110, 160}, {"Ivory", 255, 250, 240}, {"Rust", 240, 160, 110}};
    constexpr int N = int(sizeof looks / sizeof looks[0]);
    std::string base = kinds[parent.kind].name;
    for (auto& ch : base) ch = char(tolower(ch));
    auto taken = [&](const std::string& n) {
        for (const Subspecies& s : subspecies)
            if (s.name == n) return true;
        return false;
    };
    const int first = rng.below(N);
    int pick = first;
    for (int i = 0; i < N && taken(std::string(looks[(first + i) % N].name) + " " + base); ++i) pick = (first + i + 1) % N; // a name nobody uses yet, if any is left
    Subspecies s;
    s.kind = parent.kind, s.r = looks[pick].r, s.g = looks[pick].g, s.b = looks[pick].b, s.traits = traits, s.genes = genes;
    s.name = std::string(looks[pick].name) + " " + base;
    for (int n = 2; taken(s.name); ++n) s.name = std::string(looks[pick].name) + " " + base + " " + std::to_string(n);
    subspecies.push_back(s);
    return int(subspecies.size());
}

int World::newStrain(Creature& c, const char* name) {
    const int i = strainFrom(c, genesOf(c), c.traits);
    if (!i) return 0;
    c.sub = uint16_t(i);
    if (name && *name) subspecies[size_t(i - 1)].name = name;
    return i;
}

void World::removeStrain(int index) {
    if (index < 0 || size_t(index) >= subspecies.size()) return;
    const uint16_t gone = uint16_t(index + 1);
    auto fix = [&](Creature& c) { c.sub = c.sub == gone ? 0 : c.sub > gone ? uint16_t(c.sub - 1) : c.sub; };
    for (auto& c : cr) fix(c);
    for (auto& c : born_) fix(c);
    subspecies.erase(subspecies.begin() + index);
    if (size_t(index) < subCount.size()) subCount.erase(subCount.begin() + index);
}

void World::maybeBranch(Creature& kid, const Creature& parent) {
    const float rate = 0.004f * (mutationRate / 0.08f) * (rules.mutantBox ? 4.f : 1.f) * (rules.geneSpaghetti ? 4.f : 1.f); // the Genes tab's mutation rate scales it
    if (isFolk(kid.kind) || subspecies.size() >= 200 || !rng.chance(rate)) return;
    if (kid.sub && kid.sub <= subspecies.size()) { // a strain drifts: its young gain a gene, or lose one, and found a branch of their own
        const Subspecies ps = subspecies[kid.sub - 1];
        uint32_t g = ps.genes;
        if (g && rng.chance(0.3f)) {
            int bits[GENES], n = 0;
            for (int i = 0; i < GENES; ++i)
                if (g >> i & 1) bits[n++] = i;
            g &= ~(1u << bits[rng.below(n)]);
        } else g = addGenes(g, randomGene(rng, g));
        if (g == ps.genes) return;
        const int i = strainFrom(parent, g, ps.traits);
        if (!i) return;
        kid.sub = uint16_t(i);
        if (subspecies.size() % 3 == 1) addLog("The " + ps.name + " strain branched: the " + subspecies[size_t(i - 1)].name, kid.x, kid.y);
        return;
    }
    const int i = strainFrom(parent, rng.chance(0.6f) ? randomGene(rng) : 0, randomTrait(rng));
    if (!i) return;
    kid.sub = uint16_t(i);
    if (subspecies.size() % 3 == 1) addLog("A new strain emerged: the " + subspecies[size_t(i - 1)].name, kid.x, kid.y);
}

float World::atkMul(const Creature& c) const {
    float m = mod(c, &CrMods::atk);
    if ((c.traits & TR_BERSERK) && c.hp < maxHp(c) * 0.5f) m *= 1.6f;
    return m;
}

bool World::passableFor(const Creature& c, float x, float y) const {
    if (passable(kinds[c.kind], x, y)) return true;
    if (!c.sub && !(c.traits & TR_LAVAWALK)) return false;
    if (x < 0 || y < 0 || x >= W || y >= H) return false;
    const Tile t = Tile(tile[idx(int(x), int(y))]);
    if (t == T_WALL) return false;
    if ((c.traits & TR_LAVAWALK) && t == T_LAVA) return true;
    const uint32_t g = genesOf(c);
    return (g & GN_HOVER) || ((g & GN_AQUATIC) && t == T_DEEP);
}

void World::onHit(Creature& c, Creature& v, float damage) {
    c.stam = uint8_t(std::max(0, int(c.stam) - 3)); // every blow tires the arm
    if (isFolk(c.kind) && c.weapon && rng.chance(0.15f)) wearItem(c, SL_WEAPON, 2); // blows chip the blade, and take the edge off the armour that meets them
    if (isFolk(v.kind) && damage > 0.f) {
        if (v.armor && rng.chance(0.2f)) wearItem(v, SL_ARMOR, 2);
        if (v.gear[0] && rng.chance(0.12f)) wearItem(v, SL_HELM, 2);
    }
    const CTraits t = c.traits | (c.sub ? impliedTraits(genesOf(c)) : 0);
    if (t & TR_VENOM) v.st[ST_POISON] = std::max<uint16_t>(v.st[ST_POISON], 300);
    if (t & TR_VAMPIRIC) c.hp = std::min(maxHp(c), c.hp + damage * 0.33f);
    if ((t & TR_CRUSHING) && rng.chance(0.15f)) v.st[ST_STUN] = std::max<uint16_t>(v.st[ST_STUN], 30);
    if ((t & TR_CARRIER) && !v.sick && !v.immune && !(v.traits & TR_IMMUNE) && rng.chance(0.4f)) v.sick = 600;
    if (t & TR_FIREBREATH) {
        if (!(v.traits & (TR_FIREPROOF | TR_PYRO | TR_LAVAWALK))) v.st[ST_BURN] = std::max<uint16_t>(v.st[ST_BURN], 150);
        ignite(int(v.x), int(v.y));
    }
    if ((v.traits & TR_THORNY) && (v.x - c.x) * (v.x - c.x) + (v.y - c.y) * (v.y - c.y) < 6.f) { // only what is close enough to touch it bleeds
        c.hp -= std::max(0.5f, damage * 0.2f);
        addFx(FX_HIT, c.x, c.y, 0);
    }
}

void World::onKill(Creature& c, Creature& victim) {
    if (c.job == J_SOLDIER && isFolk(c.kind) && c.village && c.village < ex.vs.size()) { // the host keeps score, and the chronicle marks its round numbers
        VStat& s = ex.vs[c.village];
        static const uint16_t marks[] = {10, 25, 50, 100, 250, 500};
        if (s.felled < 65535) ++s.felled;
        if (s.rank < 6 && s.felled >= marks[s.rank]) addLog(hostName(c.village) + " has felled " + std::to_string(marks[s.rank]) + " foes", c.x, c.y), ++s.rank;
    }
    gainXp(c, 12 + std::min(20, int(kinds[victim.kind].maxHp / 15.f)) + (isMonster(victim.kind) ? 10 : 0)); // a kill teaches (Levels.cpp)
    if (isFolk(c.kind) && isFolk(victim.kind) && victim.weapon && victim.wq > c.wq && !itemCursed(victim.wseed) && (c.st[ST_OUTLAW] || c.job == J_SOLDIER)) { // the victor takes a better blade from the fallen (wiki: Equipment, stealing)
        if (victim.wq >= Q_RARE) addLog(nameOf(c) + " took " + gearLabel(SL_WEAPON, victim.weapon, victim.wq, victim.wseed, 0) + " from " + nameOf(victim), c.x, c.y);
        c.weapon = victim.weapon, c.wq = victim.wq, c.wseed = victim.wseed, c.rune = victim.rune, c.wear[SL_WEAPON] = victim.wear[SL_WEAPON];
        victim.weapon = 0, victim.wq = 0, victim.wseed = 0, victim.rune = 0;
    }
    if (c.traits & TR_BLOODLUST) c.hp = std::min(maxHp(c), c.hp + maxHp(c) * 0.25f), c.food = std::min(1.f, c.food + 0.15f);
}

// A second life: Undying rises once and is spent; the Favourite is spared again and again, but only now and then.
void World::secondLife(Creature& c, float mh) {
    if ((c.traits & TR_UNDYING) && rng.chance(0.85f)) {
        c.hp = mh * 0.6f, c.traits &= ~TR_UNDYING, c.sick = 0, c.st[ST_BURN] = c.st[ST_POISON] = 0;
        addFx(FX_SPARK, c.x, c.y, 2.f);
    } else if ((c.traits & TR_FAVOURITE) && rng.chance(0.4f)) {
        c.hp = mh * 0.25f;
        addFx(FX_SPARK, c.x, c.y, 1.6f);
    }
}

void World::explode(Creature& c) { // a Volatile creature's death: a burst of flame and shrapnel
    addFx(FX_BLAST, c.x, c.y, 1.4f);
    forNear(c.x, c.y, 2.5f, [&](Creature& o) {
        if (o.dead || &o == &c) return;
        hurt(o, 14.f);
        if (!(o.traits & (TR_FIREPROOF | TR_PYRO | TR_LAVAWALK))) o.st[ST_BURN] = std::max<uint16_t>(o.st[ST_BURN], 120);
    });
    if (rng.chance(0.4f)) ignite(int(c.x) + rng.below(5) - 2, int(c.y) + rng.below(5) - 2); // one spark now and then, not three: a tenth of all deaths used to light the land
}

void World::traitStep(Creature& c, float mh) {
    const CTraits t = c.traits;
    if ((t & TR_LIGHTSLEEP) && c.st[ST_SLEEP] > 1) --c.st[ST_SLEEP]; // sleep runs out twice as fast
    if (t & TR_MADPROOF) c.mad = 0;
    if (t & TR_VENOMPROOF) c.st[ST_POISON] = 0;
    if (t & TR_HEXPROOF) c.st[ST_CURSE] = 0;
    if (t & (TR_PYRO | TR_LAVAWALK)) c.st[ST_BURN] = 0;
    if ((t & TR_TROLLBLOOD) && c.hp > 0 && c.hp < mh) c.hp = std::min(mh, c.hp + mh / 120);
    if ((t & TR_PYRO) && rng.chance(0.00006f)) ignite(int(c.x), int(c.y)); // cannot help itself
    if ((t & TR_CLUMSY) && rng.chance(0.0006f)) c.st[ST_STUN] = std::max<uint16_t>(c.st[ST_STUN], 30), addFx(FX_DUST, c.x, c.y, 1.f);
    const uint32_t g = genesOf(c);
    const bool winter = (t & (TR_FROSTHARDY | TR_COLDBLOOD)) || (g & GN_COLDRES) ? season() > 0.75f : false;
    if (winter && ((t & TR_FROSTHARDY) || (g & GN_COLDRES))) {
        c.food = std::min(1.f, c.food + kinds[c.kind].metab * 0.3f); // eats three tenths less in the cold
        if ((t & TR_FROSTHARDY) && c.hp > 0 && c.hp < mh) c.hp = std::min(mh, c.hp + mh / 1500);
    }
    if (((tick + c.id) & 15) == 0 && (t & TR_MENDER))
        forNear(c.x, c.y, 3.f, [&](Creature& o) {
            if (!o.dead && o.kind == c.kind && o.hp > 0 && o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + maxHp(o) * 0.03f);
        });
    if (((tick + c.id) & 63) == 0 && isFolk(c.kind)) { // skills a trait guarantees
        if (t & TR_WISE) c.intel = std::max<uint8_t>(c.intel, 80);
        if (t & TR_AMBITIOUS) c.warfare = std::max<uint8_t>(c.warfare, 60), c.steward = std::max<uint8_t>(c.steward, 60);
        if (t & TR_HEROIC) c.warfare = std::max<uint8_t>(c.warfare, 70);
        if (t & TR_CHARISMA) c.dip = std::max<uint8_t>(c.dip, 85);
    }
    if (g && ((tick + c.id) & 31) == 0) { // strain genes that feed or green the land
        if (g & GN_SCAVENGE)
            for (const Grave& gr : graves)
                if ((gr.x - c.x) * (gr.x - c.x) + (gr.y - c.y) * (gr.y - c.y) < 16.f) {
                    c.food = std::min(1.f, c.food + 0.12f);
                    break;
                }
        if (g & GN_POLLEN) {
            const int i = idx(int(c.x), int(c.y));
            if (tile[i] == T_GRASS || tile[i] == T_FOREST) veg[i] = uint8_t(std::min(255, veg[i] + 25));
        }
    }
}

} // namespace dm
