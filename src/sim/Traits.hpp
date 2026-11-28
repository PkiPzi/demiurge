#pragma once
// The trait catalogue: what makes one realm, culture, clan or faith different from another. Each set is one X-macro list, so a trait's id, name, help text,
// category, rarity, exclusive group and numeric effects live on a single line (and tools/pixel_icons.py reads the same lines to draw its icon).
//   realm   = Kingdom::customs (uint64)  - how the crown rules, builds, fights and learns
//   culture = Culture::traits (uint64)   - a people's ways
//   clan    = Family::traits (uint32)    - what a bloodline is known for; works on its members and the village that is its seat
//   faith   = Religion::traits (uint32)  - the blessings of a faith (the first six also have special code in Culture.cpp)
// Effects are additive "mods" on a few channels (see ModCh); special behaviour (succession, town plans, statues) is coded where it happens, keyed on the CU_* masks.
#include <cstdint>
#include <string>

namespace dm {

enum TraitSet : uint8_t { TS_REALM, TS_CULTURE, TS_CLAN, TS_FAITH, TS_COUNT };
enum TraitCat : uint8_t { CAT_HARMONY, CAT_ARCH, CAT_SUCCESSION, CAT_KNOWLEDGE, CAT_WARFARE, CAT_WEAPONS, CAT_HAPPINESS, CAT_WORLDVIEW, CAT_FATE, CAT_ECONOMY, CAT_SPIRIT, CAT_KIN, CAT_COUNT };
enum TraitRarity : uint8_t { R_COMMON, R_UNCOMMON, R_RARE, R_EPIC, R_LEGEND, R_COUNT };
enum TraitGroup : uint8_t { G_NONE, G_SUCC, G_PLAN, G_DENSITY, G_WARMOOD, G_MOOD }; // traits in one group (within a set) exclude each other

// Effect channels. Village-level ones are applied every village step (32 ticks, 28 a year); realm-level ones are read where the realm decides.
enum ModCh : uint8_t {
    MOD_FOOD,   // +0.2 = a little over one extra food per step for a village of 30
    MOD_FISH,   // food per dock per step
    MOD_STONE,  // quarried stone (per mine)
    MOD_LORE,   // fraction of the realm's baseline learning
    MOD_LOYAL,  // loyalty points per step
    MOD_JOY,    // mood points of everyone it touches
    MOD_ARMS,   // armoury points per step
    MOD_ARMY,   // fraction of the people who take up arms in a war
    MOD_DMG,    // fraction more damage dealt
    MOD_DEF,    // fraction less damage taken
    MOD_WAR,    // fraction more (or less) often the realm starts wars
    MOD_SETTLE, // fraction more often settlers go out
    MOD_HOUSE,  // fraction more houses fit
    MOD_GROW,   // fraction faster births
    MOD_HEAL,   // healing of everyone near
    MOD_TOWER,  // fraction more damage from watch towers
    MOD_TECH,   // technology research per step
    MOD_ARC,    // sorcery research per step
    MOD_BOOK,   // fraction more books written
    MOD_N
};
struct Mods {
    float v[MOD_N] = {};
    float& operator[](int i) { return v[i]; }
    float operator[](int i) const { return v[i]; }
    Mods& operator+=(const Mods& o) { for (int i = 0; i < MOD_N; ++i) v[i] += o.v[i]; return *this; }
};
struct ModEff { uint8_t ch; float v; };
struct TraitInfo {
    const char* id; // lower-case id; the icon is i_trait_<set>_<id>
    const char* name;
    const char* help;
    uint8_t cat, rarity, group;
    ModEff eff[3];
};

// X(id, name, help, category, rarity, group, effects...)
#define REALM_TRAITS(X) \
    X(CLOSE, "Close Quarters", "Half as many houses again fit in each settlement.", CAT_ARCH, R_COMMON, G_DENSITY, {MOD_HOUSE, 0.5f}) \
    X(SPACIOUS, "Wide Hearths", "Settlements hold a fifth fewer houses, but their people live well: extra food.", CAT_ARCH, R_COMMON, G_DENSITY, {MOD_HOUSE, -0.2f}, {MOD_FOOD, 1.0f}) \
    X(TOWERS, "Tower Lovers", "Two more watch towers per settlement, and they shoot a little harder.", CAT_ARCH, R_UNCOMMON, G_NONE, {MOD_TOWER, 0.15f}) \
    X(GRID, "Gridwrights", "Every settlement is laid out on a strict grid.", CAT_ARCH, R_UNCOMMON, G_PLAN) \
    X(RINGS, "Ring Builders", "Every settlement grows in rings around its hall.", CAT_ARCH, R_UNCOMMON, G_PLAN) \
    X(DIPLOMAT, "Diplomat's Seat", "The most gifted talker among the adults is crowned.", CAT_SUCCESSION, R_COMMON, G_SUCC) \
    X(ELDER, "Elder's Seat", "The oldest adult is crowned.", CAT_SUCCESSION, R_COMMON, G_SUCC) \
    X(YOUTH, "Young Blood", "The youngest adult is crowned.", CAT_SUCCESSION, R_COMMON, G_SUCC) \
    X(WARLORD, "Warlord's Crown", "The deadliest adult is crowned, and the realm hits a little harder for it.", CAT_SUCCESSION, R_UNCOMMON, G_SUCC, {MOD_DMG, 0.05f}) \
    X(SAGE, "Sage Throne", "The cleverest adult is crowned; the realm learns a little faster.", CAT_SUCCESSION, R_RARE, G_SUCC, {MOD_LORE, 0.15f}) \
    X(ROYAL, "Royal Blood", "The crown stays in one house: the best adult of the royal clan inherits it. Loyal subjects.", CAT_SUCCESSION, R_UNCOMMON, G_NONE, {MOD_LOYAL, 0.15f}) \
    X(READERS, "Attentive Readers", "The realm learns half again as fast.", CAT_KNOWLEDGE, R_COMMON, G_NONE, {MOD_LORE, 0.5f}) \
    X(TINKERERS, "Tinkerers", "Workshops race ahead: technology research is quicker.", CAT_KNOWLEDGE, R_UNCOMMON, G_NONE, {MOD_TECH, 1.0f}) \
    X(MYSTICS, "Mystics' Circle", "Sorcery research is quicker.", CAT_KNOWLEDGE, R_UNCOMMON, G_NONE, {MOD_ARC, 1.0f}) \
    X(QUICKWITS, "Fast Learners", "Learning, technology and sorcery all come faster.", CAT_KNOWLEDGE, R_RARE, G_NONE, {MOD_LORE, 0.3f}, {MOD_TECH, 0.5f}, {MOD_ARC, 0.5f}) \
    X(DRILL, "Iron Discipline", "More of the people take up arms in a war.", CAT_WARFARE, R_COMMON, G_NONE, {MOD_ARMY, 0.2f}) \
    X(BERSERK, "Berserk Pride", "Fighters hit much harder and guard themselves less.", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_DMG, 0.15f}, {MOD_DEF, -0.08f}) \
    X(SHIELDWALL, "Shield Wall", "Fighters take a seventh less damage.", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_DEF, 0.15f}) \
    X(RAIDERS, "Raiding Tradition", "The realm starts wars far more often, and more of its people march.", CAT_WARFARE, R_UNCOMMON, G_WARMOOD, {MOD_WAR, 0.6f}, {MOD_ARMY, 0.1f}) \
    X(VETERANS, "Veteran Cadre", "Seasoned fighters: harder blows and a busy armoury.", CAT_WARFARE, R_RARE, G_NONE, {MOD_DMG, 0.1f}, {MOD_ARMS, 0.15f}) \
    X(SMITHS, "Smiths' Guild", "The armoury fills faster.", CAT_WEAPONS, R_COMMON, G_NONE, {MOD_ARMS, 0.3f}) \
    X(ARCHERS, "Archers' Creed", "Watch towers shoot much harder.", CAT_WEAPONS, R_UNCOMMON, G_NONE, {MOD_TOWER, 0.4f}) \
    X(BLADES, "Blade Lovers", "Every blow lands a tenth harder.", CAT_WEAPONS, R_UNCOMMON, G_NONE, {MOD_DMG, 0.1f}) \
    X(SERENE, "Serenity", "The realm rarely starts wars.", CAT_HARMONY, R_COMMON, G_WARMOOD, {MOD_WAR, -0.75f}) \
    X(PEACEMAKERS, "Open Hands", "Fewer wars, and warmer feeling toward strangers.", CAT_HARMONY, R_UNCOMMON, G_WARMOOD, {MOD_WAR, -0.4f}, {MOD_LOYAL, 0.1f}) \
    X(FESTIVE, "Festive Spirit", "Everyone in the realm is a little happier.", CAT_HAPPINESS, R_COMMON, G_MOOD, {MOD_JOY, 10.f}) \
    X(GOSSIPS, "Gossip Lovers", "Idle chatter keeps people cheerful and attached to home.", CAT_HAPPINESS, R_COMMON, G_NONE, {MOD_JOY, 5.f}, {MOD_LOYAL, 0.1f}) \
    X(STOIC, "Stoic Duty", "Joyless but dutiful: very loyal, a little gloomy.", CAT_HAPPINESS, R_COMMON, G_MOOD, {MOD_JOY, -4.f}, {MOD_LOYAL, 0.45f}) \
    X(STATUES, "Statue Lovers", "Kings are honoured with statues when they die, and statues are worth double.", CAT_WORLDVIEW, R_COMMON, G_NONE, {MOD_LOYAL, 0.1f}) \
    X(ANCESTORS, "Ancestor Reverence", "The dead are remembered at every hearth: loyal, content villages.", CAT_WORLDVIEW, R_COMMON, G_NONE, {MOD_LOYAL, 0.3f}, {MOD_JOY, 2.f}) \
    X(MANDATE, "Divine Mandate", "The crown is holy: great loyalty, a little less curiosity.", CAT_WORLDVIEW, R_RARE, G_NONE, {MOD_LOYAL, 0.5f}, {MOD_LORE, -0.1f}) \
    X(LUCKY, "Lucky Stars", "Wounds close faster and the harvest is kinder.", CAT_FATE, R_RARE, G_NONE, {MOD_HEAL, 0.3f}, {MOD_FOOD, 0.1f}) \
    X(CHOSEN, "Chosen Realm", "Fate smiles: harder blows, tougher fighters, fuller cradles.", CAT_FATE, R_LEGEND, G_NONE, {MOD_DMG, 0.1f}, {MOD_DEF, 0.1f}, {MOD_GROW, 0.2f}) \
    X(DOOMED, "Doomed Banner", "A black omen hangs over the realm: weak guard, low spirits, wavering loyalty.", CAT_FATE, R_UNCOMMON, G_NONE, {MOD_DEF, -0.12f}, {MOD_JOY, -5.f}, {MOD_LOYAL, -0.2f}) \
    X(PLAGUEBORN, "Plague-Touched", "Sickness lingers and the cradles stay half empty.", CAT_FATE, R_RARE, G_NONE, {MOD_HEAL, -0.3f}, {MOD_GROW, -0.2f}) \
    X(EXPAND, "Expansionists", "Settlers go out twice as often.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_SETTLE, 1.0f}) \
    X(MASONS, "Stonewrights", "Mines bring up half again as much stone.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_STONE, 0.5f}) \
    X(GRANARY, "Granary Pride", "Full granaries: extra food in every village.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_FOOD, 0.3f}) \
    X(SEALORDS, "Sea Lords", "Docks bring in far more fish.", CAT_ECONOMY, R_UNCOMMON, G_NONE, {MOD_FISH, 0.5f}) \
    X(TRADERS, "Merchant Pact", "Brisk trade: a little extra food and stone.", CAT_ECONOMY, R_UNCOMMON, G_NONE, {MOD_FOOD, 0.15f}, {MOD_STONE, 0.2f}) \
    X(CRADLES, "Many Cradles", "Babies come a third faster.", CAT_ECONOMY, R_UNCOMMON, G_NONE, {MOD_GROW, 0.4f})

#define CULTURE_TRAITS(X) \
    X(HEARTH, "Hearth-keepers", "Villages are a little more loyal; the bonfire is the heart of the home.", CAT_HAPPINESS, R_COMMON, G_NONE, {MOD_LOYAL, 0.25f}) \
    X(SEAFARERS, "Seafarers", "Docks bring in more fish.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_FISH, 0.2f}) \
    X(LOREKEEPERS, "Lorekeepers", "Libraries write books faster and the realm learns.", CAT_KNOWLEDGE, R_COMMON, G_NONE, {MOD_LORE, 0.55f}, {MOD_BOOK, 0.7f}) \
    X(MARTIAL, "Spear-proud", "Smiths forge better arms and the young take to the spear.", CAT_WEAPONS, R_COMMON, G_NONE, {MOD_ARMS, 0.1f}) \
    X(CRAFT, "Stone-singers", "Mines bring up more stone.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_STONE, 0.5f}) \
    X(PILGRIMS, "Pilgrims", "Their temples and bonfires carry the faith and the culture further.", CAT_SPIRIT, R_COMMON, G_NONE) \
    X(HOSPITABLE, "Hospitable", "Strangers settle in easily: friction in a mixed realm is halved and newcomers assimilate quickly.", CAT_HARMONY, R_COMMON, G_NONE) \
    X(FESTIVE, "Feast-lovers", "Festivals are nearly twice as rich.", CAT_HAPPINESS, R_COMMON, G_NONE) \
    X(HERBWISE, "Herb-wise", "Healers among them cure sickness around the village.", CAT_KNOWLEDGE, R_COMMON, G_NONE, {MOD_HEAL, 0.1f}) \
    X(PROUD, "Proud", "Slow to take up other ways, and a little more loyal for it.", CAT_WORLDVIEW, R_COMMON, G_NONE, {MOD_LOYAL, 0.15f}) \
    X(DENSE, "Dense Dwellers", "Houses crowd together: two fifths more fit in each settlement.", CAT_ARCH, R_COMMON, G_DENSITY, {MOD_HOUSE, 0.4f}) \
    X(STEADERS, "Wide Steaders", "Roomy farmsteads: fewer houses but a fuller table.", CAT_ARCH, R_COMMON, G_DENSITY, {MOD_HOUSE, -0.15f}, {MOD_FOOD, 0.4f}) \
    X(TEACHERS, "Eager Pupils", "Every child is taught: learning and tinkering come faster.", CAT_KNOWLEDGE, R_UNCOMMON, G_NONE, {MOD_LORE, 0.25f}, {MOD_TECH, 0.3f}) \
    X(STARGAZERS, "Star-gazers", "Their observatories feed the sorcerers' studies.", CAT_KNOWLEDGE, R_RARE, G_NONE, {MOD_ARC, 0.6f}, {MOD_LORE, 0.1f}) \
    X(INVENTORS, "Inventors", "Gears and levers everywhere: technology research is much quicker.", CAT_KNOWLEDGE, R_RARE, G_NONE, {MOD_TECH, 0.8f}) \
    X(WARBANDS, "Warbands", "Every village keeps a band of spears ready.", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_ARMY, 0.15f}, {MOD_DMG, 0.05f}) \
    X(FEARLESS, "Fearless", "They stand firm: fighters take less damage.", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_DEF, 0.1f}) \
    X(BLOODSONG, "Bloodsong", "War-chants that stir the blood: harder blows and a thirst for conflict.", CAT_WARFARE, R_RARE, G_NONE, {MOD_DMG, 0.12f}, {MOD_WAR, 0.3f}) \
    X(FORGELOVERS, "Forge-lovers", "A glowing forge in every village: the armoury fills faster.", CAT_WEAPONS, R_COMMON, G_NONE, {MOD_ARMS, 0.25f}) \
    X(BOWFOLK, "Bow Lovers", "Watch towers shoot harder.", CAT_WEAPONS, R_UNCOMMON, G_NONE, {MOD_TOWER, 0.3f}, {MOD_DMG, 0.04f}) \
    X(STORYTELLERS, "Storytellers", "Evenings by the fire lift everyone's mood and the realm's lore.", CAT_HAPPINESS, R_COMMON, G_NONE, {MOD_JOY, 4.f}, {MOD_LORE, 0.1f}) \
    X(DANCERS, "Dancers", "Music and dance: much happier people.", CAT_HAPPINESS, R_UNCOMMON, G_NONE, {MOD_JOY, 6.f}) \
    X(ANCESTORKEEP, "Ancestor Keepers", "Graves are tended and the dead consulted: loyal villages.", CAT_WORLDVIEW, R_COMMON, G_NONE, {MOD_LOYAL, 0.3f}) \
    X(WANDERERS, "Wanderers", "Restless feet: settlers go out half again as often.", CAT_WORLDVIEW, R_UNCOMMON, G_NONE, {MOD_SETTLE, 0.5f}) \
    X(HOMEBODIES, "Homebodies", "Few leave home, many are born there.", CAT_WORLDVIEW, R_UNCOMMON, G_NONE, {MOD_SETTLE, -0.3f}, {MOD_LOYAL, 0.2f}, {MOD_GROW, 0.1f}) \
    X(SOOTHSAYERS, "Soothsayers", "Omens read before every venture: fewer needless wars, kinder fortune.", CAT_FATE, R_RARE, G_NONE, {MOD_WAR, -0.15f}, {MOD_HEAL, 0.15f}, {MOD_JOY, 2.f}) \
    X(ORCHARDISTS, "Orchard-tenders", "Fruit and grain in plenty.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_FOOD, 0.35f}) \
    X(PEACEABLE, "Peaceable", "A culture that talks first: the realm starts fewer wars.", CAT_HARMONY, R_UNCOMMON, G_NONE, {MOD_WAR, -0.4f}) \
    X(PEPTALKS, "Pep Talks", "Neighbours cheer each other on: merrier people who hit a little harder (wiki: Pep Talks).", CAT_HAPPINESS, R_UNCOMMON, G_NONE, {MOD_JOY, 0.6f}, {MOD_DMG, 0.03f}) \
    X(GOSSIPLOVERS, "Gossip Lovers", "Every chat lifts the mood (wiki: Gossip Lovers).", CAT_HAPPINESS, R_COMMON, G_NONE, {MOD_JOY, 0.9f}) \
    X(ELDERREV, "Elder Reverence", "The young bring gifts to the old, who pass on what they know (wiki: Elder Reverence).", CAT_HAPPINESS, R_COMMON, G_NONE, {MOD_LOYAL, 0.08f}, {MOD_LORE, 0.3f}) \
    X(YOUTHREV, "Youth Reverence", "The old spoil the young: more children, cheerful homes (wiki: Youth Reverence).", CAT_HAPPINESS, R_UNCOMMON, G_NONE, {MOD_GROW, 0.15f}, {MOD_JOY, 0.3f}) \
    X(TRAINPOT, "Training Potential", "A little more is gained from every lesson: soldiers and scholars (wiki: Training Potential).", CAT_KNOWLEDGE, R_RARE, G_NONE, {MOD_ARMY, 0.05f}, {MOD_DMG, 0.05f}, {MOD_LORE, 0.2f}) \
    X(ANCESTORK, "Ancestors' Knowledge", "Children inherit their parents' best skill (wiki: Ancestors Knowledge).", CAT_KNOWLEDGE, R_RARE, G_NONE, {MOD_LORE, 0.5f}, {MOD_TECH, 0.15f}) \
    X(READLOVERS, "Reading Lovers", "Books are a joy, never a chore (wiki: Reading Lovers).", CAT_KNOWLEDGE, R_COMMON, G_NONE, {MOD_BOOK, 0.4f}, {MOD_JOY, 0.3f}) \
    X(ARMORSMITH, "Armorsmith Mastery", "Smiths try again until the armour is right (wiki: Armorsmith Mastery).", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_ARMS, 0.08f}, {MOD_DEF, 0.05f}) \
    X(WEAPONSMITH, "Weaponsmith Mastery", "Smiths try again until the blade is right (wiki: Weaponsmith Mastery).", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_ARMS, 0.06f}, {MOD_DMG, 0.06f}) \
    X(AXELOVERS, "Axe Lovers", "Axes at every belt: a heavier first blow (wiki: Axe Lovers).", CAT_WEAPONS, R_COMMON, G_NONE, {MOD_DMG, 0.05f}) \
    X(BOWLOVERS, "Bow Lovers", "Archery on every green: towers and soldiers shoot better (wiki: Bow Lovers).", CAT_WEAPONS, R_COMMON, G_NONE, {MOD_TOWER, 0.2f}, {MOD_DMG, 0.02f}) \
    X(HIVESOC, "Hive Society", "Twice as many houses again, packed wall to wall (wiki: Hive Society).", CAT_HARMONY, R_RARE, G_DENSITY, {MOD_HOUSE, 1.0f}) \
    X(SOLITUDE, "Solitude Seekers", "Few houses, wide fields: a third as many fit, and the people are calm (wiki: Solitude Seekers).", CAT_HARMONY, R_UNCOMMON, G_DENSITY, {MOD_HOUSE, -0.6f}, {MOD_LOYAL, 0.15f}, {MOD_FOOD, 0.5f}) \
    X(XENOPHILES, "Xenophiles", "Strangers are welcome: realms of other peoples seem friendlier, and settlers go out (wiki: Xenophiles).", CAT_WORLDVIEW, R_UNCOMMON, G_NONE, {MOD_SETTLE, 0.1f}, {MOD_WAR, -0.3f}) \
    X(XENOPHOBIC, "Xenophobic", "Outsiders are a threat: the realm marches more and starts more wars (wiki: Xenophobic).", CAT_WORLDVIEW, R_UNCOMMON, G_NONE, {MOD_WAR, 0.3f}, {MOD_ARMY, 0.1f}) \
    X(JOINORDIE, "Join or Die", "Defeated enemies are offered the banner: a hard-hitting, expansionist culture (wiki: Join or Die).", CAT_WORLDVIEW, R_RARE, G_NONE, {MOD_WAR, 0.4f}, {MOD_DMG, 0.05f}) \
    X(TINYLEGENDS, "Tiny Legends", "Children work and fight early: more hands, faster growth (wiki: Tiny Legends).", CAT_KIN, R_UNCOMMON, G_NONE, {MOD_GROW, 0.1f}, {MOD_FOOD, 0.2f}) \
    X(WHISPERERS, "Animal Whisperers", "People befriend animals: food from herds and a gentler spirit (wiki: Animal Whisperers).", CAT_KIN, R_UNCOMMON, G_NONE, {MOD_FOOD, 0.3f}, {MOD_JOY, 0.3f}) \
    X(LEGACYKEEP, "Legacy Keepers", "Nothing splits what the ancestors built: steady loyalty and learning (wiki: Legacy Keepers).", CAT_HARMONY, R_RARE, G_NONE, {MOD_LOYAL, 0.12f}, {MOD_LORE, 0.2f}) \
    X(TRUEROOTS, "True Roots", "A culture that cannot be talked out of itself: very loyal (wiki: True Roots).", CAT_WORLDVIEW, R_EPIC, G_NONE, {MOD_LOYAL, 0.2f}) \
    X(GOLDENAGE, "Golden Memory", "A remembered golden age lifts every heart, and every ledger.", CAT_FATE, R_LEGEND, G_NONE, {MOD_JOY, 6.f}, {MOD_LORE, 0.3f}, {MOD_LOYAL, 0.3f})

#define CLAN_TRAITS(X) \
    X(WARRIORS, "Warrior Clan", "Born to the spear: hits harder, and the next generation fights well.", CAT_WARFARE, R_COMMON, G_NONE, {MOD_DMG, 0.15f}) \
    X(MERCHANTS, "Merchant Clan", "Their seat village trades well: extra food and stone.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_FOOD, 0.25f}, {MOD_STONE, 0.15f}) \
    X(SCHOLARS, "Scholar Clan", "Clever children; their seat village learns and tinkers faster.", CAT_KNOWLEDGE, R_COMMON, G_NONE, {MOD_LORE, 0.35f}, {MOD_TECH, 0.3f}) \
    X(HEALERS, "Healer Clan", "Wounds close faster around them.", CAT_SPIRIT, R_COMMON, G_NONE, {MOD_HEAL, 0.3f}) \
    X(SMITHS, "Smith Clan", "Hammer-handed: a fuller armoury, tougher kin.", CAT_WEAPONS, R_COMMON, G_NONE, {MOD_ARMS, 0.3f}, {MOD_DEF, 0.08f}) \
    X(FARMERS, "Farmer Clan", "Their seat village eats well.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_FOOD, 0.35f}) \
    X(SAILORS, "Seafaring Clan", "Their seat village's docks bring in far more fish.", CAT_ECONOMY, R_UNCOMMON, G_NONE, {MOD_FISH, 0.5f}) \
    X(MYSTICS, "Mystic Clan", "Their seat village's sorcerers study twice as hard.", CAT_KNOWLEDGE, R_UNCOMMON, G_NONE, {MOD_ARC, 0.8f}) \
    X(IRONWILL, "Iron-Willed", "Stubborn to the bone: takes a sixth less damage.", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_DEF, 0.15f}) \
    X(FERTILE, "Fertile Clan", "Large families: births come faster in their seat village.", CAT_KIN, R_UNCOMMON, G_NONE, {MOD_GROW, 0.4f}) \
    X(STONEKIN, "Stone Clan", "Quarrymen: their seat village's mines bring up more stone.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_STONE, 0.5f}) \
    X(PIOUS, "Pious Clan", "Devout and steady: the seat village is loyal and members are content.", CAT_SPIRIT, R_UNCOMMON, G_NONE, {MOD_LOYAL, 0.4f}, {MOD_JOY, 2.f}) \
    X(DIPLOMATS, "Diplomat Clan", "Smooth tongues: loyal villages and silver-tongued children.", CAT_HARMONY, R_UNCOMMON, G_NONE, {MOD_LOYAL, 0.3f}, {MOD_JOY, 2.f}) \
    X(LUCKY, "Lucky Clan", "Fortune follows the bloodline: kin heal fast and are born lucky.", CAT_FATE, R_RARE, G_NONE, {MOD_HEAL, 0.2f}, {MOD_FOOD, 0.1f}) \
    X(GIANTS, "Giant-Blooded", "Towering kin, born giants, who hit harder.", CAT_KIN, R_RARE, G_NONE, {MOD_DMG, 0.1f}) \
    X(DEATHBOUND, "Deathbound Clan", "Their chief judges any kin who sides with an enemy kingdom, and kills them (wiki: Deathbound).", CAT_WARFARE, R_RARE, G_NONE, {MOD_DEF, 0.02f}) \
    X(BLOODPACT, "Blood Pact Clan", "Kin who side with an enemy kingdom are banished from the clan (wiki: Blood Pact).", CAT_HARMONY, R_UNCOMMON, G_NONE, {MOD_LOYAL, 0.05f}) \
    X(HEROLINE, "Hero Line", "A line of legends: stronger, tougher and happier than their neighbours.", CAT_FATE, R_EPIC, G_NONE, {MOD_DMG, 0.12f}, {MOD_DEF, 0.08f}, {MOD_JOY, 2.f})

#define FAITH_TRAITS(X) \
    X(HARVEST, "Blessing of the Harvest", "On the holy day fields yield a feast; farms give a little more all year.", CAT_SPIRIT, R_COMMON, G_NONE) \
    X(RAIN, "Rain Prayer", "On the holy day a rain cloud is called over every village of the faith.", CAT_SPIRIT, R_COMMON, G_NONE) \
    X(MARTYR, "Martyrdom", "Followers fight without fear: war-weariness fades, and on the holy day the soldiers rage.", CAT_WARFARE, R_UNCOMMON, G_NONE) \
    X(HEALING, "Healing Hands", "Temples and shrines mend those who live near them; the holy day heals everyone.", CAT_SPIRIT, R_COMMON, G_NONE) \
    X(TEXTS, "Sacred Texts", "The faith's scholars write faster and the realm learns; the holy day brings a revelation.", CAT_KNOWLEDGE, R_COMMON, G_NONE, {MOD_BOOK, 0.3f}) \
    X(WARD, "Holy Ward", "Monsters near its temples and shrines are burned; the holy day shields the faithful.", CAT_WARFARE, R_UNCOMMON, G_NONE) \
    X(HEARTHVOWS, "Hearth Vows", "Vows sworn at the hearth: villages stay loyal.", CAT_WORLDVIEW, R_COMMON, G_NONE, {MOD_LOYAL, 0.3f}) \
    X(FASTING, "Fasting Discipline", "Lean seasons of fasting stretch the stores, but dim the mood.", CAT_SPIRIT, R_COMMON, G_NONE, {MOD_FOOD, 0.2f}, {MOD_JOY, -3.f}) \
    X(WARSAINTS, "Warrior Saints", "Saints of the sword: fighters hit harder and more of them march.", CAT_WARFARE, R_UNCOMMON, G_NONE, {MOD_DMG, 0.1f}, {MOD_ARMY, 0.1f}) \
    X(GENTLECREED, "Gentle Creed", "Violence is a sin: the realm starts far fewer wars.", CAT_HARMONY, R_UNCOMMON, G_NONE, {MOD_WAR, -0.5f}) \
    X(ANCESTORCULT, "Ancestor Cult", "Prayers to the dead bind the living together.", CAT_WORLDVIEW, R_COMMON, G_NONE, {MOD_LOYAL, 0.2f}, {MOD_JOY, 2.f}) \
    X(SUNRITES, "Sun Rites", "The sun's warmth: crops and cradles thrive.", CAT_SPIRIT, R_UNCOMMON, G_NONE, {MOD_GROW, 0.3f}, {MOD_FOOD, 0.1f}) \
    X(MOONMYSTERIES, "Moon Mysteries", "Night rites that feed the sorcerers' studies.", CAT_KNOWLEDGE, R_UNCOMMON, G_NONE, {MOD_ARC, 0.7f}) \
    X(TITHES, "Tithes", "A tenth of everything goes to the temple: stone in the vaults, a sour mood in the villages.", CAT_ECONOMY, R_COMMON, G_NONE, {MOD_STONE, 0.4f}, {MOD_LOYAL, -0.15f}) \
    X(PILGRIMROAD, "Pilgrim's Road", "The faithful are always on the road: settlers go out more often.", CAT_SPIRIT, R_UNCOMMON, G_NONE, {MOD_SETTLE, 0.4f}) \
    X(DIVINESCHOLARS, "Divine Scholars", "Study is worship: learning and technology come faster.", CAT_KNOWLEDGE, R_RARE, G_NONE, {MOD_TECH, 0.6f}, {MOD_LORE, 0.2f}) \
    X(PENANCE, "Penance", "Hair shirts and hard roads: sombre but fiercely loyal.", CAT_SPIRIT, R_UNCOMMON, G_NONE, {MOD_JOY, -6.f}, {MOD_LOYAL, 0.6f}) \
    X(SACREDFIRE, "Sacred Fire", "A flame that never dies: fighters strike harder and flinch less.", CAT_WARFARE, R_RARE, G_NONE, {MOD_DMG, 0.15f}, {MOD_DEF, 0.05f}) \
    X(SEABLESSING, "Sea Blessing", "Priests bless the nets: docks bring in far more fish.", CAT_ECONOMY, R_UNCOMMON, G_NONE, {MOD_FISH, 0.6f}) \
    X(JOYWORSHIP, "Joyful Worship", "Song and dance in every temple: everyone is happier.", CAT_HAPPINESS, R_COMMON, G_NONE, {MOD_JOY, 8.f})

// index enums (RI_ realm, CI_ culture, KI_ clan, FI_ faith) and bit masks (CU_, CT_, KT_, FT_)
#define RI_X(id, ...) RI_##id,
#define CI_X(id, ...) CI_##id,
#define KI_X(id, ...) KI_##id,
#define FI_X(id, ...) FI_##id,
enum RealmIdx : uint8_t { REALM_TRAITS(RI_X) RI_COUNT };
enum CultureIdx : uint8_t { CULTURE_TRAITS(CI_X) CI_COUNT };
enum ClanIdx : uint8_t { CLAN_TRAITS(KI_X) KI_COUNT };
enum FaithIdx : uint8_t { FAITH_TRAITS(FI_X) FI_COUNT };
#define CU_X(id, ...) CU_##id = 1ull << RI_##id,
#define CT_X(id, ...) CT_##id = 1ull << CI_##id,
#define KT_X(id, ...) KT_##id = 1ull << KI_##id,
#define FT_X(id, ...) FT_##id = 1ull << FI_##id,
enum Custom : uint64_t { REALM_TRAITS(CU_X) };
enum CultureTrait : uint64_t { CULTURE_TRAITS(CT_X) };
enum ClanTrait : uint32_t { CLAN_TRAITS(KT_X) };
enum FaithTrait : uint32_t { FAITH_TRAITS(FT_X) };
constexpr int CUSTOMS = RI_COUNT, CTRAITS = CI_COUNT, KTRAITS = KI_COUNT, FTRAITS = FI_COUNT;
static_assert(CUSTOMS <= 64 && CTRAITS <= 64 && KTRAITS <= 32 && FTRAITS <= 32);
constexpr uint64_t CU_SUCCESSION = CU_DIPLOMAT | CU_ELDER | CU_YOUTH | CU_WARLORD | CU_SAGE;

constexpr int traitCount(TraitSet s) { return s == TS_REALM ? CUSTOMS : s == TS_CULTURE ? CTRAITS : s == TS_CLAN ? KTRAITS : FTRAITS; }
constexpr int traitCap(TraitSet s) { return s == TS_REALM ? 8 : s == TS_CULTURE ? 8 : s == TS_CLAN ? 4 : 6; } // most traits one thing can hold
const TraitInfo& traitInfo(TraitSet s, int i);
const char* const* categoryNames();                    // CAT_COUNT names
const char* const* categoryHelp();                     // CAT_COUNT one-line descriptions
const char* rarityName(int r);
std::string traitIcon(TraitSet s, int i);              // "i_trait_realm_close"
std::string categoryIcon(int cat);                     // "i_tcat_harmony"
const char* modLabel(int ch);                          // "Food", "War chance", ...
std::string traitEffects(const TraitInfo& t);          // "+30% Food, -75% War chance"
Mods traitMods(TraitSet s, uint64_t bits);             // the summed effects of every trait set in `bits`
uint64_t traitWith(TraitSet s, uint64_t bits, int idx); // bits with trait idx added and everything in its exclusive group removed
int traitRoll(TraitSet s, uint64_t have, float u);      // a rarity-weighted trait index not in `have` (u in [0,1) picks it); -1 if none is left

} // namespace dm
