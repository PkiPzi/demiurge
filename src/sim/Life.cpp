// Life events (wiki: Happiness, Books). A person's mood rises and falls with what happens to them: a child, a crown, a death in the family, a book read.
// Villagers read the books on their village's shelves and come away a little wiser (and sometimes a little changed).
#include <algorithm>
#include <cmath>

#include "sim/World.hpp"

namespace dm {

void World::mourn(const Creature& dead) { // a death in the family (-20), a lost lover (-40), a lost child (-60)
    if (!dead.village || !isFolk(dead.kind)) return;
    const Lineage* l = nullptr;
    for (const Lineage& e : lineage) if (e.id == dead.id) { l = &e; break; }
    uint32_t partner = 0;
    for (const Couple& c : ex.couples) if (c.a == dead.id) partner = c.b; else if (c.b == dead.id) partner = c.a;
    forNear(dead.x, dead.y, 14.f, [&](Creature& o) {
        if (o.dead || o.village != dead.village || !isFolk(o.kind)) return;
        if (o.id == partner) bump(o, -40);
        else if (l && (o.id == l->mother || o.id == l->father)) bump(o, dead.age < kinds[dead.kind].adultAge ? -60 : -20);
    });
}

void World::readStep(Village& v) { // one adult of the village reads a shelved book (yearly)
    // (hash-based picks, not the world rng: this yearly pass must not shift every other random event)
    std::vector<Book*> shelf;
    for (Book& b : books) if (b.state == BS_SHELVED && b.at == v.id) shelf.push_back(&b);
    if (shelf.empty()) return;
    Book* pick = shelf[size_t(cataRand(uint32_t(seed), uint32_t(tick), v.id * 131u + 1u) * float(shelf.size())) % shelf.size()];
    std::vector<Creature*> readers;
    forNear(float(v.x), float(v.y), 12.f, [&](Creature& c) { if (!c.dead && c.village == v.id && isFolk(c.kind) && c.age >= kinds[c.kind].adultAge) readers.push_back(&c); });
    if (readers.empty()) return;
    Creature* reader = readers[size_t(cataRand(uint32_t(seed), uint32_t(tick), v.id * 131u + 2u) * float(readers.size())) % readers.size()];
    const bool attentive = v.culture && v.culture <= cultures.size() && (cultures[v.culture - 1].traits >> CI_READLOVERS & 1);
    const int gain = attentive ? 2 : 1;
    auto up = [&](uint8_t& s) { s = uint8_t(std::min(100, int(s) + gain)); };
    int mood = 10; // reading is a pleasure (wiki: +10)
    switch (pick->topic) {
        case BKT_FARMING: up(reader->steward), up(reader->intel), mood = 0; break;
        case BKT_WAR: up(reader->warfare), up(reader->intel); break;
        case BKT_MEDICINE: up(reader->intel), mood = 14; break;
        case BKT_SEA: mood = 16; break;
        case BKT_TECH: up(reader->intel), up(reader->intel), mood = 2; break;
        case BKT_ARCANE: up(reader->intel), reader->mana = 100; break;
        case BKT_HISTORY: up(reader->warfare), up(reader->dip), up(reader->intel), mood = 12; break;
        default: mood = 14; break; // faith: comfort
    }
    bump(*reader, mood), gainXp(*reader, 6); // a book teaches
    if (pick->culture && pick->culture != v.culture && pick->culture <= cultures.size() && v.culture && cataRand(uint32_t(seed), uint32_t(tick), v.id * 131u + 3u) < 0.06f) { // a book from abroad may carry its culture across
        const Culture& mine = cultures[v.culture - 1];
        if (!(mine.traits >> CI_TRUEROOTS & 1) && pick->kind == v.kind) {
            addLog("Readers in " + v.name + " took up the ways of the " + cultures[pick->culture - 1].name + " from a book", float(v.x), float(v.y));
            v.culture = pick->culture;
        }
    }
}

} // namespace dm
