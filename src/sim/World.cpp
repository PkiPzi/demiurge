#include "sim/World.hpp"
#include "sim/W4.hpp"

#include <algorithm>
#include <cmath>

#include "core/Noise.hpp"

namespace dm {

const char* const kStatusNames[ST_COUNT] = {"Burning", "Poisoned", "Shielded", "Enraged", "Inspired", "Enchanted", "Cursed", "Asleep", "Stunned", "Outlaw", "Silenced", "Spell recovery", "Winded", "Frozen", "Starving", "In love", "Festive", "Good dream", "Nightmare", "Confused", "Tantrum", "Pregnant", "Soul harvested", "Caffeinated", "Possessed", "Follower", "Singing", "Surprised", "On guard", "Rallied", "Scheming", "Afterglow", "Budding", "Suspicious", "Paid taxes", "Creeped", "Bountiful", "Spy", "Captive", "(w6a)", "(w6b)"};
const char* const kStatusHelp[ST_COUNT] = {"Takes fire damage and spreads flames. Water puts it out.", "Loses health steadily.", "Takes about a third of the damage.", "Hits twice as hard.",
                                           "Moves a third faster.", "Heals quickly and hits a quarter harder. Glowwood does this.", "Slower, hits weaker, and does not heal.", "Does nothing until woken by pain.", "Cannot act.", "Left the law behind: raids villages for food, and every village fights outlaws on sight.", "Cannot cast spells.", "Has just cast a spell and cannot cast another yet.", "Has just used a combat move (dash, dodge, block) and cannot use another yet.", "Locked in a block of ice: cannot move or act.", "Nearly out of food: loses health and spirits.", "Head over heels: much happier.", "Launches fireworks and celebrates.", "Slept well: a lighter mood.", "A terrible night: a much darker mood.", "Wanders aimlessly.", "Throwing a fit: lashes out at whoever is nearest.", "Expecting: slower, and a little tired.", "Its soul is being harvested: it will turn into the undead.", "Buzzing: moves faster and feels better.", "Possessed: others follow it, and it will be sacrificed.", "Follows a possessed one.", "Singing round the fire: whoever hears it feels better.", "Caught off guard by a monster: frozen for a moment, and shaken.", "Wary: will not be startled again for a while.", "Rallied under a banner: a lighter mood, and no longer open to plots of rebellion.", "Plotting something in secret: a rebellion, a new culture or tongue, or a book.", "Basking after a birth: in a good mood, and not ready for another child yet.", "Budding: stats doubled while a copy of itself splits away.", "Just helped themselves to the stores: runs from soldiers, who will cut a thief down.", "Handed coin to the realm's tax collector: a little sour for a season (more under high tax).", "Caught in creeping flesh: moves a quarter slower and slowly weakens.", "A bountiful season: wounds mend and spirits rise.", "On a secret mission in an enemy village: counts army, burns stores, sometimes kills. Hanged if caught.", "A soldier taken in battle: held in the victor's village until peace, then ransomed or freed.", "", ""};

void World::hurt(Creature& v, float damage) {
    damage *= defMul(v);
    v.hp -= (v.st[ST_SHIELD] ? damage * 0.35f : damage) * std::max(0.2f, 1.f - traitMod(v, MOD_DEF));
    v.st[ST_SLEEP] = 0;
}

const TileDef kTiles[T_COUNT] = {
    {"Deep ocean", 22, 52, 104, 40, 0.f},  {"Shallows", 44, 100, 164, 95, 0.f}, {"Sand", 224, 206, 152, 118, 0.f},
    {"Grassland", 116, 172, 82, 135, 0.3f}, {"Forest", 46, 110, 58, 150, 0.85f}, {"Hills", 146, 134, 104, 180, 0.f},
    {"Mountain", 108, 106, 112, 205, 0.f}, {"Snow peak", 236, 240, 246, 230, 0.f}, {"Lava", 242, 98, 24, 170, 0.f},
    {"Ash", 74, 68, 64, 133, 0.f},      {"Tundra", 196, 206, 200, 140, 0.f},  {"Swamp", 84, 112, 72, 122, 0.1f},
    {"Desert", 228, 190, 118, 126, 0.f},  {"Glowwood", 34, 98, 118, 148, 0.3f}, {"Blight", 92, 60, 104, 134, 0.f},
    {"Mycelium", 168, 108, 154, 128, 0.4f},
    {"Great wall", 66, 62, 74, 250, 0.f},
};

#define BIT(k) (KMask(1) << (k))
const KindDef kKinds[K_COUNT] = {
    // name      colour          size  speed  hp  maxAge adult atk diet        aquatic sight metab      cool crowd prey meat
    {"Rabbit", 226, 214, 196, 0.28f, 0.10f, 10, 6, 0.4f, 0, D_GRAZER, false, 5, 1.f / 700, 350, 4, 0, 0.35f},
    {"Deer", 176, 122, 70, 0.42f, 0.13f, 30, 12, 1.5f, 0, D_GRAZER, false, 7, 1.f / 800, 700, 3, 0, 0.8f},
    {"Wolf", 120, 124, 134, 0.40f, 0.14f, 40, 12, 1.5f, 12, D_PREDATOR, false, 10, 1.f / 1400, 2600, 4,
     BIT(K_RABBIT) | BIT(K_DEER) | BIT(K_SHEEP) | BIT(K_SEAL), 0.5f}, // wolves leave people alone, or villagers hunt them to extinction
    {"Bear", 96, 62, 40, 0.55f, 0.09f, 90, 20, 3.f, 20, D_OMNIVORE, false, 12, 1.f / 1600, 4000, 2,
     BIT(K_RABBIT) | BIT(K_DEER) | BIT(K_FISH) | BIT(K_BOAR) | BIT(K_ANT), 1.f},
    {"Fish", 250, 170, 90, 0.25f, 0.06f, 5, 5, 0.5f, 0, D_NONE, true, 3, 0.f, 700, 3, 0, 0.4f},
    // Monsters. Dragons fly, burn and eat anything; the undead hunt people and raise those they kill.
    {"Dragon", 200, 40, 40, 0.9f, 0.20f, 400, 200, 0, 40, D_PREDATOR, false, 16, 1.f / 600, 0, 0,
     BIT(K_RABBIT) | BIT(K_DEER) | BIT(K_WOLF) | BIT(K_BEAR) | BIT(K_BOAR) | FOLK_MASK, 2.f, true},
    {"Undead", 130, 160, 120, 0.36f, 0.07f, 40, 30, 0, 6, D_PREDATOR, false, 9, 0.f, 0, 0, FOLK_MASK, 0.f},
    {"Boar", 124, 96, 84, 0.40f, 0.11f, 45, 10, 1.2f, 0, D_OMNIVORE, false, 6, 1.f / 1000, 1200, 4, 0, 0.9f},
    // Sea serpents eat fish and snatch people from boats and beaches. Trolls raid on land.
    {"Sea serpent", 60, 156, 146, 0.7f, 0.10f, 150, 60, 3, 18, D_PREDATOR, true, 10, 1.f / 2500, 6000, 2, BIT(K_FISH) | FOLK_MASK, 1.f},
    {"Troll", 112, 144, 112, 0.75f, 0.08f, 220, 80, 5, 22, D_PREDATOR, false, 9, 1.f / 1800, 9000, 2,
     BIT(K_DEER) | BIT(K_BOAR) | FOLK_MASK, 1.5f},
    // A golem guards: slow, nearly unkillable, and it smashes monsters and wolves but never harms people.
    {"Golem", 150, 152, 164, 0.8f, 0.05f, 450, 600, 0, 22, D_PREDATOR, false, 12, 1.f / 9000, 0, 0,
     BIT(K_DRAGON) | BIT(K_UNDEAD) | BIT(K_TROLL) | BIT(K_SERPENT) | BIT(K_WOLF) | BIT(K_BEAR), 0.2f},
    // Small wildlife: a fox hunts rabbits, frogs and snakes; a snake hunts rabbits and frogs; the rest graze or forage.
    {"Fox", 232, 130, 56, 0.30f, 0.15f, 18, 12, 1.5f, 4, D_PREDATOR, false, 8, 1.f / 1000, 900, 3, BIT(K_RABBIT) | BIT(K_FROG) | BIT(K_SNAKE) | BIT(K_CHICKEN), 0.5f},
    {"Frog", 96, 180, 70, 0.20f, 0.10f, 6, 6, 0.5f, 0, D_GRAZER, false, 4, 1.f / 700, 400, 5, BIT(K_ANT), 0.3f},
    {"Snake", 120, 160, 70, 0.26f, 0.09f, 14, 12, 1.f, 5, D_PREDATOR, false, 5, 1.f / 1200, 1100, 3, BIT(K_RABBIT) | BIT(K_FROG), 0.4f},
    {"Turtle", 90, 140, 90, 0.30f, 0.04f, 40, 80, 3.f, 0, D_GRAZER, false, 4, 1.f / 1500, 1500, 3, 0, 0.6f},
    {"Penguin", 50, 60, 80, 0.28f, 0.07f, 16, 20, 1.5f, 0, D_GRAZER, false, 5, 1.f / 900, 700, 4, 0, 0.5f},
    {"Crab", 230, 100, 80, 0.22f, 0.08f, 12, 14, 1.f, 3, D_OMNIVORE, false, 4, 1.f / 900, 600, 5, 0, 0.3f},
    {"Butterfly", 250, 180, 230, 0.16f, 0.18f, 2, 2, 0.2f, 0, D_NONE, false, 6, 0.f, 700, 4, 0, 0.1f, true},
    // Livestock: farms draw sheep and chickens, and a village's flock adds to its stores. Cats hunt small things; crocodiles lurk in swamps and take anything that wades near.
    {"Sheep", 236, 232, 222, 0.30f, 0.07f, 30, 14, 1.5f, 0, D_GRAZER, false, 5, 1.f / 900, 900, 5, 0, 0.9f},
    {"Chicken", 246, 240, 224, 0.18f, 0.09f, 8, 8, 0.5f, 0, D_GRAZER, false, 4, 1.f / 800, 600, 6, 0, 0.4f},
    {"Cat", 200, 150, 90, 0.20f, 0.16f, 24, 14, 1.f, 4, D_PREDATOR, false, 8, 1.f / 1600, 1000, 3, BIT(K_RABBIT) | BIT(K_FROG) | BIT(K_CHICKEN), 0.4f},
    {"Crocodile", 84, 120, 70, 0.55f, 0.08f, 130, 40, 6, 14, D_PREDATOR, false, 8, 1.f / 1800, 2800, 2,
     BIT(K_FROG) | BIT(K_TURTLE) | BIT(K_DEER) | BIT(K_BOAR) | BIT(K_SHEEP) | FOLK_MASK, 1.2f},
    // Raccoons raid frogs, crabs and hen-houses; seals laze on the tundra; ostriches roam the plains and kick hard when cornered.
    {"Raccoon", 150, 150, 160, 0.26f, 0.12f, 20, 12, 1.5f, 3, D_OMNIVORE, false, 7, 1.f / 1100, 1000, 3, BIT(K_FROG) | BIT(K_CRAB) | BIT(K_CHICKEN) | BIT(K_ANT), 0.4f},
    {"Seal", 120, 130, 150, 0.34f, 0.07f, 50, 25, 3.f, 0, D_GRAZER, false, 6, 1.f / 1500, 1400, 4, 0, 0.8f},
    {"Ostrich", 60, 56, 66, 0.42f, 0.14f, 70, 35, 3.f, 9, D_GRAZER, false, 9, 1.f / 1600, 1500, 3, 0, 1.f},
    // Crabzilla: a colossal crab from the wiki's roster of boss beasts. Slow, enormous, and it tramples whatever stands in its way.
    {"Crabzilla", 214, 70, 52, 1.7f, 0.06f, 4000, 400, 5, 55, D_PREDATOR, false, 14, 1.f / 4000, 0, 0, BIT(K_DEER) | BIT(K_BOAR) | BIT(K_SHEEP) | FOLK_MASK, 3.f},
    // More of the wiki's roster: hyenas hunt in packs, bees pollinate (the land greens where they hover), and UFOs snatch people and set them down far away.
    {"Hyena", 200, 168, 100, 0.30f, 0.15f, 35, 12, 1.5f, 11, D_PREDATOR, false, 9, 1.f / 1200, 1100, 4, BIT(K_RABBIT) | BIT(K_DEER) | BIT(K_SHEEP) | BIT(K_CHICKEN), 0.6f},
    {"Bee", 250, 212, 60, 0.12f, 0.20f, 2, 2, 0.2f, 0, D_NONE, false, 6, 0.f, 500, 6, 0, 0.1f, true},
    {"UFO", 150, 230, 200, 0.9f, 0.14f, 400, 200, 5, 0, D_PREDATOR, false, 16, 0.f, 0, 0, FOLK_MASK, 1.f, true},
    // A lone necromancer raises the dead from their graves; a snowman is harmless and melts away from the cold lands.
    {"Necromancer", 90, 60, 120, 0.42f, 0.10f, 120, 150, 5, 14, D_PREDATOR, false, 12, 0.f, 0, 0, FOLK_MASK, 1.f},
    {"Snowman", 244, 248, 252, 0.30f, 0.05f, 25, 30, 1, 0, D_NONE, false, 4, 0.f, 1500, 4, 0, 0.1f},
    // Wandering mages from the wiki's roster: the evil mage hurls fire at people, the white mage and the plague doctor mend whoever is near.
    {"Evil mage", 170, 40, 50, 0.42f, 0.10f, 140, 150, 5, 0, D_PREDATOR, false, 12, 0.f, 0, 0, FOLK_MASK, 1.f},
    {"White mage", 244, 244, 250, 0.42f, 0.10f, 100, 200, 5, 0, D_NONE, false, 8, 0.f, 0, 0, 0, 1.f},
    {"Plague doctor", 60, 54, 70, 0.42f, 0.10f, 80, 120, 5, 0, D_NONE, false, 8, 0.f, 0, 0, 0, 1.f},
    // Colonies, bosses and the dragon life cycle; their behaviour lives in Beasts.cpp. Ants forage for a mound that grows, soldiers swarm anything near it;
    // the brood mass is a stationary tumour that spreads mycelium and breeds mutants; acid blobs dissolve the ground; dragons lay eggs in nests that hatch into drakes.
    {"Ant", 112, 62, 40, 0.14f, 0.12f, 4, 3, 0.2f, 0, D_NONE, false, 6, 0.f, 2700, 0, 0, 0.05f},
    {"Ant soldier", 190, 54, 38, 0.16f, 0.13f, 18, 4, 0.3f, 4, D_PREDATOR, false, 9, 0.f, 2700, 0, FOLK_MASK, 0.05f},
    {"Brood mass", 172, 66, 108, 0.55f, 0.f, 600, 300, 1, 10, D_NONE, false, 5, 0.f, 0, 0, FOLK_MASK, 0.f},
    {"Mutant", 150, 78, 142, 0.30f, 0.12f, 70, 6, 0.3f, 10, D_PREDATOR, false, 10, 0.f, 0, 0, FOLK_MASK | BIT(K_DEER) | BIT(K_BOAR) | BIT(K_RABBIT) | BIT(K_SHEEP) | BIT(K_WOLF) | BIT(K_BEAR) | BIT(K_HYENA) | BIT(K_FOX), 0.f},
    {"Acid blob", 132, 220, 64, 0.30f, 0.06f, 120, 40, 3, 5, D_NONE, false, 8, 0.f, 2700, 0, FOLK_MASK | BIT(K_RABBIT) | BIT(K_DEER) | BIT(K_BOAR) | BIT(K_SHEEP) | BIT(K_FROG) | BIT(K_CHICKEN), 0.f},
    {"Dragon egg", 222, 120, 64, 0.35f, 0.f, 30, 30, 0, 0, D_NONE, false, 0, 0.f, 0, 0, 0, 0.f}, // hatches after three years (half that on a nest tile)
    {"Drake", 216, 96, 52, 0.38f, 0.15f, 170, 40, 2, 20, D_PREDATOR, false, 11, 1.f / 1400, 0, 0, BIT(K_RABBIT) | BIT(K_DEER) | BIT(K_WOLF) | BIT(K_BOAR) | BIT(K_SHEEP) | FOLK_MASK, 1.5f},
    {"Leviathan", 36, 84, 138, 0.6f, 0.09f, 2400, 500, 100, 40, D_PREDATOR, true, 14, 1.f / 8000, 0, 0, BIT(K_FISH) | BIT(K_SERPENT) | BIT(K_TURTLE) | FOLK_MASK, 3.f},
    {"Giant ape", 62, 56, 62, 0.5f, 0.11f, 650, 120, 30, 26, D_OMNIVORE, false, 9, 1.f / 3000, 0, 0, BIT(K_DEER) | BIT(K_BOAR) | BIT(K_WOLF) | BIT(K_BEAR) | BIT(K_HYENA) | BIT(K_CROC) | FOLK_MASK, 1.5f},
    {"Bandit lord", 84, 62, 50, 0.4f, 0.12f, 320, 60, 20, 14, D_PREDATOR, false, 12, 1.f / 1500, 0, 0, FOLK_MASK, 1.f},
    // Bound by summoning circles (or free, if a god raised them): they guard against monsters and, bound to a realm, fight its enemies. They never hunger. Spectres fade within two years.
    {"Fire elemental", 255, 130, 40, 0.6f, 0.13f, 150, 300, 0, 16, D_NONE, false, 12, 0.f, 0, 0, 0, 0.f},
    {"Storm elemental", 150, 190, 255, 0.7f, 0.17f, 120, 300, 0, 14, D_NONE, false, 14, 0.f, 0, 0, 0, 0.f, true},
    {"Spectre", 170, 220, 230, 0.4f, 0.15f, 55, 1.4f, 0, 10, D_NONE, false, 10, 0.f, 0, 0, 0, 0.f},
    // The menagerie (Menagerie.cpp): a mimic passes for a treasure chest until someone comes near; a dune wyrm burrows and erupts under its prey; a cloud spirit waters the dry land;
    // a lodestone is a golem that eats ore; a frost wyrm freezes what it breathes on; a rootwalker plants forests; blast beetles explode; a mind leech rides its host and drives it mad.
    {"Mimic", 150, 100, 56, 0.40f, 0.11f, 120, 200, 0, 24, D_PREDATOR, false, 6, 0.f, 0, 0, FOLK_MASK, 1.f},
    {"Dune wyrm", 214, 174, 104, 0.8f, 0.14f, 520, 300, 8, 28, D_PREDATOR, false, 14, 0.f, 0, 0, FOLK_MASK | BIT(K_DEER) | BIT(K_BOAR) | BIT(K_SHEEP) | BIT(K_OSTRICH) | BIT(K_HYENA), 2.f},
    {"Cloud spirit", 214, 226, 246, 0.34f, 0.07f, 40, 40, 1, 12, D_PREDATOR, false, 7, 0.f, 0, 0, 0, 0.f, true},
    {"Lodestone", 120, 116, 130, 0.72f, 0.06f, 380, 600, 10, 20, D_PREDATOR, false, 12, 0.f, 0, 0,
     BIT(K_DRAGON) | BIT(K_UNDEAD) | BIT(K_TROLL) | BIT(K_SERPENT) | BIT(K_DUNEWYRM) | BIT(K_FROSTWYRM) | BIT(K_MIMIC) | BIT(K_CRABZILLA) | BIT(K_BROODMASS) | BIT(K_MUTANT) | BIT(K_ACIDBLOB), 0.f},
    {"Frost wyrm", 150, 210, 250, 0.85f, 0.17f, 360, 300, 10, 26, D_PREDATOR, false, 16, 0.f, 0, 0,
     BIT(K_DEER) | BIT(K_BOAR) | BIT(K_WOLF) | BIT(K_BEAR) | BIT(K_SEAL) | BIT(K_PENGUIN) | BIT(K_SHEEP) | FOLK_MASK, 1.5f, true},
    {"Rootwalker", 96, 140, 70, 0.75f, 0.05f, 520, 800, 20, 14, D_PREDATOR, false, 9, 0.f, 0, 0, 0, 0.f},
    {"Blast beetle", 70, 76, 90, 0.2f, 0.13f, 14, 8, 1, 4, D_PREDATOR, false, 6, 0.f, 1500, 5, FOLK_MASK, 0.f},
    {"Mind leech", 220, 120, 150, 0.14f, 0.12f, 12, 6, 1, 0, D_PREDATOR, false, 7, 0.f, 0, 0, FOLK_MASK, 0.f, true},
    // Peoples: fed from their village's stores, born in villages (cool/crowd unused).
    {"Human", 236, 196, 160, 0.36f, 0.11f, 30, 45, 5, 5, D_FOLK, false, 6, 1.f / 900, 0, 0, 0, 0.6f},
    {"Mossborn", 150, 210, 140, 0.34f, 0.12f, 32, 80, 7, 6, D_FOLK, false, 7, 1.f / 1100, 0, 0, 0, 0.6f},
    {"Cinderfolk", 214, 96, 70, 0.40f, 0.12f, 38, 32, 4, 7, D_FOLK, false, 6, 1.f / 800, 0, 0, 0, 0.6f},
    {"Deepwright", 170, 170, 190, 0.38f, 0.09f, 50, 60, 6, 6, D_FOLK, false, 5, 1.f / 1000, 0, 0, 0, 0.6f},
    {"Dawnkin", 246, 216, 122, 0.36f, 0.11f, 34, 70, 6, 3, D_FOLK, false, 7, 1.f / 1100, 0, 0, 0, 0.6f},
    {"Tidecaller", 112, 198, 216, 0.36f, 0.12f, 32, 50, 5, 5, D_FOLK, false, 7, 1.f / 900, 0, 0, 0, 0.6f},
    {"Frostborn", 150, 200, 236, 0.37f, 0.10f, 46, 60, 6, 6, D_FOLK, false, 6, 1.f / 950, 0, 0, 0, 0.6f},
    {"Sandstrider", 224, 180, 122, 0.36f, 0.14f, 30, 55, 5, 5, D_FOLK, false, 8, 1.f / 900, 0, 0, 0, 0.6f},
    {"Elf", 190, 226, 156, 0.35f, 0.13f, 34, 120, 8, 7, D_FOLK, false, 10, 1.f / 1200, 0, 0, 0, 0.6f},
    {"Dwarf", 198, 150, 108, 0.32f, 0.09f, 64, 95, 6, 8, D_FOLK, false, 5, 1.f / 1000, 0, 0, 0, 0.6f},
    {"Orc", 118, 172, 88, 0.42f, 0.12f, 54, 38, 4, 10, D_FOLK, false, 6, 1.f / 760, 0, 0, 0, 0.6f},
    {"Magus", 156, 124, 232, 0.36f, 0.11f, 28, 75, 6, 4, D_FOLK, false, 8, 1.f / 1100, 0, 0, 0, 0.6f},
    {"Pondkin", 110, 190, 100, 0.34f, 0.12f, 28, 36, 4, 4, D_FOLK, false, 6, 1.f / 900, 0, 0, 0, 0.6f},
    {"Whiskerkin", 226, 170, 104, 0.34f, 0.15f, 30, 40, 5, 6, D_FOLK, false, 9, 1.f / 900, 0, 0, 0, 0.6f},
    {"Plumefolk", 240, 236, 220, 0.33f, 0.13f, 24, 34, 3, 4, D_FOLK, false, 10, 1.f / 850, 0, 0, 0, 0.6f},
};

const FolkDef kFolk[K_COUNT - K_HUMAN] = {
    {0.05f, 260, 0.35f, T_GRASS, "Kingdom of %s", "Balanced farmers and builders."},
    {0.015f, 320, 0.f, T_FOREST, "%s Glade", "Long-lived and peaceful. They never clear the forest."},
    {0.10f, 250, 0.6f, T_GRASS, "%s Horde", "Short-lived, quick to breed, quick to fight."},
    {0.03f, 290, 0.2f, T_HILL, "%s Hold", "Tough hill dwellers. Slow, hard to kill."},
    {0.01f, 300, 0.1f, T_GRASS, "%s Sanctum", "Gentle healers. Everyone near their hall mends."},
    {0.04f, 270, 0.3f, T_SAND, "%s Tides", "Shore dwellers. Their docks bring triple the fish."},
    {0.03f, 300, 0.25f, T_TUNDRA, "%s Rime", "Hardy northerners. Their stores swell through the winter."},
    {0.04f, 270, 0.3f, T_DESERT, "%s Caravan", "Desert nomads. Their caravans carry twice the goods."},
    {0.015f, 340, 0.05f, T_FOREST, "%s Sylvan", "Graceful archers of the deep woods: long-lived, far-sighted, gifted at sorcery. Their towers shoot half again as hard."},
    {0.04f, 300, 0.2f, T_HILL, "%s Delve", "Miners and smiths of the hills. Their mines yield double and their armouries are the best."},
    {0.12f, 230, 0.7f, T_SWAMP, "%s Warband", "Tough warbands that breed fast and fight first. Short-lived and quick to anger."},
    {0.02f, 330, 0.1f, T_GRASS, "%s Conclave", "Born to sorcery: robed scholars whose realms master the arcane arts early and raise sorcerers in numbers."},
    {0.015f, 230, 0.1f, T_SWAMP, "%s Marsh", "Frogs who woke to a mind. Swamp dwellers, quick to breed and happiest in the wet: their larders fill faster, most of all in storms."},
    {0.05f, 300, 0.2f, T_FOREST, "%s Prowl", "Cats who woke to a mind. Swift, sharp-eyed and independent: they hit first and see far."},
    {0.03f, 210, 0.3f, T_HILL, "%s Roost", "Fowl who woke to a mind. They lay clutches, so they breed very fast, and they live short, busy lives."},
};

void World::resetGenes() {
    std::copy(kKinds, kKinds + K_COUNT, kinds.begin());
    for (int i = 0; i < K_COUNT - K_HUMAN; ++i) aggression[i] = kFolk[i].aggression;
}

bool World::passable(const KindDef& k, float x, float y) const {
    if (x < 0 || y < 0 || x >= W || y >= H) return false;
    Tile t = Tile(tile[idx(int(x), int(y))]);
    if (t == T_WALL) return false; // nothing crosses the great wall, not even the winged
    if (k.flying) return true;
    if (const uint8_t b = bld[idx(int(x), int(y))]; b == B_CWALL || b == B_GATESHUT) return false; // city walls and shut gates stop everything on foot
    if (k.aquatic) return t <= T_WATER;
    return t != T_DEEP && t != T_MOUNTAIN && t != T_LAVA; // land animals can wade through shallows
}

void World::seedWildlife() {
    for (int n = W * H / 150; n > 0; --n) { // a few wild fruit bushes
        const int bx = rng.below(W), by = rng.below(H);
        if ((tile[idx(bx, by)] == T_GRASS || tile[idx(bx, by)] == T_FOREST) && !ore[idx(bx, by)] && rng.chance(0.15f)) ore[idx(bx, by)] = 5;
    }
    for (int n = W * H / 300; n > 0; --n) { // enough that every kind starts with several herds
            float x = rng.range(0, float(W)), y = rng.range(0, float(H));
            Tile t = at(x, y);
            int r = rng.below(20);
            int k = t == T_GRASS ? (r < 8 ? K_RABBIT : r < 12 ? K_DEER : r < 13 ? K_FOX : r < 14 ? K_CAT : r < 15 ? K_BUTTERFLY : r < 16 ? K_BEE : r < 17 ? K_TURTLE : r < 18 ? K_OSTRICH : r < 19 ? K_HYENA : K_SHEEP)
                    : t == T_FOREST ? (r < 9 ? K_DEER : r < 12 ? K_BOAR : r < 15 ? K_WOLF : r < 16 ? K_FOX : r < 17 ? K_RACCOON : r < 18 ? K_SNAKE : K_BEAR)
                    : t == T_SWAMP ? (r < 5 ? K_BOAR : r < 11 ? K_FROG : r < 14 ? K_SNAKE : r < 16 ? K_TURTLE : r < 17 ? K_CROC : -1)
                    : t == T_TUNDRA ? (r < 8 ? K_PENGUIN : r < 11 ? K_FOX : r < 14 ? K_SEAL : r < 16 ? K_SNOWMAN : -1)
                    : t == T_SAND ? (r < 12 ? K_CRAB : -1)
                    : t == T_WATER ? K_FISH : -1;
            for (int g = 0; k >= 0 && g < 4; ++g) spawn(Kind(k), x + rng.range(-2, 2), y + rng.range(-2, 2)); // herds: a lone animal finds no mate
        }
}

void World::generate(int w, int h, uint64_t s, bool wildlife) {
    Rules keep = rules;
    GenOptions go = gen;
    auto genes = kinds;
    float war[K_COUNT - K_HUMAN];
    std::copy(aggression, aggression + K_COUNT - K_HUMAN, war);
    *this = World{};
    rules = keep, kinds = genes, gen = go;
    std::copy(war, war + K_COUNT - K_HUMAN, aggression);
    W = std::max(w, 16), H = std::max(h, 16), seed = s; // a world under 16 tiles a side breaks the wild-spot searches (found by the sanitizer fuzz)
    rng.reseed(s);
    tile.assign(size_t(W) * H, T_DEEP);
    elev.assign(tile.size(), 0);
    veg.assign(tile.size(), 0);
    fire.assign(tile.size(), 0);
    bld.assign(tile.size(), B_NONE);
    own.assign(tile.size(), 0);
    road.assign(tile.size(), 0);
    ore.assign(tile.size(), 0);
    biome.assign(tile.size(), 0);
    gw = (W + CS - 1) / CS, gh = (H + CS - 1) / CS;
    cellStart.assign(size_t(gw) * gh + 1, 0);

    Noise2D land(s), wet(s ^ 0x5DEECE66DULL);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float freq = go.shape == 1 ? 0.021f : go.shape == 2 ? 0.007f : 0.011f;
            float e = land.fbm(x * freq, y * freq, 5) * 0.62f + 0.52f - go.sea * 0.12f;
            float ex = std::fabs(2.f * x / W - 1.f), ey = std::fabs(2.f * y / H - 1.f);
            if (go.shape == 1) e -= 0.05f;                                      // islands: more sea between smaller lands
            if (go.shape == 2) e += (1.f - std::max(ex, ey)) * 0.28f - 0.10f;   // one great land in the middle
            if (go.shape == 3) e += 0.13f;                                      // lakeland: mostly land, water in pockets
            e -= smoothstep(0.72f, 1.f, std::max(ex, ey)) * 0.5f; // sink the map edges into ocean
            float m = wet.fbm(x * 0.02f, y * 0.02f, 4) + go.forest * 0.3f + (rules.floraDensity ? 0.22f : 0.f);
            Tile t = e < 0.36f   ? T_DEEP
                     : e < 0.44f ? T_WATER
                     : e < 0.47f ? T_SAND
                     : e < 0.66f ? (m > 0.05f ? T_FOREST : T_GRASS)
                     : e < 0.74f ? T_HILL
                     : e < 0.83f ? T_MOUNTAIN
                                 : T_SNOW;
            // Climate: cold in the north, hot in the south, wet lowlands turn to swamp.
            float temp = float(y) / H + wet.fbm(x * 0.008f + 40, y * 0.008f, 3) * 0.18f + go.heat * 0.3f;
            if (t == T_GRASS && temp < 0.2f) t = T_TUNDRA;
            else if (t == T_GRASS && temp > 0.78f && m < 0.f) t = T_DESERT;
            else if ((t == T_GRASS || t == T_FOREST) && e < 0.5f && m > 0.28f) t = T_SWAMP;
            else if (t == T_HILL && temp < 0.12f) t = T_SNOW;
            if (t == T_FOREST && wet.fbm(x * 0.03f + 90, y * 0.03f + 7, 2) > 0.42f) t = T_GLOW; // rare enchanted groves
            int i = idx(x, y);
            tile[i] = t;
            elev[i] = uint8_t(clamp01(e) * 255.f);
            if (t == T_GRASS || t == T_FOREST || t == T_SWAMP || t == T_GLOW) veg[i] = uint8_t(100 + rng.below(150));
        }
    // Rivers: start in the high ground and run downhill to the sea, pooling into a lake where they get stuck.
    for (int n = W * H / 7000; n > 0; --n) {
        int x = rng.below(W), y = rng.below(H);
        if (tile[idx(x, y)] != T_HILL && tile[idx(x, y)] != T_MOUNTAIN) continue;
        for (int step = 0; step < 500; ++step) {
            int i = idx(x, y);
            if (tile[i] <= T_WATER && step > 0) break; // reached the sea, a lake or another river
            if (tile[i] != T_MOUNTAIN && tile[i] != T_SNOW) tile[i] = T_WATER, elev[i] = uint8_t(std::max<int>(elev[i] - 6, 0)), veg[i] = 0;
            int best = elev[i], bx = x, by = y;
            for (int oy = -1; oy <= 1; ++oy)
                for (int ox = -1; ox <= 1; ++ox) {
                    if (!in(x + ox, y + oy) || (ox && oy)) continue;
                    int e = elev[idx(x + ox, y + oy)] - rng.below(3);
                    if (e < best) best = e, bx = x + ox, by = y + oy;
                }
            if (bx == x && by == y) { // a hollow: fill it
                for (int oy = -2; oy <= 2; ++oy)
                    for (int ox = -2; ox <= 2; ++ox)
                        if (in(x + ox, y + oy) && ox * ox + oy * oy <= 4 && tile[idx(x + ox, y + oy)] > T_WATER) tile[idx(x + ox, y + oy)] = T_WATER, veg[idx(x + ox, y + oy)] = 0;
                break;
            }
            x = bx, y = by;
        }
    }
    if (wildlife) seedWildlife(), seedBeasts(), seedMenagerie(), seedAdventure();
    for (auto& c : cr) ++pop[c.kind];
}

Creature* World::spawn(Kind k, float x, float y, bool adult) {
    if (!passable(kinds[k], x, y)) return nullptr;
    Creature c{};
    c.id = nextId++;
    c.x = c.tx = x, c.y = c.ty = y;
    c.kind = k;
    c.traits = addTraits(rollTraits(), kindTraits[k]);
    c.dip = uint8_t(20 + rng.below(61)), c.joy = 60;
    if (isFolk(k)) rollStats(c);
    if (isFolk(k)) { // founders belong to a family: an existing one of their people half the time, else a new house
        for (int tries = 0; tries < 8 && !c.fam; ++tries)
            if (!families.empty() && rng.chance(0.5f)) {
                const uint16_t f = uint16_t(1 + rng.below(int(families.size())));
                if (families[f - 1].kind == k) c.fam = f;
            }
        if (!c.fam) c.fam = newFamily(k);
    }
    c.hp = maxHp(c);
    c.food = 0.7f;
    c.age = adult ? kinds[k].adultAge : 0.f;
    c.cool = rng.below(kinds[k].breedCool);
    cr.push_back(c);
    return &cr.back();
}

int World::removeWalls() {
    int n = 0;
    for (int i = 0; i < W * H; ++i)
        if (tile[i] == T_WALL) tile[i] = T_GRASS, elev[i] = uint8_t(kTiles[T_GRASS].elev + rng.below(8)), veg[i] = 140, ++n;
    if (n) addLog("The great wall was torn down", W * 0.5f, H * 0.5f);
    return n;
}

// An arena for experiments: the same flat land on both sides (the west half mirrored east), a great wall down the middle, and one people each side.
void World::generateBlank(int w, int h, uint64_t s, Tile ground) {
    generate(w, h, s, false);
    cr.clear(), hazards.clear(), burning.clear(), villages.clear(), kingdoms.clear();
    std::fill(tile.begin(), tile.end(), uint8_t(ground));
    std::fill(elev.begin(), elev.end(), uint8_t(kTiles[ground].elev));
    std::fill(veg.begin(), veg.end(), uint8_t(ground == T_GRASS ? 140 : 0));
    std::fill(fire.begin(), fire.end(), uint8_t(0));
    std::fill(bld.begin(), bld.end(), uint8_t(B_NONE));
    std::fill(own.begin(), own.end(), uint16_t(0));
    std::fill(road.begin(), road.end(), uint8_t(0));
    std::fill(biome.begin(), biome.end(), uint8_t(0));
    std::fill(ore.begin(), ore.end(), uint8_t(0));
    std::fill(pop, pop + K_COUNT, 0);
    adv = Adventure{};
    log.clear();
}

void World::generateBox(int w, int h, uint64_t s, Kind west, Kind east, int wallWidth) {
    generate(w, h, s, false);
    const int mid = W / 2, half = std::max(1, wallWidth / 2);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < mid; ++x) {
            const int i = idx(x, y);
            Tile t = Tile(tile[i]);
            if (t == T_DEEP || t == T_WATER || t == T_SAND || t == T_TUNDRA || t == T_DESERT || t == T_SNOW || t == T_LAVA || t == T_ASH || t == T_BLIGHT) t = T_GRASS;
            if (t == T_MOUNTAIN) t = T_HILL; // no mountains: everywhere can be walked and mined
            tile[i] = t, elev[i] = uint8_t(kTiles[t].elev + rng.below(8)), veg[i] = (t == T_GRASS || t == T_FOREST || t == T_SWAMP) ? 140 : 0;
            const int j = idx(W - 1 - x, y);
            tile[j] = tile[i], elev[j] = elev[i], veg[j] = veg[i];
        }
    for (int y = 0; y < H; ++y)
        for (int x = mid - half; x < mid + std::max(1, wallWidth - half); ++x)
            if (in(x, y)) tile[idx(x, y)] = T_WALL, elev[idx(x, y)] = 250, veg[idx(x, y)] = 0;
    seedWildlife();
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < mid; ++x) ore[idx(W - 1 - x, y)] = ore[idx(x, y)]; // bushes too, so neither side eats better
    std::vector<Creature> mirrored; // the west's animals, copied east so neither side has the better hunting
    for (auto& c : cr)
        if (c.x < float(mid - half)) mirrored.push_back(c);
    cr.clear();
    for (auto& c : mirrored) {
        spawn(Kind(c.kind), c.x, c.y);
        spawn(Kind(c.kind), float(W) - 0.01f - c.x, c.y);
    }
    const float wx = float(W) * 0.25f, ex = float(W) * 0.75f, cy = float(H) * 0.5f;
    for (int i = 0; i < 12; ++i) {
        spawn(west, wx + float(i % 4) * 0.8f, cy + float(i / 4) * 0.8f);
        spawn(east, ex + float(i % 4) * 0.8f, cy + float(i / 4) * 0.8f);
    }
    std::fill(pop, pop + K_COUNT, 0);
    for (auto& c : cr) ++pop[c.kind];
    addLog("An arena was raised: a great wall divides the west from the east", W * 0.5f, H * 0.5f);
}

float World::oreValue(int type, int people) {
    static const float base[5] = {0.f, 1.f, 1.5f, 3.f, 6.f};
    const float b = base[std::clamp(type, 0, 4)];
    const bool loved = (type == 2 && people == K_MOSSBORN) || (type == 3 && people == K_DEEPWRIGHT) || (type == 1 && (people == K_DAWNKIN || people == K_HUMAN)) || (type == 4 && people == K_CINDERFOLK) || (people == K_DWARF && type >= 3) || (people == K_ELF && type == 2) || (people == K_MAGI && type == 3);
    return loved ? b * 2.f : b;
}

void World::paint(int cx, int cy, int r, Tile t) {
    for (int y = cy - r; y <= cy + r; ++y)
        for (int x = cx - r; x <= cx + r; ++x) {
            if (!in(x, y) || (x - cx) * (x - cx) + (y - cy) * (y - cy) > r * r) continue;
            int i = idx(x, y);
            tile[i] = t;
            elev[i] = uint8_t(kTiles[t].elev + rng.below(8));
            veg[i] = (t == T_GRASS || t == T_FOREST || t == T_SWAMP || t == T_GLOW) ? 140 : 0;
            fire[i] = 0;
            biome[i] = 0; // painting terrain wipes the biome skin
            if (derelict(i)) bld[i] = B_NONE; // and clears ruins and rubble, so the ground can be used again
            if (t <= T_WATER || t == T_MOUNTAIN || t == T_SNOW || t == T_LAVA || t == T_WALL) bld[i] = B_NONE, road[i] = 0; // nothing built survives the sea or a mountain
        }
}

void World::ignite(int x, int y) {
    if (!in(x, y) || rules.gaia == 0) return; // Gaia's covenant: nothing burns
    int i = idx(x, y);
    if (fire[i] || !flammable(i)) return;
    fire[i] = uint8_t(std::min(255, int((40 + rng.below(60)) * (rules.gaia == 2 ? 2.f : 1.f))));
    burning.push_back(i);
}

Creature* World::nearest(float x, float y, float r) {
    Creature* best = nullptr;
    float bd = r * r;
    for (auto& c : cr) {
        float d = (c.x - x) * (c.x - x) + (c.y - y) * (c.y - y);
        if (d < bd) bd = d, best = &c;
    }
    return best;
}

uint64_t World::hash() const {
    uint64_t h = 1469598103934665603ULL ^ uint64_t(tick);
    auto mix = [&](uint64_t v) { h = (h ^ v) * 1099511628211ULL; };
    for (uint8_t t : tile) mix(t);
    for (auto& c : cr) mix(uint64_t(c.x * 16) << 20 | uint64_t(c.y * 16) << 4 | c.kind);
    mix(books.size() << 20 | cultures.size() << 10 | religions.size());
    for (auto& b : boats) mix(uint64_t(b.x * 16) << 20 | uint64_t(b.y * 16) << 4 | b.type);
    for (auto& c : caravans) mix(uint64_t(c.x * 16) << 20 | uint64_t(c.y * 16) << 4 | c.id);
    return h;
}

void World::buildHash() {
    std::fill(cellStart.begin(), cellStart.end(), 0);
    auto cell = [&](const Creature& c) { return int(c.y) / CS * gw + int(c.x) / CS; };
    for (auto& c : cr) ++cellStart[cell(c) + 1];
    for (size_t i = 1; i < cellStart.size(); ++i) cellStart[i] += cellStart[i - 1];
    cellItems.resize(cr.size());
    std::vector<int> fill(cellStart.begin(), cellStart.end() - 1);
    hostile.clear();
    for (size_t i = 0; i < cr.size(); ++i) {
        cellItems[fill[cell(cr[i])]++] = int(i);
        if (((kinds[cr[i].kind].prey & FOLK_MASK) && !disguised(cr[i])) || cr[i].st[ST_OUTLAW]) hostile.push_back(int(i));
    }
}

void World::stepTiles() {
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (size_t b = 0; b < burning.size();) {
        int i = burning[b];
        if (fire[i] && rules.fireSpread && rng.chance(rules.gaia == 2 ? 0.08f : 0.045f)) { // low enough that forest fires leave patches standing
            int d = rng.below(4), x = i % W + DX[d], y = i / W + DY[d];
            if (in(x, y) && rng.chance(bld[idx(x, y)] ? 0.6f : kTiles[tile[idx(x, y)]].burn * (biome[idx(x, y)] == 1 ? 1.7f : 1.f))) ignite(x, y); // dry savanna grass burns fast
        }
        if (fire[i] > 1) {
            --fire[i], ++b;
            continue;
        }
        if (fire[i] == 1) { // burnt out
            if ((tile[i] == T_GRASS || tile[i] == T_FOREST) && biome[i] != 5) tile[i] = T_ASH, veg[i] = 0; // infernal ground cannot burn away
            if (bld[i] && razable(bld[i])) bld[i] = bld[i] == B_FARM ? B_NONE : B_RUIN;
        }
        fire[i] = 0; // 0 already means rain put it out
        burning[b] = burning.back();
        burning.pop_back();
    }
    const int grow = (season() > 0.75f ? 2 : 1) * (rules.ages && (ex.worldAge == AG_DESPAIR || ex.worldAge == AG_DARK || ex.worldAge == AG_ICE) ? 2 : 1); // winter: plants grow at half speed, and in the Age of Despair at half again
    const int fast = (rules.fastPlants ? 3 : 1) * (rules.ages && ex.worldAge == AG_PLENTY ? 2 : 1);  // fast plant growth triples every rate below
    const bool lush = rules.floraDensity;
    auto landTile = [&](Tile t) { return t != T_DEEP && t != T_WATER && t != T_LAVA && t != T_MOUNTAIN && t != T_SNOW && t != T_WALL; };
    for (int n = W * H / 200; n > 0; --n) {
        int x = rng.below(W), y = rng.below(H), i = idx(x, y);
        int d = rng.below(4), nx = x + DX[d], ny = y + DY[d];
        Tile nb = in(nx, ny) ? Tile(tile[idx(nx, ny)]) : T_DEEP;
        const int ni = in(nx, ny) ? idx(nx, ny) : i;
        if (const uint8_t bm = biome[i]) { // a biome creeps slowly over neighbouring land and shapes what grows there
            if (bm != 15 && in(nx, ny) && !biome[ni] && landTile(nb) && nb != T_GLOW && nb != T_FUNGUS && rng.chance(0.012f)) biome[ni] = bm; // enchanted ground does not spread on its own
            if (bm == 2 && (tile[i] == T_GRASS || tile[i] == T_FOREST)) veg[i] = uint8_t(std::min(255, veg[i] + 25)); // jungle: everything grows
            if (bm == 3 && tile[i] == T_HILL && !ore[i] && !bld[i] && rng.chance(0.004f)) ore[i] = uint8_t(rng.chance(0.15f) ? 3 : rng.chance(0.4f) ? 2 : 1); // crystal ground breeds ore
        }
        switch (tile[i]) {
            case T_GRASS:
                if (!rules.growth) break;
                veg[i] = uint8_t(std::min(255, veg[i] + fast * (bld[i] == B_FARM ? 90 : 35) / grow));
                if (bld[i]) break;
                if (veg[i] > 180 && nb == T_FOREST && rng.chance((lush ? 0.02f : 0.008f) * float(fast))) tile[i] = T_FOREST;
                if (rules.randomSeeds && veg[i] > 120 && rng.chance(0.002f * float(fast))) tile[i] = T_FOREST; // a seed takes
                break;
            case T_FOREST:
            case T_SWAMP:
                if (rules.growth) veg[i] = uint8_t(std::min(255, veg[i] + fast * 25 / grow));
                if (tile[i] == T_FOREST && rules.rootsNoBorders && !bld[ni] && (nb == T_SAND || nb == T_DESERT || nb == T_TUNDRA || nb == T_HILL || nb == T_ASH) && rng.chance(0.006f * float(fast)))
                    tile[ni] = T_FOREST, veg[ni] = 40; // roots without borders: trees take any ground
                if (rules.randomSeeds && tile[i] == T_SWAMP && rng.chance(0.001f * float(fast))) tile[i] = T_FOREST;
                if (rules.fungiGrowth && !bld[i] && rng.chance(0.0006f * (rules.fastFungi ? 3.f : 1.f))) tile[i] = T_FUNGUS; // spores catch in the damp
                break;
            case T_TUNDRA:
                if (rules.randomSeeds && rules.rootsNoBorders && rng.chance(0.0006f * float(fast))) tile[i] = T_FOREST, veg[i] = 30;
                break;
            case T_GLOW: // glowwood creeps into the forest beside it
                if (rules.growth) veg[i] = uint8_t(std::min(255, veg[i] + fast * 40 / grow));
                if (rules.growth && nb == T_FOREST && rng.chance(0.01f * float(fast))) tile[idx(nx, ny)] = T_GLOW;
                break;
            case T_FUNGUS: // mycelium: slow among the damp lands, hungry for everything once biomass overgrowth is on
                if (rules.biomassOvergrowth) {
                    if (landTile(nb) && nb != T_FUNGUS && !bld[ni] && rng.chance(0.07f)) tile[ni] = T_FUNGUS, veg[ni] = 0;
                } else if (rules.fungiGrowth && (nb == T_FOREST || nb == T_SWAMP || nb == T_GRASS) && !bld[ni] && rng.chance(0.008f * (rules.fastFungi ? 3.f : 1.f))) tile[ni] = T_FUNGUS;
                break;
            case T_BLIGHT: // blight eats the living land around it, and now and then burns itself out
                if ((nb == T_GRASS || nb == T_FOREST || nb == T_SWAMP || nb == T_GLOW) && !bld[idx(nx, ny)] && rng.chance(0.15f)) tile[idx(nx, ny)] = T_BLIGHT, veg[idx(nx, ny)] = 0;
                else if (!rules.foreverCreep && rng.chance(0.012f)) tile[i] = T_ASH;
                break;
            case T_ASH:
                if (rules.growth && rng.chance(0.15f)) tile[i] = T_GRASS, veg[i] = 20;
                break;
            case T_LAVA:
                ignite(nx, ny);
                if (!rules.eternalLava && rng.chance(0.08f)) tile[i] = T_HILL;
                break;
            default: break;
        }
    }
}

void World::think(Creature& c) {
    const KindDef& k = kinds[c.kind];
    if (c.sick || c.mad) { // the sick infect their own sort; the mad attack whoever is nearest
        const bool folk = isFolk(c.kind);
        Creature* victim = nullptr;
        float bd = k.sight * k.sight;
        forNear(c.x, c.y, k.sight, [&](Creature& o) {
            float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
            if (o.dead || &o == &c || o.kind == K_LEECH) return; // a host never turns on its own parasite
            if (c.sick && d < 6 && !o.sick && !o.immune && diseaseOf(c.id) == 0 && (folk ? isFolk(o.kind) : o.kind == c.kind) && rng.chance(0.25f)) o.sick = 600;
            if (d < bd) bd = d, victim = &o;
        });
        if (c.mad && victim) {
            c.follow = 0, c.tx = victim->x, c.ty = victim->y;
            if (bd < 2.25f && (victim->hp -= std::max(4.f, k.attack) * atkMul(c)) <= 0) victim->dead = true;
            return;
        }
    }
    if (rules.planticles && !c.sail && (tile[idx(int(c.x), int(c.y))] == T_FOREST || tile[idx(int(c.x), int(c.y))] == T_GLOW) && rng.chance(0.05f)) { // pollen and drifting seeds: distracted
        const float x = c.x + rng.range(-3.f, 3.f), y = c.y + rng.range(-3.f, 3.f);
        if (passable(k, x, y)) c.tx = x, c.ty = y, c.follow = 0;
        return;
    }
    if (k.diet == D_FOLK) return thinkFolk(c);
    if (c.bound || (c.kind >= K_FIREEL && c.kind <= K_SPECTRE)) return thinkBound(c);
    auto roam = [&](float r) {
        float x = c.x + rng.range(-r, r), y = c.y + rng.range(-r, r);
        if (!passableFor(c, x, y)) return false;
        c.tx = x, c.ty = y;
        return true;
    };
    if (!passableFor(c, c.x, c.y)) { // the ground changed under it: drowning, buried or beached
        c.hp -= maxHp(c) * 0.05f;
        for (int n = 0; n < 12 && !roam(4); ++n) {}
        return;
    }
    if (isBeast(c.kind) && beastThink(c)) return;
    if (isMenagerie(c.kind) && menagerieThink(c)) return;
    if (k.diet == D_GRAZER) {
        Creature* threat = nullptr;
        float bd = k.sight * k.sight;
        forNear(c.x, c.y, k.sight, [&](Creature& o) {
            float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
            if (!o.dead && (kinds[o.kind].prey >> c.kind & 1) && d < bd) bd = d, threat = &o;
        });
        if (threat) {
            float d = std::sqrt(bd) + 0.01f;
            c.tx = c.x + (c.x - threat->x) / d * 6, c.ty = c.y + (c.y - threat->y) / d * 6;
            return;
        }
    }
    const bool hungry = c.food < 0.7f;
    const float hit = k.attack * atkMul(c) * dmgMul(c);
    const uint32_t genes = c.sub ? genesOf(c) : 0;
    KMask preyMask = k.prey; // diet genes rewrite it: herbivores hunt nothing, carnivores and omnivores hunt what is well under their own weight
    if (genes & (GN_HERB | GN_CARN | GN_OMNI)) {
        preyMask = (genes & GN_HERB) ? 0 : preyMask;
        if (!(genes & GN_HERB)) {
            const float cap = maxHp(c) * ((genes & GN_CARN) ? 0.8f : 0.4f);
            for (int j = 0; j < K_COUNT; ++j)
                if (j != c.kind && !isFolk(j) && !isMonster(j) && kinds[j].diet != D_NONE && kinds[j].maxHp < cap) preyMask |= KMask(1) << j;
        }
    }
    if (preyMask && !rules.peacefulMonsters && !has(c, TR_GENTLE | TR_PEACEFUL | TR_PACIFIST) && (c.food < 0.5f || c.kind == K_UNDEAD || has(c, TR_FIERCE | TR_BLOODLUST))) { // hunters only kill when properly hungry; the undead always do
        Creature* prey = nullptr;
        float bd = k.sight * k.sight;
        forNear(c.x, c.y, k.sight, [&](Creature& o) {
            float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
            if (!o.dead && (preyMask >> o.kind & 1) && d < bd) bd = d, prey = &o;
        });
        if (prey) {
            c.tx = prey->x, c.ty = prey->y;
            if (bd < 1.5f * 1.5f) {
                hurt(*prey, isFolk(prey->kind) && prey->armor ? hit * (1.f - guardOf(*prey)) : hit); // armour turns monsters' blows too
                onHit(c, *prey, hit);
                if (isFolk(prey->kind) && prey->arune) runeStrike(c, *prey, hit);
                addFx(FX_HIT, prey->x, prey->y, 0);
                if (c.kind == K_DRAGON || c.kind == K_DRAKE) // dragon fire
                    for (int n = 0; n < 4; ++n) ignite(int(prey->x) + rng.below(5) - 2, int(prey->y) + rng.below(5) - 2);
                if (prey->hp <= 0) {
                    prey->dead = true, ++c.kills, c.food = std::min(1.f, c.food + kinds[prey->kind].meat), onKill(c, *prey);
                    if (isMonster(c.kind) && c.kills == 10) addLog(std::string("A ") + k.name + " has killed ten and become a terror", c.x, c.y);
                    if (c.kind == K_UNDEAD && isFolk(prey->kind)) { // the victim rises
                        Creature z{};
                        z.id = nextId++, z.kind = K_UNDEAD, z.hp = kinds[K_UNDEAD].maxHp, z.food = 0.7f;
                        z.x = z.tx = prey->x, z.y = z.ty = prey->y;
                        born_.push_back(z);
                    }
                }
            }
            return;
        }
    }
    if (hungry && (k.diet == D_GRAZER || k.diet == D_OMNIVORE || (genes & (GN_HERB | GN_OMNI)))) {
        int i = idx(int(c.x), int(c.y));
        const bool berries = k.diet == D_OMNIVORE && !(genes & (GN_HERB | GN_OMNI));
        const float bite = (genes & GN_HERB) ? 0.4f : (genes & GN_CARN) ? 0.1f : 0.2f; // food per mouthful (omnivores only forage in forest, which keeps them woodland animals)
        if (veg[i] >= 40 && (!berries || tile[i] == T_FOREST)) {
            veg[i] -= 40, c.food += bite;
            c.tx = c.x, c.ty = c.y;
            return;
        }
        int best = 39;
        for (int n = 0; n < 6; ++n) {
            float x = c.x + rng.range(-5, 5), y = c.y + rng.range(-5, 5);
            if (passableFor(c, x, y) && veg[idx(int(x), int(y))] > best && (!berries || at(x, y) == T_FOREST)) best = veg[idx(int(x), int(y))], c.tx = x, c.ty = y;
        }
        if (best > 39) return;
    }
    if (rules.breeding && c.cool <= 0 && c.age >= k.adultAge && c.food > 0.6f) { // animal babies
        int near = 0;
        auto count = [&](float r, Creature*& mate) {
            float bd = 1e9f;
            forNear(c.x, c.y, r, [&](Creature& o) {
                if (o.dead || o.kind != c.kind || &o == &c) return;
                ++near;
                float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
                if (d < bd) bd = d, mate = &o;
            });
        };
        Creature* mate = nullptr;
        count(k.sight * 1.5f, mate);
        const bool solo = near == 0 && reproModeOf(c.kind) == RM_PARTHENO && rng.chance(0.35f); // parthenogenesis (kRepro): no partner needed
        if (solo) near = 1;
        if (near == 0) { // alone: go looking for company instead of dying out one by one
            count(32, mate);
            if (mate) {
                c.tx = mate->x, c.ty = mate->y;
                return;
            }
        } else if (near < int(float(k.crowd) * mod(c, &CrMods::crowd))) {
            Creature kid{};
            kid.id = nextId++;
            kid.x = kid.tx = c.x, kid.y = kid.ty = c.y;
            kid.kind = c.kind, kid.food = 0.6f, kid.cool = k.breedCool;
            kid.traits = inherit(c.traits, mate ? mate->traits : c.traits);
            kid.sub = c.sub;
            selectionGain(kid);
            if (c.sub && c.sub <= subspecies.size() && (subspecies[c.sub - 1].genes & GN_SMALL) && c.sub <= subCount.size() && subCount[c.sub - 1] >= 60) { c.cool = k.breedCool; return; } // a small-population strain is full
            maybeBranch(kid, c);
            if (kid.sub) kid.traits = addTraits(kid.traits, subspecies[kid.sub - 1].traits);
            kid.traits = addTraits(kid.traits, kindTraits[c.kind]);
            kid.hp = maxHp(kid) * 0.5f;
            if (reproModeOf(c.kind) == RM_EGG && passable(kinds[K_DRAGONEGG], c.x, c.y)) kid.kills = uint16_t(c.kind + 1), kid.kind = K_DRAGONEGG, kid.hp = kinds[K_DRAGONEGG].maxHp, kid.age = 0; // an egg that hatches into its own kind (Beasts.cpp)
            born_.push_back(kid);
            ++births[c.kind];
            c.food -= 0.3f, c.cool = int(float(k.breedCool) * mod(c, &CrMods::breed));
        } else
            c.cool = k.breedCool / 2; // too crowded: skip this season, or waiting animals breed the moment a gap opens
    }
    if (rng.chance(0.3f)) roam(k.flying ? 25 : 6);
}

void World::move(Creature& c) {
    const KindDef& k = kinds[c.kind];
    if (c.follow) { // step to the neighbouring tile that is closest to the hall being walked to
        Village& v = villages[c.follow - 1];
        int cx = int(c.x), cy = int(c.y), best = v.alive ? v.d(cx, cy) : 0xFFFF;
        if (best == 0xFFFF) c.follow = 0; // no way there on foot
        else
            for (int oy = -1; oy <= 1; ++oy)
                for (int ox = -1; ox <= 1; ++ox)
                    if (v.d(cx + ox, cy + oy) < best) best = v.d(cx + ox, cy + oy), c.tx = cx + ox + 0.5f, c.ty = cy + oy + 0.5f;
    }
    float dx = c.tx - c.x, dy = c.ty - c.y, d = std::sqrt(dx * dx + dy * dy);
    if (d < 0.05f) return;
    float sp = k.speed * mod(c, &CrMods::speed) * (1.f + gearMod(c, GF_SPEED)) * (c.st[ST_INSPIRED] ? 1.3f : 1.f) * (c.st[ST_CURSE] ? 0.8f : 1.f) * (c.st[ST_CAFF] ? 1.25f : 1.f) * (c.st[ST_PREGNANT] ? 0.8f : 1.f) * (c.village && c.village < ex.vs.size() && ex.vs[c.village].captain == c.id ? 0.85f : 1.f) * (c.st[ST_BURN] ? 1.2f : 1.f) * (c.job == J_SOLDIER && mounted(c) ? 1.5f : 1.f) * (c.stam < 25 ? 0.75f : 1.f);
    const uint32_t mg = c.sub ? genesOf(c) : 0;
    if (c.traits & TR_COLDBLOOD) sp *= season() > 0.75f ? 0.66f : season() > 0.2f && season() < 0.45f ? 1.15f : 1.f; // sluggish in winter, brisk in summer
    if (!k.aquatic && !k.flying && !(mg & GN_HOVER)) {
        int i = idx(int(c.x), int(c.y));
        const bool light = (c.traits & TR_WEIGHTLESS) != 0; // floats over what slows others
        const float water = (mg & GN_FINS) ? 1.35f : (mg & GN_AQUATIC) ? 1.f : 0.5f;
        if (light) {}
        else if (tile[i] == T_FOREST) {
            if (rules.entanglewood) sp *= 0.65f; // roots and branches slow everyone
            if (rules.rootPranks && rng.chance(0.0006f)) c.st[ST_STUN] = 40, addFx(FX_DUST, c.x, c.y, 1.2f); // tripped
        } else if (tile[i] == T_FUNGUS) sp *= 0.85f;
        if (biome[i] == 14 && !isMonster(c.kind)) sp *= 0.75f; // creeping flesh drags at the feet
        else if (rules.nectarNap && tile[i] == T_GRASS && veg[i] > 150 && rng.chance(0.0003f)) { // a puff of sleepy pollen
            addFx(FX_SPARK, c.x, c.y, 2.f);
            forNear(c.x, c.y, 2.5f, [&](Creature& o) { if (!o.dead) o.st[ST_SLEEP] = 200; });
        }
        if (!light && tile[i] <= T_WATER && !(mg & (GN_FINS | GN_AQUATIC)) && c.stam && ((tick + c.id) & 3) == 0) --c.stam; // swimming is hard work
        sp *= light ? 1.f : c.sail && tile[i] <= T_WATER ? 1.3f : road[i] == kRoadPaved ? 1.85f : road[i] ? 1.4f : tile[i] == T_WATER || (tile[i] == T_DEEP && (mg & (GN_FINS | GN_AQUATIC))) ? water : tile[i] == T_SWAMP ? 0.6f : 1.f;
    }
    sp = std::min(d, sp);
    float nx = c.x + dx / d * sp, ny = c.y + dy / d * sp;
    auto ok = [&](float x, float y) { return passableFor(c, x, y) || (c.sail && at(x, y) == T_DEEP && in(int(x), int(y))); };
    if (!ok(c.x, c.y)) { // stranded: let it scramble out
        c.x = clampf(nx, 0, W - 0.01f), c.y = clampf(ny, 0, H - 0.01f);
    } else if (ok(nx, ny)) c.x = nx, c.y = ny;
    else if (ok(nx, c.y)) c.x = nx;
    else if (ok(c.x, ny)) c.y = ny;
    else c.tx = c.x, c.ty = c.y; // blocked: wait for the next think
}

void World::step() {
    ++tick;
    buildHash();
    lawsStep();
    if ((tick & 7) == 0 && !scaffolds.empty()) constructStep();
    if ((tick & 255) == 0) weatherRuins();
    adventureStep(); // the hash is fresh: ruins, parties, quests, mysteries
    caravanStep();
    agesStep();
    biomeStep();
    spawnersStep();
    eventsStep();
    w4Step(*this); // W4: disasters, creep ground, borders, rain and bolts (W4.cpp)
    engineStep();
    warMachines();
    boatsStep(); // before the creature pass: it uses the spatial hash built above and may wound creatures
    for (auto& v : villages) v.pop = v.adults = 0, v.joySum = 0;
    for (size_t n = 0; n < cr.size(); ++n) {
        Creature& c = cr[n];
        if (c.dead) continue;
        const KindDef& k = kinds[c.kind];
        if (c.village) {
            if (Village* v = village(c.village)) ++v->pop, v->adults += c.age >= k.adultAge, v->joySum += float(c.joy);
            else c.village = c.follow = 0, c.job = J_IDLE;
        }
        if (c.frozen) { --c.frozen; continue; } // in stasis: nothing happens to it
        const float mh = maxHp(c);
        c.hp = std::min(c.hp, mh); // a gene or trait change can lower the ceiling
        if (c.traits & TR_IMMUNE) c.sick = 0;
        if (rules.aging) c.age += 1.f / YEAR;
        if (c.cool > 0) --c.cool;
        if (rules.hunger) {
            c.food -= k.metab * mod(c, &CrMods::metab);
            if (k.diet == D_NONE) c.food = 1; // filter feeders are always fed
            if (rules.peacefulMonsters && k.prey && !isFolk(c.kind)) c.food = 1; // hunters that may not hunt live on air
            if (k.diet == D_FOLK && c.food < 0.5f)
                if (Village* v = village(c.village); v && v->food >= 0.5f) v->food -= 0.5f, c.food += 0.5f;
            if (c.food < 0) c.food = 0, c.hp -= mh / 300;
            else if (c.hp < mh) c.hp += mh / (c.traits & TR_HARDY ? 700 : 2000);
        }
        if (c.traits & TR_REGEN && c.hp > 0 && c.hp < mh) c.hp = std::min(mh, c.hp + mh / 250);
        const uint32_t genes = genesOf(c);
        if ((genes & GN_HEAL) && c.hp > 0 && c.hp < mh) c.hp = std::min(mh, c.hp + mh / 700);
        if (c.sick && --c.sick == 0) c.immune = true;
        if (c.sick) c.hp -= mh / 800;
        if (c.mad) --c.mad;
        int ti = idx(int(c.x), int(c.y));
        const float resB = 1.f - std::min(0.9f, gearMod(c, GF_RESBURN)), resP = 1.f - std::min(0.9f, gearMod(c, GF_RESPOIS)); // boots, rings and amulets that shrug off fire and venom
        if (fire[ti] && !(c.traits & (TR_FIREPROOF | TR_PYRO | TR_LAVAWALK))) c.hp -= ((genes & GN_HEATRES) ? 1.5f : 3.f) * resB, c.st[ST_BURN] = std::max<uint16_t>(c.st[ST_BURN], 180);
        if (tile[ti] == T_GLOW) c.st[ST_ENCHANT] = std::max<uint16_t>(c.st[ST_ENCHANT], 240);
        if (tile[ti] == T_BLIGHT && !c.st[ST_CURSE] && rng.chance(0.01f)) c.st[ST_CURSE] = 600;
        for (int sidx = 0; sidx < ST_COUNT; ++sidx)
            if (c.st[sidx]) --c.st[sidx];
        if (c.st[ST_BURN]) {
            if (tile[ti] <= T_WATER) c.st[ST_BURN] = 0; // water puts it out
            else {
                c.hp -= mh * ((genes & GN_HEATRES) ? 0.002f : 0.004f) * resB;
                if (rng.chance(0.015f)) ignite(int(c.x), int(c.y));
            }
        }
        statusStep(c, mh, ti);
        if (c.st[ST_POISON] && ((tick + c.id) & 31) == 0) c.hp -= mh * 0.02f * resP;
        if (c.st[ST_ENCHANT] && c.hp < mh) c.hp += mh / 600;
        if (c.st[ST_CURSE]) c.food -= k.metab * 0.5f; // the cursed starve faster and do not mend
        if (((tick + c.id) & 31) == 0) { // mood
            float target = 55.f + (c.food > 0.7f ? 12.f : c.food < 0.3f ? -22.f : 0.f) + (c.sick ? -18.f : 0.f) + (c.st[ST_BURN] ? -12.f : 0.f) + (c.st[ST_CURSE] ? -14.f : 0.f) +
                           (c.st[ST_ENCHANT] ? 10.f : 0.f) + (c.st[ST_INSPIRED] ? 14.f : 0.f) + (c.st[ST_LOVE] ? 25.f : 0.f) + (c.st[ST_FESTIVE] ? 15.f : 0.f) + (c.st[ST_DREAM] ? 14.f : 0.f) - (c.st[ST_NIGHTMARE] ? 20.f : 0.f) - (c.st[ST_STARVE] ? 18.f : 0.f) + (c.st[ST_CAFF] ? 8.f : 0.f) - (c.st[ST_POSSESSED] ? 20.f : 0.f) + (tile[ti] == T_GLOW ? 8.f : 0.f) + (c.hp < mh * 0.4f ? -10.f : 0.f) + joyMod(c) + traitMod(c, MOD_JOY) + econMood(c); // realm, culture, faith and clan moods
            c.joy = uint8_t(std::clamp(float(c.joy) + (std::clamp(target, 0.f, 100.f) - float(c.joy)) * 0.15f, 0.f, 100.f));
            traitCreatureStep(c);
        }
        if (tile[ti] == T_LAVA && !(c.traits & TR_LAVAWALK)) c.hp -= 25;
        if (tile[ti] == T_GLOW && c.hp < mh) c.hp += mh / 400;
        if (biome[ti] == 4 && ((tick + c.id) & 31) == 0) c.joy = uint8_t(std::min(100, c.joy + 4)); // candy land: everyone is a little happier
        if (tile[ti] == T_BLIGHT && !c.sick && !c.immune && c.kind != K_UNDEAD && rng.chance(0.01f)) c.sick = 600;
        float lifespan = k.maxAge * (0.8f + 0.4f * float(c.id * 2654435761u >> 24) / 255.f) * mod(c, &CrMods::life) * (knows(realmOf(c), M_LONGEVITY) ? 1.15f : 1.f);
        if ((c.hp <= 0 || c.age > lifespan) && (genes & (GN_FENIX | GN_MORPH_MASK)) && rng.chance(0.5f)) { // strain genes: rise again, or change into a butterfly, bee, frog or crab
            if (genes & GN_FENIX) c.hp = mh, c.age = std::min(c.age, kinds[c.kind].adultAge), c.food = 0.8f;
            else {
                const Kind to = (genes & GN_FLUTTER) ? K_BUTTERFLY : (genes & GN_BEEMORPH) ? K_BEE : (genes & GN_FROGMORPH) ? K_FROG : K_CRAB;
                c.kind = to, c.sub = 0, c.hp = maxHp(c), c.age = kinds[to].adultAge, c.food = 0.8f;
            }
            addFx(FX_SPARK, c.x, c.y, 1.6f);
            continue;
        }
        if (c.hp <= 0 && ((c.traits & TR_LUCKY) ? rng.chance(0.6f) : rng.chance(std::min(0.5f, gearMod(c, GF_LUCK))))) { // a stroke of luck: a lethal blow, survived once
            c.hp = mh * 0.3f, c.traits = c.traits & ~TR_LUCKY;
            addFx(FX_SPARK, c.x, c.y, 1.4f);
        }
        if (c.hp <= 0 && (c.traits & (TR_UNDYING | TR_FAVOURITE))) secondLife(c, mh);
        if (c.hp > 0 && c.age > lifespan && rules.metamorphosis && deathMorph(c)) continue; // a natural death in the right place: reborn as something else (Repro.cpp)
        if (c.hp <= 0 || c.age > lifespan) {
            if (c.traits & TR_VOLATILE) explode(c);
            c.dead = true;
            continue;
        }
        if ((c.traits & TR_STEP_MASK) || (c.sub && (genes & (GN_COLDRES | GN_SCAVENGE | GN_POLLEN)))) traitStep(c, mh);
        if (c.st[ST_SLEEP] || c.st[ST_STUN] || c.st[ST_FROZEN] || c.st[ST_SURPRISED] || rooted(c)) continue; // asleep, stunned, frozen or rooted: nothing happens
        if (c.kind == K_CRABZILLA && ((tick + c.id) & 15) == 0) { // it tramples whatever it stands on and the tiles beside it
            for (int oy = -1; oy <= 1; ++oy)
                for (int ox = -1; ox <= 1; ++ox)
                    if (in(int(c.x) + ox, int(c.y) + oy) && bld[idx(int(c.x) + ox, int(c.y) + oy)] && rng.chance(0.35f)) {
                        const int bi = idx(int(c.x) + ox, int(c.y) + oy);
                        if (bld[bi] != B_RUIN && bld[bi] != B_MONOLITH) bld[bi] = bld[bi] == B_FARM ? B_NONE : B_RUIN; // a monster ignores Gaia's covenant
                    }
        }
        if (c.kind == K_NECROMANCER && ((tick + c.id) & 63) == 0 && !graves.empty()) { // it raises the nearest grave within reach
            size_t best = graves.size();
            float bd = 14.f * 14.f;
            for (size_t gi = 0; gi < graves.size(); ++gi) {
                const float d = (graves[gi].x - c.x) * (graves[gi].x - c.x) + (graves[gi].y - c.y) * (graves[gi].y - c.y);
                if (d < bd) bd = d, best = gi;
            }
            if (best < graves.size()) {
                Creature z{};
                z.id = nextId++, z.kind = K_UNDEAD, z.hp = kinds[K_UNDEAD].maxHp, z.food = 0.7f, z.dip = 30;
                z.x = z.tx = graves[best].x, z.y = z.ty = graves[best].y;
                born_.push_back(z);
                addFx(FX_DUST, z.x, z.y, 1.5f);
                graves.erase(graves.begin() + long(best));
                if (rng.chance(0.2f)) addLog("A necromancer raised the dead", c.x, c.y);
            }
        }
        if (c.kind == K_EVILMAGE && ((tick + c.id) & 15) == 0) { // fireballs
            Creature* tgt = nullptr;
            float bd = 64.f;
            forNear(c.x, c.y, 8.f, [&](Creature& o) {
                const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
                if (!o.dead && isFolk(o.kind) && d < bd) bd = d, tgt = &o;
            });
            if (tgt) tgt->hp -= 12.f, tgt->st[ST_BURN] = std::max<uint16_t>(tgt->st[ST_BURN], 150), addFx(FX_BLAST, tgt->x, tgt->y, 1.f);
        }
        if ((c.kind == K_WHITEMAGE || c.kind == K_PLAGUEDOCTOR) && ((tick + c.id) & 31) == 0) // healing hands: everyone near is mended, and the plague doctor cures sickness
            forNear(c.x, c.y, 6.f, [&](Creature& o) {
                if (o.dead) return;
                if (o.hp < maxHp(o)) o.hp = std::min(maxHp(o), o.hp + (c.kind == K_WHITEMAGE ? 6.f : 2.f));
                if (c.kind == K_PLAGUEDOCTOR) o.sick = 0;
            });
        if (c.kind == K_SNOWMAN && ((tick + c.id) & 7) == 0 && in(int(c.x), int(c.y))) { // away from the cold it melts
            const Tile st = Tile(tile[idx(int(c.x), int(c.y))]);
            if (st != T_TUNDRA && st != T_SNOW && !rules.foreverCold) c.hp -= 0.6f;
        }
        if (c.kind == K_BEE && ((tick + c.id) & 31) == 0 && in(int(c.x), int(c.y))) { // pollinating: whatever grows under a bee grows faster
            const int bi = idx(int(c.x), int(c.y));
            if (tile[bi] == T_GRASS || tile[bi] == T_FOREST) veg[bi] = uint8_t(std::min(255, veg[bi] + 40));
        }
        if (c.kind == K_UFO && ((tick + c.id) & 31) == 0) { // abduction: the nearest person within reach is set down somewhere else entirely
            Creature* victim = nullptr;
            float bd = 36.f;
            forNear(c.x, c.y, 6.f, [&](Creature& o) {
                const float d = (o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y);
                if (!o.dead && isFolk(o.kind) && d < bd) bd = d, victim = &o;
            });
            if (victim)
                for (int tries = 0; tries < 30; ++tries) {
                    const float nx = rng.range(2.f, float(W) - 2.f), ny = rng.range(2.f, float(H) - 2.f);
                    if (std::hypot(nx - victim->x, ny - victim->y) < 40.f || !passable(kinds[victim->kind], nx, ny)) continue;
                    if (rng.chance(0.3f)) addLog(nameOf(*victim) + " was abducted by a UFO", victim->x, victim->y);
                    addFx(FX_SPARK, victim->x, victim->y, 2.f);
                    victim->x = victim->tx = nx, victim->y = victim->ty = ny, victim->follow = 0, victim->sail = false;
                    addFx(FX_SPARK, nx, ny, 2.f);
                    break;
                }
        }
        if (isBeast(c.kind)) beastStep(c);
        if (isMenagerie(c.kind)) menagerieStep(c);
        if (((tick + c.id) & 7) == 0) think(c);
        if (k.diet != D_NONE || ((tick + c.id) & 1)) move(c); // fish are background life: half the steps
    }
    for (auto& c : cr) {
        deaths[c.kind] += c.dead;
        if (c.dead && c.kind == K_UFO && c.hp <= 0) crashUfo(c.x, c.y); // shot down: it leaves a wreck to salvage
        if (c.dead && isMenagerie(c.kind)) menagerieDeath(c);
        if (c.dead) econKill(c);
        if (c.dead && isFolk(c.kind)) {
            if (c.job == J_SOLDIER && c.village && c.village < ex.vs.size() && ex.vs[c.village].lost < 65535) ++ex.vs[c.village].lost;
            graves.push_back({c.x, c.y, tick});
            mourn(c);
            if (biome[idx(std::clamp(int(c.x), 0, W - 1), std::clamp(int(c.y), 0, H - 1))] == 6 && ghosts.size() < 16 && rng.chance(0.5f)) ghosts.push_back({c.x, c.y}); // the corrupted land keeps its dead
            for (int slot = 0; slot < 2; ++slot) { // a great weapon or armour is kept for the next worthy owner
                const uint8_t item = slot ? c.armor : c.weapon, q = slot ? c.aq : c.wq;
                if (item && q >= Q_EPIC && c.village && heirlooms.size() < 80) heirlooms.push_back({c.village, item, q, uint8_t(slot), slot ? c.aseed : c.wseed});
            }
            gearOnDeath(c);
            const Kingdom* dk = kingdom(kingdomOf(c));
            if (c.relic || (dk && dk->king == c.id && (dk->customs & CU_STATUES))) // a hero's people (or a Statue Lovers' king's) raise a statue
                if (Village* hv = village(c.village); hv && !hv->planned && place(*hv, B_STATUE)) addLog("A statue of " + nameOf(c) + " was raised in " + hv->name, c.x, c.y);
        }
    }
    if (graves.size() > 600) graves.erase(graves.begin(), graves.begin() + 300);
    std::erase_if(cr, [](const Creature& c) { return c.dead; });
    cr.insert(cr.end(), born_.begin(), born_.end());
    born_.clear();
    std::fill(pop, pop + K_COUNT, 0);
    subCount.assign(subspecies.size(), 0);
    for (auto& c : cr) {
        ++pop[c.kind];
        if (c.sub && c.sub <= subCount.size()) ++subCount[c.sub - 1];
    }
    if (tick % YEAR == 0) // a strain nobody belongs to any more is forgotten, so the list (and the 200 cap) holds living strains
        for (int i = int(subspecies.size()) - 1; i >= 0; --i)
            if (size_t(i) < subCount.size() && subCount[size_t(i)] == 0) removeStrain(i);
    for (int k = 0; k < K_COUNT; ++k) seenKinds |= KMask(pop[k] > 0) << k;
    stepTiles();
    stepCiv();
    stepHazards();
    extrasStep();
    gearStep();
}

} // namespace dm
