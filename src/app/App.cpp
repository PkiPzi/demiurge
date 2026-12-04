#include <SDL3/SDL.h>
#include <epoxy/gl.h>

#include <algorithm>
#include <functional>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "sim/W4.hpp"
#include "app/BannerW1.hpp"
#include "app/BuildingUi.hpp"
#include "app/Icons.hpp"
#include "app/PeopleUi.hpp"
#include "app/UiGlyphs.hpp"
#include "app/Achievements.hpp"
#include "app/Scenarios.hpp"
#include "app/Tips.hpp"
#include "app/Audio.hpp"
#include "app/PixelBuildings.hpp"
#include "app/Fleet.hpp"
#include "app/TechUi.hpp"
#include "app/BattleUi.hpp"
#include "app/MapShader.hpp"
#include "app/Sprites.hpp"
#include "app/Anim.hpp"
#include "app/Options.hpp"
#include "app/HelpUi.hpp"
#include "app/LogCat.hpp"
#include "imgui.h"
#include "app/CultureUi.hpp"
#include "app/GeneUi.hpp"
#include "app/WorldUi.hpp"
#include "app/AdventureUi.hpp"
#include "app/TraitUi.hpp"
#include "app/GearUi.hpp"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include "sim/PowersW3.hpp"
#include "sim/World.hpp"
#include "app/PxDraw.hpp"

namespace dm {

enum ToolType { TL_INSPECT, TL_TERRAIN, TL_SPAWN, TL_POWER, TL_GRAB, TL_PAN };
struct Tool {
    ToolType type;
    int arg;
    const char* name;
    const char* icon; // powers only; terrain and creatures show a colour swatch
    const char* help;
};
// The Build tab's tools: one per building the gods can raise (Skyline.cpp placeables()); the tool's argument is PW_BUILD0 + the index.
static const std::vector<Tool>& buildTools() {
    static const std::vector<Tool> list = [] {
        std::vector<Tool> v;
        int k = 0;
        for (const Placeable& p : placeables()) v.push_back({TL_POWER, PW_BUILD0 + k++, p.name, ICON_CUBES, p.help});
        return v;
    }();
    return list;
}
static const Tool kInspect = {TL_INSPECT, 0, "Inspect", ICON_SEARCH, "Click a creature to see who it is. Drag anywhere to move the map. (Esc)"};
static const Tool kPan = {TL_PAN, 0, "Pan", ICON_ARROWS_H, "Drag the map with the left mouse button. Right-drag and WASD work with every tool."};
static const std::vector<Tool> kTabs[] = {
    {{TL_TERRAIN, T_DEEP, "Deep ocean", 0, "Too deep to cross. Fish live here."},
     {TL_TERRAIN, T_WATER, "Shallows", 0, "Land animals can wade through, slowly."},
     {TL_TERRAIN, T_SAND, "Sand", 0, "Barren beach. Nothing grows."},
     {TL_TERRAIN, T_GRASS, "Grassland", 0, "Food for grazers. Burns quickly."},
     {TL_TERRAIN, T_FOREST, "Forest", 0, "Spreads over lush grass. Burns fiercely."},
     {TL_TERRAIN, T_HILL, "Hills", 0, "Bare rock that can be walked on."},
     {TL_TERRAIN, T_MOUNTAIN, "Mountain", 0, "A wall. Nothing on foot gets past."},
     {TL_TERRAIN, T_SNOW, "Snow peak", 0, "Frozen heights."},
     {TL_TERRAIN, T_LAVA, "Lava", 0, "Kills, starts fires, cools into hills."},
     {TL_TERRAIN, T_TUNDRA, "Tundra", 0, "Cold, bare ground. Nothing grows."},
     {TL_TERRAIN, T_SWAMP, "Swamp", 0, "Wet lowland. Slow to cross."},
     {TL_TERRAIN, T_DESERT, "Desert", 0, "Hot sand. Nothing grows."},
     {TL_TERRAIN, T_GLOW, "Glowwood", 0, "Enchanted grove. Heals whoever walks in it, glows at night, creeps into forest."},
     {TL_TERRAIN, T_FUNGUS, "Mycelium", 0, "Fungal ground. Spreads slowly through the damp; hungrily once biomass overgrowth is on."},
     {TL_TERRAIN, T_WALL, "Great wall", ICON_CUBES, "A towering wall nothing can cross, not even the winged. Paint it to split the land; paint grass over it, or use Remove walls in the World tab, to open the way."},
     {TL_TERRAIN, T_BLIGHT, "Blight", 0, "Sickens who walks on it and spreads over living land. Rain and blessings wash it out."},
     {TL_POWER, P_RAISE, "Raise land", ICON_UP, "Lifts the ground a step at a time: sea to shore to hills to peaks."},
     {TL_POWER, P_LOWER, "Lower land", ICON_DOWN, "Sinks the ground a step at a time, down to deep ocean."},
     {TL_POWER, PW_ISLAND, "Island", ICON_GLOBE, "Raises a random island from the sea: beach, woods, hills and a peak. A bigger brush makes a bigger island."},
     {TL_POWER, PW_RANGE, "Mountain range", ICON_UP, "Draws a wandering ridge of peaks with hills along its flanks."},
     {TL_POWER, PW_RIVER, "River", ICON_TINT, "A river runs downhill from the click to the sea, or as far as it can."},
     {TL_POWER, PW_ROAD, "Road", ICON_ARROWS_H, "Lays dirt road under the brush. Walkers on it go 1.4 times as fast. Villages build their own between neighbours."},
     {TL_POWER, PW_PAVE, "Pave", ICON_CUBES, "Paves the road under the brush with stone: walkers go 1.85 times as fast."},
     {TL_POWER, P_SAVANNA, "Savanna seeds", ICON_LEAF, "A skin of dry golden savanna over the land under the brush; it creeps slowly outward. Terrain paint wipes it."},
     {TL_POWER, P_JUNGLE, "Jungle seeds", ICON_LEAF, "A skin of dense jungle: everything grows faster. Creeps slowly outward."},
     {TL_POWER, P_CRYSTAL, "Crystal seeds", ICON_LEAF, "Pale crystal ground that breeds ore deposits in the hills."},
     {TL_POWER, P_CANDY, "Candy seeds", ICON_LEAF, "Candy land: everyone on it grows a little happier. Evil in its sweetness."},
     {TL_POWER, P_PARADOX, "Paradox seeds", ICON_STAR, "Ground where time runs wild: creatures age a year now and then just by standing on it."},
     {TL_POWER, P_SINGULAR, "Singularity seeds", ICON_STAR, "A black swamp that teleports whoever steps in it to another singularity tile."},
     {TL_POWER, P_LEMON, "Lemon seeds", ICON_LEAF, "Bright lemon groves that heal and restore stamina."},
     {TL_POWER, P_ARCANE, "Arcane desert seeds", ICON_MAGIC, "Violet-flecked sand that restores mana fast."},
     {TL_POWER, P_INFERNAL, "Infernal seeds", ICON_FIRE, "Ground that lights its own fires but can never burn away. Creeps slowly outward. Terrain paint wipes it."},
     {TL_POWER, P_CORRUPT, "Corrupted seeds", ICON_SKULL, "Ground that curses and confuses whoever lingers; people who die on it rise as spectres."},
     {TL_POWER, P_PERMAFROST, "Permafrost seeds", ICON_STAR, "Ground that never thaws, whatever the season or the age; the people who live on it freeze."},
     {TL_POWER, P_GROWLAKE, "Grow lake", ICON_GLOBE, "Low land under the brush floods into a lake with a sandy rim."},
     {TL_POWER, P_HEALLAND, "Heal the land", ICON_LEAF, "Washes away creep, goo, spores, corruption and blight, greens the ground and heals whoever stands on it."},
     {TL_POWER, P_BUSH, "Fruit bush", ICON_LEAF, "Plants fruit bushes. Villages pick them for food, and the bushes seed themselves nearby."},
     {TL_POWER, P_GOLD, "Gold", ICON_STAR, "Scatters gold deposits on the land. Miners carry them home: richer villages forge finer kit."},
     {TL_POWER, P_SILVER, "Silver", ICON_STAR, "Scatters silver deposits. Mossborn prize it double."},
     {TL_POWER, P_MYTHRIL, "Mythril", ICON_STAR, "Scatters mythril deposits. Deepwrights prize it double."},
     {TL_POWER, P_ADAMANT, "Adamantine", ICON_STAR, "Scatters adamantine, the finest metal: six times gold, double for Cinderfolk."},
     {TL_POWER, P_MONOLITH, "Monolith", ICON_CUBE, "Raises a standing stone. With the monoliths law on it mutates and evolves creatures nearby."}},
    {{TL_SPAWN, K_RABBIT, "Rabbit", 0, "Small grazer. Breeds fast, eaten by everything."},
     {TL_SPAWN, K_DEER, "Deer", 0, "Large grazer. Flees from hunters."},
     {TL_SPAWN, K_WOLF, "Wolf", 0, "Hunts rabbits and deer."},
     {TL_SPAWN, K_BEAR, "Bear", 0, "Eats plants, fish and whatever it can catch."},
     {TL_SPAWN, K_FISH, "Fish", 0, "Lives in water. Place it on ocean or shallows."},
     {TL_SPAWN, K_DRAGON, "Dragon", 0, "Flies over anything, eats anyone, and sets fire to what it bites."},
     {TL_SPAWN, K_BOAR, "Boar", 0, "Forest forager. Good eating for wolves, bears and trolls."},
     {TL_SPAWN, K_UNDEAD, "Undead", 0, "Hunts people. Those it kills rise to join it."},
     {TL_SPAWN, K_SERPENT, "Sea serpent", 0, "Eats fish, and snatches people from boats and beaches. Place it on water."},
     {TL_SPAWN, K_TROLL, "Troll", 0, "A huge raider that hunts people, deer and boar."},
     {TL_SPAWN, K_FOX, "Fox", 0, "Quick little hunter of rabbits, frogs and snakes. Bushy tail, white tip."},
     {TL_SPAWN, K_FROG, "Frog", 0, "Hops about the swamps. Food for foxes and snakes."},
     {TL_SPAWN, K_SNAKE, "Snake", 0, "Slithers after rabbits and frogs. Come in many colours."},
     {TL_SPAWN, K_TURTLE, "Turtle", 0, "Slow, hardy grazer under a domed shell."},
     {TL_SPAWN, K_PENGUIN, "Penguin", 0, "Waddles across the cold ground in flocks."},
     {TL_SPAWN, K_CRAB, "Crab", 0, "Scuttles along beaches, claws up."},
     {TL_SPAWN, K_BUTTERFLY, "Butterfly", 0, "Harmless, flits over any ground. Every one has its own wings."},
     {TL_SPAWN, K_SHEEP, "Sheep", 0, "Woolly grazer. Farms draw flocks, and a village's flock adds to its stores; wolves and crocodiles hunt them."},
     {TL_SPAWN, K_CHICKEN, "Chicken", 0, "Pecks about farms and adds to the stores. Foxes and cats chase it."},
     {TL_SPAWN, K_CAT, "Cat", 0, "Small hunter of rabbits, frogs and chickens."},
     {TL_SPAWN, K_CROC, "Crocodile", 0, "Lurks in the swamps and takes frogs, turtles, deer, sheep and anyone who wades near."},
     {TL_SPAWN, K_RACCOON, "Raccoon", 0, "Masked forager that raids frogs, crabs and hen-houses."},
     {TL_SPAWN, K_SEAL, "Seal", 0, "Lazes on the cold tundra, slow and sleek. Wolves hunt it."},
     {TL_SPAWN, K_OSTRICH, "Ostrich", 0, "Fast plains runner. Gentle until cornered, then it kicks hard."},
     {TL_SPAWN, K_HYENA, "Hyena", 0, "Pack hunter of the grasslands: rabbits, deer, sheep and hens."},
     {TL_SPAWN, K_BEE, "Bee", 0, "Harmless. The land greens faster wherever it hovers."},
     {TL_SPAWN, K_UFO, "UFO", 0, "A flying saucer that snatches the nearest person and sets them down far away. Villagers shoot it on sight."},
     {TL_SPAWN, K_EVILMAGE, "Evil mage", 0, "Hurls fireballs at any person within sight. Villagers hunt it."},
     {TL_SPAWN, K_FIREEL, "Fire elemental", 0, "A free guardian of living flame: burns monsters, never hurts people. Summoning circles bind them to a realm."},
     {TL_SPAWN, K_STORMEL, "Storm elemental", 0, "A flying guardian that hurls chain lightning at monsters. Bound ones fight their realm's enemies."},
     {TL_SPAWN, K_SPECTRE, "Spectre", 0, "A spectral warrior that fades within two years. Realms raise whole hosts of them in a great ritual."},
     {TL_SPAWN, K_WHITEMAGE, "White mage", 0, "A wandering healer: everyone nearby, of any kind, is mended."},
     {TL_SPAWN, K_PLAGUEDOCTOR, "Plague doctor", 0, "Cures sickness in everyone near, and mends them a little."},
     {TL_SPAWN, K_NECROMANCER, "Necromancer", 0, "A lone sorcerer who raises the fallen from their graves to serve. Villagers hunt it."},
     {TL_SPAWN, K_SNOWMAN, "Snowman", 0, "Harmless and cheerful. Melts away if it wanders out of the cold lands."},
     {TL_SPAWN, K_CRABZILLA, "Crabzilla", 0, "A colossal crab. Slow, nearly unkillable, and it tramples buildings and swallows anyone in reach."},
     {TL_SPAWN, K_ANT, "Ant", 0, "Forages for its colony's mound, which grows into a great hill and breeds more ants. Frogs, raccoons and bears eat them."},
     {TL_SPAWN, K_ANTSOLDIER, "Ant soldier", 0, "Guards its mound: every soldier near it swarms anything that comes close, with a stinging bite."},
     {TL_SPAWN, K_BROODMASS, "Brood mass", 0, "A giant tumour that never moves. It turns the ground to mycelium, breeds mutants and, when old, buds new growths."},
     {TL_SPAWN, K_MUTANT, "Mutant", 0, "A hunting horror spawned by a brood mass. What it kills is often remade as another mutant."},
     {TL_SPAWN, K_ACIDBLOB, "Acid blob", 0, "A slow slime that dissolves the ground it crawls over, buildings included, and splits in two. Water dilutes it."},
     {TL_SPAWN, K_DRAGONEGG, "Dragon egg", 0, "Hatches into a drake after three years (half that on a nest), and the drake grows into a dragon."},
     {TL_SPAWN, K_DRAKE, "Drake", 0, "A young dragon that cannot fly yet. Hunts and burns what it bites; in six years it grows wings."},
     {TL_SPAWN, K_LEVIATHAN, "Leviathan", 0, "A colossal beast of the deep ocean. Sinks settlers' boats, drags docks under, and takes anyone on the beach. Place it on deep water."},
     {TL_SPAWN, K_APE, "Giant ape", 0, "A forest titan. Hunts big game and people, and pounds the ground to stun everything around it."},
     {TL_SPAWN, K_BANDITLORD, "Bandit lord", 0, "Camps near a settlement, shakes it down for food and gathers a gang of outlaws. Villagers fight them on sight."},
     {TL_SPAWN, K_GOLEM, "Golem", 0, "A stone guardian. Slow and nearly unkillable; smashes dragons, trolls, undead, serpents and wolves, and never harms people."},
     {TL_SPAWN, K_MIMIC, "Mimic", 0, "Passes for a treasure chest. Villagers do not hunt it until it springs on someone; its hoard spills when it dies."},
     {TL_SPAWN, K_DUNEWYRM, "Dune wyrm", 0, "A giant worm that burrows out of sight, tunnels under footsteps and erupts: stuns everyone near and turns grass to sand."},
     {TL_SPAWN, K_NIMBUS, "Cloud spirit", 0, "A drifting spirit that waters the driest land and puts out fires. Hurt, it throws lightning; three that meet become a thunderstorm."},
     {TL_SPAWN, K_LODESTONE, "Lodestone", 0, "A golem of ore that smashes monsters and devours ore deposits; each metal gives it a trait, and it shatters back into what it ate."},
     {TL_SPAWN, K_FROSTWYRM, "Frost wyrm", 0, "A winged beast of the cold. Its breath freezes prey solid and turns the ground to tundra; winter follows it."},
     {TL_SPAWN, K_ROOTWALKER, "Rootwalker", 0, "A walking tree that roots in wasteland and plants forest around it. Entangles woodcutters; fire is its ruin."},
     {TL_SPAWN, K_BLASTBEETLE, "Blast beetle", 0, "Charges anything that moves and detonates, setting off its kin. Breeds on grass and hills."},
     {TL_SPAWN, K_LEECH, "Mind leech", 0, "Rides a host and keeps it in a madness that attacks whoever is near. It breeds on its host; Cleanse or a soldier's blade frees it."},
     {TL_POWER, P_TAME, "Tame", ICON_HEART, "Wild animals under the brush turn gentle for good and drift to the nearest settlement."},
     {TL_POWER, P_HORDE, "Spawn horde", ICON_PAW, "A horde of the wild animal that suits the ground under the brush: wolves on the plain, penguins on the ice, crocodiles in the swamp."},
     {TL_POWER, P_EVOLVE, "Evolution", ICON_STAR, "Animals under the brush step up a form (rabbit to fox, ant to blast beetle, snake to dune wyrm...); the rest grow stronger."},
     {TL_POWER, P_EGGSTORM, "Egg storm", ICON_STAR, "A meteor shower of dragon eggs: each lands in a spark of fire and hatches into a drake, in time a dragon."},
     {TL_GRAB, 0, "Hand", ICON_MOVE, "Pick a creature up, carry it, and drop it anywhere. Anywhere."},
     {TL_POWER, P_ICETOWER, "Ice tower", ICON_STAR, "A cold spire that spawns snowmen and Cold Ones now and then."},
     {TL_POWER, P_FLAMETOWER, "Flame tower", ICON_FIRE, "A tower of living flame: fire elementals step out of it."},
     {TL_POWER, P_ANGLETOWER, "Angle tower", ICON_HEART, "A white spire: healers come out of it and mend everyone near."},
     {TL_POWER, P_BIOMASS, "Biomass", ICON_FLASK, "A growing mass of flesh that throws out mutants."},
     {TL_POWER, P_PUMPKIN, "Super pumpkin", ICON_GIFT, "A giant pumpkin that hatches swarms of little ones, which blast when they die."},
     {TL_POWER, P_HIVE, "Beehive", ICON_LEAF, "A hive of bees that pollinate the land around it."},
     {TL_POWER, P_DESIRE, "Desire tower", ICON_MAGIC, "Everyone who comes near is lured in and dazed."},
     {TL_POWER, P_GOLDBRAIN, "Golden brain", ICON_STAR, "Calls animals from far away."},
     {TL_POWER, P_CORRBRAIN, "Corrupted brain", ICON_SKULL, "Drives everyone near it mad."},
     {TL_POWER, P_CLONE, "Clone rain", ICON_COPY, "Everyone under the brush gets a twin with the same traits, skills and kit."}},
    {{TL_SPAWN, K_HUMAN, "Humans", 0, "Balanced farmers and builders. Drop a few on land and they found a village."},
     {TL_SPAWN, K_MOSSBORN, "Mossborn", 0, "Long-lived and peaceful. They never clear the forest."},
     {TL_SPAWN, K_CINDERFOLK, "Cinderfolk", 0, "Short-lived, quick to breed, quick to start wars."},
     {TL_SPAWN, K_DEEPWRIGHT, "Deepwrights", 0, "Tough hill dwellers. Slow, hard to kill."},
     {TL_SPAWN, K_DAWNKIN, "Dawnkin", 0, "Gentle, long-lived healers. Anyone near their hall mends, plague included."},
     {TL_SPAWN, K_TIDECALLER, "Tidecallers", 0, "Shore dwellers on stilts. Docks sooner and each brings triple the fish."},
     {TL_SPAWN, K_FROSTBORN, "Frostborn", 0, "Hardy northerners in fur hoods. Their food stores swell through the winter."},
     {TL_SPAWN, K_SANDSTRIDER, "Sandstriders", 0, "Desert nomads in turbans. Their caravans carry twice the goods."},
     {TL_SPAWN, K_ELF, "Elves", 0, "Graceful, long-lived archers of the woods. Gifted at sorcery; their towers shoot half again as hard."},
     {TL_SPAWN, K_DWARF, "Dwarves", 0, "Bearded miners and smiths of the hills. Their mines yield double and they prize mythril and adamantine."},
     {TL_SPAWN, K_ORC, "Orcs", 0, "Green-skinned warbands. Breed fast, hit hard, start wars, and do not live long."},
     {TL_SPAWN, K_MAGI, "Magi", 0, "A people of sorcerers in pointed hats. Their realms start with the first arcane arts and raise sorcerers in numbers."},
     {TL_SPAWN, K_PONDKIN, "Pondkin", 0, "Frogs who woke to a mind. Swamp dwellers who breed fast; their larders fill faster, most of all in storms."},
     {TL_SPAWN, K_WHISKERKIN, "Whiskerkin", 0, "Cats who woke to a mind. Swift and sharp-eyed, they see far and hit first."},
     {TL_SPAWN, K_PLUMEFOLK, "Plumefolk", 0, "Fowl who woke to a mind. They lay clutches and breed very fast, and live short, busy lives."}},
    {{TL_POWER, P_CROWN, "Crown", ICON_TROPHY, "The nearest adult under the brush becomes ruler of their realm."},
     {TL_POWER, P_UPRISING, "Uprising", ICON_BULLSEYE, "Inspiration: click a village that is not its realm's only one and it breaks away as a new realm, at war with its old one."},
     {TL_POWER, P_SOWPLOT, "Sow plot", ICON_SITEMAP, "The village under the brush's best mind or fighter starts a scheme at once (Plots window): brush size 0 rebellion, 1 new culture, 2 cultural divide, 3 new language, 4 new book, then it repeats."},
     {TL_POWER, P_RAISEBANNER, "Raise banner", ICON_FLAG, "Raises the realm's banner over the village under the brush: its people are rallied (a lighter mood, more loyalty), and any plot there collapses."},
     {TL_POWER, P_PROPHET, "Prophet", ICON_STAR, "A prophet rises in the village under the brush and founds a new faith (a schism of its old one); neighbours of the old faith follow."},
     {TL_POWER, P_FESTIVAL, "Festival", ICON_GIFT, "The villages under the brush hold their culture's festival now: a feast, games or lanterns, and merrier, more loyal people."},
     {TL_POWER, P_TOME, "Tome", ICON_LIST, "A rare book falls from the heavens into the nearest library: a topic of knowledge and a burst of learning."},
     {TL_POWER, P_BABEL, "Babel", ICON_RANDOM, "Confounds the tongue of the village under the brush and its neighbours: they become a new culture with a new language."},
     {TL_POWER, PW_CUPID, "Cupid", ICON_HEART, "Adults under the brush of the same village pair off. Couples have the children, and are seen together."},
     {TL_POWER, PW_WALLS, "Raise walls", ICON_CUBES, "The village under the brush raises its whole ring of stone walls and four gates at once. Gates shut when enemies come near."},
     {TL_POWER, P_MINT, "Mint", ICON_STAR, "Villages near the brush find their treasuries filled with coin."},
     {TL_POWER, P_THIEVES, "Thieves", ICON_SKULL, "Everyone under the brush robs their own village's stores and turns suspicious: they run from soldiers."},
     {TL_POWER, PW_FAMINE, "Famine", ICON_WARNING, "Empties the stores of the villages under the brush. The hungry sicken and flee as refugees."},
     {TL_POWER, P_SEALPACT, "Seal pact", ICON_HEART, "The realm under the brush swears an alliance with its nearest neighbour. Pacts deepen with the years."},
     {TL_POWER, P_HARMONY, "Harmony", ICON_CHECK, "Click a realm: it makes peace with everyone."},
     {TL_POWER, P_UNITY, "Unity", ICON_HEART, "Every realm with a village near the brush swears an alliance with the others (three each at most), even ending wars between them."},
     {TL_POWER, P_FRIENDSHIP, "Friendship", ICON_HEART, "Makes the realm under the brush and its nearest neighbour friends: an alliance, even out of war."},
     {TL_POWER, P_SEVER, "Discord", ICON_FLAG, "Plant seeds of dispute: the realm under the brush breaks every alliance it has."},
     {TL_POWER, P_SPITE, "Spite", ICON_SKULL, "Poisons the realm under the brush against its nearest neighbour: they go to war."},
     {TL_POWER, P_DISCORD, "Whisper of war", ICON_FLAG, "Whisper into a realm's ear: it goes to war with its nearest neighbour, a war no peace talk can end."},
     {TL_POWER, Power(245), "Raise levy", ICON_FLAG, "Click a village: its realm calls its people to arms one step higher (volunteers, levy, total war) and every village may hire at once."},
     {TL_POWER, Power(246), "Send spy", ICON_EYE, "Click a village: its realm sends a spy to the nearest enemy village. The spy counts the host, may burn a granary, break a gate or kill, and is hanged if caught."},
     {TL_POWER, Power(248), "Land host", ICON_FLAG, "Click a village: it loads soldiers on a transport and sails them to the nearest enemy coast it can reach by boat."},
     {TL_POWER, Power(249), "Rally host", ICON_TROPHY, "Click a village: its realm's soldiers mend and take heart, and a broken host is whole again."},
     {TL_POWER, Power(247), "Call ceasefire", ICON_CHECK, "Click a village: its realm ends every war the gods did not force. Prisoners are ransomed or freed."},
     {TL_POWER, P_WHISPER_REALM, "Whisper realm", ICON_MAGIC, "Whispers a random trait (a custom: succession, town plan, warfare, learning, fate...) into the realm under the brush. Common ones are likelier; a full realm forgets one first."},
     {TL_POWER, P_WHISPER_CULTURE, "Whisper culture", ICON_MAGIC, "Whispers a random culture trait into the culture of the village under the brush."},
     {TL_POWER, P_WHISPER_CLAN, "Whisper clan", ICON_MAGIC, "Whispers a random clan trait into the family of the nearest person under the brush: warrior, merchant, scholar, healer, giant-blooded..."},
     {TL_POWER, P_WHISPER_FAITH, "Whisper faith", ICON_MAGIC, "Whispers a random blessing or doctrine into the faith of the village under the brush."}},
    {{TL_POWER, P_LIGHTNING, "Lightning", ICON_BOLT, "Kills what it hits and sets the ground alight."},
     {TL_POWER, P_FIRE, "Fire", ICON_FIRE, "Sets everything under the brush on fire."},
     {TL_POWER, P_RAIN, "Rain", ICON_TINT, "Puts out fire and makes plants grow."},
     {TL_POWER, P_STORM, "Storm cloud", ICON_LEAF, "A rain cloud that drifts for a couple of years, watering, dousing fires and throwing lightning."},
     {TL_POWER, P_SNOWCLOUD, "Snow cloud", ICON_SNOW, "A drifting cloud that turns the land under it to tundra, then snow, and puts out fires."},
     {TL_POWER, P_ACIDCLOUD, "Acid cloud", ICON_TINT, "A drifting cloud that rains acid: stinging, ground-eating droplets."},
     {TL_POWER, P_HELLCLOUD, "Hell cloud", ICON_FIRE, "A drifting cloud that rains fire onto the land beneath."},
     {TL_POWER, P_LIFECLOUD, "Life cloud", ICON_HEART, "A drifting cloud that heals, greens the ground and scatters new animals."},
     {TL_POWER, P_RAGECLOUD, "Rage cloud", ICON_FIRE, "A drifting cloud that whips everyone beneath into a rage."},
     {TL_POWER, P_MAGICCLOUD, "Magic cloud", ICON_MAGIC, "A drifting cloud that enchants everyone beneath and sprouts glowwood."},
     {TL_POWER, P_ASHCLOUD, "Ash cloud", ICON_FIRE, "A drifting cloud of ash: the green land greys and the living cough."},
     {TL_POWER, P_LAVACLOUD, "Lava cloud", ICON_FIRE, "A drifting cloud that rains lava. Doom."},
     {TL_POWER, P_GEYSER, "Geyser", ICON_TINT, "A vent that spouts water for a few years: douses fires and mends whoever stands near."},
     {TL_POWER, P_ACIDGEYSER, "Acid geyser", ICON_TINT, "A vent that spews acid: poisons the living and strips the ground bare."},
     {TL_POWER, P_BLESS, "Blessing", ICON_HEART, "Heals and feeds everyone, cures plague and madness, fills village stores."},
     {TL_POWER, P_RAISERUIN, "Raise ruin", ICON_CUBES, "Raises an ancient ruin or dungeon (temple, barrow, vault, wizard tower, cursed shrine) with guardians, a trap and treasure. A bigger brush makes a deadlier place. Heroes will post quests for it."},
     {TL_POWER, P_PLANTTREASURE, "Plant treasure", ICON_GIFT, "Hides treasure in the ruin under the brush: rare metal, a book, stores. A looted ruin is filled again; with none near, a new mound is buried."},
     {TL_POWER, P_WANDERHERO, "Summon wandering hero", ICON_STAR, "A legendary hero with a named relic and the best kit appears and joins the nearest village, ready to take quests."},
     {TL_POWER, P_CURSESITE, "Curse a site", ICON_SKULL, "Curses the ruin under the brush: deadlier, a new guardian, a curse trap, and a cursed relic inside. Blight creeps round it."},
     {TL_POWER, P_TELEPORT, "Teleport", ICON_ARROWS_H, "Everyone under the brush blinks to open ground 20 to 60 tiles away, keeping their home and kin (Banish sends them anywhere, homeless)."},
     {TL_POWER, P_SKELETONS, "Raise skeletons", ICON_SKULL, "Skeletons claw out of the ground under the brush and attack the living."},
     {TL_POWER, P_PLAGUE, "Plague", ICON_BUG, "Infects creatures. It spreads among their own sort; survivors become immune."},
     {TL_POWER, P_MADNESS, "Madness", ICON_MAGIC, "Victims attack whoever is nearest, friend or foe."},
     {TL_POWER, P_DROUGHT, "Drought", ICON_SUN, "Withers plants. Held long enough, grass turns to desert and forest to grass."},
     {TL_POWER, P_FROST, "Frost", ICON_SNOW, "Chills everything under the brush and turns the ground to tundra."},
     {TL_POWER, P_ACID, "Acid rain", ICON_FLASK, "Strips plants and farms bare and burns whoever stands in it."},
     {TL_POWER, P_SMITE, "Smite", ICON_TIMES, "Every creature under the brush dies."},
     {TL_POWER, PW_HOT, "Heat", ICON_SUN, "Pours heat into the ground: grass turns to desert, forest to grass, snow melts, shallows dry, and fires start. It fades over years. See the Temperature overlay."},
     {TL_POWER, PW_COLD, "Cold", ICON_SNOW, "Pours cold into the ground: grass and forest turn to tundra, tundra to snow. It fades over years."},
     {TL_POWER, PW_HEATWAVE, "Heat wave", ICON_SUN, "A season of scorching weather: crops wither, grass catches fire, the unsheltered suffer."},
     {TL_POWER, PW_COLDSNAP, "Cold snap", ICON_SNOW, "A bitter freeze: villages burn their wood, the unsheltered take cold, plants stop growing."},
     {TL_POWER, PW_STORMFRONT, "Storm front", ICON_BOLT, "Thunderclouds roll in for a season, watering the land and throwing lightning."},
     {TL_POWER, PW_AURORA, "Aurora", ICON_STAR, "Lights dance in the sky: everyone is merrier and the realms' scholars learn faster."},
     {TL_POWER, PW_COUGH, "Frostcough", ICON_BUG, "Infects people with Frostcough: it races through crowds in winter and seldom kills."},
     {TL_POWER, PW_FEVER, "Bogshake", ICON_BUG, "Infects creatures with marsh fever, which spreads fast in swamp and by water."},
     {TL_POWER, PW_POX, "Scarlet pox", ICON_BUG, "Infects creatures with the deadly Scarlet pox. Infirmaries cure it; survivors are immune for years."},
     {TL_POWER, PW_WASTING, "Hollow wasting", ICON_BUG, "A hunger sickness that does not spread."}},
    {{TL_POWER, P_METEOR, "Meteor", ICON_STAR, "Leaves a lava crater ringed by fire."},
     {TL_POWER, P_CRASH, "Crash site", ICON_ROCKET, "A UFO plunges to earth and leaves a wreck. Villages nearby salvage it for alien technology: plasma pistols, deflector vests, phase armour."},
     {TL_POWER, P_BOMB, "Bomb", ICON_BOMB, "Flattens buildings and scorches the ground."},
     {TL_POWER, P_QUAKE, "Earthquake", ICON_ARROWS_H, "Topples buildings over a wide area and opens a lava fissure."},
     {TL_POWER, P_VOLCANO, "Volcano", ICON_WARNING, "Raises a mountain that pours lava for a while."},
     {TL_POWER, P_FLOOD, "Flood", ICON_TINT, "The sea rises over low coast: beaches and lowland drown, houses wash away. Hills and peaks stay dry."},
     {TL_POWER, P_SHIPWRECK, "Shipwreck", ICON_TINT, "Sinks every boat under the brush and leaves floating wreckage. Ferries drown their settlers."},
     {TL_POWER, P_WHIRLPOOL, "Whirlpool", ICON_REFRESH, "A whirlpool opens in the sea for a minute: it drags boats in and crushes them at the eye."},
     {TL_POWER, P_TORNADO, "Tornado", ICON_REFRESH, "Wanders about, flinging creatures and tearing up forest and houses."},
     {TL_POWER, P_LOCUST, "Locusts", ICON_BUG, "A swarm that wanders for a year, stripping plants and crops. Famine follows."},
     {TL_POWER, PW_SHOWER, "Meteor shower", ICON_STAR, "A shower of meteors streaks across the sky and strikes the land below, one after another."},
     {TL_POWER, PW_TSUNAMI, "Tsunami", ICON_TINT, "Click the sea: a great wave runs toward the nearest village, wrecking everything low on the coast. High ground breaks it."},
     {TL_POWER, PW_ERUPT, "Eruption", ICON_WARNING, "A volcano that erupts for years: lava bombs, drifting ash clouds and ash that blackens the land."},
     {TL_POWER, P_GOO, "Grey goo", ICON_FLASK, "A spreading goo that eats buildings, plants and ground and hurts everything in it."},
     {TL_POWER, P_MUSH, "Mush spores", ICON_FLASK, "Spreading spores: whoever lingers has their soul harvested and rises as the undead."},
     {TL_POWER, P_TUMOR, "Tumor", ICON_SKULL, "A mound of flesh that breeds mutants and leaves creeping ground around it. The creep slows and gnaws at anyone not a monster, and stays if the Forever creep law is on."},
     {TL_POWER, P_WILDFIRE, "Wildfire", ICON_FIRE, "Dry fire catches across the brush and forest under a wide brush, far more than a spark does."},
     {TL_POWER, P_HURRICANE, "Hurricane", ICON_FLASK, "A great storm cloud with three twisters in it drifts over the land: rain, wind and ruin."},
     {TL_POWER, P_FREEZE, "Freeze", ICON_STAR, "Everyone under the brush is locked in a block of ice for a few seconds."},
     {TL_POWER, P_NAPALM, "Napalm", ICON_FIRE, "A sea of fire over a wide area: it burns for a long time."},
     {TL_POWER, P_ATOMIC, "Atomic bomb", ICON_BOMB, "A huge blast: the core melts to lava, the fireball turns to ash, fallout poisons the rest and the survivors fall sick."},
     {TL_POWER, P_ANTIMATTER, "Antimatter bomb", ICON_BOMB, "Annihilates the land under it: buildings, trees, ground, all gone into deep water."},
     {TL_POWER, P_TSAR, "Tsar bomb", ICON_BOMB, "The biggest bomb of all. Do not click near anything you want to keep."},
     {TL_POWER, P_INFINITY, "Infinity coin", ICON_STAR, "Half of all life in the world snaps away at once."},
     {TL_POWER, P_CRABBOMB, "Crab bomb", ICON_PAW, "Dozens of crabs rain down: it is rave time."},
     {TL_POWER, P_ZOMBIE, "Zombie infection", ICON_SKULL, "Everyone under the brush rises as the undead and goes hunting the living."}},
    {{TL_POWER, P_VERDANT, "Verdant surge", ICON_LEAF, "Bare ground greens over and grass grows into forest. Hold to keep it coming."},
     {TL_POWER, P_OASIS, "Oasis", ICON_TINT, "A spring wells up under the brush and green spreads around it, even in the desert."},
     {TL_POWER, P_ENCHANT, "Enchant", ICON_MAGIC, "Forest and grass turn to Glowwood that heals whoever walks in it."},
     {TL_POWER, P_CLEANSE, "Cleanse", ICON_HEART, "Cures plague and madness, washes out blight, and leaves everyone immune."},
     {TL_POWER, P_RESURRECT, "Resurrect", ICON_REFRESH, "The fallen under the brush (headstones) stand up again as their own people."},
     {TL_POWER, P_SHAPE, "Shapeshift", ICON_STAR, "Animals under the brush take a new form: rabbit, deer, wolf, bear or boar."},
     {TL_POWER, P_BANISH, "Banish", ICON_ARROWS_H, "Flings everyone under the brush to a random place in the world."},
     {TL_POWER, P_MUTATE, "Gene bomb", ICON_FLASK, "Two random traits, good or bad, land on everyone under the brush. Their children inherit them."},
     {TL_POWER, P_BOON, "Boon bomb", ICON_GIFT, "Two helpful traits land on everyone under the brush: rare ones are rare, but legends exist."},
     {TL_POWER, P_BANE, "Bane bomb", ICON_SKULL, "Two handicaps land on everyone under the brush: clumsy, jinxed, short-lived or worse."},
     {TL_POWER, P_GENE, "Mutate gene", ICON_RANDOM, "Strains under the brush gain a random gene (aquatic, hovering, venom gland, metamorphosis...). Stock animals found a new strain with one."},
     {TL_POWER, P_CLONESTRAIN, "Clone strain", ICON_COPY, "The creature nearest the brush founds a strain if it has none, and eight of its kin appear around it."},
     {TL_POWER, P_PURGE, "Purge strain", ICON_TRASH, "Everyone under the brush returns to the stock species: strain genes gone."},
     {TL_POWER, Power(230), "Hatch eggs", ICON_STAR, "Every egg under the brush hatches at once: dragon eggs into drakes, the eggs of hens, penguins, turtles, crocodiles and ostriches into their young."},
     {TL_POWER, Power(231), "Seed spores", ICON_LEAF, "Everything under the brush has just eaten. Spore-bearing brood masses send a spore far off that takes root."},
     {TL_POWER, Power(232), "Uplift", ICON_MAGIC, "Up to three wild animals under the brush gain a sage's mind and turn Pure (the monolith no longer touches them). Often they go to live in the nearest village. Half the time, a frog, cat or fowl wakes with its whole flock (six at most) and becomes a people of its own: Pondkin, Whiskerkin or Plumefolk."},
     {TL_POWER, Power(233), "Fertility", ICON_HEART, "Up to eight adults of the peoples under the brush are expecting; animals are ready to breed at once."},
     {TL_POWER, P_STASIS, "Stasis", ICON_CLOCK, "Freezes everyone under the brush for a hundred seconds: no hunger, no ageing, no blows."},
     {TL_POWER, P_WARD, "Ward", ICON_CROSSHAIRS, "A standing dome for two minutes: monsters are shoved out and singed, fires die, villagers heal."},
     {TL_POWER, P_CHARM, "Charm", ICON_HEART, "Monsters, wolves and bears under the brush turn Gentle: they stop fighting and hunting."},
     {TL_POWER, P_RUNESTORM, "Rune storm", ICON_MAGIC, "Graves a random rune (flame, frost, vampiric or ward) on the weapon and armour of everyone under the brush; monsters are scorched and cursed."},
     {TL_POWER, P_CIRCLE, "Summon circle", ICON_MAGIC, "Raises a ring of runes that binds an elemental or golem guardian. In a village it joins the realm and keeps summoning."},
     {TL_POWER, P_TIMEWARP, "Time warp", ICON_FORWARD, "A year passes under the brush: the young grow up, the old die, forests spread."},
     {TL_POWER, P_AEGIS, "Aegis", ICON_CROSSHAIRS, "A shield spell: everyone under the brush takes about a third of the damage for a minute."},
     {TL_POWER, P_FURY, "Fury", ICON_FIRE, "Whips everyone under the brush into a rage: twice the damage for forty seconds."},
     {TL_POWER, P_MUSE, "Muse", ICON_STAR, "Inspiration: a third faster, and happier, for a minute."},
     {TL_POWER, P_VENOM, "Venom", ICON_BUG, "Poisons everyone under the brush: steady damage for thirty seconds."},
     {TL_POWER, P_HEX, "Hex", ICON_SKULL, "A curse: slower, weaker, unhappy, and they stop healing."},
     {TL_POWER, P_DISPEL, "Dispel", ICON_TIMES, "Every blessing and boost under the brush (enchantment, shield, inspiration, rage, festive spirit) is stripped away."},
     {TL_POWER, P_DIVINE, "Divine light", ICON_STAR, "Burns away madness, plague, curses, flames, possession and the other afflictions, and closes wounds a little."},
     {TL_POWER, P_POKE, "Poke", ICON_BULLSEYE, "Poke whoever is under the brush: a little damage and a bad mood."},
     {TL_POWER, P_POSSESS, "Possess", ICON_SKULL, "One person is possessed: the village follows them, and in the end they are sacrificed."},
     {TL_POWER, Power(250), "Anoint", ICON_STAR, "Everyone under the brush gains a level: +4% health, +3% damage and +1% critical chance each (people top out at level 20, monsters at 10)."},
     {TL_POWER, P_GIFT, "Gift traits", ICON_GIFT, "Gives the traits picked below to everyone under the brush. Their children inherit them."},
     {TL_POWER, P_STRIP, "Strip traits", ICON_TRASH, "Takes the traits picked below away from everyone under the brush."},
     {TL_POWER, P_REFORGE, "Reforge", ICON_COG, "Everyone under the brush has their weapon and armour reforged: a new quality, fresh from the forge."},
     {TL_POWER, P_TRANSMUTE, "Transmutation", ICON_COG, "Reforges the weapon and armour of everyone under the brush five times over and keeps the best quality."},
     {TL_POWER, P_DIVINEREFORGE, "Divine reforge", ICON_STAR, "Reforges weapon and armour thirty times over, keeping the best, and lifts any curse on them."},
     {TL_POWER, P_LOOT, "Loot rain", ICON_GIFT, "Everyone under the brush finds a full kit (weapon, armour, helmet, boots, ring, amulet) of any doctrine, sometimes epic or even legendary."},
     {TL_POWER, GP_LOOTDROP, "Loot drop", ICON_GIFT, "Scatters piles of kit on the ground in every slot: helmets, boots, rings, amulets, weapons and armour. Anyone who can use a piece and would gain by it picks it up."},
     {TL_POWER, GP_RELICRAIN, "Relic rain", ICON_STAR, "A few epic and legendary pieces fall from the sky and lie where they land, each with a written history. Watch who finds them in the Armoury window."},
     {TL_POWER, GP_FULLKIT, "Full kit", ICON_TROPHY, "Every adult under the brush is dressed in all six slots, in the best their realm can make, of fine to epic quality."},
     {TL_POWER, P_LEGEND, "Forge legend", ICON_STAR, "Arms the nearest person with a legendary weapon and armour of the highest tier."}}
};
static const char* kTabNames[] = {ICON_GLOBE "  Terrain", ICON_PAW "  Creatures", ICON_USERS "  Peoples", ICON_FLAG "  Realms", ICON_BOLT "  Powers", ICON_BOMB "  Disasters", ICON_MAGIC "  Sorcery", ICON_FLASK "  Genes", ICON_COG "  World", ICON_CUBES "  Build"};
constexpr int TAB_PEOPLES = 2, TAB_REALMS = 3, TAB_GENES = 7, TAB_WORLD = 8, TAB_BUILD = 9; // tabs: 0 Terrain 1 Creatures 2 Peoples 3 Realms 4 Powers 5 Disasters 6 Sorcery 7 Genes 8 World 9 Build (--tab N)
constexpr int DAY = 450; // ticks; two days to the year
// Powers that keep working while the mouse is held; the rest fire once per click.
static bool heldPower(int p) {
    return p == P_FIRE || p == P_RAIN || p == P_BLESS || p == P_PLAGUE || p == P_MADNESS || p == P_SMITE || p == P_RAISE || p == P_LOWER ||
           p == P_ACID || p == P_GIFT || p == P_STRIP || p == P_DROUGHT || p == P_FROST || p == P_VERDANT || p == P_ENCHANT || p == P_CLEANSE ||
           p == PW_HOT || p == PW_COLD || p == PW_ROAD || p == PW_PAVE;
}

static const ImU32 kAccent = IM_COL32(236, 176, 72, 255);

struct App {
    SDL_Window* win = nullptr;
    SDL_GLContext gl = nullptr;
    Options opt;
    World w;
    GLuint prog = 0, vao = 0, texA = 0, texB = 0, texPal = 0, fbo = 0, mapTex = 0;
    int mapW = 512, mapH = 320;          // minimap picture, redrawn by the same shader every frame
    std::vector<uint32_t> bufA, bufB, pal; // world data packed for the shader
    float skyNight[3] = {1, 1, 1}, skyWinter = 0, skyAutumn = 0;
    void uploadWorld();
    void renderMap(int fw, int fh, float cx, float cy, float z, bool minimap);
    float scale = 1, camX = 0, camY = 0, zoom = 3; // zoom = screen pixels per tile
    ImFont* bold = nullptr;
    bool running = true, paused = false;
    int speed = 0, tab = 0, brush = 3;
    double acc = 0, tps = 0;
    Anim anim;                  // render-side creature animation and particles
    double animNow = 0;
    float frameDt = 0.016f;         // the animation clock: wall time, or a fixed 60 fps clock under --run
    uint32_t prevGrabbed = 0;
    void loadAnimSettings();
    void saveAnimSettings();
    Tool tool = kInspect;
    uint32_t selected = 0;
    uint16_t selectedVillage = 0;
    int selectedBuilding = -1;            // tile index of the building whose panel is open, -1 = none
    std::vector<int> bldMarks;            // buildings flashed after "find more" or a click in a village's building list
    double bldMarkUntil = 0;
    int bldMarkNext = 0;                  // which of them the camera visits next
    void locateBuildings(int bld, uint16_t village);
    ImVec2 lastTile{-1, -1};
    int spawnTimer = 0;
    int newSeed = 0, newSize = 1;
    std::string savePath, toast;
    double toastUntil = 0;
    bool showTree = false, wantTree = false; uint32_t treeId = 0;
    bool showPeople = false, showBestiary = false, showRoster = false, showPlots = false, showFleet = false, showFaiths = false, showTech = false, showBattles = false, watchWar = false;
    double watchUntil = 0; uint32_t watchId = 0;
    uint16_t techPick = 0;
    int faithTab = -1;
    bool showArmoury = false; ArmouryState armoury; // items, crafting and equipment (GearUi.cpp)
    bool showTraitEd = false, showStrainEd = false, wantStrainTraits = false;
    bool showAdv = false; // Quests and heroes window (AdventureUi.cpp)
    bool showTraits = false; TraitEditorState traitEd; uint16_t lastSelK = 0, lastSelV = 0; uint32_t lastSelC = 0; // Trait editor (TraitUi.cpp) and the selection it last followed
    int rosterRealm = 0;
    bool showRecords = false, spectate = false, wantShot = false, gliding = false;
    float glideX = 0, glideY = 0;
    double lastJump = 0;
    size_t seenLog = 0;
    int64_t seenLogTick = -1;
    char nameBuf[48] = "";
    uint16_t nameFor = 0;
    bool menu = false, inGame = false, wasPaused = false;
    bool inGameOrScript() const { return inGame || opt.screenshot.empty(); }
    int menuPage = 0; // 0 main, 1 new world, 2 load
    double menuClock = 0;
    void drawMenu();
    void drawAffairs();
    bool showAffairs = false;
    void drawLaws();
    bool showLaws = false;
    char lawFilter[48] = "";
    bool showHelp = false; // F1 (HelpUi.cpp)
    // Options that survive a restart (prefs.txt, see prefsText), and the save/autosave bookkeeping
    bool pauseWar = false, pauseFall = false, pauseDisaster = false; // "Pause on big events"
    unsigned chronMask = (1u << LC_COUNT) - 1;                          // which chronicle categories are shown
    int autosaveYears = 5;                                              // 0 = off
    int64_t autosaveAt = -1;                                            // year of the next autosave, -1 = not scheduled yet
    int autosaveNext = 0;                                               // which of the two rotating autosave files comes next
    int confirmSlot = -1;                                               // the slot this run last saved to or loaded from: overwriting it needs no question
    bool askOverwrite = false;
    size_t pauseSeen = 0; int64_t pauseSeenTick = -1; std::string pauseSeenText; // the newest chronicle line the pause check has looked at
    std::string prefsLast;
    double prefsCheck = 0;
    std::string prefsText() const;
    void loadPrefs();
    void savePrefs(bool force);
    bool scanPause();
    void writeInfo(const std::string& path) const;
    bool saveTo(const std::string& path);
    void requestSave(); // asks first when the slot already holds a different world
    void quickSave();
    void quickLoad();
    void autosave();
    void drawOverwrite();
    struct Snap { std::vector<uint8_t> tile, elev, veg; };
    std::vector<Snap> undo; // terrain before each of the last few strokes or powers
    void pushUndo() {
        undo.push_back({w.tile, w.elev, w.veg});
        if (undo.size() > 8) undo.erase(undo.begin());
    }
    void doUndo() {
        if (undo.empty()) return (void)(toast = "Nothing to undo", toastUntil = ImGui::GetTime() + 2);
        Snap& sn = undo.back();
        if (sn.tile.size() == w.tile.size()) w.tile = sn.tile, w.elev = sn.elev, w.veg = sn.veg;
        undo.pop_back();
        toast = "Undid the last change to the land", toastUntil = ImGui::GetTime() + 2;
    }
    double achCheck = 0; // medals (Achievements.cpp) are checked about once a second
    ScenParams scnParams; // the Scenarios page's choices
    void startScenario(int idx);
    void scenarioFlow();  // goals panel, summary screen and what its buttons do
    static const char* lockWhy(const Tool& t); // why a tool cannot be used (Progression mode, gods-only scenarios), or nullptr
    Audio audio;
    void playFx(const Fx& f);
    void drawRelations();
    float baseScale = 1, uiMul = 1; // uiMul: the player's interface size
    bool panelRealms = true, panelHistory = true, hideUi = false, showRelations = false;
    int overlay = 0; // 0 none, 1 elevation, 2 vegetation
    void setUiSize(float m) {
        uiMul = clampf(m, 0.7f, 1.8f), scale = baseScale * uiMul;
        applyStyleFn();
    }
    void applyStyleFn();
    void drawEvents();
    void drawSearch();
    struct EventToast { std::string text; const char* icon; ImU32 col; float x, y; double t0; };
    std::vector<EventToast> events; // the most recent things worth shouting about, newest last
    int64_t evTick = -1;
    std::string evText;
    bool searching = false, focusSearch = false;
    char searchBuf[48] = "";
    void seedDemo();
    void startGame();
    std::string slotPath(int s) const { return saveBase + (s ? "world" + std::to_string(s + 1) : std::string("world")) + ".dmg"; }
    bool follow = false, showRealms = true, dayNight = true, showStats = false, clouds = true, showChronicle = false;
    uint32_t grabbed = 0;
    uint16_t selectedKingdom = 0;
    int slot = 0;
    std::string saveBase;
    struct Fav { uint32_t id; std::string name; };
    std::vector<Fav> favs; // creatures the player is keeping an eye on
    void setSlot(int s) { slot = s, savePath = saveBase + (s ? "world" + std::to_string(s + 1) : std::string("world")) + ".dmg"; }
    CTraits giftMask = TR_STRONG;
    int geneKind = K_HUMAN;
    struct LiveFx { Fx f; double t0; };
    std::vector<LiveFx> fxs;
    std::vector<float> histPeople, histAnimals, histMonsters; // one sample a season, for the graph
    int64_t lastSample = -1;
    float night() const { // 0 = full day, 1 = deep night; skipped at high speed, where it would strobe
        if (!dayNight || (speed >= 2 && !paused)) return 0;
        float d = float(w.tick % DAY) / DAY;
        if (w.rules.ages && w.ex.worldAge == AG_DARK) return std::max(0.3f, smoothstep(0.40f, 0.52f, d) * (1.f - smoothstep(0.94f, 1.f, d))); // the Age of Dark: a dim day and a long night
        return smoothstep(0.58f, 0.70f, d) * (1.f - smoothstep(0.90f, 1.f, d));
    }
    void drawScenery(ImDrawList* dl, ImVec2 lo, ImVec2 hi, float time, const float* nt, float nightAmt);
    void drawFx(ImDrawList* dl);
    void worldChanged();
    void saveWorld() {
        const bool ok = saveTo(savePath);
        if (ok) confirmSlot = slot;
        toast = ok ? "Saved to slot " + std::to_string(slot + 1) + " (year " + std::to_string(w.tick / YEAR + 1) + ")" : "Could not save the world", toastUntil = ImGui::GetTime() + 3;
    }
    void loadedWorld(const std::string& path) { worldChanged(), scenarioLoad(path + ".scn"), medals().noteStat(SK_LOADS, 1); } // a saved world replaced this one: its scenario (if any) comes back
    void loadWorld(const std::string& path) {
        bool ok = w.load(path);
        if (ok) loadedWorld(path);
        toast = ok ? "World loaded" : "No saved world to load", toastUntil = ImGui::GetTime() + 3;
    }

    bool init(const Options& o);
    void newWorld(int ww, int hh, uint64_t seed);
    void newBlank(int ww, int hh, uint64_t seed, Tile ground);
    void fit();
    void frame(float dt);
    void input();
    void useTool(float tx, float ty, bool pressed);
    void drawWorld();
    void drawUi();
    bool toolButton(const Tool& t);
    float shake = 0.f; // screen shake from big blasts, in screen pixels; dies away by itself
    ImVec2 toScreen(float x, float y) const {
        ImVec2 d = ImGui::GetIO().DisplaySize;
        const float t = float(ImGui::GetTime()) * 60.f;
        return {d.x * 0.5f + (x - camX) * zoom + std::sin(t * 1.7f) * shake, d.y * 0.5f + (y - camY) * zoom + std::cos(t * 2.3f) * shake};
    }
    ImVec2 toTile(ImVec2 p) const {
        ImVec2 d = ImGui::GetIO().DisplaySize;
        return {camX + (p.x - d.x * 0.5f) / zoom, camY + (p.y - d.y * 0.5f) / zoom};
    }
};

static void applyStyle(float scale) {
    ImGuiStyle& s = ImGui::GetStyle();
    s = ImGuiStyle();
    s.WindowRounding = 0, s.FrameRounding = 0, s.GrabRounding = 0, s.PopupRounding = 0, s.TabRounding = 0, s.ScrollbarRounding = 0, s.ChildRounding = 0; // square, hard-edged panels
    s.WindowPadding = {12, 10}, s.FramePadding = {10, 6}, s.ItemSpacing = {8, 7};
    s.WindowBorderSize = 1, s.FrameBorderSize = 0;
    ImVec4* c = s.Colors;
    auto rgb = [](int r, int g, int b, float a = 1.f) { return ImVec4(r / 255.f, g / 255.f, b / 255.f, a); };
    c[ImGuiCol_WindowBg] = rgb(22, 26, 34, 0.94f);
    c[ImGuiCol_PopupBg] = rgb(22, 26, 34, 0.98f);
    c[ImGuiCol_Border] = rgb(70, 80, 100, 0.5f);
    c[ImGuiCol_Text] = rgb(232, 234, 240);
    c[ImGuiCol_TextDisabled] = rgb(140, 148, 164);
    c[ImGuiCol_FrameBg] = rgb(40, 46, 60);
    c[ImGuiCol_FrameBgHovered] = rgb(54, 62, 80);
    c[ImGuiCol_FrameBgActive] = rgb(66, 76, 98);
    c[ImGuiCol_Button] = rgb(44, 51, 66);
    c[ImGuiCol_ButtonHovered] = rgb(62, 72, 94);
    c[ImGuiCol_ButtonActive] = rgb(80, 92, 120);
    c[ImGuiCol_SliderGrab] = c[ImGuiCol_CheckMark] = rgb(236, 176, 72);
    c[ImGuiCol_SliderGrabActive] = rgb(250, 200, 100);
    c[ImGuiCol_Separator] = rgb(70, 80, 100, 0.5f);
    c[ImGuiCol_PlotHistogram] = rgb(110, 190, 110);
    s.ScaleAllSizes(scale);
}

void App::applyStyleFn() {
    applyStyle(scale);
    ImGui::GetStyle().FontScaleMain = uiMul;
}

bool App::init(const Options& o) {
    opt = o;
    if (!SDL_Init(SDL_INIT_VIDEO)) return std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()), false;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!opt.screenshot.empty()) flags |= SDL_WINDOW_HIDDEN;
    win = SDL_CreateWindow("Demiurge", opt.width, opt.height, flags);
    gl = win ? SDL_GL_CreateContext(win) : nullptr;
    if (!gl) return std::fprintf(stderr, "Window/OpenGL 3.3 failed: %s\n", SDL_GetError()), false;
    SDL_GL_MakeCurrent(win, gl);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // the layout is fixed, nothing to remember
    ImGui_ImplSDL3_InitForOpenGL(win, gl);
    ImGui_ImplOpenGL3_Init("#version 330");
    scale = baseScale = std::max(1.f, SDL_GetWindowDisplayScale(win) / std::max(0.5f, SDL_GetWindowPixelDensity(win)));
    std::string fonts = std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "./") + "assets/fonts/";
    loadUiGlyphs((std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "./") + "assets/sprites/").c_str()); // the ICON_* code points are pixel-art pictures (UiGlyphs.cpp)
    auto load = [&](const char* file) {
        ImFont* f = io.Fonts->AddFontFromFileTTF((fonts + file).c_str(), 17.f * scale);
        ImFontConfig cfg;
        uiGlyphFontConfig(cfg);
        io.Fonts->AddFont(&cfg);
        return f;
    };
    if (!load("NotoSans-Regular.ttf")) io.Fonts->AddFontDefault();
    bold = load("NotoSans-SemiBold.ttf");
    applyStyle(scale);
    if (opt.screenshot.empty() && !getenv("DM_NOSOUND")) audio.init();
    {
        const Uint64 t0 = SDL_GetTicksNS();
        SpriteAtlas::instance().bake();
        SceneAtlas::instance().bake();
        PixelBuildings::instance().load();
        if (getenv("DM_TIMING")) std::fprintf(stderr, "sprite atlas baked in %.0f ms\n", double(SDL_GetTicksNS() - t0) / 1e6);
    }

    auto compile = [](GLenum type, const char* src) {
        GLuint sh = glCreateShader(type);
        glShaderSource(sh, 1, &src, nullptr);
        glCompileShader(sh);
        GLint ok = 0;
        glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        char msg[2048] = "";
        if (!ok) glGetShaderInfoLog(sh, sizeof msg, nullptr, msg), std::fprintf(stderr, "map shader: %s\n", msg);
        return sh;
    };
    prog = glCreateProgram();
    glAttachShader(prog, compile(GL_VERTEX_SHADER, kMapVert));
    glAttachShader(prog, compile(GL_FRAGMENT_SHADER, kMapFrag));
    glLinkProgram(prog);
    GLint linked = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &linked);
    if (!linked) return std::fprintf(stderr, "map shader failed to link\n"), false;
    glGenVertexArrays(1, &vao);
    GLuint t[4];
    glGenTextures(4, t);
    texA = t[0], texB = t[1], texPal = t[2], mapTex = t[3];
    glGenFramebuffers(1, &fbo);
    pal.assign(256 * 256, 0);
    if (char* pref = SDL_GetPrefPath("demiurge", "demiurge")) saveBase = pref, SDL_free(pref);
    medals().load(saveBase), scenarioInit(saveBase), tipsInit(saveBase, opt.tips, opt.screenshot.empty()); // pictures never show the tips unless asked (--tips N)
    setSlot(0);
    newWorld(opt.worldW, opt.worldH, opt.seed);
    if (!opt.load.empty()) loadWorld(opt.load);
    if (!opt.scenario.empty()) {
        if (const int sc = opt.scenario == "daily" ? scenarioCount() : scenarioFind(opt.scenario); sc >= 0) startScenario(sc);
        else std::fprintf(stderr, "unknown scenario: %s\n", opt.scenario.c_str());
    }
    runScript(w, opt.script);
    for (int i = 0; i < opt.warmup; ++i) w.step(), scenarioTick(w);
    if (opt.dropScript)
        for (const Creature& c : w.cr) anim.drop(c.id, true); // --drop: the script's creatures fall from the sky
    w.fx.clear(); // nothing to animate from before the window opened
    loadAnimSettings();
    if (opt.noAnim) anim.on = false;
    if (opt.tab >= 0) tab = std::min(opt.tab, TAB_BUILD);
    if (opt.realm) selectedKingdom = uint16_t(opt.realm);
    menu = opt.menu == 1 || (opt.menu == -1 && opt.screenshot.empty() && opt.load.empty() && opt.script.empty() && opt.warmup == 0 && opt.tab < 0 && !opt.seedSet);
    showRelations = opt.relations, overlay = opt.overlay, hideUi = opt.hideUi, medals().open = opt.achievements, showLaws = opt.laws;
    if (opt.search) searching = focusSearch = true, std::snprintf(searchBuf, sizeof searchBuf, "fi");
    if (menu) seedDemo(), menuPage = opt.tab >= 0 ? std::min(opt.tab, 3) : 0;
    showArmoury = opt.wins.find("armoury") != std::string::npos, wantTree = opt.tree, showBestiary = opt.bestiary, showRoster = opt.roster, showPeople = opt.wins.find("people") != std::string::npos, showHelp = opt.wins.find("help") != std::string::npos, showPlots = opt.plots, showFleet = opt.fleet, showTech = opt.wins.find("tech") != std::string::npos, showBattles = opt.wins.find("battles") != std::string::npos, watchWar = opt.wins.find("watch") != std::string::npos, showFaiths = opt.faiths, (worldUiOpen(opt.wins), false), showAdv = advUiOpen(opt.wins), faithTab = opt.faiths ? opt.faithTab : -1, showTraits = opt.traits, traitEd.want = opt.traits ? opt.traitTab : -1;
    showTraitEd = opt.ctEd, showStrainEd = opt.strainEd;
    loadPrefs();
    if (opt.inspect) {
        if (opt.inspectBuilding) { // --inspect-building: the building on (or nearest) the --at tile
            int best = -1;
            float bd = 1e9f;
            for (size_t i = 0; i < w.bld.size(); ++i)
                if (w.bld[i]) if (const float d = std::hypot(float(int(i) % w.W) - opt.atX, float(int(i) / w.W) - opt.atY); d < bd) bd = d, best = int(i);
            if (best >= 0) selectedBuilding = best, selectedVillage = w.own[size_t(best)];
        } else if (Creature* c = w.nearest(opt.atX, opt.atY, 40)) selected = c->id;
    }
    return true;
}

// The menu's backdrop is a live world: a few peoples dropped on the land and left to get on with it.
void App::seedDemo() {
    for (int kind = K_HUMAN; kind < K_COUNT; ++kind)
        for (int cluster = 0, placed = 0; cluster < 300 && placed < 3; ++cluster)
            if (w.spawn(Kind(kind), float(w.rng.below(w.W)), float(w.rng.below(w.H)))) {
                for (int i = 0; i < 5; ++i) w.spawn(Kind(kind), w.cr.back().x + w.rng.range(-2.f, 2.f), w.cr.back().y + w.rng.range(-2.f, 2.f));
                ++placed;
            }
    for (int i = 0; i < 2500; ++i) w.step();
    w.fx.clear();
}

void App::startGame() {
    fit();
    menu = false, inGame = true, paused = false, speed = 0, menuPage = 0;
    toast = "Pick a tab below and shape your world. Inspect shows who lives in it.", toastUntil = ImGui::GetTime() + 6;
    tipsMaybeStart();
}

void App::newWorld(int ww, int hh, uint64_t seed) {
    if (opt.shape >= 0) w.gen.shape = opt.shape;
    scenarioStop();
    medals().noteWorld(w.gen.shape);
    w.generate(ww, hh, seed, opt.wildlife);
    worldChanged();
}

// Fly to the nearest building of this kind in the village (the next one on each further click) and flash all of them for a few seconds.
void App::locateBuildings(int bld, uint16_t village) {
    std::vector<int> tiles = findBuildings(w, bld, village, camX, camY);
    if (tiles.empty()) return (void)(toast = "None of those left", toastUntil = ImGui::GetTime() + 2.5);
    const bool same = !bldMarks.empty() && std::equal(tiles.begin(), tiles.end(), bldMarks.begin(), bldMarks.end(), [&](int a, int b) { return a == b; }) && ImGui::GetTime() < bldMarkUntil;
    if (!same) bldMarkNext = 0;
    std::sort(tiles.begin(), tiles.end());
    bldMarks = tiles;
    bldMarkUntil = ImGui::GetTime() + 7.0;
    const int t = bldMarks[size_t(bldMarkNext++ % int(bldMarks.size()))];
    glideX = float(t % w.W) + 0.5f, glideY = float(t / w.W) + 0.5f, gliding = true, follow = false;
    selectedBuilding = t;
    toast = std::to_string(bldMarks.size()) + " found: " + buildingTypeName(uint8_t(bld)) + (bldMarks.size() > 1 ? " (click again for the next)" : ""), toastUntil = ImGui::GetTime() + 3;
}

void App::newBlank(int ww, int hh, uint64_t seed, Tile ground) {
    scenarioStop();
    w.generateBlank(ww, hh, seed, ground);
    worldChanged();
}

// A scenario (or today's world): the world is built, its peoples placed and its goals set; then it plays like any other world.
void App::startScenario(int idx) {
    const bool daily = idx >= scenarioCount();
    const uint64_t seed = daily ? dailySeed(dailyKey()) : scnParams.seed > 0 ? uint64_t(scnParams.seed) : uint64_t(opt.seedSet ? opt.seed : SDL_GetTicksNS() % 1000000 + 1);
    scenarioStart(w, idx, seed, scnParams);
    medals().noteWorld(-1);
    worldChanged();
    tool = kInspect;
    startGame();
}

// Every frame: the Goals panel, the end-of-scenario screen and what its buttons do.
void App::scenarioFlow() {
    ScenRun& sr = scenarioRun();
    if (!sr.active) return;
    if (sr.ended && sr.summary && !paused) paused = true;
    if (!hideUi) drawGoals(w, scale);
    const ScenAction a = drawSummary(w, scale);
    if (a.keep) sr.keepPlaying = true, sr.summary = false, paused = false;
    else if (a.retry) scnParams.seed = int(sr.seed), startScenario(sr.def >= scenarioCount() ? scenarioCount() : sr.def);
    else if (a.scenarios || a.menu) menu = true, menuPage = a.scenarios ? 3 : 0, wasPaused = true, paused = true, sr.summary = false;
}

const char* App::lockWhy(const Tool& t) {
    const int ty = t.type == TL_TERRAIN ? 1 : t.type == TL_SPAWN ? 2 : t.type == TL_POWER ? 3 : 0;
    if (!ty) return nullptr;
    if (const char* r = scenarioBlocks(ty, t.arg)) return r;
    return medals().lockReason(ty, t.arg, t.name);
}

// The world was replaced (new or loaded): size the map texture to it and reset the view.
void App::loadAnimSettings() {
    if (!opt.screenshot.empty()) return; // pictures always show the defaults
    std::ifstream in(saveBase + "anim.txt");
    int on = 1, q = 2;
    if (in >> on >> q) anim.on = on != 0, anim.quality = std::clamp(q, 0, 2);
}
void App::saveAnimSettings() {
    std::ofstream out(saveBase + "anim.txt");
    out << int(anim.on) << " " << anim.quality << "\n";
}

// ---- preferences (prefs.txt: "key value" lines): the interface size, last tab, which windows were open, and the options below ----------------
std::string App::prefsText() const {
    std::string t;
    auto put = [&](const char* k, long v) { t += std::string(k) + " " + std::to_string(v) + "\n"; };
    put("ui", std::lround(uiMul * 100)), put("tab", tab), put("autosave", autosaveYears), put("pausewar", pauseWar), put("pausefall", pauseFall), put("pausedisaster", pauseDisaster), put("chron", chronMask);
    put("laws", showLaws), put("chronicle", showChronicle), put("stats", showStats), put("tech", showTech), put("battles", showBattles), put("fleet", showFleet), put("roster", showRoster), put("bestiary", showBestiary), put("people", showPeople);
    put("realms", panelRealms), put("history", panelHistory), put("mute", audio.muted), put("spectate", spectate);
    return t;
}
void App::loadPrefs() {
    if (!opt.screenshot.empty()) return; // pictures always show the defaults
    std::ifstream in(saveBase + "prefs.txt");
    std::string k;
    long v;
    while (in >> k >> v) {
        if (k == "ui") setUiSize(float(v) / 100.f);
        else if (k == "tab") tab = int(std::clamp<long>(v, 0, TAB_BUILD));
        else if (k == "autosave") autosaveYears = int(std::clamp<long>(v, 0, 100));
        else if (k == "pausewar") pauseWar = v != 0;
        else if (k == "pausefall") pauseFall = v != 0;
        else if (k == "pausedisaster") pauseDisaster = v != 0;
        else if (k == "chron") chronMask = unsigned(v) & ((1u << LC_COUNT) - 1);
        else if (k == "laws") showLaws = v != 0;
        else if (k == "chronicle") showChronicle = v != 0;
        else if (k == "stats") showStats = v != 0;
        else if (k == "tech") showTech = v != 0;
        else if (k == "battles") showBattles = v != 0;
        else if (k == "fleet") showFleet = v != 0;
        else if (k == "roster") showRoster = v != 0;
        else if (k == "bestiary") showBestiary = v != 0;
        else if (k == "people") showPeople = v != 0;
        else if (k == "realms") panelRealms = v != 0;
        else if (k == "history") panelHistory = v != 0;
        else if (k == "mute") audio.muted = v != 0;
        else if (k == "spectate") spectate = v != 0;
    }
    prefsLast = prefsText();
}
void App::savePrefs(bool force) {
    if (!opt.screenshot.empty() || saveBase.empty()) return;
    const std::string t = prefsText();
    if (!force && t == prefsLast) return;
    std::ofstream(saveBase + "prefs.txt") << t;
    prefsLast = t;
}

// ---- saving: slots, quick-save, autosave, with a small .info file beside each so the load list can say year and realms ------------------------
void App::writeInfo(const std::string& path) const {
    int realms = 0, people = 0;
    for (auto& k : w.kingdoms) realms += k.alive;
    for (int k = K_HUMAN; k < K_COUNT; ++k) people += w.pop[k];
    std::ofstream(path + ".info") << w.tick / YEAR + 1 << " " << realms << " " << people << " " << w.W << " " << w.H << "\n";
}
static std::string saveSummary(const std::string& path) {
    std::ifstream in(path + ".info");
    long year = 0, realms = 0, people = 0, ww = 0, hh = 0;
    if (!(in >> year >> realms >> people >> ww >> hh)) return {};
    return "year " + std::to_string(year) + ", " + std::to_string(realms) + (realms == 1 ? " realm, " : " realms, ") + std::to_string(people) + " people, " + std::to_string(ww) + "x" + std::to_string(hh);
}
bool App::saveTo(const std::string& path) {
    const bool ok = w.save(path);
    if (ok) writeThumb(w, path), scenarioSave(path + ".scn"), writeInfo(path), medals().noteStat(SK_SAVES, 1);
    return ok;
}
void App::requestSave() {
    std::error_code ec;
    if (confirmSlot != slot && std::filesystem::exists(savePath, ec)) askOverwrite = true; // the slot holds some other world: ask first
    else saveWorld();
}
void App::quickSave() {
    const bool ok = saveTo(saveBase + "quicksave.dmg");
    toast = ok ? "Quick-saved (year " + std::to_string(w.tick / YEAR + 1) + "). F9 loads it." : "Could not save the world", toastUntil = ImGui::GetTime() + 3;
}
void App::quickLoad() {
    const std::string path = saveBase + "quicksave.dmg";
    bool ok = w.load(path);
    if (ok) loadedWorld(path);
    toast = ok ? "Quick-save loaded" : "No quick-save yet (F5 makes one)", toastUntil = ImGui::GetTime() + 3;
}
void App::autosave() {
    const bool ok = saveTo(saveBase + "autosave" + std::to_string(autosaveNext + 1) + ".dmg");
    if (ok) autosaveNext ^= 1;
    toast = ok ? "Autosaved (year " + std::to_string(w.tick / YEAR + 1) + ")" : "Autosave failed", toastUntil = ImGui::GetTime() + 2;
}
void App::drawOverwrite() {
    if (askOverwrite) ImGui::OpenPopup("Overwrite save?"), askOverwrite = false;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.4f}, ImGuiCond_Always, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal("Overwrite save?", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) return;
    ImGui::Text("Slot %d already holds another world:", slot + 1);
    ImGui::TextDisabled("%s", saveSummary(savePath).empty() ? "(an older save)" : saveSummary(savePath).c_str());
    ImVec2 tsz;
    if (const ImTextureID tex = slotThumb(savePath, tsz)) ImGui::Image(tex, {tsz.x * 1.2f * scale, tsz.y * 1.2f * scale});
    ImGui::Text("Replace it with this world (year %lld)?", (long long)(w.tick / YEAR) + 1);
    if (ImGui::Button("Overwrite", {120 * scale, 0}) || ImGui::IsKeyPressed(ImGuiKey_Enter, false)) saveWorld(), ImGui::CloseCurrentPopup();
    ImGui::SameLine();
    if (ImGui::Button("Cancel", {120 * scale, 0}) || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

// Pause on big events: looks at the chronicle lines written since the last look. Returns true when it paused the game.
bool App::scanPause() {
    if (w.log.empty() || (w.log.size() == pauseSeen && w.log.back().tick == pauseSeenTick)) return false;
    bool hit = false;
    std::string why;
    for (size_t i = w.log.size(), n = 0; i > 0 && n < 16; --i, ++n) {
        const LogEntry& e = w.log[i - 1];
        if (e.tick == pauseSeenTick && e.text == pauseSeenText) break;
        if ((pauseWar && logIsWarDeclared(e.text)) || (pauseFall && logIsRealmFall(e.text)) || (pauseDisaster && logIsDisaster(e.text))) { if (!hit) why = e.text; hit = true; }
    }
    pauseSeen = w.log.size(), pauseSeenTick = w.log.back().tick, pauseSeenText = w.log.back().text;
    if (hit) paused = true, acc = 0, toast = "Paused: " + why, toastUntil = ImGui::GetTime() + 6;
    return hit;
}

void App::worldChanged() {
    autosaveAt = -1, pauseSeen = w.log.size(), pauseSeenTick = w.log.empty() ? -1 : w.log.back().tick, pauseSeenText = w.log.empty() ? std::string() : w.log.back().text;
    anim.reset();
    medals().newWorld(w);
    const int ww = w.W, hh = w.H;
    bufA.assign(size_t(ww) * hh, 0), bufB.assign(size_t(ww) * hh, 0);
    mapH = std::max(1, mapW * hh / ww);
    auto alloc = [](GLuint tex, int tw, int th, GLint filter) {
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    };
    alloc(texA, ww, hh, GL_NEAREST), alloc(texB, ww, hh, GL_NEAREST), alloc(texPal, 256, 256, GL_NEAREST), alloc(mapTex, mapW, mapH, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mapTex, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    selected = 0, selectedVillage = 0, selectedKingdom = 0, grabbed = 0, follow = false, favs.clear();
    undo.clear(), events.clear(), evTick = w.log.empty() ? -1 : w.log.back().tick, evText = w.log.empty() ? std::string() : w.log.back().text;
    histPeople.clear(), histAnimals.clear(), histMonsters.clear(), lastSample = -1, fxs.clear();
    newSeed = int(w.seed);
    fit();
}

// Hand the shader this frame's world: two bytes-per-field textures and the realm colour of every village.
void App::uploadWorld() {
    const size_t n = bufA.size();
    static std::vector<uint8_t> temp;
    static int tempFrame = 0, lastOverlay = -1;
    const bool fresh = lastOverlay != overlay; // switching overlays rebuilds the shared picture at once
    lastOverlay = overlay;
    if (overlay == 3 && (fresh || temp.size() != n || ++tempFrame % 20 == 0)) { const uint8_t* t = w.tempPicture(); temp.assign(t, t + n); } // temperature overlay: recomputed every 20 frames
    if (overlay == 4 && (fresh || temp.size() != n || ++tempFrame % 20 == 0)) { // borders overlay: 0 free land, 80 claimed, 140 the edge of a claim, 255 contested (a neighbour of another realm)
        temp.assign(n, 0);
        const auto realm = [&](int i) { return w.own[i] ? int(w.villages[w.own[i] - 1].kingdom) : 0; };
        for (int y = 0; y < w.H; ++y)
            for (int x = 0; x < w.W; ++x) {
                const int i = y * w.W + x, k = realm(i);
                if (!k) continue;
                uint8_t v = 80;
                for (int d = 0; d < 4; ++d) {
                    const int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);
                    if (!w.in(nx, ny)) continue;
                    const int k2 = realm(ny * w.W + nx);
                    if (k2 != k) v = std::max<uint8_t>(v, k2 ? 255 : 140);
                }
                temp[size_t(i)] = v;
            }
    }
    for (size_t i = 0; i < n; ++i) {
        bufA[i] = uint32_t(w.tile[i] | (w.biome[i] & 7) << 5) | uint32_t(w.elev[i]) << 8 | uint32_t((overlay == 3 || overlay == 4) && !temp.empty() ? temp[i] : w.veg[i]) << 16 | ((w.fire[i] ? 0x80u : 0u) | (w.biome[i] >> 3 & 1u)) << 24; // fire is the alpha's top bit, the biome's fourth bit its lowest
        bufB[i] = uint32_t(w.own[i]) | uint32_t(w.bld[i]) << 16 | (w.road[i] ? (w.road[i] == kRoadPaved ? 0xFF000000u : 0x80000000u) : 0u);
    }
    const size_t nv = std::min<size_t>(w.villages.size(), 65535);
    for (size_t i = 0; i < nv; ++i) {
        const Kingdom& k = w.kingdoms[w.villages[i].kingdom - 1];
        pal[i + 1] = 0xFF000000u | uint32_t(k.b) << 16 | uint32_t(k.g) << 8 | k.r;
    }
    glBindTexture(GL_TEXTURE_2D, texA);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w.W, w.H, GL_RGBA, GL_UNSIGNED_BYTE, bufA.data());
    glBindTexture(GL_TEXTURE_2D, texB);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w.W, w.H, GL_RGBA, GL_UNSIGNED_BYTE, bufB.data());
    glBindTexture(GL_TEXTURE_2D, texPal);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, int(nv / 256) + 1, GL_RGBA, GL_UNSIGNED_BYTE, pal.data());
}

// z = framebuffer pixels per tile, (cx, cy) = the tile at the centre of the picture.
void App::renderMap(int fw, int fh, float cx, float cy, float z, bool minimap) {
    glUseProgram(prog);
    const GLuint tex[3] = {texA, texB, texPal};
    static const char* names[3] = {"uA", "uB", "uPal"};
    for (int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, tex[i]);
        glUniform1i(glGetUniformLocation(prog, names[i]), i);
    }
    glActiveTexture(GL_TEXTURE0);
    auto u = [&](const char* name) { return glGetUniformLocation(prog, name); };
    glUniform2f(u("uSize"), float(w.W), float(w.H));
    glUniform2f(u("uCam"), cx, cy);
    glUniform2f(u("uScreen"), float(fw), float(fh));
    glUniform1f(u("uZoom"), z);
    glUniform1f(u("uTime"), float(animNow));
    glUniform1f(u("uAnim"), anim.on ? 1.f : 0.f);
    glUniform1f(u("uWinter"), skyWinter);
    glUniform1f(u("uAutumn"), skyAutumn);
    glUniform1f(u("uRealms"), showRealms ? 1.f : 0.f);
    glUniform1f(u("uClouds"), clouds && !minimap ? 1.f : 0.f);
    glUniform1f(u("uGrade"), minimap ? 0.f : 1.f);
    glUniform1i(u("uOverlay"), minimap ? 0 : overlay);
    if (minimap) glUniform3f(u("uNight"), 1, 1, 1); // the minimap stays readable at night
    else glUniform3fv(u("uNight"), 1, skyNight);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void App::fit() {
    int ww, wh;
    SDL_GetWindowSize(win, &ww, &wh);
    zoom = std::min(float(ww) / w.W, float(wh - 190 * scale) / w.H);
    camX = w.W * 0.5f, camY = w.H * 0.5f + 20 * scale / zoom;
    if (opt.zoom > 0) zoom = opt.zoom;
    if (opt.atX >= 0) camX = opt.atX, camY = opt.atY;
}

void App::useTool(float tx, float ty, bool pressed) {
    int x = int(std::floor(tx)), y = int(std::floor(ty));
    if (const char* lk = lockWhy(tool)) return (void)(toast = lk, toastUntil = ImGui::GetTime() + 4, tool = kInspect);
    if (pressed) medals().noteTool(tool.type == TL_TERRAIN ? 1 : tool.type == TL_SPAWN ? 2 : tool.type == TL_POWER ? 3 : 0, tool.arg);
    switch (tool.type) {
        case TL_INSPECT:
            if (pressed) {
                Creature* c = w.nearest(tx, ty, std::max(1.5f, 10.f / zoom));
                selected = c ? c->id : 0;
                selectedVillage = !c && w.in(x, y) ? w.own[w.idx(x, y)] : 0; // empty ground inside a village selects the village
                selectedBuilding = -1;
                if (!c && w.in(x, y)) { // a building: on the tile clicked, or (for the tall ones) standing just below it
                    auto tall = [](uint8_t b) { return b == B_FUSION || b == B_LEYOBELISK || b == B_ASTRALGATE || b == B_MOTHERSHIP || b == B_PALACE || b == B_SKYSCRAPER || b == B_LAUNCHPAD || b == B_WIZTOWER || b == B_LIGHTHOUSE || b == B_CATHEDRAL || b == B_PYLON || b == B_APARTMENT || b == B_SPIRE || b == B_TOWER || b == B_KEEP || b == B_WONDER || b == B_MONOLITH || b == B_RADAR || b == B_OBSERVATORY || b == B_FACTORY || b == B_HALL; };
                    for (int dy = 0; dy <= 3 && selectedBuilding < 0; ++dy)
                        if (w.in(x, y + dy) && w.bld[size_t(w.idx(x, y + dy))] && (dy == 0 || tall(w.bld[size_t(w.idx(x, y + dy))]))) {
                            selectedBuilding = w.idx(x, y + dy);
                            if (w.own[size_t(selectedBuilding)]) selectedVillage = w.own[size_t(selectedBuilding)];
                        }
                }
            }
            break;
        case TL_TERRAIN: {
            if (pressed) pushUndo();
            // Paint along the drag so a fast stroke leaves no gaps.
            ImVec2 from = pressed || lastTile.x < 0 ? ImVec2(tx, ty) : lastTile;
            float len = std::hypot(tx - from.x, ty - from.y);
            int n = std::max(1, int(len / std::max(1.f, brush * 0.5f)));
            const WorldTools& wt = worldTools();
            auto stamp = [&](int px, int py) { // one dab, and its mirror images
                auto dab = [&](int qx, int qy) { if (wt.fill) w.floodFill(qx, qy, Tile(tool.arg)); else w.paint(qx, qy, brush, Tile(tool.arg)); };
                dab(px, py);
                if (wt.mirrorX) dab(w.W - 1 - px, py);
                if (wt.mirrorY) dab(px, w.H - 1 - py);
                if (wt.mirrorX && wt.mirrorY) dab(w.W - 1 - px, w.H - 1 - py);
            };
            if (wt.fill) { if (pressed) stamp(x, y); break; }
            for (int i = 1; i <= n; ++i) stamp(int(from.x + (tx - from.x) * i / n), int(from.y + (ty - from.y) * i / n));
            break;
        }
        case TL_SPAWN:
            if (pressed || ++spawnTimer % 5 == 0) {
                float r = pressed ? 0.f : float(brush);
                if (Creature* sp = w.spawn(Kind(tool.arg), tx + w.rng.range(-r, r), ty + w.rng.range(-r, r))) {
                    anim.drop(sp->id, true);
                    if (w.rules.dropOfThought && isFolk(sp->kind)) w.addFx(FX_SPARK, sp->x, sp->y, 1.6f), sp->hp = w.maxHp(*sp); // floats down on a cloud of life
                }
            }
            break;
        case TL_PAN: break;
        case TL_GRAB: {
            if (pressed)
                if (Creature* c = w.nearest(tx, ty, std::max(1.5f, 12.f / zoom))) grabbed = c->id;
            for (Creature& c : w.cr)
                if (c.id == grabbed) c.x = c.tx = clampf(tx, 0, w.W - 0.01f), c.y = c.ty = clampf(ty, 0, w.H - 0.01f), c.follow = 0, anim.hold(c.id);
            break;
        }
        case TL_POWER:
            w.brushTraits = giftMask;
            if (pressed && tool.arg != P_LIGHTNING && tool.arg != P_SMITE && tool.arg != P_PLAGUE && tool.arg != P_MADNESS) pushUndo();
            if (pressed || heldPower(tool.arg)) w.power(Power(tool.arg), x, y, brush);
            break;
    }
    lastTile = {tx, ty};
}

void App::input() {
    ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureKeyboard) {
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z, false)) doUndo();
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) requestSave();
        if (ImGui::IsKeyPressed(ImGuiKey_F5, false)) quickSave();
        if (ImGui::IsKeyPressed(ImGuiKey_F9, false)) quickLoad();
        if (ImGui::IsKeyPressed(ImGuiKey_F1, false)) showHelp = !showHelp;
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_L, false)) loadWorld(savePath);
        if (ImGui::IsKeyPressed(ImGuiKey_Space)) paused = !paused;
        for (int i = 0; i < 5; ++i)
            if (ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_1 + i))) speed = i, paused = false;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket)) brush = std::max(0, brush - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_RightBracket)) brush = std::min(30, brush + 1);
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) tool = kInspect;
        if (ImGui::IsKeyPressed(ImGuiKey_F)) fit();
        if (ImGui::IsKeyPressed(ImGuiKey_F12)) wantShot = true;
        if (ImGui::IsKeyPressed(ImGuiKey_H, false) && !io.KeyCtrl) hideUi = !hideUi;
        if (ImGui::IsKeyPressed(ImGuiKey_L, false) && !io.KeyCtrl) showLaws = !showLaws;
        if (ImGui::IsKeyPressed(ImGuiKey_M, false) && !io.KeyCtrl) audio.muted = !audio.muted, toast = audio.muted ? "Sound off" : "Sound on", toastUntil = ImGui::GetTime() + 2;
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Equal)) setUiSize(uiMul + 0.1f);
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Minus)) setUiSize(uiMul - 0.1f);
        if ((io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_K, false)) || ImGui::IsKeyPressed(ImGuiKey_Slash, false)) searching = true, focusSearch = true, searchBuf[0] = 0;
        if (ImGui::IsKeyPressed(ImGuiKey_Tab)) tab = (tab + (io.KeyShift ? TAB_BUILD : 1)) % (TAB_BUILD + 1);
        float pan = 600.f * io.DeltaTime / zoom;
        for (ImGuiKey k : {ImGuiKey_A, ImGuiKey_D, ImGuiKey_W, ImGuiKey_S, ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_UpArrow, ImGuiKey_DownArrow})
            if (ImGui::IsKeyDown(k) && !io.KeyCtrl) follow = gliding = watchWar = false; // steering the camera yourself lets go of whoever it was following
        if (ImGui::IsKeyDown(ImGuiKey_A) || ImGui::IsKeyDown(ImGuiKey_LeftArrow)) camX -= pan;
        if (ImGui::IsKeyDown(ImGuiKey_D) || ImGui::IsKeyDown(ImGuiKey_RightArrow)) camX += pan;
        if (ImGui::IsKeyDown(ImGuiKey_W) || ImGui::IsKeyDown(ImGuiKey_UpArrow)) camY -= pan;
        if ((ImGui::IsKeyDown(ImGuiKey_S) && !io.KeyCtrl) || ImGui::IsKeyDown(ImGuiKey_DownArrow)) camY += pan;
    }
    if (watchWar && !menu) { // the war camera: glide to the biggest battle, zoom to fit it, and move on to the next when it ends or after a while
        const double nowT = ImGui::GetTime();
        const Battle* tgt = nullptr;
        for (const Battle& b : w.battles) if (b.id == watchId) tgt = &b;
        if (!tgt || nowT > watchUntil) {
            const Battle* nxt = nullptr;
            for (const Battle& b : w.battles) if (b.id != watchId && (!nxt || b.na + b.nb > nxt->na + nxt->nb)) nxt = &b; // the biggest other fight
            if (nxt) tgt = nxt, watchId = nxt->id;
            else if (!tgt && !w.battles.empty()) tgt = &w.battles[0], watchId = tgt->id;
            watchUntil = nowT + 14.0;
        }
        if (tgt) {
            const float R = std::sqrt(float(tgt->na + tgt->nb)) * 0.9f + 3.f;
            camX += (tgt->x - camX) * std::min(1.f, io.DeltaTime * 2.2f), camY += (tgt->y - camY) * std::min(1.f, io.DeltaTime * 2.2f);
            zoom += (clampf(io.DisplaySize.y * 0.28f / R, 8.f, 24.f) - zoom) * std::min(1.f, io.DeltaTime * 1.2f);
            follow = gliding = false;
        }
    }
    if (io.WantCaptureMouse) return;
    if (io.MouseWheel != 0) { // zoom around the cursor
        ImVec2 before = toTile(io.MousePos);
        zoom = clampf(zoom * std::pow(1.2f, io.MouseWheel), 1.f, 64.f), gliding = false;
        ImVec2 after = toTile(io.MousePos);
        camX += before.x - after.x, camY += before.y - after.y;
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0) || ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0))
        camX -= io.MouseDelta.x / zoom, camY -= io.MouseDelta.y / zoom, follow = gliding = false;
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) && grabbed) anim.release(grabbed), grabbed = 0;
    if (tool.type == TL_INSPECT || tool.type == TL_PAN) { // left-drag moves the map; a click that never moved selects
        static ImVec2 pressAt;
        static bool dragged = false;
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) pressAt = io.MousePos, dragged = false;
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            if (!dragged && std::hypot(io.MousePos.x - pressAt.x, io.MousePos.y - pressAt.y) > 5.f * scale) dragged = true;
            if (dragged) camX -= io.MouseDelta.x / zoom, camY -= io.MouseDelta.y / zoom, follow = gliding = false, ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        }
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !dragged && tool.type == TL_INSPECT) {
            const ImVec2 t = toTile(io.MousePos);
            useTool(t.x, t.y, true);
        }
    } else if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        ImVec2 t = toTile(io.MousePos);
        useTool(t.x, t.y, ImGui::IsMouseClicked(ImGuiMouseButton_Left));
    }
}

static bool savePng(const std::string& path, int w, int h);

static std::vector<uint8_t> shadows; // per half tile counters, reset each use: caps stacked creature shadows and headstones

static inline float tileNoise(int x, int y) {
    uint32_t h = uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u;
    h ^= h >> 13, h *= 0x5bd1e995u, h ^= h >> 15;
    return float(h & 255) / 255.f;
}

// Ground inside a settled village (a town or a handful of houses): the people keep it free of stray saplings, so towns read as planned and fields as tended.
static bool plannedGround(const World& w, int i) {
    const uint16_t o = w.own[size_t(i)];
    return o && o <= w.villages.size() && w.villages[o - 1].alive && (w.villages[o - 1].tier >= 1 || w.villages[o - 1].houses >= 5);
}

// Trees, peaks and buildings: one sprite per visible tile, row by row so nearer ones overlap farther ones.
// A puff of smoke: one of the hand-drawn cloud sprites, tinted and faded; r is the old disc radius.
static void smokePuff(ImDrawList* dl, ImVec2 c, float r, ImU32 col, int key) { // key: which puff this is, so its shape stays put from frame to frame
    PixelBuildings::instance().drawBox(dl, "b_puff_" + std::to_string(key & 3), c, std::max(6.f, r * 3.4f), col);
}

// How much bigger than one tile each building is drawn. People are drawn about two tiles tall so they can be read, which would make every house a
// dollhouse; so shelters and workplaces are drawn wider, halls and wonders far wider. Walls, gates and wild mounds stay one tile (they tile edge to edge).
static float buildingScale(uint8_t b, const std::string& nm) {
    if (nm.rfind("b_sky_tent", 0) == 0) return 1.3f;
    if (nm.rfind("b_sky_townhouse", 0) == 0) return 1.8f;
    if (nm.rfind("b_sky_skyscraper", 0) == 0) return 2.2f; // house levels 4 and 5 are blocks of flats and towers
    if (nm.rfind("b_sky_apartment", 0) == 0) return 1.9f;
    switch (b) {
        case B_HOUSE: return 1.6f;
        case B_HALL: return 2.5f;
        case B_WONDER: return 3.2f;
        case B_TEMPLE: case B_BARRACKS: return 2.1f;
        case B_LIBRARY: case B_ARCHIVE: case B_LAB: case B_POWER: case B_SPIRE: return 1.9f;
        case B_MILL: case B_MARKET: case B_FORGE: case B_WORKSHOP: case B_CIRCLE: return 1.7f;
        case B_TOWER: case B_MINE: case B_DOCK: case B_BATTERY: case B_RADAR: case B_SHRINE: return 1.5f;
        case B_MONOLITH: return 1.6f;
        case B_STATUE: case B_STOCKPILE: return 1.3f;
        case B_WELL: case B_DUMMY: case B_BONFIRE: case B_RUIN: case B_WRECK: return 1.1f;
        case B_RUBBLE: return 0.9f;
        case B_GARDEN: return 1.15f;
        case B_FOUNTAIN: return 1.3f;
        case B_LAMP: return 0.55f;
        default: break;
    }
    if (isSpawner(b)) return 1.7f;
    if (isXBuilding(b)) return 1.7f;
    if (isSky(b)) return (b == B_SKYSCRAPER || b == B_LAUNCHPAD || b == B_CATHEDRAL || b == B_FUSION || b == B_ASTRALGATE || b == B_MOTHERSHIP || b == B_PALACE) ? 2.2f : 1.8f;
    if (b >= B_ADV0 && b < B_ADV_END) return 1.6f;
    return 1.f; // walls, gates, scaffolds, mounds, nests, infirmaries
}

void App::drawScenery(ImDrawList* dl, ImVec2 lo, ImVec2 hi, float time, const float* nt, float nightAmt) {
    if (zoom < 4) return;
    const int W = w.W, H = w.H;
    const float z = zoom, season = w.season();
    const float winter = clamp01(1.f - std::fabs(season - 0.875f) / 0.125f), autumn = clamp01(1.f - std::fabs(season - 0.625f) / 0.125f);
    const bool trees = z >= 7, detail = z >= 12;
    const bool pixelArt = PixelBuildings::instance().has("b_house_human"); // the hand-drawn sprites are installed
    auto C = [&](float r, float g, float b, int a = 255) { return IM_COL32(int(clampf(r, 0, 255) * nt[0]), int(clampf(g, 0, 255) * nt[1]), int(clampf(b, 0, 255) * nt[2]), a); };
    const ImU32 ink = C(34, 26, 22), lamp = IM_COL32(255, 214, 110, 255);
    const int x0 = std::max(0, int(lo.x) - 1), x1 = std::min(W - 1, int(hi.x) + 1), y0 = std::max(0, int(lo.y) - 1), y1 = std::min(H - 1, int(hi.y) + 2);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const int i = y * W + x;
            const float n = tileNoise(x, y), n2 = tileNoise(y + 91, x + 17);
            const ImVec2 a = toScreen(float(x), float(y));
            ImVec2 c(a.x + z * 0.5f, a.y + z * 0.5f);
            if (pixelArt && w.biome[i] && !w.bld[i] && z >= 8 && n < 0.3f && w.tile[i] != T_FOREST) { // biome decorations: acacias, jungle trees, crystals, lollipops
                static const char* bn[] = {"", "b_bio_savanna", "b_bio_jungle", "b_bio_crystal", "", "b_bio_infernal", "b_bio_corrupted", "b_bio_permafrost", "b_bio_paradox", "b_bio_singularity", "b_bio_lemon", "b_bio_arcane", "b_bio_goo", "b_bio_mush", "b_bio_creep", "b_bio_enchanted"};
                const int bm = w.biome[i];
                const std::string nm = bm == 4 ? std::string("b_bio_candy_") + std::to_string(int(n * 10.f) % 3) : std::string(bn[bm & 15]);
                PixelBuildings::instance().draw(dl, nm, {c.x + (n2 - 0.5f) * z * 0.4f, c.y + z * 0.45f}, z * (bm == 2 ? 1.2f : 1.f), IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255), IM_COL32_WHITE);
            }
            if (pixelArt && w.ore[i] && !w.bld[i] && z >= 5) { // an ore deposit glinting on the hill
                static const char* oreName[] = {"", "b_ore_gold", "b_ore_silver", "b_ore_mythril", "b_ore_adamantine", "b_bush"};
                PixelBuildings::instance().draw(dl, oreName[std::min<int>(w.ore[i], 5)], {c.x, c.y + z * 0.36f}, z, IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255), IM_COL32_WHITE);
                if (z >= 10 && std::fmod(time * 1.3f + n * 9.f, 2.f) < 0.25f) px::disc(dl, {c.x + (n - 0.5f) * z * 0.5f, c.y - z * 0.1f}, std::max(1.5f, z * 0.06f), IM_COL32(255, 255, 255, 220));
            }
            if (uint8_t b = w.bld[i]) {
                if (b == B_FARM) {
                    if (detail)
                        for (int k = 1; k <= 3; ++k) px::line(dl, {a.x + 1, a.y + z * k * 0.25f}, {a.x + z - 1, a.y + z * k * 0.25f}, IM_COL32(60, 40, 20, 70));
                    continue;
                }
                if (pixelArt) { // hand-drawn pixel buildings: the sprite's foot sits on the bottom edge of the tile
                    const Village* pv = w.own[i] ? &w.villages[w.own[i] - 1] : nullptr;
                    const char* const* people = nullptr; (void)people;
                    const std::string pkey = peopleKey(pv ? pv->kind : K_HUMAN);
                    std::string nm;
                    switch (b) {
                        case B_HOUSE: // an upgraded house is a townhouse; a young village lives in tents, a city in townhouses; the town between has the people's own house
                            nm = w.bldLevel(i) >= 4 ? std::string("b_sky_skyscraper__") + pkey : w.bldLevel(i) == 3 ? std::string("b_sky_apartment__") + pkey : w.bldLevel(i) ? std::string("b_sky_townhouse_") + pkey : pv && pv->tier == 0 && pv->pop < 14 && n < 0.5f ? "b_sky_tent" : pv && pv->tier >= 2 && n < 0.6f ? std::string("b_sky_townhouse_") + pkey : std::string("b_house_") + pkey;
                            break;
                        case B_HALL: nm = std::string("b_hall_") + pkey; break;
                        case B_MILL: nm = (int(time * 3.f + n * 7.f) & 1) ? "b_mill_1" : "b_mill"; break;
                        case B_TOWER: nm = "b_tower"; break;
                        case B_DOCK: nm = "b_dock"; break;
                        case B_MINE: nm = "b_mine"; break;
                        case B_WONDER: nm = "b_wonder"; break;
                        case B_MONOLITH: nm = "b_monolith"; break;
                        case B_RUIN: nm = "b_ruin"; break;
                        case B_RUBBLE: nm = "b_rubble"; break;
                        case B_GARDEN: nm = "b_garden"; break;
                        case B_FOUNTAIN: nm = "b_fountain"; break;
                        case B_LAMP: nm = "b_lamp"; break;
                        case B_LIBRARY: nm = w.bldLevel(i) ? "b_sky_academy" : "b_library"; break;
                        case B_STATUE: nm = "b_statue"; break;
                        case B_TEMPLE: nm = "b_temple"; break;
                        case B_BARRACKS: nm = "b_barracks"; break;
                        case B_MARKET: nm = w.bldLevel(i) ? "b_sky_bank" : "b_market"; break;
                        case B_WELL: nm = "b_well"; break;
                        case B_DUMMY: nm = "b_dummy"; break;
                        case B_STOCKPILE: nm = "b_stockpile"; break;
                        case B_BONFIRE: nm = (int(time * 6.f + n * 9.f) & 1) ? "b_bonfire_1" : "b_bonfire"; break;
                        case B_SPIRE: nm = "b_spire"; break;
                        case B_BATTERY: nm = "b_battery"; break;
                        case B_SHRINE: nm = "b_shrine"; break;
                        case B_CIRCLE: nm = (int(time * 2.f + n * 5.f) & 1) ? "b_circle_1" : "b_circle"; break;
                        case B_FORGE: nm = "b_forge"; break;
                        case B_ARCHIVE: nm = "b_archive"; break;
                        case B_LAB: nm = "b_lab"; break;
                        case B_POWER: nm = (int(time * 4.f + n * 5.f) & 1) ? "b_power_1" : "b_power"; break;
                        case B_RADAR: nm = (int(time * 2.f + n * 3.f) & 1) ? "b_radar_1" : "b_radar"; break;
                        case B_WRECK: nm = (int(time * 5.f + n * 11.f) & 1) ? "b_wreck_1" : "b_wreck"; break;
                        case B_WORKSHOP: nm = "b_workshop"; break;
                        case B_SCAFFOLD: { // a building going up: poles, frame, walls as the work goes on
                            for (const Scaffold& sc : w.scaffolds)
                                if (sc.tile == i) {
                                    const float done = 1.f - float(sc.left) / float(std::max<uint16_t>(1, sc.total));
                                    const uint8_t ty = sc.type;
                                    const bool tallT = ty == B_FUSION || ty == B_LEYOBELISK || ty == B_ASTRALGATE || ty == B_MOTHERSHIP || ty == B_PALACE || ty == B_SKYSCRAPER || ty == B_LAUNCHPAD || ty == B_WIZTOWER || ty == B_PYLON || ty == B_LIGHTHOUSE || ty == B_CATHEDRAL || ty == B_APARTMENT || ty == B_SPIRE || ty == B_TOWER || ty == B_WONDER || ty == B_KEEP;
                                    nm = std::string("b_sky_scaffold_") + (tallT ? "t_" : "s_") + std::to_string(done < 0.34f ? 0 : done < 0.7f ? 1 : 2);
                                    break;
                                }
                            break;
                        }
                        case B_MOUND1: nm = "b_mound1"; break;
                        case B_MOUND2: nm = "b_mound2"; break;
                        case B_MOUND3: nm = "b_mound3"; break;
                        case B_NEST: nm = "b_nest"; break;
                        default:
                            if (isXBuilding(b)) nm = "b_x" + std::to_string(int(b)); // a parallel worker's building: its sprite is b_x<id>
                            else if (isSpawner(b)) nm = std::string("b_sp_") + kSpawners[b - B_SP0].sprite; // spawner and desire buildings (Spawners.cpp)
                            else if (isSky(b)) { // skyline works (Skyline.cpp): a second frame flips for smoke, flame, beams and blinking lights
                                const SkyDef& sd = kSky[b - B_SKY0];
                                nm = std::string("b_sky_") + sd.sprite;
                                if (pkey != "human") nm += "__" + pkey; // the people's own stone and timber
                                if (sd.animated && (int(time * (b == B_LAUNCHPAD ? 5.f : b == B_FACTORY ? 2.f : 1.5f) + n * 7.f) & 1)) nm += "_1";
                                if (!PixelBuildings::instance().has(nm)) nm = std::string("b_sky_") + sd.sprite + (sd.animated && nm.size() > 2 && nm.compare(nm.size() - 2, 2, "_1") == 0 ? "_1" : "");
                            } else if (b >= B_ADV0 && b < B_ADV_END) nm = advBuildingSprite(w, i); else if (b >= B_CWALL && b < B_BLD_END) nm = worldBuildingSprite(w, i); break; // walls, gates, infirmary (WorldUi.cpp)
                    }
                    if (!nm.empty() && PixelBuildings::instance().has(nm)) {
                        const float bs = buildingScale(b, nm); // people are about two tiles tall, so a house must be wider than a villager and a hall far wider
                        const ImU32 nightTint = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255);
                        const ImU32 realmCol = pv ? C(w.kingdoms[pv->kingdom - 1].r, w.kingdoms[pv->kingdom - 1].g, w.kingdoms[pv->kingdom - 1].b) : nightTint;
                        const ImVec2 foot(c.x, c.y + z * 0.5f);
                        if (z >= 8 && b != B_RUIN && b != B_RUBBLE && b != B_LAMP) px::ellipse(dl, {foot.x + z * 0.12f, foot.y - z * 0.04f}, {z * bs * (b == B_HALL || b == B_WONDER || b == B_TEMPLE ? 0.8f : 0.5f), z * bs * 0.14f}, IM_COL32(0, 0, 0, 52));
                        PixelBuildings& pb = PixelBuildings::instance();
                        pb.draw(dl, nm, foot, z * bs, nightTint, realmCol);
                        if (const int lv = w.bldLevel(i); lv && z >= 8) // upgrade pips: a gold square per level at the foot, turning white-blue from the fourth (level 5 shows four)
                            for (int k = 0; k < lv; ++k) px::dot(dl, foot.x - z * 0.5f + z * 0.12f + float(k) * z * 0.14f, foot.y - z * 0.08f, px::cell, z * 0.1f, lv >= 3 ? IM_COL32(190, 235, 255, 255) : IM_COL32(255, 214, 80, 255));
                        if (b == B_HALL && pv && pv->tier) // towns and cities raise stone towers beside the hall
                            for (int side = pv->tier >= 2 ? -1 : 1; side <= 1; side += 2) pb.draw(dl, "b_tower", {foot.x + side * z * 1.0f * bs * 0.6f, foot.y}, z * buildingScale(B_TOWER, "b_tower"), nightTint, realmCol);
                        const bool litB = nightAmt > 0.3f && (b == B_LAMP || b == B_FOUNTAIN || b == B_HALL || b == B_TEMPLE || b == B_LIBRARY || b == B_BARRACKS || (b == B_HOUSE && n > 0.25f) || b == B_LAB || b == B_POWER || (isSky(b) && b != B_SAWMILL && b != B_QUARRY && b != B_GRANARY && b != B_GREENHOUSE && b != B_AQUEDUCT && b != B_SEEDVAULT));
                        if (litB) {
                            px::disc(dl, {c.x, foot.y - z * 0.25f}, z * 0.45f, IM_COL32(255, 200, 100, 22));
                        }
                        if (b == B_LAMP && nightAmt > 0.15f && z >= 6) // a pool of lamplight on the street
                            px::disc(dl, {c.x, foot.y - z * 0.45f}, z * (1.5f + 0.1f * std::sin(time * 3.f + n * 5.f)), IM_COL32(255, 205, 110, int(46 * std::min(1.f, nightAmt * 1.5f))));
                        if (b == B_BONFIRE || b == B_SPIRE || b == B_MONOLITH || b == B_WONDER || b == B_CIRCLE || b == B_FORGE) { // things that glow
                            const float pulse = 0.5f + 0.5f * std::sin(time * 2.f + n * 6.f);
                            const ImU32 gl = b == B_BONFIRE || b == B_FORGE ? IM_COL32(255, 170, 70, 0) : b == B_CIRCLE ? IM_COL32(170, 120, 255, 0) : b == B_WONDER ? IM_COL32(255, 220, 90, 0) : IM_COL32(120, 232, 255, 0);
                            const float gy = b == B_BONFIRE ? foot.y - z * 0.25f : b == B_WONDER ? foot.y - z * 2.0f : b == B_SPIRE ? foot.y - z * 1.7f : b == B_CIRCLE ? foot.y - z * 0.4f : b == B_FORGE ? foot.y - z * 0.5f : foot.y - z * 0.9f;
                            const int alpha = int((b == B_BONFIRE ? 50 + 40 * nightAmt : 25 + 40 * pulse) * (b == B_BONFIRE ? 1.f : 1.f));
                            px::disc(dl, {c.x, gy}, z * (0.5f + 0.25f * pulse), (gl & 0x00FFFFFF) | (ImU32(alpha) << IM_COL32_A_SHIFT));
                        }
                        if (b == B_HOUSE && anim.on && z >= 10 && n > 0.3f && (nightAmt > 0.2f || winter > 0.25f)) // a chimney puff on cold or dark evenings
                            for (int s = 0; s < 2; ++s) {
                                float ph = time * 0.35f + s * 0.5f + n * 3.f;
                                ph -= std::floor(ph);
                                smokePuff(dl, {c.x + z * 0.18f + std::sin(ph * 6.f + float(s)) * z * 0.08f + ph * z * 0.15f, foot.y - z * 0.85f - ph * z * 0.8f}, z * (0.04f + 0.09f * ph), IM_COL32(220, 220, 228, int(110 * (1.f - ph))), int(n * 40.f) + s);
                            }
                        if (b == B_HALL && z >= 8)
                            for (int s = 0; s < 3; ++s) { // smoke from the hearth
                                float ph = time * 0.25f + s / 3.f + n;
                                ph -= std::floor(ph);
                                smokePuff(dl, {c.x + z * 0.35f + std::sin(ph * 6.f + s) * z * 0.15f, foot.y - z * 1.3f - ph * z * 1.4f}, z * (0.08f + 0.14f * ph), IM_COL32(225, 225, 230, int(100 * (1 - ph))), int(n * 40.f) + s);
                            }
                        if ((b == B_POWER || b == B_WRECK) && z >= 8) // chimney smoke from the power plant, a dark wisp from the wreck
                            for (int s = 0; s < (b == B_POWER ? 4 : 2); ++s) {
                                float ph = time * 0.3f + s / 2.f + n;
                                ph -= std::floor(ph);
                                const float px = b == B_POWER ? (s & 1 ? 0.28f : -0.47f) : 0.05f, top = b == B_POWER ? 1.2f : 0.6f;
                                smokePuff(dl, {c.x + z * px + std::sin(ph * 5.f + s) * z * 0.08f, foot.y - z * top - ph * z * 1.1f}, z * (0.06f + 0.11f * ph), b == B_POWER ? IM_COL32(70, 70, 80, int(120 * (1 - ph))) : IM_COL32(40, 40, 46, int(140 * (1 - ph))), int(n * 40.f) + s);
                            }
                        continue;
                    }
                }
                continue; // every building has pixel art (b_*.png); the old vector drawings are gone
            }
            if (!trees) continue;
            const Tile t = Tile(w.tile[i]);
            c.x += (n - 0.5f) * z * 0.5f, c.y += (n2 - 0.5f) * z * 0.4f;
            const float snow = winter * (0.3f + 0.5f * (1.f - float(y) / H));
            const SceneAtlas& sc = SceneAtlas::instance();
            const ImU32 tint = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255);
            const int var = int(n * 4.f) & 3;
            if (t == T_FOREST || (t == T_SWAMP && n < 0.4f) || (t == T_TUNDRA && n < 0.07f) || (t == T_GRASS && n < 0.03f && w.veg[i] > 120 && !plannedGround(w, i))) {
                if (w.fire[i]) continue; // the flames are drawn by the map
                const float sz = t == T_GRASS ? 0.5f : 1.f;
                const ImU32 tc = t == T_SWAMP ? IM_COL32(int(250 * nt[0]), int(222 * nt[1]), int(196 * nt[2]), 255) : tint; // swamp trees are murkier
                if (z >= 9) px::ellipse(dl, {c.x + z * 0.2f, c.y + z * 0.3f}, {z * 0.42f * sz, z * 0.13f * sz}, IM_COL32(0, 0, 0, 30)); // sun from the north-west: shadows fall south-east
                // trees sway in a wind that gusts across the land: a lean that varies with place and time
                const float sway = anim.on && z >= 9.f ? (std::sin(time * 1.5f + float(x) * 0.35f + float(y) * 0.2f) * 0.6f + std::sin(time * 3.1f + n * 20.f) * 0.25f) * z * 0.035f * sz : 0.f;
                if (n2 < 0.45f || t == T_TUNDRA) sc.draw(dl, SceneAtlas::CONIFER, snow > 0.35f ? 1 : 0, var, c, z, sz, tc, sway * 0.7f);
                else sc.draw(dl, SceneAtlas::BROAD, winter > 0.45f ? 2 : autumn * (0.4f + n) > 0.35f ? 1 : 0, var, c, z, sz, tc, sway);
            } else if (t == T_GLOW) { // glowwood: twisted trees that shine from within, with fireflies drifting between them
                const float pulse = 0.5f + 0.5f * std::sin(time * 1.5f + n * TAU);
                if (n < 0.5f) { // not every tile: the grove has clearings of glowing moss
                    const float sz = 0.8f + 0.5f * n2;
                    const int bright = int(222 + 33 * pulse);
                    sc.draw(dl, n2 > 0.55f ? SceneAtlas::GLOW_PINK : SceneAtlas::GLOW_TEAL, 0, var, c, z, sz, IM_COL32(bright, bright, bright, 255), anim.on && z >= 9.f ? std::sin(time * 1.1f + n * 9.f) * z * 0.05f : 0.f);
                    if (nightAmt > 0.3f) px::disc(dl, {c.x, c.y - z * 0.9f * sz}, z * 1.1f * sz, IM_COL32(140, 255, 240, int(34 * nightAmt)));
                }
                if (z >= 7 && n2 < 0.5f) // fireflies
                    for (int f = 0; f < 2; ++f) {
                        const float ph = time * (0.35f + 0.2f * float(f)) + n * 13.f + float(f) * 3.1f;
                        const float tw = 0.5f + 0.5f * std::sin(ph * 5.f);
                        px::dot(dl, c.x + std::sin(ph) * z * 0.9f, c.y - z * (0.4f + 0.5f * (0.5f + 0.5f * std::sin(ph * 0.7f))), px::cell, px::cell, IM_COL32(255, 240, 140, int(70 + 170 * tw * (0.6f + 0.4f * nightAmt))));
                    }
            } else if (t == T_BLIGHT && n < 0.45f) { // dead trees
                sc.draw(dl, SceneAtlas::DEAD, 0, int(n / 0.45f * 4.f) & 3, c, z, 1.f, tint);
            } else if (t == T_FUNGUS && n < 0.5f) { // giant toadstools
                sc.draw(dl, SceneAtlas::MUSHROOM, n2 > 0.55f ? 1 : 0, var, c, z, 1.f, tint);
            } else if (t == T_DESERT && n < 0.05f && z >= 9) { // cactus
                sc.draw(dl, SceneAtlas::CACTUS, 0, 0, c, z, 1.f, tint);
            } else if ((t == T_MOUNTAIN || t == T_SNOW) && n < 0.55f) { // a peak, lit from the left
                const int pal = t == T_SNOW ? 1 : (n2 < 0.5f || snow > 0.3f) ? 2 : 0;
                sc.draw(dl, SceneAtlas::PEAK, pal, int(n / 0.55f * 4.f) & 3, c, z, 1.f, tint);
            } else if (t == T_HILL && n < 0.25f)
                px::ellipse(dl, {c.x, c.y + z * 0.1f}, {z * 0.5f, z * 0.28f}, C(124, 112, 86, 255));
        }
}

// A world effect makes a sound, quieter the farther it is from the middle of the screen.
void App::playFx(const Fx& f) {
    if (!audio.ok() || menu) return;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    const float reach = std::max(8.f, disp.x / std::max(1.f, zoom) * 0.75f);
    const float near = clamp01(1.25f - std::hypot(f.x - camX, f.y - camY) / reach);
    switch (f.type) {
        case FX_BOLT: audio.play(Audio::THUNDER, near); break;
        case FX_BLAST: audio.play(Audio::BOOM, near); if (f.r >= 3.5f) shake = std::max(shake, 14.f * near); break; // missiles and meteors shake the screen
        case FX_ARROW: audio.play(Audio::WHOOSH, near * 0.35f); break;
        case FX_FIREBALL: case FX_BOMB: audio.play(Audio::WHOOSH, near * 0.7f); break;
        case FX_CAST: audio.play(Audio::CHIME, near * 0.5f); break;
        case FX_MISSILE: audio.play(Audio::WHOOSH, near); break;
        case FX_METEOR: audio.play(Audio::BOOM, near); break;
        case FX_STONE: audio.play(Audio::WHOOSH, near * 0.6f); break;
        case FX_SPARK: audio.play(Audio::CHIME, near * 0.4f); break;
        case FX_RAIN: case FX_ACID: audio.play(Audio::WHOOSH, near * 0.5f); break;
        case FX_DUST: audio.play(Audio::RUMBLE, near * 0.6f); break;
        case FX_HIT: audio.play(Audio::HIT, near * 0.35f); break;
        case FX_MEND: case FX_WARD: case FX_SIGIL: case FX_FROST: audio.play(Audio::CHIME, near * 0.3f); break;
        default: break;
    }
}

void App::drawFx(ImDrawList* dl) {
    const double now = ImGui::GetTime();
    for (const Fx& f : w.fx) {
        playFx(f);
        anim.fx(w, f);
        if (fxs.size() < 256) fxs.push_back({f, now});
    }
    w.fx.clear();
    shake *= 0.9f;
    const float z = zoom;
    for (const LiveFx& e : fxs) {
        const ImVec2 p = toScreen(e.f.x + 0.5f, e.f.y + 0.5f);
        const float a = float(now - e.t0), R = e.f.r * z;
        const int seed = int(e.t0 * 1000);
        switch (e.f.type) {
            case FX_BOLT: {
                const float k = clamp01(a / 0.35f);
                ImVec2 q = p;
                for (int s = 0; s < 7; ++s) { // a jagged line down from the sky
                    ImVec2 up(q.x + (tileNoise(seed, s) - 0.5f) * 46, q.y - 60);
                    px::line(dl, q, up, IM_COL32(190, 220, 255, int(120 * (1 - k))), 9), px::line(dl, q, up, IM_COL32(255, 255, 240, int(255 * (1 - k))), 3);
                    q = up;
                }
                px::disc(dl, p, (2.f + 3.f * k) * z, IM_COL32(255, 250, 210, int(170 * (1 - k))));
                break;
            }
            case FX_BLAST: {
                const float k = clamp01(a / 0.7f);
                px::disc(dl, p, R * (0.3f + 0.7f * k), IM_COL32(255, 150, 40, int(190 * (1 - k))));
                px::disc(dl, p, R * 0.5f * (1 - k), IM_COL32(255, 245, 200, int(230 * (1 - k))));
                px::ring(dl, p, R * 1.3f * k, IM_COL32(255, 255, 255, int(255 * (1 - k))), 0, 3.f);
                break;
            }
            case FX_DUST: {
                const float k = clamp01(a / 0.8f);
                for (int ring = 0; ring < 3; ++ring) px::ring(dl, p, R * k * (1.f - ring * 0.25f), IM_COL32(196, 170, 130, int(200 * (1 - k))), 0, 4.f);
                break;
            }
            case FX_SPARK: {
                const float k = clamp01(a / 0.8f);
                for (int s = 0; s < 12; ++s) {
                    const float ang = s * 2.4f, rr = R * tileNoise(seed, s);
                    const ImVec2 q(p.x + std::cos(ang) * rr, p.y + std::sin(ang) * rr - k * z * 2.f);
                    px::ngon(dl, q, 2.f + 3.f * (1 - k), IM_COL32(255, 226, 110, int(255 * (1 - k))), 4);
                }
                break;
            }
            case FX_MEND: { // green crosses drifting up
                const float k = clamp01(a / 0.8f);
                for (int s = 0; s < 6; ++s) {
                    const float rr = std::max(R, z) * tileNoise(seed, s), ang = s * 1.9f;
                    const ImVec2 q(p.x + std::cos(ang) * rr * 0.6f, p.y + std::sin(ang) * rr * 0.3f - k * z * 1.6f);
                    const float h = std::max(2.f, z * 0.18f) * (1 - 0.4f * k);
                    const ImU32 col = IM_COL32(120, 255, 150, int(255 * (1 - k)));
                    dl->AddRectFilled({q.x - h, q.y - h * 0.35f}, {q.x + h, q.y + h * 0.35f}, col), dl->AddRectFilled({q.x - h * 0.35f, q.y - h}, {q.x + h * 0.35f, q.y + h}, col);
                }
                break;
            }
            case FX_WARD: { // a shield of hexagons flashing out around the caster
                const float k = clamp01(a / 0.8f);
                px::ngon(dl, p, R * (0.6f + 0.4f * k), IM_COL32(150, 210, 255, int(40 * (1 - k))), 6);
                px::ngonRing(dl, p, R * (0.6f + 0.4f * k), IM_COL32(190, 230, 255, int(230 * (1 - k))), 6, 3.f);
                px::ngonRing(dl, p, R * 0.8f * (0.6f + 0.4f * k), IM_COL32(190, 230, 255, int(140 * (1 - k))), 6, 2.f);
                break;
            }
            case FX_SIGIL: { // a rune circle that spins and spreads
                const float k = clamp01(a / 0.8f), rr = std::max(R, z * 1.2f) * (0.5f + 0.5f * k);
                const int al = int(230 * (1 - k));
                px::ring(dl, p, rr, IM_COL32(190, 130, 255, al), 0, 3.f), px::ring(dl, p, rr * 0.72f, IM_COL32(120, 230, 255, al), 0, 2.f);
                for (int s = 0; s < 8; ++s) {
                    const float ang = s * TAU / 8.f + a * 2.5f;
                    const ImVec2 q(p.x + std::cos(ang) * rr * 0.86f, p.y + std::sin(ang) * rr * 0.86f);
                    px::ngon(dl, q, std::max(2.f, z * 0.2f), IM_COL32(255, 240, 160, al), 4);
                    px::line(dl, p, {p.x + std::cos(ang + 2.5f) * rr * 0.72f, p.y + std::sin(ang + 2.5f) * rr * 0.72f}, IM_COL32(190, 130, 255, al / 2), 1.5f);
                }
                break;
            }
            case FX_FROST: { // ice shards bursting out
                const float k = clamp01(a / 0.5f);
                for (int s = 0; s < 7; ++s) {
                    const float ang = s * 0.9f + tileNoise(seed, s), len = std::max(R, z * 0.8f) * (0.3f + k), w2 = std::max(2.f, z * 0.12f);
                    const ImVec2 tip(p.x + std::cos(ang) * len, p.y + std::sin(ang) * len), side(-std::sin(ang) * w2, std::cos(ang) * w2);
                    px::tri(dl, {p.x + side.x, p.y + side.y}, {p.x - side.x, p.y - side.y}, tip, IM_COL32(170, 230, 255, int(230 * (1 - k))));
                }
                break;
            }
            case FX_FIREBALL: case FX_BOMB: { // a fireball with a trail of embers, or a thrown grenade with a spark on the fuse
                const bool fire = e.f.type == FX_FIREBALL;
                const float flight = fire ? 0.5f : 0.6f, k = clamp01(a / flight);
                const ImVec2 q = toScreen(e.f.x2 + 0.5f, e.f.y2 + 0.5f);
                auto at = [&](float u) { return ImVec2(p.x + (q.x - p.x) * u, p.y + (q.y - p.y) * u - std::sin(u * 3.14159f) * z * 2.2f); };
                if (k < 1.f) {
                    const ImVec2 h = at(k);
                    if (fire) {
                        for (int t = 5; t >= 1; --t) px::disc(dl, at(std::max(0.f, k - 0.05f * float(t))), std::max(2.f, z * (0.28f - 0.04f * float(t))), IM_COL32(255, 120 + 20 * t, 30, int(200 - 30 * t)));
                        px::disc(dl, h, std::max(3.f, z * 0.3f), IM_COL32(255, 150, 40, 255)), px::disc(dl, h, std::max(2.f, z * 0.15f), IM_COL32(255, 240, 160, 255));
                    } else {
                        px::disc(dl, h, std::max(3.f, z * 0.2f), IM_COL32(50, 52, 60, 255)), px::dot(dl, h.x + z * 0.1f, h.y - z * 0.22f, px::cell, std::max(2.f, z * 0.1f), (int(a * 30.f) & 1) ? IM_COL32(255, 220, 90, 255) : IM_COL32(255, 120, 40, 255));
                    }
                } else {
                    const float u = clamp01((a - flight) / 0.3f);
                    px::ring(dl, q, z * (0.3f + 1.4f * u), IM_COL32(255, 160, 60, int(220 * (1.f - u))), 0, std::max(2.f, z * 0.15f));
                }
                break;
            }
            case FX_MISSILE: { // a guided missile: up on a pillar of flame, over in a great arc, down on the target
                const float flight = 1.6f, k = clamp01(a / flight);
                const ImVec2 q = toScreen(e.f.x2 + 0.5f, e.f.y2 + 0.5f);
                auto at = [&](float u) { return ImVec2(p.x + (q.x - p.x) * u, p.y + (q.y - p.y) * u - std::sin(u * 3.14159f) * std::max(z * 9.f, 90.f)); };
                if (k < 1.f) {
                    const ImVec2 h = at(k), t1 = at(std::max(0.f, k - 0.02f));
                    for (int t = 8; t >= 1; --t) { const ImVec2 sp = at(std::max(0.f, k - 0.012f * float(t))); px::disc(dl, sp, std::max(2.f, z * (0.26f - 0.025f * float(t))), IM_COL32(255, 200 - 18 * t, 90, int(230 - 25 * t))); }
                    px::line(dl, t1, h, IM_COL32(240, 240, 250, 255), std::max(3.f, z * 0.25f));
                    px::disc(dl, h, std::max(2.f, z * 0.2f), IM_COL32(255, 80, 60, 255));
                } else {
                    const float u = clamp01((a - flight) / 0.6f);
                    px::disc(dl, q, z * (1.f + 4.f * u), IM_COL32(255, 220, 140, int(200 * (1.f - u)))), px::ring(dl, q, z * (1.5f + 7.f * u), IM_COL32(255, 120, 50, int(230 * (1.f - u))), 0, std::max(3.f, z * 0.3f));
                }
                break;
            }
            case FX_METEOR: { // a meteor from the sky on a slant, with a burning tail, then the crater
                const float flight = 0.9f, k = clamp01(a / flight);
                const ImVec2 q = toScreen(e.f.x2 + 0.5f, e.f.y2 + 0.5f);
                auto at = [&](float u) { return ImVec2(q.x - (1.f - u) * z * 9.f, q.y - (1.f - u) * std::max(z * 14.f, 140.f)); };
                if (k < 1.f) {
                    const ImVec2 h = at(k);
                    for (int t = 10; t >= 1; --t) px::disc(dl, at(std::max(0.f, k - 0.03f * float(t))), std::max(2.f, z * (0.5f - 0.04f * float(t))), IM_COL32(255, 110 + 12 * t, 40, int(220 - 18 * t)));
                    px::disc(dl, h, std::max(4.f, z * 0.55f), IM_COL32(120, 60, 40, 255)), px::disc(dl, {h.x - z * 0.1f, h.y - z * 0.1f}, std::max(2.f, z * 0.25f), IM_COL32(255, 190, 90, 255));
                } else {
                    const float u = clamp01((a - flight) / 0.7f);
                    px::disc(dl, q, z * (0.8f + 3.f * u), IM_COL32(255, 200, 120, int(220 * (1.f - u)))), px::ring(dl, q, z * (1.f + 6.f * u), IM_COL32(255, 100, 40, int(240 * (1.f - u))), 0, std::max(3.f, z * 0.3f));
                }
                break;
            }
            case FX_CAST: { // the spell's name rises over the caster in its own colour
                static const char* names[] = {"FIREBALL", "SHIELD", "CURSE", "HEAL", "LIGHTNING", "SILENCE", "TORNADO", "BLINK", "STARFALL"};
                static const ImU32 cols[] = {IM_COL32(255, 150, 60, 255), IM_COL32(150, 210, 255, 255), IM_COL32(190, 110, 230, 255), IM_COL32(120, 240, 150, 255), IM_COL32(255, 240, 120, 255), IM_COL32(220, 220, 235, 255), IM_COL32(170, 220, 240, 255), IM_COL32(170, 140, 255, 255), IM_COL32(255, 200, 120, 255)};
                const int sp = std::clamp(int(e.f.r) - 100, 0, 8);
                const float rise = clamp01(a / 0.8f);
                if (z >= 4) {
                    const ImVec2 sz = ImGui::CalcTextSize(names[sp]);
                    const ImVec2 tp(p.x - sz.x * 0.5f, p.y - z * (1.4f + 0.9f * rise));
                    const int al = int(255 * (1.f - rise * rise));
                    dl->AddText({tp.x + 1, tp.y + 1}, IM_COL32(0, 0, 0, al), names[sp]);
                    dl->AddText(tp, (cols[sp] & ~IM_COL32_A_MASK) | (ImU32(al) << IM_COL32_A_SHIFT), names[sp]);
                }
                px::ring(dl, p, z * (0.4f + 1.2f * rise), (cols[sp] & ~IM_COL32_A_MASK) | (ImU32(int(200 * (1.f - rise))) << IM_COL32_A_SHIFT), 0, std::max(2.f, z * 0.1f));
                break;
            }
            case FX_ARROW: case FX_STONE: { // a projectile arcing from shooter to target, with a trail; a stone lands in a puff of dust
                const bool stone = e.f.type == FX_STONE;
                const float flight = stone ? 0.7f : 0.4f, k = clamp01(a / flight);
                const ImVec2 q = toScreen(e.f.x2 + 0.5f, e.f.y2 + 0.5f);
                auto at = [&](float u) { return ImVec2(p.x + (q.x - p.x) * u, p.y + (q.y - p.y) * u - std::sin(u * 3.14159f) * z * (stone ? 3.f : 1.8f)); };
                if (k < 1.f) {
                    const ImVec2 h = at(k), t0 = at(std::max(0.f, k - 0.12f));
                    if (stone) {
                        px::ellipse(dl, {p.x + (q.x - p.x) * k, p.y + (q.y - p.y) * k}, {z * 0.22f, z * 0.08f}, IM_COL32(0, 0, 0, 70)); // its shadow on the ground
                        px::disc(dl, h, std::max(2.f, z * 0.2f), IM_COL32(86, 80, 78, 255));
                        px::disc(dl, {h.x - z * 0.05f, h.y - z * 0.05f}, std::max(1.f, z * 0.08f), IM_COL32(150, 144, 140, 255));
                        px::line(dl, t0, h, IM_COL32(200, 190, 180, 90), 2.f);
                    } else {
                        const int style = int(e.f.r);
                        if (style == 1) { // a bullet: a quick bright tracer
                            px::line(dl, at(std::max(0.f, k - 0.3f)), h, IM_COL32(255, 230, 120, 200), 2.f), px::dot(dl, h.x, h.y, px::cell, std::max(2.f, z * 0.12f), IM_COL32(255, 255, 220, 255));
                        } else if (style == 2) { // plasma: a glowing cyan orb
                            px::disc(dl, h, std::max(3.f, z * 0.28f), IM_COL32(60, 220, 255, 90)), px::disc(dl, h, std::max(2.f, z * 0.15f), IM_COL32(190, 250, 255, 255));
                        } else if (style == 3) { // a magic bolt: violet with sparks
                            px::line(dl, t0, h, IM_COL32(190, 120, 255, 200), 3.f), px::disc(dl, h, std::max(2.f, z * 0.17f), IM_COL32(235, 200, 255, 255));
                            px::dot(dl, h.x + std::sin(a * 40.f) * z * 0.2f, h.y + std::cos(a * 37.f) * z * 0.2f, px::cell, std::max(2.f, z * 0.08f), IM_COL32(255, 255, 255, 220));
                        } else if (style == 4) { // a beam: the whole line at once, thin and white-hot
                            const float fadeB = 1.f - k;
                            px::line(dl, p, q, IM_COL32(255, 90, 90, int(140 * fadeB)), std::max(3.f, z * 0.2f)), px::line(dl, p, q, IM_COL32(255, 240, 240, int(255 * fadeB)), std::max(1.5f, z * 0.07f));
                        } else {
                            px::line(dl, t0, h, IM_COL32(236, 228, 200, 255), 2.f);
                            px::dot(dl, h.x, h.y, px::cell, std::max(2.f, z * 0.14f), IM_COL32(255, 255, 255, 255));
                        }
                    }
                } else if (stone) {
                    const float u = clamp01((a - flight) / 0.3f);
                    px::disc(dl, q, z * (0.2f + 0.5f * u), IM_COL32(170, 150, 120, int(150 * (1.f - u))));
                }
                break;
            }
            case FX_HIT: { // a blow landing
                const float k = clamp01(a / 0.25f), s = std::max(4.f, z * 0.5f) * (0.5f + k);
                const ImU32 col = IM_COL32(255, 240, 220, int(255 * (1 - k)));
                px::line(dl, {p.x - s, p.y - s}, {p.x + s, p.y + s}, col, 2.f), px::line(dl, {p.x - s, p.y + s}, {p.x + s, p.y - s}, col, 2.f);
                if (e.f.r >= 1.f && z >= 8) // flecks fly off a real blow: sparks and a few red drops, arcing outward and falling
                    for (int f = 0; f < 5; ++f) {
                        const float ang = float(f) * 1.27f + float(int(e.f.x * 13.f + e.f.y * 7.f)), t2 = clamp01(a / 0.45f), sp = z * (0.5f + 0.15f * float(f % 3));
                        const ImVec2 q{p.x + std::cos(ang) * sp * t2, p.y - z * 0.3f + std::sin(ang) * sp * t2 * 0.6f + z * 0.9f * t2 * t2};
                        dl->AddRectFilled({q.x - 1.5f, q.y - 1.5f}, {q.x + 1.5f, q.y + 1.5f}, f & 1 ? IM_COL32(255, 220, 120, int(255 * (1 - t2))) : IM_COL32(200, 40, 40, int(255 * (1 - t2))));
                    }
                static int numbersThisFrame = 0, numbersFrame = -1;
                if (numbersFrame != ImGui::GetFrameCount()) numbersFrame = ImGui::GetFrameCount(), numbersThisFrame = 0;
                if (e.f.r <= -1.f && z >= 6 && ++numbersThisFrame <= 8) { // a defensive move or a thrown bomb, in words
                    static const char* words[] = {"", "DODGE", "BLOCK", "DEFLECT", "", "", "GRENADE"};
                    static const ImU32 wcol[] = {0, IM_COL32(150, 220, 255, 255), IM_COL32(230, 230, 240, 255), IM_COL32(120, 255, 240, 255), 0, 0, IM_COL32(255, 170, 70, 255)};
                    const int wi = std::clamp(int(-e.f.r), 1, 6);
                    const float rise = clamp01(a / 0.8f);
                    const char* wd = words[wi][0] ? words[wi] : "";
                    const ImVec2 sz = ImGui::CalcTextSize(wd);
                    const ImVec2 tp(p.x - sz.x * 0.5f, p.y - z * (0.9f + 0.9f * rise));
                    dl->AddText({tp.x + 1, tp.y + 1}, IM_COL32(0, 0, 0, int(200 * (1 - rise))), wd);
                    dl->AddText(tp, (wcol[wi] & ~IM_COL32_A_MASK) | (ImU32(int(255 * (1 - rise))) << IM_COL32_A_SHIFT), wd);
                } else if (e.f.r >= 1.f && z >= 10 && ++numbersThisFrame <= 8) { // the damage (at most eight numbers at once, so a melee does not turn to soup), rising off the victim: red and bigger for heavy blows
                    char num[16];
                    std::snprintf(num, sizeof num, "%.0f", e.f.r);
                    const float rise = clamp01(a / 0.8f), big = e.f.r >= 15.f ? 1.f : 0.f;
                    const ImVec2 tp(p.x - 6.f, p.y - z * (0.9f + 1.1f * rise));
                    const ImU32 tc = big ? IM_COL32(255, 90, 70, int(255 * (1 - rise))) : IM_COL32(255, 240, 200, int(230 * (1 - rise)));
                    dl->AddText(nullptr, ImGui::GetFontSize() * (1.f + 0.3f * big), {tp.x + 1, tp.y + 1}, IM_COL32(0, 0, 0, int(200 * (1 - rise))), num);
                    dl->AddText(nullptr, ImGui::GetFontSize() * (1.f + 0.3f * big), tp, tc, num);
                }
                break;
            }
            default: { // rain and acid rain: slanted streaks
                const float k = clamp01(a / 0.35f);
                const ImU32 col = e.f.type == FX_ACID ? IM_COL32(176, 232, 60, int(220 * (1 - k))) : IM_COL32(140, 186, 255, int(220 * (1 - k)));
                for (int s = 0; s < 14; ++s) {
                    const float ang = tileNoise(seed, s) * TAU, rr = R * std::sqrt(tileNoise(s, seed));
                    const ImVec2 q(p.x + std::cos(ang) * rr, p.y + std::sin(ang) * rr - (1 - k) * z * 2.f);
                    px::line(dl, {q.x + z * 0.25f, q.y - z * 0.9f}, q, col, 2.f);
                }
            }
        }
    }
    std::erase_if(fxs, [&](const LiveFx& e) { return now - e.t0 > (e.f.type == FX_MISSILE ? 2.6 : e.f.type == FX_METEOR ? 1.8 : 0.8); });
}

// Little marks over a creature's head for each status it carries.
static void drawStatusIcons(ImDrawList* dl, ImVec2 p, float rad, const Creature& c, float time) {
    int n = 0;
    for (int i = 0; i < ST_COUNT; ++i) n += c.st[i] > 0 && i != ST_SPELLREC && i != ST_ACTREC;
    if (!n) return;
    const float r = std::max(3.2f, rad * 0.32f), gap = r * 2.3f;
    float x = p.x - gap * float(n - 1) * 0.5f;
    const float y = p.y - rad * 2.55f;
    for (int i = 0; i < ST_COUNT; ++i) {
        if (!c.st[i] || i == ST_SPELLREC || i == ST_ACTREC) continue;
        const float fade = c.st[i] < 40 ? float(c.st[i]) / 40.f : 1.f;
        const int a = int(255 * fade);
        switch (i) {
            case ST_BURN:
                px::tri(dl, {x - r * 0.8f, y + r}, {x + r * 0.8f, y + r}, {x + std::sin(time * 14.f) * r * 0.25f, y - r * 1.2f}, IM_COL32(255, 130, 30, a));
                px::tri(dl, {x - r * 0.4f, y + r}, {x + r * 0.4f, y + r}, {x, y - r * 0.3f}, IM_COL32(255, 230, 90, a));
                break;
            case ST_POISON: px::disc(dl, {x, y}, r, IM_COL32(110, 200, 60, a)), px::disc(dl, {x - r * 0.3f, y - r * 0.2f}, r * 0.25f, IM_COL32(20, 40, 10, a)), px::disc(dl, {x + r * 0.3f, y - r * 0.2f}, r * 0.25f, IM_COL32(20, 40, 10, a)); break;
            case ST_SHIELD: px::ring(dl, p, rad * 1.45f, IM_COL32(150, 210, 255, int(120 * fade)), 0, std::max(1.5f, rad * 0.12f)), px::disc(dl, p, rad * 1.45f, IM_COL32(150, 210, 255, int(28 * fade))); break;
            case ST_RAGE: dl->AddRectFilled({x - r * 0.22f, y - r}, {x + r * 0.22f, y + r * 0.3f}, IM_COL32(240, 60, 50, a)), px::disc(dl, {x, y + r * 0.8f}, r * 0.26f, IM_COL32(240, 60, 50, a)); break;
            case ST_INSPIRED: px::ngon(dl, {x, y}, r, IM_COL32(255, 226, 90, a), 5); break;
            case ST_ENCHANT: { const ImVec2 pxq_[4] = {{x, y - r}, {x + r * 0.7f, y}, {x, y + r}, {x - r * 0.7f, y}}; px::poly(dl, pxq_, 4, IM_COL32(120, 240, 220, a)); }; break;
            case ST_CURSE: px::disc(dl, {x, y}, r, IM_COL32(120, 60, 160, a)), px::ring(dl, {x, y}, r, IM_COL32(40, 20, 60, a), 0, 1.5f); break;
            case ST_SLEEP: dl->AddText(ImGui::GetFont(), r * 2.2f, {x - r * 0.6f, y - r * 1.2f - std::sin(time * 2.f) * r * 0.3f}, IM_COL32(200, 220, 255, a), "z"); break;
            case ST_SILENCE: px::disc(dl, {x, y}, r, IM_COL32(210, 210, 224, a)), px::line(dl, {x - r, y + r}, {x + r, y - r}, IM_COL32(220, 60, 60, a), std::max(1.5f, r * 0.3f)); break;
            case ST_SPELLREC: case ST_ACTREC: break; // timers only: no mark over the head
            case ST_TANTRUM: px::tri(dl, {x - r, y + r}, {x + r, y + r}, {x, y - r}, IM_COL32(255, 90, 60, a)), px::disc(dl, {x, y + r * 0.25f}, r * 0.22f, IM_COL32(255, 255, 255, a)); break;
            case ST_PREGNANT: px::disc(dl, {x, y}, r, IM_COL32(255, 200, 220, a)), px::disc(dl, {x, y}, r * 0.4f, IM_COL32(255, 150, 190, a)); break;
            case ST_SOUL: px::ring(dl, {x, y}, r, IM_COL32(120, 255, 170, a), 0, 1.6f), px::disc(dl, {x, y + std::sin(time * 4.f) * r * 0.3f}, r * 0.4f, IM_COL32(200, 255, 220, a)); break;
            case ST_CAFF: px::ngon(dl, {x, y}, r, IM_COL32(150, 90, 40, a), 5), px::disc(dl, {x, y}, r * 0.4f, IM_COL32(60, 30, 10, a)); break;
            case ST_POSSESSED: px::disc(dl, {x, y}, r, IM_COL32(80, 20, 100, a)), px::disc(dl, {x, y}, r * 0.5f, IM_COL32(255, 60, 255, a)); break;
            case ST_FOLLOWER: px::ring(dl, {x, y}, r, IM_COL32(180, 90, 220, a), 0, 1.4f); break;
            case ST_SING: px::disc(dl, {x - r * 0.3f, y + r * 0.45f}, r * 0.45f, IM_COL32(255, 230, 120, a)), px::line(dl, {x + r * 0.15f, y + r * 0.4f}, {x + r * 0.15f, y - r}, IM_COL32(255, 230, 120, a), std::max(1.f, r * 0.25f)), px::line(dl, {x + r * 0.15f, y - r}, {x + r * 0.9f, y - r * 0.6f}, IM_COL32(255, 230, 120, a), std::max(1.f, r * 0.25f)); break;
            case ST_SURPRISED: px::line(dl, {x, y - r}, {x, y + r * 0.3f}, IM_COL32(255, 230, 60, a), std::max(1.5f, r * 0.45f)), px::disc(dl, {x, y + r * 0.85f}, r * 0.28f, IM_COL32(255, 230, 60, a)); break;
            case ST_SPY: px::disc(dl, {x, y}, r, IM_COL32(40, 40, 52, a)), px::disc(dl, {x, y}, r * 0.45f, IM_COL32(255, 230, 120, a)), px::disc(dl, {x, y}, r * 0.2f, IM_COL32(20, 20, 30, a)); break;
            case ST_CAPTIVE: px::line(dl, {x - r, y - r * 0.6f}, {x + r, y - r * 0.6f}, IM_COL32(170, 170, 180, a), std::max(1.2f, r * 0.3f)), px::line(dl, {x - r, y + r * 0.6f}, {x + r, y + r * 0.6f}, IM_COL32(170, 170, 180, a), std::max(1.2f, r * 0.3f)), px::line(dl, {x, y - r}, {x, y + r}, IM_COL32(170, 170, 180, a), std::max(1.2f, r * 0.3f)); break;
            case ST_ONGUARD: px::ring(dl, {x, y}, r, IM_COL32(120, 190, 255, a), 0, 1.4f); break;
            case ST_RALLIED: px::line(dl, {x - r * 0.5f, y + r}, {x - r * 0.5f, y - r}, IM_COL32(230, 220, 190, a), std::max(1.f, r * 0.22f)), px::tri(dl, {x - r * 0.5f, y - r}, {x - r * 0.5f, y}, {x + r, y - r * 0.5f}, IM_COL32(240, 190, 60, a)); break;
            case ST_SCHEMING: { const ImVec2 q_[4] = {{x, y - r}, {x + r * 0.85f, y}, {x, y + r}, {x - r * 0.85f, y}}; px::poly(dl, q_, 4, IM_COL32(70, 40, 90, a)); px::disc(dl, {x, y}, r * 0.3f, IM_COL32(230, 90, 90, a)); } break;
            case ST_SUSPICIOUS: px::disc(dl, {x, y}, r, IM_COL32(40, 40, 55, a)), px::disc(dl, {x - r * 0.35f, y - r * 0.1f}, r * 0.2f, IM_COL32(255, 230, 90, a)), px::disc(dl, {x + r * 0.35f, y - r * 0.1f}, r * 0.2f, IM_COL32(255, 230, 90, a)); break; // a masked face
            case ST_PAIDTAX: px::disc(dl, {x, y}, r, IM_COL32(230, 190, 60, a)), px::ring(dl, {x, y}, r * 0.6f, IM_COL32(150, 110, 20, a), 0, 1.2f); break; // a coin
            case ST_FROZEN: { const ImVec2 q_[4] = {{x, y - r * 1.1f}, {x + r * 0.8f, y}, {x, y + r * 1.1f}, {x - r * 0.8f, y}}; px::poly(dl, q_, 4, IM_COL32(190, 235, 255, a)); px::line(dl, {x, y - r}, {x, y + r}, IM_COL32(255, 255, 255, a), std::max(1.f, r * 0.2f)); } break;
            case ST_STARVE: px::disc(dl, {x, y}, r, IM_COL32(150, 130, 100, a)), px::disc(dl, {x, y}, r * 0.45f, IM_COL32(40, 30, 20, a)); break;
            case ST_LOVE: px::disc(dl, {x - r * 0.45f, y - r * 0.2f}, r * 0.55f, IM_COL32(240, 80, 120, a)), px::disc(dl, {x + r * 0.45f, y - r * 0.2f}, r * 0.55f, IM_COL32(240, 80, 120, a)), px::tri(dl, {x - r, y}, {x + r, y}, {x, y + r * 1.1f}, IM_COL32(240, 80, 120, a)); break;
            case ST_FESTIVE: px::ngon(dl, {x, y}, r, IM_COL32(int(180 + 75 * std::sin(time * 7.f)), 90, int(160 + 90 * std::sin(time * 5.f + 2.f)), a), 6); break;
            case ST_DREAM: px::ring(dl, {x, y}, r, IM_COL32(150, 200, 255, a), 0, 1.6f); px::disc(dl, {x + r * 0.25f, y - r * 0.2f}, r * 0.45f, IM_COL32(40, 50, 90, a)); break;
            case ST_NIGHTMARE: px::disc(dl, {x, y}, r, IM_COL32(60, 20, 70, a)), px::disc(dl, {x - r * 0.35f, y - r * 0.15f}, r * 0.2f, IM_COL32(255, 80, 80, a)), px::disc(dl, {x + r * 0.35f, y - r * 0.15f}, r * 0.2f, IM_COL32(255, 80, 80, a)); break;
            case ST_AFTERGLOW: px::disc(dl, {x, y}, r, IM_COL32(255, 190, 120, int(a * 0.55f))), px::ring(dl, {x, y}, r * 0.8f + std::sin(time * 3.f) * r * 0.12f, IM_COL32(255, 235, 170, a), 0, 1.2f); break;
            case ST_BUDDING: px::disc(dl, {x - r * 0.35f, y}, r * 0.7f, IM_COL32(120, 230, 120, a)), px::disc(dl, {x + r * 0.45f, y - r * 0.2f}, r * 0.5f, IM_COL32(190, 255, 150, a)); break;
            case ST_CONFUSED: px::ring(dl, {x + std::cos(time * 5.f) * r * 0.2f, y}, r, IM_COL32(255, 230, 90, a), 0, 1.5f), px::ring(dl, {x, y}, r * 0.5f, IM_COL32(255, 230, 90, a), 0, 1.5f); break;
            case ST_CREEPED: px::disc(dl, {x, y}, r, IM_COL32(150, 50, 90, a)), px::disc(dl, {x - r * 0.3f, y - r * 0.2f}, r * 0.3f, IM_COL32(230, 130, 160, a)), px::disc(dl, {x + r * 0.35f, y + r * 0.3f}, r * 0.25f, IM_COL32(230, 130, 160, a)); break;
            case ST_BOUNTY: px::disc(dl, {x, y + r * 0.2f}, r * 0.8f, IM_COL32(230, 190, 60, a)), px::line(dl, {x, y - r * 0.6f}, {x, y - r}, IM_COL32(90, 170, 70, a), std::max(1.5f, r * 0.3f)), px::disc(dl, {x - r * 0.25f, y - r * 0.05f}, r * 0.22f, IM_COL32(255, 245, 190, a)); break;
            case ST_STUN:
                for (int k = 0; k < 3; ++k) px::disc(dl, {x + std::cos(time * 6.f + float(k) * 2.1f) * r, y + std::sin(time * 6.f + float(k) * 2.1f) * r * 0.45f}, r * 0.3f, IM_COL32(255, 230, 90, a));
                break;
        }
        x += gap;
    }
}

void App::drawWorld() {
    px::cell = std::max(2.f, std::round(zoom / 16.f)); // world shapes are drawn on the sprites' own pixel grid
    const float time = float(animNow);
    const float nightAmt = night(), season = w.season();
    const float nt[3] = {lerp(1.f, 0.56f, nightAmt), lerp(1.f, 0.62f, nightAmt), lerp(1.f, 0.86f, nightAmt)};
    const float winter = clamp01(1.f - std::fabs(season - 0.875f) / 0.125f), autumn = clamp01(1.f - std::fabs(season - 0.625f) / 0.125f);
    std::copy(nt, nt + 3, skyNight), skyWinter = winter, skyAutumn = autumn; // the ground itself is drawn by the map shader
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImVec2 lo = toTile({0, 0}), hi = toTile(disp);
    auto shadowText = [&](ImFont* f, float size, ImVec2 c, ImU32 col, const char* text) { // centred, readable on any ground
        ImVec2 ts = f->CalcTextSizeA(size, FLT_MAX, 0, text);
        ImVec2 p(c.x - ts.x * 0.5f, c.y);
        dl->AddRectFilled({p.x - 5, p.y - 1}, {p.x + ts.x + 5, p.y + ts.y + 1}, IM_COL32(12, 14, 20, 170));
        dl->AddText(f, size, p, col, text);
    };
    drawScenery(dl, lo, hi, time, nt, nightAmt);
    if (zoom >= 5) { // embers drift up from every burning tile
        int shown = 0;
        for (int i : w.burning) {
            if (!w.fire[i] || shown > 500) continue;
            const float tx = float(i % w.W), ty = float(i / w.W);
            if (tx < lo.x - 1 || ty < lo.y - 2 || tx > hi.x + 1 || ty > hi.y + 1) continue;
            ++shown;
            for (int k = 0; k < 2; ++k) {
                float ph = time * (0.5f + 0.3f * tileNoise(i, k)) + tileNoise(k, i);
                ph -= std::floor(ph);
                const ImVec2 p = toScreen(tx + 0.2f + 0.6f * tileNoise(i + 5, k) + std::sin(ph * 6.f + k) * 0.15f, ty + 0.4f - ph * 1.8f);
                px::disc(dl, p, std::max(1.2f, zoom * 0.05f), IM_COL32(255, int(190 - 100 * ph), 60, int(230 * (1.f - ph))));
            }
        }
    }
    if (zoom >= 8) {
        shadows.assign(size_t(w.W) * 2 * size_t(w.H) * 2, 0); // reuse the crowd grid: one headstone per half tile, or a battlefield turns into a black blot
        for (const Grave& g : w.graves) { // headstones where people fell, fading after three years
            if (w.tick - g.tick > 3 * YEAR || g.x < lo.x || g.y < lo.y || g.x > hi.x || g.y > hi.y) continue;
            if (shadows[size_t(std::clamp(int(g.y * 2), 0, w.H * 2 - 1)) * size_t(w.W) * 2 + size_t(std::clamp(int(g.x * 2), 0, w.W * 2 - 1))]++) continue;
            const ImVec2 p = toScreen(g.x, g.y);
            const float s = zoom * 0.16f;
            const int a = int(255 * (1.f - float(w.tick - g.tick) / (3 * YEAR)));
            dl->AddRectFilled({p.x - s - 1, p.y - s * 1.6f - 1}, {p.x + s + 1, p.y + s + 1}, IM_COL32(30, 30, 36, a)); // outline: a darker stone behind (AddRect's rounded outline renders as a blot here)
            dl->AddRectFilled({p.x - s, p.y - s * 1.6f}, {p.x + s, p.y + s}, IM_COL32(int(150 * nt[0]), int(150 * nt[1]), int(160 * nt[2]), a));
        }
    }
    if (!w.gs.loot.empty() && zoom >= 2.5f) drawLootPiles(dl, w, [&](float x, float y) { return toScreen(x, y); }, zoom, time, ImGui::GetIO().DisplaySize); // piles of kit where people fell (GearUi.cpp)
    if (zoom < 4) // too far out for buildings: a flag marks each settlement, bigger for towns and cities
        for (const Village& v : w.villages) {
            if (!v.alive || v.planned) continue;
            const Kingdom& k = w.kingdoms[v.kingdom - 1];
            const ImVec2 p = toScreen(v.x + 0.5f, v.y + 0.5f);
            const float s = 5.f + 2.5f * v.tier;
            px::line(dl, {p.x, p.y + s * 0.6f}, {p.x, p.y - s}, IM_COL32(20, 20, 26, 255), 2.f);
            const float fw = anim.on ? std::sin(time * 4.f + v.x * 0.7f) * s * 0.18f : 0.f; // the pennant ripples
            px::tri(dl, {p.x, p.y - s}, {p.x, p.y - s * 0.2f}, {p.x + s, p.y - s * 0.6f + fw}, IM_COL32(int(k.r * nt[0]), int(k.g * nt[1]), int(k.b * nt[2]), 255));
            px::triRing(dl, {p.x, p.y - s}, {p.x, p.y - s * 0.2f}, {p.x + s, p.y - s * 0.6f + fw}, IM_COL32(20, 20, 26, 255));
            { // the realm banner's emblem colour as a dot on the cloth, and its darker cloth as a hem (W1)
                const BannerLookW1 bl = bannerLookW1(realmBannerSeed(k), k.r, k.g, k.b);
                px::disc(dl, {p.x + s * 0.3f, p.y - s * 0.62f + fw * 0.3f}, std::max(1.f, s * 0.14f), bl.emblem);
                if (bl.texture % 2) px::line(dl, {p.x + 1.f, p.y - s * 0.25f}, {p.x + s * 0.55f, p.y - s * 0.4f + fw * 0.5f}, bl.dark, std::max(1.f, s * 0.12f));
            }
        }
    if (const Village* v = w.village(selectedVillage)) px::ring(dl, toScreen(v->x + 0.5f, v->y + 0.5f), 7 * zoom, IM_COL32(255, 255, 255, 200), 0, 2.f);

    drawBattleMarkers(dl, w, [&](float x, float y) { return toScreen(x, y); }, zoom, time, disp);
    drawSeaLife(dl, w, [&](float x, float y) { return toScreen(x, y); }, zoom, disp, time, nt); // boats, wrecks and whirlpools sit under the creatures (settlers ride in them)
    auto C = [&](int r, int g, int b, int a = 255) { return IM_COL32(int(r * nt[0]), int(g * nt[1]), int(b * nt[2]), a); };
    const Creature* sel = nullptr;
    const Creature* hover = nullptr; // whoever is under the mouse gets a name tag
    const ImVec2 mouseTile = toTile(ImGui::GetIO().MousePos);
    float hoverD = std::max(1.f, 14.f / zoom);
    hoverD *= hoverD;
    shadows.assign(size_t(w.W) * 2 * size_t(w.H) * 2, 0);
    if (anim.on) anim.begin(w, animNow, frameDt, camX, camY, zoom, disp), anim.drawGround(dl, nt);
    auto nightMul = [&](ImU32 col) { return IM_COL32(int(((col >> 0) & 255) * nt[0]), int(((col >> 8) & 255) * nt[1]), int(((col >> 16) & 255) * nt[2]), 255); };
    for (const Creature& c : w.cr) {
        if (c.id == selected) sel = &c;
        if (float d = (c.x - mouseTile.x) * (c.x - mouseTile.x) + (c.y - mouseTile.y) * (c.y - mouseTile.y); d < hoverD) hoverD = d, hover = &c;
        if (c.x < lo.x - 2 || c.y < lo.y - 2 || c.x > hi.x + 2 || c.y > hi.y + 2) continue;
        const KindDef& k = w.kinds[c.kind];
        ImVec2 p = toScreen(c.x, c.y);
        float rad = k.size * zoom * (isFolk(c.kind) || c.kind == K_UNDEAD ? 1.55f : 1.3f) * (c.age < k.adultAge ? 0.5f + 0.2f * c.age / std::max(0.1f, k.adultAge) : 1.f) * w.mod(c, &CrMods::size);
        const Kingdom* realm = c.village && w.villages[c.village - 1].alive ? &w.kingdoms[w.villages[c.village - 1].kingdom - 1] : nullptr;
        if (c.kind == K_DUNEWYRM && c.amount) { // burrowed: only a mound of sand shows
            if (rad >= 2.5f) px::disc(dl, {p.x, p.y + rad * 0.3f}, rad * 0.8f, C(196, 160, 100, 170));
            continue;
        }
        if (rad < 2.5f) { // zoomed out: a dot you can still see against the land
            ImU32 col = realm ? C(realm->r, realm->g, realm->b) : C(k.r, k.g, k.b);
            if (k.aquatic) dl->AddRectFilled({p.x - 1, p.y - 1}, {p.x + 1, p.y + 1}, C(k.r, k.g, k.b, 110)); // fish: faint, they are background life
            else if (c.kind == K_DRAGON) px::tri(dl, {p.x - 4, p.y + 3}, {p.x + 4, p.y + 3}, {p.x, p.y - 4}, C(k.r, k.g, k.b));
            else if (isMonster(c.kind)) px::ngon(dl, p, 3.f, C(k.r, k.g, k.b), 4);
            else if (isFolk(c.kind) && c.job == J_SOLDIER && !c.sail) { // a soldier: a bigger dark-backed dot, so armies read as columns and lines against the villagers
                dl->AddRectFilled({p.x - 2.5f, p.y - 2.5f}, {p.x + 2.5f, p.y + 2.5f}, C(20, 16, 14, 230));
                dl->AddRectFilled({p.x - 1.5f, p.y - 1.5f}, {p.x + 1.5f, p.y + 1.5f}, col);
            } else dl->AddRectFilled({p.x - 1.5f, p.y - 1.5f}, {p.x + 1.5f, p.y + 1.5f}, c.sail ? C(250, 250, 250) : col);
            continue;
        }
        const bool folk = isFolk(c.kind);
        uint8_t& crowd = shadows[size_t(std::clamp(int(c.y * 2), 0, w.H * 2 - 1)) * size_t(w.W) * 2 + size_t(std::clamp(int(c.x * 2), 0, w.W * 2 - 1))];
        const bool walking = std::hypot(c.tx - c.x, c.ty - c.y) > 0.1f && !c.frozen;
        const unsigned tool = folk && c.age >= k.adultAge && c.job == J_FOOD ? 1u : c.job == J_WOOD ? 2u : c.job == J_STONE ? 3u : 0u;
        unsigned flags = (crowd++ >= 2 ? CF_NOSHADOW : 0) | (folk && c.kills >= 15 ? CF_HERO : 0) | (folk && c.job == J_SOLDIER ? CF_SOLDIER : 0) | (folk && w.paragon(c) ? CF_PARAGON : 0) | (realm && realm->king == c.id ? CF_KING : 0) |
                         (zoom >= 8 ? unsigned(c.carry) << CF_CARRY_SHIFT : 0) | (walking ? CF_MOVING : 0) | (folk && zoom >= 8 ? tool << CF_TOOL_SHIFT : 0) | (folk && realm ? (std::min(3u, unsigned(realm->age)) << CF_TIER_SHIFT) | (realm->age >= 4 ? unsigned(CF_TIER4) : 0u) : 0u) | (folk ? unsigned(c.calling & 7) << CF_CALL_SHIFT : 0u);
        const ImU32 trimRaw = realm ? IM_COL32(realm->r, realm->g, realm->b, 255) : c.kind == K_UNDEAD ? IM_COL32(70, 84, 70, 255) : IM_COL32(214, 214, 214, 255);
        ImU32 trim = nightMul(trimRaw);
        Anim::Out ao;
        float face = c.tx < c.x ? -1.f : 1.f;
        const AnimPose* pose = nullptr;
        if (anim.on) { // gliding position, walk cycle, idle, drops, hits: see Anim.hpp
            anim.pose(c, w, rad / zoom, trimRaw, ao);
            p = toScreen(ao.x, ao.y), face = ao.face, pose = &ao.pose;
            if (ao.pose.moving) flags |= CF_MOVING; else flags &= ~unsigned(CF_MOVING);
        }
        float tn[3] = {nt[0], nt[1], nt[2]};
        if (c.sub && c.sub <= w.subspecies.size()) { // a strain: tinted by its own colour
            const Subspecies& sp = w.subspecies[c.sub - 1];
            tn[0] *= float(sp.r) / 255.f, tn[1] *= float(sp.g) / 255.f, tn[2] *= float(sp.b) / 255.f;
        }
        if (c.kind == K_DRAGONEGG && c.kills && c.kills <= K_COUNT) { // an animal's egg takes a hint of its species' colour
            const KindDef& hk = w.kinds[c.kills - 1];
            tn[0] *= 0.55f + 0.45f * float(hk.r) / 255.f, tn[1] *= 0.55f + 0.45f * float(hk.g) / 255.f, tn[2] *= 0.55f + 0.45f * float(hk.b) / 255.f;
        }
        if (c.traits & TR_ALBINO) tn[0] = tn[0] * 0.55f + 0.45f * nt[0], tn[1] = tn[1] * 0.55f + 0.45f * nt[1], tn[2] = tn[2] * 0.55f + 0.45f * nt[2]; // washed pale
        if ((c.traits & TR_LUMINOUS) || (c.sub && (w.genesOf(c) & GN_GLOW))) { // glows: a soft halo that shows most at night
            const float glow = 0.25f + 0.75f * (1.f - nt[0]);
            px::disc(dl, p, rad * 2.4f, IM_COL32(150, 255, 210, int(40 * glow)));
            px::disc(dl, p, rad * 1.5f, IM_COL32(190, 255, 230, int(60 * glow)));
        }
        if (c.job == J_SOLDIER && zoom >= 5 && w.mounted(c)) { // a horseman: the horse under him, the rider lifted into the saddle
            const bool mv = (flags & CF_MOVING) != 0;
            const std::string hn = std::string("b_horse_") + (face > 0 ? "r_" : "l_") + std::to_string(mv ? int(time * 9.f + float(c.id)) & 1 : 0);
            const ImU32 nightTint = IM_COL32(int(255 * nt[0]), int(255 * nt[1]), int(255 * nt[2]), 255);
            PixelBuildings::instance().draw(dl, hn, {p.x, p.y + rad * 0.9f}, rad * 3.4f, nightTint, trimRaw);
            p.y -= rad * 0.55f;
        }
        drawCreature(dl, p, rad, c.kind, C(k.r, k.g, k.b), trim, face, time, flags, tn, c.id, pose);
        if (c.kind == K_ROOTWALKER && w.rooted(c)) { // Taking Roots: roots fan out into the ground under its feet
            for (int k = -2; k <= 2; ++k) px::line(dl, {p.x, p.y + rad * 0.7f}, {p.x + float(k) * rad * 0.5f, p.y + rad * (1.05f + 0.1f * float(std::abs(k)))}, IM_COL32(112, 84, 52, 230), std::max(1.f, rad * 0.1f));
        }
        if (zoom >= 9 && (c.traits & (TR_EYEPATCH | TR_SCARRED))) { // cosmetic marks on the face
            const float f = face;
            if (c.traits & TR_EYEPATCH) dl->AddRectFilled({p.x + f * rad * 0.28f - rad * 0.12f, p.y - rad * 0.55f - rad * 0.12f}, {p.x + f * rad * 0.28f + rad * 0.12f, p.y - rad * 0.55f + rad * 0.12f}, IM_COL32(20, 16, 20, 255));
            if (c.traits & TR_SCARRED) px::line(dl, {p.x + f * rad * 0.1f, p.y - rad * 0.8f}, {p.x + f * rad * 0.4f, p.y - rad * 0.3f}, IM_COL32(230, 120, 110, 255), std::max(1.f, rad * 0.08f));
        }
        if (zoom >= 9) drawStatusIcons(dl, p, rad, c, time);
        if (zoom >= 12 && c.lvl >= 5) { // rank chevrons: one per five levels, bronze, silver, gold, white
            const int n = c.lvl / 5;
            const ImU32 col = n == 1 ? IM_COL32(205, 140, 80, 255) : n == 2 ? IM_COL32(210, 215, 225, 255) : n == 3 ? IM_COL32(250, 210, 70, 255) : IM_COL32(255, 255, 255, 255);
            const float cw = std::max(2.f, rad * 0.3f), th = std::max(1.2f, rad * 0.1f);
            for (int i = 0; i < n; ++i) {
                const float cy = p.y + rad * 0.9f - float(i) * cw * 0.9f, cxx = p.x + rad * 1.15f;
                px::line(dl, {cxx - cw, cy}, {cxx, cy - cw * 0.7f}, col, th), px::line(dl, {cxx, cy - cw * 0.7f}, {cxx + cw, cy}, col, th);
            }
        }
        if (c.sick) px::disc(dl, {p.x - rad, p.y - rad}, std::max(2.5f, rad * 0.4f), IM_COL32(120, 230, 60, 255));
        if (c.mad) px::ring(dl, p, rad * 1.3f + 3, IM_COL32(200, 70, 240, 255), 0, 2.f);
        const float mh = w.maxHp(c);
        if (zoom >= 12 && c.hp < mh * 0.99f) {
            float bw = rad * 1.2f, by = p.y - rad * 2.1f - 5;
            dl->AddRectFilled({p.x - bw, by}, {p.x + bw, by + 3}, IM_COL32(0, 0, 0, 160));
            dl->AddRectFilled({p.x - bw, by}, {p.x - bw + 2 * bw * clamp01(c.hp / mh), by + 3}, IM_COL32(110, 220, 110, 255));
        }
    }
    if (anim.on) { // the dead finish their animation; particles over everything
        for (const Anim::Ghost& g : anim.ghosts) {
            AnimPose gp;
            bool live = false;
            anim.ghostPose(g, gp, live);
            const ImVec2 gpos = toScreen(g.x, g.y);
            const float grad = g.radT * zoom;
            if (!live || grad < 3.f || gpos.x < -grad * 3 || gpos.y < -grad * 3 || gpos.x > disp.x + grad * 3 || gpos.y > disp.y + grad * 3) continue;
            const KindDef& gk = w.kinds[g.kind];
            drawCreature(dl, gpos, grad, g.kind, C(gk.r, gk.g, gk.b), nightMul(g.trim), g.face, time, 0, nt, g.seed, &gp);
        }
        anim.drawAir(dl, nt);
        anim.end(w);
    }
    if (sel) {
        if (follow) camX = sel->x, camY = sel->y;
        ImVec2 p = toScreen(sel->x, sel->y);
        px::ring(dl, p, std::max(9.f, w.kinds[sel->kind].size * zoom * 1.7f + 4), IM_COL32(255, 255, 255, 255), 0, 2.f);
    } else
        selected = 0, follow = false;

    for (const Hazard& h : w.hazards) { // rain cloud: streaks under a bank of grey puffs
        if (h.type != H_RAIN && (h.type < H_SNOWC || h.type > H_LAVAC)) continue;
        const ImVec2 p = toScreen(h.x, h.y);
        const float R = h.r * zoom;
        if (p.x < -2 * R || p.y < -2 * R || p.x > disp.x + 2 * R || p.y > disp.y + 2 * R) continue;
        const float fade = clamp01(h.life / 120.f);
        static const ImU32 dropCol[9] = {IM_COL32(150, 190, 255, 170), IM_COL32(246, 250, 255, 220), IM_COL32(150, 230, 90, 190), IM_COL32(255, 140, 50, 220), IM_COL32(255, 170, 220, 200),
                                         IM_COL32(255, 70, 60, 220), IM_COL32(200, 150, 255, 220), IM_COL32(150, 140, 130, 200), IM_COL32(255, 90, 20, 230)};
        static const float puff[9][3] = {{196, 202, 214}, {232, 238, 248}, {150, 188, 120}, {104, 58, 52}, {226, 196, 240}, {190, 70, 64}, {170, 130, 230}, {96, 92, 90}, {160, 60, 30}};
        const int kindIdx = h.type == H_RAIN ? 0 : h.type - H_SNOWC + 1;
        if (zoom >= 3)
            for (int s = 0; s < 40; ++s) {
                const float fall = tileNoise(s, 11) + time * (h.type == H_SNOWC ? 0.6f : 1.6f);
                const ImVec2 q(p.x + (tileNoise(s, 4) - 0.5f) * 1.8f * R + (h.type == H_SNOWC ? std::sin(time + s) * zoom * 0.3f : 0.f), p.y + (tileNoise(s, 8) - 0.5f) * 1.6f * R + (fall - std::floor(fall)) * zoom * 2);
                const ImU32 dc = (dropCol[kindIdx] & ~IM_COL32_A_MASK) | (ImU32(int(float((dropCol[kindIdx] >> IM_COL32_A_SHIFT) & 255) * fade)) << IM_COL32_A_SHIFT);
                if (h.type == H_SNOWC || h.type == H_LIFEC || h.type == H_MAGICC || h.type == H_ASHC) px::disc(dl, q, std::max(1.5f, zoom * 0.1f), dc);
                else px::line(dl, {q.x + zoom * 0.2f, q.y - zoom * 0.8f}, q, dc, 1.5f);
                if (anim.on && zoom >= 6 && (h.type == H_RAIN || h.type == H_ACIDC) && fall - std::floor(fall) > 0.9f) { // a drop lands: a little ring
                    const float sp = (fall - std::floor(fall) - 0.9f) * 10.f;
                    px::ellipseRing(dl, q, {zoom * 0.14f * sp + 1.f, zoom * 0.06f * sp + 0.5f}, (dc & ~IM_COL32_A_MASK) | (ImU32(int(150.f * (1.f - sp) * fade)) << IM_COL32_A_SHIFT), 0, 0, 1.f);
                }
            }
        const int style = int(h.seed) % 3; // each cloud is smooth, lumpy or fluffy: 5, 9 or 13 puffs
        const int nPuff = style == 0 ? 5 : style == 1 ? 9 : 13;
        for (int s = 0; s < nPuff; ++s) {
            const float a = s * 0.7f, rr = R * (0.2f + 0.55f * tileNoise(s, 21)) * (style == 0 ? 0.8f : 1.f);
            const ImVec2 pc(p.x + std::cos(a) * rr + std::sin(time * 0.3f + s) * 4, p.y + std::sin(a) * rr * (style == 0 ? 0.35f : 0.6f) - R * 0.2f);
            const float pw = R * (style == 0 ? 0.9f : style == 1 ? 0.55f + 0.2f * tileNoise(s, 31) : 0.4f + 0.2f * tileNoise(s, 31)) * 3.2f;
            PixelBuildings::instance().drawBox(dl, "b_puff_" + std::to_string(style * 2 + (s & 1)), pc, pw, IM_COL32(int(puff[kindIdx][0] * nt[0]), int(puff[kindIdx][1] * nt[1]), int(puff[kindIdx][2] * nt[2]), int((style == 2 ? 130 : 150) * fade))); // hand-drawn puffs, tinted by the cloud's colour
        }
    }
    for (const Hazard& h : w.hazards) { // geysers: a pixel plume bubbling up from a stone vent
        if (h.type != H_GEYSER && h.type != H_ACIDGEYSER) continue;
        const ImVec2 p = toScreen(h.x, h.y);
        if (p.x < -3 * zoom || p.y < -4 * zoom || p.x > disp.x + 3 * zoom || p.y > disp.y + 3 * zoom) continue;
        const std::string nm = std::string(h.type == H_GEYSER ? "b_geyser_" : "b_acid_geyser_") + std::to_string(int(time * 7.f + h.x) % 3);
        PixelBuildings::instance().draw(dl, nm, {p.x, p.y + zoom * 0.5f}, zoom * 2.2f, IM_COL32_WHITE, IM_COL32_WHITE);
    }
    for (const Hazard& h : w.hazards) { // ward: a shimmering dome with runes circling its rim
        if (h.type != H_WARD) continue;
        const ImVec2 p = toScreen(h.x, h.y);
        const float R = h.r * zoom, fade = clamp01(h.life / 180.f);
        if (p.x < -R || p.y < -R || p.x > disp.x + R || p.y > disp.y + R) continue;
        px::disc(dl, p, R, IM_COL32(150, 190, 255, int(26 * fade)));
        px::ring(dl, p, R, IM_COL32(190, 220, 255, int(170 * fade)), 0, 2.f);
        px::ring(dl, p, R * (0.94f - 0.04f * std::sin(time * 2.f)), IM_COL32(190, 220, 255, int(60 * fade)), 0, 1.5f);
        for (int s = 0; s < 8; ++s) {
            const float a = time * 0.5f + s * TAU / 8.f;
            px::ngon(dl, {p.x + std::cos(a) * R, p.y + std::sin(a) * R}, std::max(2.5f, zoom * 0.18f), IM_COL32(220, 240, 255, int(220 * fade)), 4);
        }
    }
    for (const Hazard& h : w.hazards) { // locusts: a dark, seething cloud of specks
        if (h.type != H_LOCUST) continue;
        const ImVec2 p = toScreen(h.x, h.y);
        const float R = (h.r + 1) * zoom;
        for (int s = 0; s < 90; ++s) {
            const float a = tileNoise(s, 13) * TAU + time * (0.6f + tileNoise(s, 17)), rr = R * std::sqrt(tileNoise(s, 19)) * (0.8f + 0.2f * std::sin(time * 3.f + s));
            px::disc(dl, {p.x + std::cos(a) * rr, p.y + std::sin(a) * rr}, std::max(1.2f, zoom * 0.09f), IM_COL32(40, 46, 20, 220));
        }
    }
    for (const Hazard& h : w.hazards) { // tornado: a pixel funnel that spins, with debris flung around it
        if (h.type != H_TORNADO) continue;
        const ImVec2 p = toScreen(h.x, h.y);
        const float width = (h.r + 1) * zoom * 1.6f;
        const int frame = int(time * 9.f) & 3;
        PixelBuildings::instance().drawBox(dl, "b_tornado_" + std::to_string(frame), {p.x, p.y - width * 0.45f}, width, IM_COL32(255, 255, 255, 235));
        for (int k = 0; k < 6; ++k) {
            const float ang = time * (3.f + float(k) * 0.5f) + float(k) * 1.1f, rr = width * (0.45f + 0.1f * float(k % 3));
            px::dot(dl, p.x + std::cos(ang) * rr, p.y - width * 0.1f * float(k) + std::sin(ang) * rr * 0.25f, px::cell, px::cell * 1.5f, IM_COL32(110, 84, 58, 230));
        }
    }
    { // buildings picked out: the selected one and any flashed by a search, in a pulsing pixel frame
        auto frame = [&](int tile, ImU32 col, float grow) {
            const float tx = float(tile % w.W), ty = float(tile / w.W);
            const ImVec2 a = toScreen(tx - grow, ty - grow - 0.9f), b = toScreen(tx + 1.f + grow, ty + 1.f + grow);
            const float arm = std::max(4.f, zoom * 0.45f), th = std::max(2.f, zoom * 0.12f);
            const ImVec2 pts[4] = {a, {b.x, a.y}, b, {a.x, b.y}};
            for (int i = 0; i < 4; ++i) {
                const ImVec2 p = pts[i];
                const float sx = (i == 0 || i == 3) ? 1.f : -1.f, sy = i < 2 ? 1.f : -1.f;
                px::line(dl, p, {p.x + sx * arm, p.y}, col, th), px::line(dl, p, {p.x, p.y + sy * arm}, col, th);
            }
        };
        const float pulse = 0.5f + 0.5f * std::sin(time * 6.f);
        if (ImGui::GetTime() < bldMarkUntil)
            for (int t : bldMarks)
                if (w.bld[size_t(t)]) frame(t, IM_COL32(255, int(200 + 55 * pulse), 90, 255), 0.1f + 0.25f * pulse);
        if (selectedBuilding >= 0 && w.bld[size_t(selectedBuilding)]) frame(selectedBuilding, IM_COL32(255, 255, 255, 255), 0.12f);
    }
    drawFx(dl);
    drawWorldFx(dl, w, [&](float x, float y) { return toScreen(x, y); }, zoom, disp, time, nt, nightAmt); // weather, cataclysms, lovers, captains
    drawAdventureFx(dl, w, [&](float x, float y) { return toScreen(x, y); }, zoom, disp, time, nt, nightAmt); // ruin auras, lights, merchants, party pennants
    if (hover && zoom >= 5 && !ImGui::GetIO().WantCaptureMouse) {
        const KindDef& hk = w.kinds[hover->kind];
        ImVec2 p = toScreen(hover->x, hover->y);
        shadowText(ImGui::GetFont(), ImGui::GetFontSize() * 0.85f, {p.x, p.y - hk.size * zoom * 2.2f - ImGui::GetFontSize()}, IM_COL32(255, 240, 200, 255),
                   isFolk(hover->kind) ? w.nameOf(*hover).c_str() : hk.name);
    }
    // Ambience: flocks of birds by day, drifting snow in winter. Pure decoration, computed from the clock.
    if (zoom >= 4 && nightAmt < 0.5f)
        for (int f = 0; f < 6; ++f) {
            const float sp = 1.2f + f * 0.25f, ang = f * 1.1f;
            float bx = std::fmod(tileNoise(f, 3) * w.W + std::cos(ang) * time * sp, float(w.W)), by = std::fmod(tileNoise(f, 9) * w.H + std::sin(ang) * time * sp, float(w.H));
            if (bx < 0) bx += w.W;
            if (by < 0) by += w.H;
            for (int b = 0; b < 5; ++b) {
                ImVec2 p = toScreen(bx + (b - 2) * 1.1f * std::sin(ang) - std::abs(b - 2) * 0.9f * std::cos(ang), by - (b - 2) * 1.1f * std::cos(ang) - std::abs(b - 2) * 0.9f * std::sin(ang));
                if (p.x < 0 || p.y < 0 || p.x > disp.x || p.y > disp.y) continue;
                const float s = std::max(3.f, zoom * 0.35f), flap = std::sin(time * 9.f + b + f) * s * 0.5f;
                px::line(dl, {p.x - s, p.y - flap}, p, IM_COL32(30, 30, 40, 210), 1.6f), px::line(dl, p, {p.x + s, p.y - flap}, IM_COL32(30, 30, 40, 210), 1.6f);
            }
        }
    if (winter > 0.15f)
        for (int s = 0; s < 140; ++s) {
            const float fall = tileNoise(s, 5) + time * (0.05f + 0.05f * tileNoise(s, 7));
            const ImVec2 p(tileNoise(s, 1) * disp.x + std::sin(time * 0.8f + s) * 18, (fall - std::floor(fall)) * disp.y);
            px::disc(dl, p, 1.2f + 1.6f * tileNoise(s, 2), IM_COL32(255, 255, 255, int(190 * winter)));
        }

    // Names: realms when zoomed out (at their oldest village), villages when zoomed in.
    std::vector<bool> named(w.kingdoms.size() + 1, false);
    for (const Village& v : w.villages) {
        if (!v.alive || v.planned) continue;
        const Kingdom& k = w.kingdoms[v.kingdom - 1];
        ImVec2 p = toScreen(v.x + 0.5f, v.y + 1.6f);
        if (zoom >= 5) {
            shadowText(ImGui::GetFont(), ImGui::GetFontSize() * 0.9f, p, IM_COL32(255, 255, 255, 255), v.name.c_str());
            if (w.isCapital(v)) { // a gold crown beside the capital's name
                const float tw = ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize() * 0.9f, 1e9f, 0.f, v.name.c_str()).x;
                PixelBuildings::instance().drawIcon(dl, "i_capital", {p.x - tw * 0.5f - 11.f * scale, p.y + 7.f * scale}, 16.f * scale);
            }
        }
        else if (!named[k.id]) shadowText(bold, ImGui::GetFontSize(), p, IM_COL32(k.r, k.g, k.b, 255), k.name.c_str());
        named[k.id] = true;
        if (v.capture > 0 && v.captor && v.captor <= w.kingdoms.size() && v.captor != v.kingdom && zoom >= 3) { // under siege: the attacker's colour creeps over the village in diagonal stripes, with a progress bar
            const Kingdom& ck = w.kingdoms[v.captor - 1];
            const float prog = clamp01(float(v.capture) / 30.f), Rr = (3.5f + std::sqrt(float(v.houses + v.farms)) * 0.9f) * zoom;
            const ImVec2 hc = toScreen(v.x + 0.5f, v.y + 0.5f);
            if (hc.x > -Rr && hc.y > -Rr && hc.x < disp.x + Rr && hc.y < disp.y + Rr) {
                const float step = std::max(8.f, zoom * 0.9f);
                dl->PushClipRect({hc.x - Rr, hc.y - Rr}, {hc.x + Rr, hc.y + Rr}, true);
                for (float o = -2.f * Rr; o < 2.f * Rr; o += step * 2.f) // the stripes fill in as the siege goes on
                    if (o + 2.f * Rr < 4.f * Rr * prog) px::line(dl, {hc.x - Rr + o, hc.y + Rr}, {hc.x + Rr + o, hc.y - Rr}, IM_COL32(ck.r, ck.g, ck.b, 90), std::max(3.f, zoom * 0.35f));
                dl->PopClipRect();
            }
            const float bw = 70.f, bh = 6.f;
            dl->AddRectFilled({p.x - bw * 0.5f, p.y + 16.f}, {p.x + bw * 0.5f, p.y + 16.f + bh}, IM_COL32(0, 0, 0, 170));
            dl->AddRectFilled({p.x - bw * 0.5f, p.y + 16.f}, {p.x - bw * 0.5f + bw * prog, p.y + 16.f + bh}, IM_COL32(ck.r, ck.g, ck.b, 255));
            char pc[32];
            std::snprintf(pc, sizeof pc, "Captured %d%%", int(prog * 100.f));
            shadowText(ImGui::GetFont(), ImGui::GetFontSize() * 0.75f, {p.x, p.y + 24.f}, IM_COL32(255, 200, 190, 255), pc);
        }
    }

    ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse && tool.type != TL_INSPECT) { // brush outline
        ImVec2 t = toTile(io.MousePos);
        float r = std::max(0.5f, float(brush));
        if (tool.type == TL_POWER) {
            int p = tool.arg;
            r = p >= PW_BUILD0 && !isBigPower(Power(p)) ? 0.5f : p == P_LIGHTNING || p == P_DISCORD || p == P_HARMONY ? 1.f : p == P_METEOR ? std::max(3, brush) + 2.f : p == P_BOMB ? std::max(2, brush) + 0.f
                : p == P_QUAKE ? std::max(6, brush * 2) + 0.f : p == P_VOLCANO ? std::max(4, brush) + 0.f : r;
        }
        px::ring(dl, toScreen(std::floor(t.x) + 0.5f, std::floor(t.y) + 0.5f), (r + 0.5f) * zoom, IM_COL32(255, 255, 255, 220), 0, 1.5f);
    }
}

// A realm's banner: a pixel-art pennant made from its colour and a frame, cloth and symbol chosen by its id (BannerW1.cpp), so every realm is recognisable.
void drawBanner(ImDrawList* dl, ImVec2 p, float cell, const Kingdom& k) { drawBannerW1(dl, p, cell, realmBannerSeed(k), k.r, k.g, k.b); }

bool App::toolButton(const Tool& t) {
    const ImVec2 size(92 * scale, 62 * scale);
    ImGui::PushID(&t);
    bool clicked = ImGui::InvisibleButton("##tool", size);
    bool hovered = ImGui::IsItemHovered();
    bool active = tool.type == t.type && tool.arg == t.arg;
    ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(a, b, active ? IM_COL32(74, 64, 40, 255) : hovered ? IM_COL32(62, 72, 94, 255) : IM_COL32(40, 46, 60, 255));
    if (active) dl->AddRect(a, b, kAccent, 0.f, 0, 2.f);
    ImVec2 mid((a.x + b.x) * 0.5f, a.y + 22 * scale);
    if (t.type == TL_TERRAIN) {
        const TileDef& d = kTiles[t.arg];
        std::string tn = "i_t_";
        for (const char* ch = d.name; *ch; ++ch) tn += *ch == ' ' ? '_' : char(std::tolower(static_cast<unsigned char>(*ch)));
        if (!PixelBuildings::instance().drawIcon(dl, tn, {mid.x, mid.y + 1 * scale}, 36 * scale)) { // a pixel tile of the ground, or a plain swatch
            dl->AddRectFilled({mid.x - 16 * scale, mid.y - 11 * scale}, {mid.x + 16 * scale, mid.y + 11 * scale}, IM_COL32(d.r, d.g, d.b, 255));
            dl->AddRect({mid.x - 16 * scale, mid.y - 11 * scale}, {mid.x + 16 * scale, mid.y + 11 * scale}, IM_COL32(0, 0, 0, 90));
        }
    } else if (t.type == TL_SPAWN) {
        const KindDef& d = kKinds[t.arg];
        static const float day[3] = {1, 1, 1};
        const bool tall = isFolk(t.arg) || t.arg == K_UNDEAD || t.arg == K_TROLL; // upright figures sit lower
        drawCreature(dl, {mid.x, mid.y + (tall ? 4 : 2) * scale}, (tall ? 8.5f : t.arg == K_DRAGON ? 9 : 7 + d.size * 6) * scale, t.arg, IM_COL32(d.r, d.g, d.b, 255),
                     t.arg == K_UNDEAD ? IM_COL32(70, 84, 70, 255) : kAccent, 1, 0, 0, day);
    } else {
        std::string iconName = "i_";
        if (t.type == TL_POWER && t.arg >= PW_BUILD0 && size_t(t.arg - PW_BUILD0) < placeables().size()) iconName = placeables()[size_t(t.arg - PW_BUILD0)].sprite; // the building's own picture
        else for (const char* ch = t.name; *ch; ++ch)
            if (*ch != '\'') iconName += *ch == ' ' ? '_' : char(std::tolower(static_cast<unsigned char>(*ch)));
        if (!PixelBuildings::instance().drawIcon(dl, iconName, mid, 40 * scale)) { // no pixel icon yet: fall back to the font glyph
            ImVec2 ts = ImGui::CalcTextSize(t.icon);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 1.5f, {mid.x - ts.x * 0.75f, mid.y - ts.y * 0.75f}, kAccent, t.icon);
        }
    }
    ImVec2 ts = ImGui::CalcTextSize(t.name);
    dl->AddText({(a.x + b.x - ts.x) * 0.5f, b.y - ts.y - 5 * scale}, ImGui::GetColorU32(ImGuiCol_Text), t.name);
    const char* locked = lockWhy(t);
    if (locked) { // Progression mode or a gods-only scenario: dimmed, with a padlock
        dl->AddRectFilled(a, b, IM_COL32(10, 12, 20, 165));
        PixelBuildings::instance().drawIcon(dl, "i_lock", {b.x - 13 * scale, a.y + 15 * scale}, 20 * scale);
    }
    if (hovered) ImGui::SetTooltip("%s", locked ? locked : t.help);
    ImGui::PopID();
    if (clicked && locked) toast = locked, toastUntil = ImGui::GetTime() + 4;
    else if (clicked) tool = active ? kInspect : t; // clicking the active tool puts it away
    return clicked && !locked;
}

void App::drawMenu() {
    ImGuiIO& io = ImGui::GetIO();
    const ImVec2 disp = io.DisplaySize;
    ImDrawList* bg = ImGui::GetBackgroundDrawList();
    bg->AddRectFilledMultiColor({0, 0}, disp, IM_COL32(8, 10, 18, 235), IM_COL32(8, 10, 18, 120), IM_COL32(8, 10, 18, 40), IM_COL32(8, 10, 18, 200));
    const float panelW = std::min(disp.x * 0.9f, (menuPage == 3 ? 860.f : 460.f) * scale);
    ImGui::SetNextWindowPos({std::max(24.f * scale, disp.x * 0.07f), disp.y * 0.5f}, 0, {0, 0.5f});
    ImGui::SetNextWindowSize({panelW, 0});
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
    ImGui::Begin("menu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleColor(2);
    ImGui::PushFont(bold);
    ImGui::SetWindowFontScale(3.4f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kAccent), "DEMIURGE");
    ImGui::SetWindowFontScale(1.f);
    ImGui::PopFont();
    ImGui::PushTextWrapPos(panelW);
    ImGui::TextDisabled("A god sandbox. Shape the land, breed new peoples, rewrite their genes, and watch their kingdoms rise and fall.");
    ImGui::PopTextWrapPos();
    ImGui::Dummy({0, 18 * scale});
    const ImVec2 big(-FLT_MIN, 46 * scale);
    auto accent = [&](bool on) { if (on) ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(150, 108, 38, 255)), ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(184, 134, 50, 255)); };
    auto unaccent = [&](bool on) { if (on) ImGui::PopStyleColor(2); };
    const bool esc = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    auto resume = [&] { menu = false, paused = wasPaused; };
    if (menuPage == 0) {
        if (inGame) {
            accent(true);
            if (ImGui::Button(ICON_PLAY "   Resume", big) || esc) resume();
            unaccent(true);
        }
        accent(!inGame);
        if (ImGui::Button(ICON_GLOBE "   New world", big)) menuPage = 1;
        unaccent(!inGame);
        if (ImGui::Button(ICON_FLAG "   Scenarios", big)) menuPage = 3;
        ImGui::SetItemTooltip("Preset worlds with goals, win and lose conditions, and the daily world");
        bool anySave = false;
        for (int i = 0; i < 3; ++i) anySave |= std::filesystem::exists(slotPath(i));
        for (const char* f : {"quicksave.dmg", "autosave1.dmg", "autosave2.dmg"}) anySave |= std::filesystem::exists(saveBase + f);
        ImGui::BeginDisabled(!anySave);
        if (ImGui::Button(ICON_OPEN "   Load world", big)) menuPage = 2;
        ImGui::EndDisabled();
        if (inGame && ImGui::Button(ICON_SAVE "   Save world", big)) requestSave();
        { char lab[64]; std::snprintf(lab, sizeof lab, ICON_TROPHY "   Achievements   %d / %d", medals().unlocked(), kAchCount); if (ImGui::Button(lab, big)) medals().open = !medals().open; }
        if (ImGui::Button(ICON_TIMES "   Quit", big)) running = false;
        ImGui::Dummy({0, 14 * scale});
        ImGui::TextDisabled("Space pause   1-4 speed   wheel zoom   right-drag or WASD pan   F10 menu");
    } else if (menuPage == 1) {
        ImGui::PushFont(bold), ImGui::Text("New world"), ImGui::PopFont();
        static const char* shapes[] = {"Continents", "Islands", "One great land", "Lakeland"};
        static const char* shapeHelp[] = {"Several landmasses with seas between them", "Scattered island chains: boats needed", "One huge continent, room for empires to collide", "Land riddled with lakes and rivers"};
        for (int i = 0; i < 4; ++i) {
            const bool on = w.gen.shape == i;
            accent(on);
            if (ImGui::Button(shapes[i], {panelW * 0.48f - 4 * scale, 40 * scale})) w.gen.shape = i;
            unaccent(on);
            ImGui::SetItemTooltip("%s", shapeHelp[i]);
            if (i % 2 == 0) ImGui::SameLine();
        }
        static const char* sizes[] = {"Small", "Medium", "Large", "Huge"};
        static const int dims[][2] = {{320, 200}, {512, 320}, {800, 500}, {1280, 800}};
        ImGui::TextDisabled("Size");
        for (int i = 0; i < 4; ++i) {
            if (i) ImGui::SameLine();
            const bool on = newSize == i;
            accent(on);
            if (ImGui::Button(sizes[i], {panelW * 0.22f, 34 * scale})) newSize = i;
            unaccent(on);
            ImGui::SetItemTooltip("%d x %d tiles", dims[i][0], dims[i][1]);
        }
        ImGui::SetNextItemWidth(panelW * 0.5f);
        ImGui::SliderFloat("Sea", &w.gen.sea, -1, 1, "%+.1f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetNextItemWidth(panelW * 0.5f);
        ImGui::SliderFloat("Forest", &w.gen.forest, -1, 1, "%+.1f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetNextItemWidth(panelW * 0.5f);
        ImGui::SliderFloat("Heat", &w.gen.heat, -1, 1, "%+.1f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetNextItemWidth(panelW * 0.3f);
        ImGui::InputInt("Seed (0 = random)", &newSeed, 0);
        ImGui::Dummy({0, 8 * scale});
        accent(true);
        if (ImGui::Button(ICON_GLOBE "   Create world", big)) {
            const uint64_t seed = newSeed > 0 ? uint64_t(newSeed) : uint64_t(SDL_GetTicksNS() % 1000000 + 1);
            newWorld(dims[newSize][0], dims[newSize][1], seed);
            tool = kInspect;
            startGame();
        }
        unaccent(true);
        ImGui::Dummy({0, 6 * scale});
        ImGui::TextDisabled("Or start from nothing and shape it yourself (size from above):");
        for (int i = 0; i < 2; ++i) {
            if (i) ImGui::SameLine();
            if (ImGui::Button(i ? ICON_LEAF "   Blank land" : ICON_TINT "   Blank sea", {panelW * 0.48f - 4 * scale, 36 * scale})) {
                newBlank(dims[newSize][0], dims[newSize][1], uint64_t(newSeed > 0 ? newSeed : 1), i ? T_GRASS : T_DEEP);
                tool = kInspect;
                startGame();
            }
            ImGui::SetItemTooltip(i ? "A flat grassland with nothing on it: no animals, no peoples, no mountains. Paint, raise and place everything yourself." : "An empty ocean with nothing on it: raise land, plant forests, drop creatures and peoples where you want them.");
        }
        ImGui::Dummy({0, 6 * scale});
        ImGui::Separator();
        if (ImGui::Button(ICON_FLAG "   Scenarios and the daily world (the Arena lives there)", big)) menuPage = 3;
        if (ImGui::Button("Back", {-FLT_MIN, 34 * scale}) || esc) menuPage = 0;
    } else if (menuPage == 3) {
        bool back = false;
        const int pick = drawScenarioPage(scale, panelW, scnParams, back);
        if (pick >= 0) startScenario(pick);
        if (back) menuPage = 0;
    } else {
        ImGui::PushFont(bold), ImGui::Text("Load world"), ImGui::PopFont();
        struct Entry { std::string name, path; int slot; };
        std::vector<Entry> list;
        for (int i = 0; i < 3; ++i) list.push_back({"Slot " + std::to_string(i + 1), slotPath(i), i});
        list.push_back({"Quick-save", saveBase + "quicksave.dmg", -1});
        for (int i = 1; i <= 2; ++i) list.push_back({"Autosave " + std::to_string(i), saveBase + "autosave" + std::to_string(i) + ".dmg", -1});
        for (const Entry& e : list) {
            std::error_code ec;
            const bool has = std::filesystem::exists(e.path, ec);
            if (!has && e.slot < 0) continue; // the extra files only appear once they exist
            std::string label = e.name + (has ? "   saved " : "   (empty)");
            if (has) {
                const auto t = std::filesystem::last_write_time(e.path, ec);
                const auto sys = std::chrono::time_point_cast<std::chrono::system_clock::duration>(t - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
                const std::time_t tt = std::chrono::system_clock::to_time_t(sys);
                char when[32] = "";
                std::strftime(when, sizeof when, "%d %b %H:%M", std::localtime(&tt));
                label += when;
            }
            ImGui::PushID(e.name.c_str());
            ImVec2 tsz;
            if (const ImTextureID tex = has ? slotThumb(e.path, tsz) : ImTextureID(0)) ImGui::Image(tex, {tsz.x * 0.9f * scale, tsz.y * 0.9f * scale}), ImGui::SameLine(); // a picture of the saved world
            ImGui::BeginGroup();
            ImGui::BeginDisabled(!has);
            if (ImGui::Button(label.c_str(), {panelW - (has && tsz.x > 0 ? tsz.x * 0.9f * scale + 12 * scale : 0.f) - 8 * scale, 34 * scale})) {
                if (e.slot >= 0) setSlot(e.slot);
                if (w.load(e.path)) loadedWorld(e.path), confirmSlot = e.slot, startGame();
                else toast = "That save could not be read (wrong version?)", toastUntil = ImGui::GetTime() + 4;
            }
            ImGui::EndDisabled();
            if (has) ImGui::TextDisabled("%s", saveSummary(e.path).empty() ? "(saved before details were kept)" : saveSummary(e.path).c_str());
            ImGui::EndGroup();
            ImGui::PopID();
        }
        if (ImGui::Button("Back", {-FLT_MIN, 34 * scale}) || esc) menuPage = 0;
    }
    if (!toast.empty() && ImGui::GetTime() < toastUntil) ImGui::TextColored({1, 0.7f, 0.4f, 1}, "%s", toast.c_str());
    ImGui::End();
}

void App::drawUi() {
    if (hideUi) { drawEvents(); return; }
    ImGuiIO& io = ImGui::GetIO();
    const ImVec2 disp = io.DisplaySize;
    const ImGuiWindowFlags fixed = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar;
    const ImGuiWindowFlags scrolly = (fixed & ~ImGuiWindowFlags_NoScrollbar) | ImGuiWindowFlags_HorizontalScrollbar; // side panels: scroll down when tall and sideways when a line runs long
    const float pad = 10 * scale;
    const auto room = [] { return ImGui::GetWindowPos().x + ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - ImGui::GetItemRectMax().x; }; // width left on this row of the window, after the last item
    static float topBottom = 0; // where the top bar ended last frame (it takes a second row in a narrow window)
    const float topY = std::max(70 * scale, topBottom + pad);
    const int histLines = disp.y < 1300.f ? 4 : 7; // small windows: fewer history lines, so the left panel keeps room

    // --- top bar: time, speed, headcount -------------------------------------------------------
    ImGui::SetNextWindowPos({pad, pad});
    ImGui::SetNextWindowSize({disp.x - 2 * pad, 0});
    ImGui::Begin("top", nullptr, fixed);
    ImGui::AlignTextToFramePadding();
    ImGui::PushFont(bold);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kAccent), "DEMIURGE");
    ImGui::SameLine(0, 18 * scale);
    static const char* seasons[] = {"Spring", "Summer", "Autumn", "Winter"};
    ImGui::Text("Year %lld, %s", (long long)(w.tick / YEAR) + 1, seasons[int(w.season() * 4) & 3]);
    ImGui::PopFont();
    ImGui::SetItemTooltip("Age of the world. A year is %d steps; winter slows growth. Tick %lld.", YEAR, (long long)w.tick);
    if (night() > 0.5f) ImGui::SameLine(), ImGui::TextDisabled("night");
    if (w.rules.ages) { // the world's age, with its pixel emblem
        static const char* const kAgeIcon[AG_COUNT] = {"i_age_hope", "i_age_sun", "i_age_chaos", "i_age_despair", "i_age_tears", "i_age_ash", "i_age_wonders", "i_age_moon", "i_age_ice", "i_age_dark", "i_age_plenty"};
        static const ImVec4 kAgeCol[AG_COUNT] = {{0.6f, 0.9f, 0.6f, 1}, {1, 0.78f, 0.3f, 1}, {1, 0.45f, 0.4f, 1}, {0.6f, 0.8f, 1, 1}, {0.5f, 0.7f, 0.95f, 1}, {0.75f, 0.7f, 0.7f, 1}, {0.85f, 0.6f, 1, 1}, {0.8f, 0.85f, 1, 1}, {0.75f, 0.92f, 1, 1}, {0.62f, 0.55f, 0.85f, 1}, {0.95f, 0.85f, 0.4f, 1}};
        ImGui::SameLine(0, 14 * scale);
        const ImVec2 q = ImGui::GetCursorScreenPos();
        PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), kAgeIcon[w.ex.worldAge], {q.x + 10 * scale, q.y + 11 * scale}, 22 * scale);
        ImGui::Dummy({22 * scale, 22 * scale});
        ImGui::SetItemTooltip("%s", kWorldAgeHelp[w.ex.worldAge]);
        ImGui::SameLine(0, 4 * scale);
        ImGui::TextColored(kAgeCol[w.ex.worldAge], "%s", kWorldAgeNames[w.ex.worldAge]);
        ImGui::SetItemTooltip("%s\nEnds in about %lld years.", kWorldAgeHelp[w.ex.worldAge], (long long)std::max<int64_t>(0, (w.ex.ageEnd - w.tick) / YEAR));
    }
    ImGui::SameLine(0, 18 * scale);
    if (ImGui::Button(ICON_COG "  Menu")) menu = true, menuPage = 0, wasPaused = paused, paused = true;
    ImGui::SetItemTooltip("Main menu (F10): new world, load, scenarios, achievements");
    ImGui::SameLine();
    if (ImGui::Button("?")) showHelp = !showHelp;
    ImGui::SetItemTooltip("Help and keys (F1)");
    ImGui::SameLine();
    if (ImGui::Button(ICON_BALANCE "  Laws")) showLaws = !showLaws;
    ImGui::SetItemTooltip("World laws (L): every rule of the simulation as a switch");
    ImGui::SameLine();
    if (ImGui::Button(paused ? ICON_PLAY "  Resume" : ICON_PAUSE "  Pause")) paused = !paused;
    ImGui::SetItemTooltip("Space. The world holds still while you paint, place and inspect.");
    static const char* speeds[] = {"1x", "3x", "10x", "40x", "Max"};
    for (int i = 0; i < 5; ++i) {
        ImGui::SameLine();
        bool on = speed == i && !paused;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(120, 92, 40, 255));
        if (ImGui::Button(speeds[i])) speed = i, paused = false;
        if (i == 4) ImGui::SetItemTooltip("Runs as many steps as the machine can manage (key 5). For letting a world grow through the centuries.");
        else ImGui::SetItemTooltip("Key %d: %d steps a second.", i + 1, i == 0 ? 30 : i == 1 ? 90 : i == 2 ? 300 : 1200);
        if (on) ImGui::PopStyleColor();
    }
    if (room() < ImGui::CalcTextSize("Animals 0000   People 0000   Villages 00   Realms 00").x + 140 * scale) ImGui::NewLine(); // narrow window: the counts take a second row instead of running off the edge
    else ImGui::SameLine(0, 22 * scale);
    int animals = 0, people = 0, nVillages = 0, nRealms = 0;
    for (int k = 0; k < K_COUNT; ++k) (isFolk(k) ? people : animals) += w.pop[k];
    for (auto& v : w.villages) nVillages += v.alive && !v.planned;
    for (auto& k : w.kingdoms) nRealms += k.alive;
    ImGui::Text(ICON_PAW "  Animals %d", animals);
    if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
        for (int k = 0; k < K_HUMAN; ++k)
            if (w.pop[k] || !isMonster(k)) ImGui::Text("%s  %d", kKinds[k].name, w.pop[k]);
        ImGui::EndTooltip();
    }
    ImGui::SameLine(0, 18 * scale);
    ImGui::Text(ICON_USERS "  People %d", people);
    if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
        for (int k = K_HUMAN; k < K_COUNT; ++k) ImGui::Text("%s  %d", kKinds[k].name, w.pop[k]);
        ImGui::EndTooltip();
    }
    ImGui::SameLine(0, 18 * scale);
    ImGui::Text(ICON_FLAG "  Villages %d   Realms %d", nVillages, nRealms);
    ImGui::SetItemTooltip("Live villages and realms. The Realms panel on the right has the details; click a realm there to open it.");
    ImGui::SameLine();
    ImVec2 mt = toTile(io.MousePos);
    char right[96] = "";
    if (w.in(int(std::floor(mt.x)), int(std::floor(mt.y))) && !io.WantCaptureMouse)
        std::snprintf(right, sizeof right, "%s  (%d, %d)", kTiles[w.at(mt.x, mt.y)].name, int(mt.x), int(mt.y));
    char perf[64];
    std::snprintf(perf, sizeof perf, "   %.0f fps", io.Framerate);
    std::strncat(right, perf, sizeof right - std::strlen(right) - 1);
    ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowWidth() - ImGui::CalcTextSize(right).x - 14 * scale));
    ImGui::TextDisabled("%s", right);
    ImGui::SetItemTooltip("The tile under the cursor, and frames per second (%.1f steps a second now).", tps);
    topBottom = ImGui::GetWindowPos().y + ImGui::GetWindowHeight();
    ImGui::End();

    // --- bottom palette: every god tool, with a name on it --------------------------------------
    float pw = std::min(disp.x - 2 * pad, 1040 * scale);
    if (panelHistory && !w.log.empty()) pw = std::max(std::min(pw, 480 * scale), std::min(pw, disp.x - 2 * (260 * scale + 2 * pad))); // narrow window: leave the history box its corner
    ImGui::SetNextWindowPos({(disp.x - pw) * 0.5f, disp.y - pad}, 0, {0, 1});
    ImGui::SetNextWindowSize({pw, 0});
    ImGui::Begin("palette", nullptr, fixed);
    for (int i = 0; i <= TAB_BUILD; ++i) {
        if (i && room() > ImGui::CalcTextSize(kTabNames[i]).x + 3 * ImGui::GetStyle().FramePadding.x + ImGui::GetStyle().ItemSpacing.x) ImGui::SameLine(); // else the row wraps
        bool on = tab == i;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(120, 92, 40, 255));
        if (ImGui::Button(kTabNames[i])) tab = i;
        if (on) ImGui::PopStyleColor();
    }
    if (room() > 110 * scale + ImGui::CalcTextSize("Brush").x + 40 * scale) ImGui::SameLine(0, 14 * scale); // else it wraps below the tabs
    ImGui::SetNextItemWidth(110 * scale);
    ImGui::SliderInt("Brush", &brush, 0, 30);
    ImGui::SameLine(0, 14 * scale);
    ImGui::TextDisabled("Tool: %s", tool.name);
    ImGui::Separator();
    if (tab < TAB_GENES || tab == TAB_BUILD) {
        toolButton(kInspect);
        ImGui::SameLine();
        toolButton(kPan);
        if (tab == TAB_BUILD) ImGui::TextDisabled("Click free ground inside or beside a village: the nearest village raises the building there (docks need a shore).");
        if (tab == TAB_BUILD) ImGui::Spacing();
        for (const Tool& t : (tab == TAB_BUILD ? buildTools() : kTabs[tab])) {
            if (!(tab == TAB_BUILD && &t == &buildTools().front())) ImGui::SameLine();
            if (ImGui::GetCursorPosX() + 92 * scale > pw) ImGui::NewLine();
            toolButton(t);
        }
        if (tool.type == TL_POWER && (tool.arg == P_GIFT || tool.arg == P_STRIP)) { // which traits the brush hands out
            ImGui::TextDisabled(tool.arg == P_GIFT ? "Traits to give:" : "Traits to take:");
            ImGui::SameLine();
            if (!traitIconRow(w, giftMask, scale)) ImGui::TextDisabled("none");
            ImGui::SameLine();
            if (ImGui::Button(ICON_FLASK "  Pick traits")) showTraitEd = true, opt.ctEd = true, opt.ctTarget = 3, opt.ctTab = -1;
        }
    } else if (tab == TAB_GENES) {
        ImGui::TextDisabled("Rewrite a whole kind at once. Every creature of that kind changes right away, and the genes are saved with the world.");
        for (int k = 0; k < K_COUNT; ++k) {
            if (k) ImGui::SameLine();
            bool on = geneKind == k;
            if (on) ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(120, 92, 40, 255));
            if (ImGui::Button(kKinds[k].name)) geneKind = k;
            if (on) ImGui::PopStyleColor();
        }
        KindDef& g = w.kinds[geneKind];
        const float sw = 190 * scale;
        auto gene = [&](const char* label, float* v, float lo, float hi, const char* fmt, const char* help, bool newRow) {
            if (!newRow) ImGui::SameLine(0, 22 * scale);
            ImGui::SetNextItemWidth(sw);
            ImGui::SliderFloat(label, v, lo, hi, fmt, ImGuiSliderFlags_AlwaysClamp);
            ImGui::SetItemTooltip("%s", help);
        };
        gene("Body size", &g.size, 0.15f, 1.5f, "%.2f", "How big it is drawn, in tiles.", true);
        gene("Speed", &g.speed, 0.02f, 0.4f, "%.2f", "Tiles walked per tick.", false);
        gene("Health", &g.maxHp, 1, 1000, "%.0f", "How much damage it takes to kill.", false);
        gene("Lifespan", &g.maxAge, 1, 500, "%.0f years", "Old age comes at around this many years.", true);
        gene("Attack", &g.attack, 0, 100, "%.0f", "Damage per blow or bite.", false);
        gene("Sight", &g.sight, 1, 30, "%.0f tiles", "How far it notices food, mates and enemies.", false);
        if (isFolk(geneKind)) gene("War-hunger", &w.aggression[geneKind - K_HUMAN], 0, 0.5f, "%.2f", "Chance, every half year, that one of their realms starts a war.", true);
        ImGui::SameLine(0, 22 * scale);
        if (ImGui::Button(ICON_REFRESH "  Reset all genes")) w.resetGenes();
        ImGui::SetNextItemWidth(sw);
        ImGui::SliderFloat("Mutation rate", &w.mutationRate, 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Chance that a newborn's traits mutate. Not saved with the world.");
    } else {
        ImGui::BeginGroup();
        ImGui::TextDisabled("Laws of nature");
        ImGui::Checkbox("Hunger", &w.rules.hunger);
        ImGui::SameLine();
        ImGui::Checkbox("Breeding", &w.rules.breeding);
        ImGui::SameLine();
        ImGui::Checkbox("Old age", &w.rules.aging);
        ImGui::SameLine();
        ImGui::Checkbox("Fire spreads", &w.rules.fireSpread);
        ImGui::SameLine();
        ImGui::Checkbox("Plants grow", &w.rules.growth);
        ImGui::SameLine();
        ImGui::Checkbox("Wars", &w.rules.war);
        ImGui::SameLine();
        ImGui::Checkbox("Settlers", &w.rules.settling);
        ImGui::SameLine();
        ImGui::Checkbox("Lightning storms", &w.rules.storms);
        ImGui::SameLine();
        ImGui::Checkbox("Random disasters", &w.rules.disasters);
        ImGui::Checkbox("Rebellions", &w.rules.rebellions);
        ImGui::SameLine();
        ImGui::Checkbox("Alliances", &w.rules.alliances);
        ImGui::EndGroup();
        ImGui::TextDisabled("View");
        ImGui::SameLine();
        ImGui::Checkbox("Realm colours", &showRealms);
        ImGui::SameLine();
        ImGui::Checkbox("Day and night", &dayNight);
        ImGui::SetItemTooltip("Shown at 1x and 3x speed only; faster than that it would flicker.");
        ImGui::SameLine();
        ImGui::Checkbox("Cloud shadows", &clouds);
        ImGui::SameLine();
        bool animChanged = ImGui::Checkbox("Animations", &anim.on);
        ImGui::SetItemTooltip("Walk cycles, gliding, drops from the sky, hits, deaths, dust, ripples and footprints. Off draws plain standing sprites.");
        ImGui::BeginDisabled(!anim.on);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100 * scale);
        static const char* animQ[] = {"Low", "Medium", "High"};
        animChanged |= ImGui::Combo("Animation quality", &anim.quality, animQ, 3);
        ImGui::SetItemTooltip("Low: poses only. Medium: smooth gliding between ticks and event effects. High: adds footprints, walking dust and splashes.");
        ImGui::EndDisabled();
        if (animChanged) saveAnimSettings();
        {
            int walls = 0;
            for (uint8_t t : w.tile) walls += t == T_WALL;
            ImGui::BeginDisabled(walls == 0);
            if (ImGui::Button(ICON_CUBES "  Remove every wall")) { const int n = w.removeWalls(); toast = std::to_string(n) + " wall tiles torn down", toastUntil = ImGui::GetTime() + 4; }
            ImGui::EndDisabled();
            ImGui::SetItemTooltip("Turns every Great wall tile to grass, so the realms on either side can meet.");
            ImGui::SameLine(), ImGui::TextDisabled("%d wall tiles", walls);
        }
        ImGui::SameLine();
        ImGui::Checkbox("Spectate", &spectate);
        ImGui::SetItemTooltip("The camera travels to wherever something just happened. Pan or scroll to take it back.");
        ImGui::SetNextItemWidth(110 * scale);
        { float m = uiMul; if (ImGui::SliderFloat("UI size", &m, 0.7f, 1.8f, "%.1fx")) setUiSize(m); }
        ImGui::SetItemTooltip("Ctrl+ and Ctrl- change it too. Remembered between runs.");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(90 * scale);
        if (ImGui::SliderInt("Autosave (years)", &autosaveYears, 0, 50, autosaveYears ? "%d" : "off")) autosaveAt = -1;
        ImGui::SetItemTooltip("Every N years the world is written to one of two rotating autosave files (Menu > Load world lists them). 0 turns it off.");
        ImGui::SameLine();
        ImGui::TextDisabled("Pause on:");
        ImGui::SameLine();
        ImGui::Checkbox("War", &pauseWar);
        ImGui::SetItemTooltip("Pause the game when a realm declares war.");
        ImGui::SameLine();
        ImGui::Checkbox("Realm falls", &pauseFall);
        ImGui::SameLine();
        ImGui::Checkbox("Disaster", &pauseDisaster);
        ImGui::SetItemTooltip("Pause on meteors, quakes, volcanoes, plagues, famines, bombs and the like.");
        ImGui::SameLine();
        ImGui::Checkbox("Realms panel", &panelRealms);
        ImGui::SameLine();
        ImGui::Checkbox("History panel", &panelHistory);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(130 * scale);
        static const char* overlays[] = {"No overlay", "Elevation", "Vegetation", "Temperature", "Borders"};
        ImGui::Combo("Map overlay", &overlay, overlays, 5);
        ImGui::SameLine();
        ImGui::TextDisabled("H hides the interface");
        ImGui::SetNextItemWidth(110 * scale);
        ImGui::SliderFloat("Volume", &audio.volume, 0.f, 1.f, "%.2f");
        ImGui::SameLine();
        ImGui::Checkbox("Mute (M)", &audio.muted);
        ImGui::SameLine();
        ImGui::TextDisabled(audio.ok() ? "Sound is synthesised: no audio files." : "No audio device.");
        ImGui::TextDisabled("New world");
        ImGui::SetNextItemWidth(130 * scale);
        ImGui::InputInt("Seed", &newSeed, 0);
        ImGui::SameLine();
        static const char* sizes[] = {"Small 320x200", "Medium 512x320", "Large 800x500", "Huge 1280x800"};
        static const int dims[][2] = {{320, 200}, {512, 320}, {800, 500}, {1280, 800}};
        ImGui::SetNextItemWidth(170 * scale);
        ImGui::Combo("Size", &newSize, sizes, 4);
        ImGui::SameLine();
        if (ImGui::Button(ICON_RANDOM "  Random seed")) newSeed = int(SDL_GetTicksNS() % 1000000);
        ImGui::SameLine();
        if (ImGui::Button(ICON_GLOBE "  Create world")) newWorld(dims[newSize][0], dims[newSize][1], uint64_t(std::max(1, newSeed)));
        ImGui::SameLine();
        if (ImGui::Button(ICON_TINT "  Blank sea")) newBlank(dims[newSize][0], dims[newSize][1], uint64_t(std::max(1, newSeed)), T_DEEP);
        ImGui::SameLine();
        if (ImGui::Button(ICON_LEAF "  Blank land")) newBlank(dims[newSize][0], dims[newSize][1], uint64_t(std::max(1, newSeed)), T_GRASS);
        static const char* shapes[] = {"Continents", "Islands", "One great land", "Lakeland"};
        ImGui::SetNextItemWidth(150 * scale);
        ImGui::Combo("Shape", &w.gen.shape, shapes, 4);
        auto dial = [&](const char* label, float* v, const char* help) {
            ImGui::SameLine();
            ImGui::SetNextItemWidth(110 * scale);
            ImGui::SliderFloat(label, v, -1, 1, "%+.1f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::SetItemTooltip("%s", help);
        };
        dial("Sea", &w.gen.sea, "Higher: more water. Applies to the next world you create.");
        dial("Forest", &w.gen.forest, "Higher: more forest and swamp, less open grass.");
        dial("Heat", &w.gen.heat, "Higher: more desert. Lower: more tundra and snow.");
        ImGui::SameLine(0, 24 * scale);
        static const char* slots[] = {"Slot 1", "Slot 2", "Slot 3"};
        ImGui::SetNextItemWidth(90 * scale);
        if (ImGui::Combo("##slot", &slot, slots, 3)) setSlot(slot);
        ImGui::SameLine();
        if (ImGui::Button(ICON_SAVE "  Save")) requestSave();
        ImGui::SetItemTooltip("Ctrl+S. Saves to %s (asks first when the slot holds another world). F5 quick-saves, F9 quick-loads.", savePath.c_str());
        ImGui::SameLine();
        if (ImGui::Button(ICON_OPEN "  Load")) loadWorld(savePath);
        ImGui::SetItemTooltip("Ctrl+L. Replaces the current world with the saved one.");
        worldTabUi(w, scale);
        ImGui::TextDisabled("Space pause   1-4 speed   [ ] brush   wheel zoom   right-drag or WASD pan   F fit map   Tab next tab   F12 screenshot   Ctrl+Z undo land   Ctrl+K find a tool   Esc inspect");
    }
    ImGui::End();

    if (wantTree && !w.lineage.empty()) { // screenshots: open the tree of the youngest person who has a grandparent on record, else the latest birth
        uint32_t pick = w.lineage.back().id;
        for (size_t i = w.lineage.size(); i-- > 0;)
            if (const Lineage* m = w.parentsOf(w.lineage[i].mother); m && w.parentsOf(m->mother)) { pick = w.lineage[i].id; break; }
        selected = treeId = pick, showTree = true, wantTree = false;
    }
    // --- inspector: whoever is selected ----------------------------------------------------------
    float sideY = topY;
    for (Creature& c : w.cr) {
        if (c.id != selected) continue;
        const KindDef& k = w.kinds[c.kind];
        ImGui::SetNextWindowPos({disp.x - pad, sideY}, 0, {1, 0});
        ImGui::SetNextWindowSize({270 * scale, 0});
        ImGui::SetNextWindowSizeConstraints({0, 0}, {FLT_MAX, std::max(160.f, disp.y - sideY - pad)});
        ImGui::Begin("inspect", nullptr, scrolly);
        const Kingdom* realm = w.kingdom(w.kingdomOf(c));
        { // a portrait: the same painted sprite, standing on a soft patch of its own colour
            const float ph = 84 * scale;
            const ImVec2 o = ImGui::GetCursorScreenPos();
            const float cw = ImGui::GetContentRegionAvail().x;
            ImGui::Dummy({cw, ph});
            ImDrawList* wl = ImGui::GetWindowDrawList();
            wl->AddRectFilled(o, {o.x + cw, o.y + ph}, IM_COL32(30, 36, 48, 255));
            px::ellipse(wl, {o.x + cw * 0.5f, o.y + ph * 0.8f}, {ph * 0.55f, ph * 0.13f}, IM_COL32(realm ? realm->r : 90, realm ? realm->g : 120, realm ? realm->b : 90, 90));
            static const float day[3] = {1, 1, 1};
            const float rs = (13.f + 16.f * k.size) * scale;
            drawCreature(wl, {o.x + cw * 0.5f, o.y + ph * 0.58f}, rs, c.kind, IM_COL32(k.r, k.g, k.b, 255), realm ? IM_COL32(realm->r, realm->g, realm->b, 255) : IM_COL32(214, 214, 214, 255), 1.f, float(ImGui::GetTime()),
                         CF_NOSHADOW | (realm && realm->king == c.id ? unsigned(CF_KING) : 0u) | (c.kills >= 15 && isFolk(c.kind) ? unsigned(CF_HERO) : 0u) | (isFolk(c.kind) ? unsigned(c.calling & 7) << CF_CALL_SHIFT : 0u), day, c.id);
        }
        ImGui::PushFont(bold);
        if (realm && realm->king == c.id) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kAccent), ICON_TROPHY "  %s", realm->kingName.c_str());
        else if (isFolk(c.kind)) ImGui::Text("%s the %s", w.nameOf(c).c_str(), k.name);
        else if (c.sub && c.sub <= w.subspecies.size()) ImGui::Text("%s #%u", w.subspecies[c.sub - 1].name.c_str(), c.id);
        else ImGui::Text("%s #%u", k.name, c.id);
        ImGui::PopFont();
        if (c.sub && c.sub <= w.subspecies.size())
            for (int g = 0; g < GENES; ++g)
                if (w.subspecies[c.sub - 1].genes >> g & 1) ImGui::TextColored(ImVec4(0.6f, 0.9f, 0.7f, 1.f), ICON_LEAF "  %s", kGenes[g].name), ImGui::SetItemTooltip("%s", kGenes[g].help);
        if (c.sub && c.sub <= w.subspecies.size() && (w.subspecies[c.sub - 1].sorc || w.subspecies[c.sub - 1].intel)) {
            const Subspecies& bl = w.subspecies[c.sub - 1];
            ImGui::TextColored(ImVec4(0.8f, 0.7f, 1.f, 1.f), ICON_MAGIC "  Bred line: sorcery %d, intellect %d (of 10)", int(bl.sorc), int(bl.intel));
        }
        ImGui::TextDisabled("%s, %.1f years old", c.age < k.adultAge ? "Young" : "Adult", c.age);
        if (c.kills) ImGui::SameLine(), ImGui::TextDisabled("  %d kill%s", c.kills, c.kills == 1 ? "" : "s");
        if (isFolk(c.kind)) { // skills and kit: both can be edited, the god's own gene splicing for one person
            auto skill = [&](const char* label, uint8_t& f) {
                int x = f;
                ImGui::SetNextItemWidth(130 * scale);
                if (ImGui::SliderInt(label, &x, 0, 100)) f = uint8_t(x);
            };
            skill("Intellect", c.intel), skill("Warfare", c.warfare), skill("Stewardship", c.steward), skill("Diplomacy", c.dip);
            ImGui::SetItemTooltip("Intellect drives research, warfare hardens a fighter, stewardship helps a ruler, diplomacy talks, trades and holds a crown. Drag to edit.");
            drawPaperDoll(w, c, scale); // all six slots with icons, effects and the history of great items (GearUi.cpp)
            if (ImGui::TreeNode("Edit kit")) {
                static const char* items[] = {"Nothing", "Club", "Bronze sword", "Iron sword", "Steel blade", "Starsteel greatblade", "Clockwork crossbow", "Powder musket", "Rifled carbine", "Repeating rifle", "Guided launcher", "Hedge staff", "Runeblade", "Stormstaff", "Archmage's staff", "Worldloom staff", "Plasma pistol", "Shock carbine", "Pulse rifle", "Disintegrator", "Singularity gun"};
                static const char* armors[] = {"Nothing", "Hide jerkin", "Bronze mail", "Iron plate", "Steel harness", "Starsteel bulwark", "Padded vest", "Plated coat", "Composite armour", "Powered frame", "Servo exosuit", "Charmed cloak", "Warded robe", "Runed mantle", "Aegis vestments", "Loomwoven regalia", "Deflector vest", "Shield harness", "Reflector suit", "Phase armour", "Void carapace"};
                int wi = c.weapon, ai = c.armor, wqi = c.wq, aqi = c.aq;
                ImGui::SetNextItemWidth(150 * scale);
                if (ImGui::Combo("Weapon", &wi, items, 1 + NITEMS)) c.weapon = uint8_t(wi), c.wseed = uint16_t(c.id * 31u);
                ImGui::SetNextItemWidth(150 * scale);
                if (ImGui::Combo("Weapon quality", &wqi, kQualityNames, Q_COUNT)) c.wq = uint8_t(wqi);
                ImGui::SetNextItemWidth(150 * scale);
                if (ImGui::Combo("Armour", &ai, armors, 1 + NITEMS)) c.armor = uint8_t(ai), c.aseed = uint16_t(c.id * 17u);
                ImGui::SetNextItemWidth(150 * scale);
                if (ImGui::Combo("Armour quality", &aqi, kQualityNames, Q_COUNT)) c.aq = uint8_t(aqi);
                int wri = c.rune, ari = c.arune;
                ImGui::SetNextItemWidth(150 * scale);
                if (ImGui::Combo("Weapon rune", &wri, "None\0Flame\0Frost\0Vampiric\0Ward\0")) c.rune = uint8_t(wri);
                ImGui::SetNextItemWidth(150 * scale);
                if (ImGui::Combo("Armour rune", &ari, "None\0Flame\0Frost\0Vampiric\0Ward\0")) c.arune = uint8_t(ari);
                ImGui::TreePop();
            }
        }
        if (c.calling) {
            ImGui::TextColored(ImVec4(0.75f, 0.6f, 1.f, 1.f), ICON_STAR "  %s", kCallingNames[c.calling]), ImGui::SetItemTooltip("%s", kCallingHelp[c.calling]);
            const Kingdom* rk = w.kingdom(w.kingdomOf(c));
            for (int slot = 0; slot < 3; ++slot) { // the spells it can cast, with their cooldowns
                const int sp = callingSpell(c.calling, slot);
                if (sp < 0) continue;
                const bool open = rk && rk->arcana >= kSpells[sp].arcana;
                if (!open) ImGui::TextDisabled("   %s (needs %s)", kSpells[sp].name, kArcanaNames[kSpells[sp].arcana]);
                else if (c.cd[slot]) ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.75f, 1.f), "   %s  %ds", kSpells[sp].name, int(c.cd[slot]) * 32 / 30);
                else ImGui::TextColored(ImVec4(0.7f, 1.f, 0.8f, 1.f), "   %s  ready", kSpells[sp].name);
                ImGui::SetItemTooltip("%s", kSpells[sp].help);
            }
        }
        if (c.bound) ImGui::TextColored(ImVec4(0.7f, 0.6f, 1.f, 1.f), ICON_LINK "  Bound to %s", c.bound <= w.kingdoms.size() ? w.kingdoms[c.bound - 1].name.c_str() : "a realm");
        if (c.fam && c.fam <= w.families.size()) ImGui::TextDisabled("House %s%s", w.families[c.fam - 1].name.c_str(), w.families[c.fam - 1].clan ? " (clan)" : "");
        if (c.relic && c.relic <= w.relics.size()) ImGui::TextColored(ImVec4(0.99f, 0.82f, 0.25f, 1), ICON_STAR "  Wields %s", w.relics[c.relic - 1].c_str());
        if (isFolk(c.kind) && (c.calling || c.mana < 100)) ImGui::TextDisabled("Mana %d / 100", c.mana), ImGui::SetItemTooltip("Spells cost mana. It returns slowly, faster in a village with a well and on arcane desert.");
        if (!isFolk(c.kind) && reproModeOf(c.kind) != RM_SEXUAL) ImGui::TextDisabled("Reproduces by: %s", kReproNames[reproModeOf(c.kind)]), ImGui::SetItemTooltip("%s", kReproHelp[reproModeOf(c.kind)]);
        if (c.kind == K_DRAGONEGG && c.kills && c.kills <= K_COUNT) ImGui::TextColored(ImVec4(1.f, 0.9f, 0.6f, 1.f), "An egg: a %s will hatch from it", w.kinds[c.kills - 1].name);
        if (w.rooted(c)) ImGui::TextColored(ImVec4(0.6f, 0.8f, 0.45f, 1.f), "Taking roots: still and healing, it will uproot soon");
        if (!isFolk(c.kind) && (c.traits & TR_MADPROOF) && c.intel >= 75) ImGui::TextColored(ImVec4(0.8f, 0.9f, 1.f, 1.f), ICON_STAR "  Uplifted and Pure: a sage's mind that no monolith touches");
        for (int sidx = 0; sidx < ST_COUNT; ++sidx)
            if (c.st[sidx]) {
                ImGui::TextColored(ImVec4(1.f, 0.82f, 0.4f, 1.f), "%s", kStatusNames[sidx]);
                ImGui::SetItemTooltip("%s", kStatusHelp[sidx]);
                ImGui::SameLine();
                ImGui::TextDisabled("%ds", int(c.st[sidx] / 30));
            }
        ImGui::Text("Health");
        ImGui::ProgressBar(clamp01(c.hp / w.maxHp(c)), {-1, 0});
        {
            const int cap = isFolk(c.kind) ? 20 : 10;
            char lv[40];
            std::snprintf(lv, sizeof lv, c.lvl >= cap ? "Level %d (max)" : "Level %d", int(c.lvl));
            ImGui::Text("Experience");
            ImGui::ProgressBar(c.lvl >= cap ? 1.f : clamp01(float(c.xp) / float(World::xpNeed(c.lvl))), {-1, 0}, lv);
            ImGui::SetItemTooltip("Kills, blows, books and holding office teach. Each level: +4%% health, +3%% damage, +1%% critical chance.");
        }
        ImGui::Text("Stamina");
        ImGui::ProgressBar(clamp01(c.stam / 100.f), {-1, 0}, c.stam < 25 ? "winded" : nullptr);
        ImGui::SetItemTooltip("Blows and swimming spend it; rest, sleep and lemon groves restore it. Under a quarter it is slower and hits 30%% softer.");
        if (k.diet != D_NONE) {
            ImGui::Text("Fed");
            ImGui::ProgressBar(clamp01(c.food), {-1, 0});
            ImGui::Text("Mood");
            ImGui::ProgressBar(clamp01(c.joy / 100.f), {-1, 0}, c.joy < 10 ? "very sad" : c.joy < 30 ? "sad" : c.joy < 45 ? "uneasy" : c.joy < 60 ? "neutral" : c.joy < 70 ? "happy" : c.joy < 90 ? "very happy" : "overjoyed");
        }
        if (isFolk(c.kind)) {
            static const char* jobs[] = {"Resting at home", "Gathering food", "Felling trees", "Quarrying stone", "Walking home", "Marching to war"};
            const Village* v = w.village(c.village);
            ImGui::Text("%s", c.age < k.adultAge ? "Child" : jobs[c.job]);
            if (v) {
                ImGui::TextDisabled("of %s, %s", v->name.c_str(), w.kingdoms[v->kingdom - 1].name.c_str());
                if (ImGui::Button(ICON_FLAG "  Show village")) selectedVillage = v->id, selected = 0;
                ImGui::SameLine();
                if (ImGui::Button(ICON_LIST "  Family tree")) showTree = true, treeId = c.id;
            } else
                ImGui::TextDisabled("Homeless, looking for a place to settle");
        } else
            ImGui::TextDisabled("%s", c.kind == K_UNDEAD ? "Hunts the living" : k.diet == D_GRAZER ? "Eats plants" : k.diet == D_PREDATOR ? "Hunts other animals" : k.diet == D_OMNIVORE ? "Eats plants and animals" : "Lives in water");
        ImGui::Separator();
        ImGui::TextDisabled("Traits");
        ImGui::SameLine();
        if (!traitIconRow(w, c.traits, scale)) ImGui::TextDisabled("none");
        if (ImGui::Button(ICON_FLASK "  Edit traits")) showTraitEd = true, opt.ctEd = true, opt.ctTarget = 0, opt.ctTab = -1;
        ImGui::SetItemTooltip("Opens the Trait editor on this creature.");
        if (!isFolk(c.kind)) {
            ImGui::SameLine();
            if (ImGui::Button(ICON_LEAF "  Edit strain")) showStrainEd = true;
        }
        if (ImGui::Checkbox("Follow with the camera", &follow) && follow) zoom = std::max(zoom, 10.f);
        auto fav = std::find_if(favs.begin(), favs.end(), [&](const Fav& f) { return f.id == c.id; });
        bool starred = fav != favs.end();
        if (ImGui::Checkbox(ICON_STAR "  Favourite", &starred)) {
            if (starred) favs.push_back({c.id, isFolk(c.kind) ? w.nameOf(c) + " the " + k.name : std::string(k.name) + " #" + std::to_string(c.id)});
            else favs.erase(fav);
        }
        ImGui::SetItemTooltip("Keeps them in the list under the minimap and tells you when they die.");
        sideY += ImGui::GetWindowHeight() + pad;
        ImGui::End();
        break;
    }
    if (!selected && selectedBuilding >= 0 && w.bld[size_t(selectedBuilding)]) { // a building was clicked: its own panel
        ImGui::SetNextWindowPos({disp.x - pad, sideY}, 0, {1, 0});
        ImGui::SetNextWindowSize({300 * scale, 0});
        ImGui::SetNextWindowSizeConstraints({0, 0}, {FLT_MAX, std::max(160.f, disp.y - sideY - pad)});
        ImGui::Begin("building", nullptr, scrolly);
        const int act = drawBuildingPanel(w, selectedBuilding, scale);
        sideY += ImGui::GetWindowHeight() + pad;
        ImGui::End();
        if (act == 1) selectedBuilding = -1;
        else if (act == 2) locateBuildings(w.bld[size_t(selectedBuilding)], w.own[size_t(selectedBuilding)]);
        else if (act == 3) selectedBuilding = -1, selectedVillage = 0;
    } else if (const Village* v = selected ? nullptr : w.village(selectedVillage)) {
        const Kingdom& k = w.kingdoms[v->kingdom - 1];
        ImGui::SetNextWindowPos({disp.x - pad, sideY}, 0, {1, 0});
        ImGui::SetNextWindowSize({270 * scale, 0});
        ImGui::SetNextWindowSizeConstraints({0, 0}, {FLT_MAX, std::max(160.f, disp.y - sideY - pad)});
        ImGui::Begin("village", nullptr, scrolly);
        ImGui::PushFont(bold);
        ImGui::Text("%s", v->name.c_str());
        ImGui::PopFont();
        ImGui::TextColored(ImVec4(k.r / 255.f, k.g / 255.f, k.b / 255.f, 1), "%s", k.name.c_str());
        static const char* tiers[] = {"village", "town", "city", "metropolis", "world city"};
        ImGui::TextDisabled("%s %s, founded year %lld", kKinds[v->kind].name, tiers[v->tier], (long long)(v->founded / YEAR) + 1);
        ImGui::Separator();
        ImGui::Text("People %d  (%d adults)", v->pop, v->adults);
        ImGui::Text("Houses %d   Farms %d", v->houses, v->farms);
        ImGui::Text("Food %.0f   Wood %.0f   Stone %.0f", v->food, v->wood, v->stone);
        drawVillageGear(w, *v, scale);
        ImGui::Text("Armoury: %s  (%.0f)", v->gear() == 2 ? "forged arms" : v->gear() == 1 ? "iron kit" : "rough tools", v->arms);
        if (v->labs || v->plants || v->radars) ImGui::TextDisabled("Laboratory %d  Power plant %d  Radar %d%s", v->labs, v->plants, v->radars, v->alert ? "  (ALERT)" : "");
        ImGui::TextDisabled("Mined: gold %d  silver %d  mythril %d  adamantine %d", v->metal[0], v->metal[1], v->metal[2], v->metal[3]);
        ImGui::SetItemTooltip("Rare metals in store (%.0f) raise the odds of fine, rare, epic and legendary kit as it is forged. Mines turn up deposits in the hills; you can scatter more with the Gold, Silver, Mythril and Adamantine powers.", v->rare);
        ImGui::SetItemTooltip("Towns and mining villages forge arms from stone and wood. Better arms make soldiers hit harder and take less damage; war wears them out.");
        if (w.isCapital(*v)) {
            const ImVec2 q = ImGui::GetCursorScreenPos();
            PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), "i_capital", {q.x + 9 * scale, q.y + 9 * scale}, 18 * scale);
            ImGui::Dummy({20 * scale, 18 * scale}), ImGui::SameLine();
            ImGui::TextColored(ImVec4(1, 0.82f, 0.35f, 1), "Capital of %s", k.name.c_str());
            ImGui::SetItemTooltip("Its ruler lives here, it is more loyal and it never breaks away.");
        }
        if (v->motto && v->motto <= MOTTOS) {
            const LoreDef& m = kMottos[v->motto - 1];
            const ImVec2 q = ImGui::GetCursorScreenPos();
            PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), "i_motto", {q.x + 9 * scale, q.y + 9 * scale}, 18 * scale);
            ImGui::Dummy({20 * scale, 18 * scale}), ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.95f, 0.85f, 0.55f, 1), "\"%s\"", m.name);
            ImGui::SetItemTooltip("%s motto: %s", kThemeNames[m.theme], m.help);
        }
        if (v->inno) {
            const ImVec2 q = ImGui::GetCursorScreenPos();
            PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), "i_innovation", {q.x + 9 * scale, q.y + 9 * scale}, 18 * scale);
            ImGui::Dummy({20 * scale, 18 * scale}), ImGui::SameLine();
            if (ImGui::TreeNode("innov", "Innovations (%d of %d)", __builtin_popcount(v->inno), INNOS)) {
                for (int i = 0; i < INNOS; ++i)
                    if (v->inno >> i & 1) ImGui::TextDisabled("%s", kInnos[i].name), ImGui::SetItemTooltip("%s motto theme: %s", kThemeNames[kInnos[i].theme], kInnos[i].help);
                ImGui::TreePop();
            }
        }
        if (v->culture && v->culture <= w.cultures.size()) ImGui::TextDisabled(ICON_FLAG "  %s culture%s", w.cultures[v->culture - 1].name.c_str(), v->festival ? "  (festival)" : "");
        if (v->culture && v->culture <= w.cultures.size()) ImGui::TextDisabled("      Language: %s", langName(w.cultures[v->culture - 1].lang)), ImGui::SetItemTooltip("%s", langHelp(w.cultures[v->culture - 1].lang));
        if (v->faith && v->faith <= w.religions.size()) ImGui::TextDisabled(ICON_STAR "  %s", w.religions[v->faith - 1].name.c_str());
        ImGui::Text("Loyalty");
        ImGui::ProgressBar(clamp01(v->loyalty / 100.f), {-1, 0}, v->loyalty < 25.f ? "restless" : v->loyalty < 50.f ? "uneasy" : "loyal");
        ImGui::SetItemTooltip("Villages whose loyalty falls below about 25 may break away (needs the diplomacy and rebellions laws).");
        ImGui::TextColored(ImVec4(0.95f, 0.82f, 0.35f, 1), "Treasury: %.0f coins", double(v->money));
        ImGui::SetItemTooltip("Taxes, markets, mines, ore and caravans fill it; smiths, repairs, walls and army pay drain it. Thieves empty it.");
        if (v->mat[0] + v->mat[1] + v->mat[2] + v->mat[3] >= 1.f) {
            ImGui::TextDisabled("      Leather %.0f, bones %.0f, dragon scales %.0f, gems %.0f", double(v->mat[0]), double(v->mat[1]), double(v->mat[2]), double(v->mat[3]));
            ImGui::SetItemTooltip("Animals killed near the village give leather and bones; dragons give scales and gems; ore sometimes gives a gem. The workshop makes bone blades, leather and dragon-scale armour and gem rings from them.");
        }
        if (v->id < w.gs.vg.size() && !w.gs.vg[v->id].stock.empty()) {
            ImGui::TextDisabled("      Armoury stock: %d item%s", int(w.gs.vg[v->id].stock.size()), w.gs.vg[v->id].stock.size() == 1 ? "" : "s");
            ImGui::SetItemTooltip("Finished items wait here for new soldiers. It keeps three of each kind (six with a library's learning or a full armoury); the rest is sold for coin.");
        }
        if (const Village* t = w.village(v->attack)) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), ICON_WARNING "  Marching on %s", t->name.c_str());
        if (v->capture > 0) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), ICON_WARNING "  Enemy soldiers at the hall");
        if (ImGui::SmallButton("City overview")) openCity();
        sideY += ImGui::GetWindowHeight() + pad;
        ImGui::End();
    }

    // --- realms: who rules what, and who is fighting whom ---------------------------------------
    int alive = 0;
    for (auto& k : w.kingdoms) alive += k.alive;
    if (alive && panelRealms) {
        ImGui::SetNextWindowPos({disp.x - pad, sideY}, 0, {1, 0});
        ImGui::SetNextWindowSize({270 * scale, 0});
        ImGui::SetNextWindowSizeConstraints({0, 0}, {FLT_MAX, std::max(120.f, disp.y - sideY - 210 * scale)});
        ImGui::Begin("realms", nullptr, scrolly);
        ImGui::TextDisabled(ICON_FLAG "  REALMS");
        ImGui::SameLine();
        if (ImGui::SmallButton(ICON_SITEMAP " Relations")) showRelations = !showRelations;
        for (const Kingdom& k : w.kingdoms) {
            if (!k.alive) continue;
            int pop = 0, vil = 0;
            const Village* seat = nullptr;
            for (auto& v : w.villages)
                if (v.alive && !v.planned && v.kingdom == k.id) pop += v.pop, ++vil, seat = seat ? seat : &v;
            ImVec2 p = ImGui::GetCursorScreenPos();
            drawBanner(ImGui::GetWindowDrawList(), {p.x, p.y + 1 * scale}, 1.5f * scale, k);
            ImGui::Dummy({18 * scale, 0});
            ImGui::SameLine();
            ImGui::PushID(k.id);
            if (ImGui::Selectable(k.name.c_str(), selectedKingdom == k.id) && seat) camX = seat->x, camY = seat->y, selectedVillage = seat->id, selectedKingdom = k.id, selected = 0, follow = false;
            ImGui::PopID();
            ImGui::TextDisabled("      %d people in %d village%s", pop, vil, vil == 1 ? "" : "s");
            ImGui::TextDisabled("      " ICON_STAR "  %s", kCreedNames[k.creed % CREEDS]);
            ImGui::SetItemTooltip("%s", kCreedHelp[k.creed % CREEDS]);
            ImGui::TextDisabled("      \"%s\"", kRealmMottos[w.realmMotto(k)].name);
            ImGui::SetItemTooltip("%s", kRealmMottos[w.realmMotto(k)].help);
            ImGui::TextDisabled("      " ICON_FLAG "  Town plan: %s", kPlanNames[planOf(k) % PLANS]);
            ImGui::TextDisabled("      " ICON_COG "  Technology: %s", kTechNames[std::min<int>(k.tech, 5)]), ImGui::TextDisabled("      " ICON_MAGIC "  Sorcery: %s", kArcanaNames[std::min<int>(k.arcana, 5)]);
            if (k.alien || k.alienPts > 0) ImGui::TextDisabled("      " ICON_ROCKET "  Alien tech: %s", kAlienNames[std::min<int>(k.alien, 5)]);
            for (int cb = 0; cb < CUSTOMS; ++cb)
                if (k.customs >> cb & 1) ImGui::TextDisabled("      " ICON_FLAG "  %s", traitInfo(TS_REALM, cb).name), ImGui::SetItemTooltip("%s", traitInfo(TS_REALM, cb).help);
            if (k.king) {
                ImGui::TextDisabled("      " ICON_TROPHY "  %s", k.kingName.c_str());
                if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (ImGui::IsItemClicked()) selected = k.king, follow = true, zoom = std::max(zoom, 10.f);
            }
            if (!k.past.empty() && ImGui::TreeNode(("Past rulers##pr" + std::to_string(k.id)).c_str())) { // the realm's earlier kings, newest first
                for (size_t e = k.past.size(); e > 0;) {
                    const size_t b = k.past.rfind('\n', e - 1), from = b == std::string::npos ? 0 : b + 1;
                    ImGui::TextDisabled("      %s", k.past.substr(from, e - from).c_str());
                    if (b == std::string::npos) break;
                    e = b;
                }
                ImGui::TreePop();
            }
            if (w.supreme == k.id) ImGui::TextColored(ImVec4(1, 0.82f, 0.35f, 1), "      SUPREME KINGDOM"), ImGui::SetItemTooltip("The strongest realm by far. It cannot form alliances, and the lesser realms may band together against it.");
            ImGui::TextDisabled("      Power %d  Renown %d  Villages %d/%d", w.strength(k.id), w.renown(k.id), k.villages, w.maxVillages(k));
            ImGui::SetItemTooltip("Power = warriors x 2 + villages x 5 + 1. Renown is prestige from age, villages, wars won and soldiers. Past the village limit every village loses loyalty and may break away.");
            ImGui::TextDisabled("      Ruler's way: %s", kPersonaNames[k.persona]), ImGui::SetItemTooltip("%s", kPersonaHelp[k.persona]);
            { static const char* const kRate[3] = {"low", "normal", "high"}; ImGui::TextDisabled("      Tax %s, tribute %s%s", kRate[k.tax], kRate[k.tribute], k.crownAt > w.tick ? "   (throne empty)" : ""); ImGui::SetItemTooltip("High tax sends food to the capital but angers the villages; low tax pleases them. The ruler's way decides. Tribute is what vassals owe. After a king dies the throne stays empty for 1-4 months."); }
            ImGui::TextDisabled("      Treasuries: %.0f coins", double(w.realmMoney(k.id))), ImGui::SetItemTooltip("The sum of the coins in the realm's villages. High tax sends a third of its yield to the capital; low tax collects little but pleases the people.");
            for (uint16_t o : k.wars) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "      at war with %s", w.kingdoms[o - 1].name.c_str());
            for (uint16_t o : k.allies) ImGui::TextColored(ImVec4(0.5f, 0.85f, 0.55f, 1), "      allied with %s", w.kingdoms[o - 1].name.c_str()), ImGui::SetItemTooltip("Bound by %s", w.pactName(k.id, o).c_str());
            if (k.overlord) ImGui::TextColored(ImVec4(0.9f, 0.7f, 0.4f, 1), "      pays tribute to %s", w.kingdoms[k.overlord - 1].name.c_str());
        }
        ImGui::End();
    }

    // --- minimap: the whole world, the part on screen boxed; click or drag to go there ------------
    {
        if (w.tick / (YEAR / 4) != lastSample) { // one sample a season for the graph
            lastSample = w.tick / (YEAR / 4);
            if (histPeople.size() >= 400) histPeople.erase(histPeople.begin()), histAnimals.erase(histAnimals.begin()), histMonsters.erase(histMonsters.begin());
            int monsters = 0;
            for (int k = 0; k < K_HUMAN; ++k) monsters += isMonster(k) ? w.pop[k] : 0;
            histPeople.push_back(float(people)), histAnimals.push_back(float(animals - monsters - w.pop[K_FISH])), histMonsters.push_back(float(monsters));
        }
        const float mw = 230 * scale, mh = mw * w.H / w.W;
        ImGui::SetNextWindowPos({pad, topY});
        const float histReserve = panelHistory && !w.log.empty() ? (2 + histLines * 2) * ImGui::GetTextLineHeightWithSpacing() + 2 * pad : pad;
        ImGui::SetNextWindowSizeConstraints({mw + 2 * ImGui::GetStyle().WindowPadding.x, 0}, {mw + 2 * ImGui::GetStyle().WindowPadding.x, std::max(200.f * scale, disp.y - topY - histReserve)});
        ImGui::SetNextWindowSize({mw + 2 * ImGui::GetStyle().WindowPadding.x, 0});
        ImGui::Begin("minimap", nullptr, scrolly); // the list scrolls when the window is short
        const ImVec2 a = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##map", {mw, mh});
        if (ImGui::IsItemActive()) camX = (io.MousePos.x - a.x) / mw * w.W, camY = (io.MousePos.y - a.y) / mh * w.H, follow = false;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddImage(ImTextureID(mapTex), a, {a.x + mw, a.y + mh}, {0, 1}, {1, 0}); // drawn bottom-up by the shader
        const ImVec2 lo = toTile({0, 0}), hi = toTile(disp);
        dl->PushClipRect(a, {a.x + mw, a.y + mh}, true);
        dl->AddRect({a.x + lo.x / w.W * mw, a.y + lo.y / w.H * mh}, {a.x + hi.x / w.W * mw, a.y + hi.y / w.H * mh}, IM_COL32(255, 255, 255, 230), 0.f, 0, 1.5f);
        dl->PopClipRect();
        ImGui::Checkbox(ICON_LINECHART "  Population graph", &showStats);
        ImGui::Checkbox(ICON_TROPHY "  World records", &showRecords);
        ImGui::Checkbox(ICON_LIST "  Bestiary", &showBestiary);
        ImGui::Checkbox(ICON_USERS "  People", &showPeople);
        ImGui::Checkbox(ICON_CROSSHAIRS "  Roster", &showRoster);
        ImGui::Checkbox(ICON_SITEMAP "  Plots", &showPlots);
        ImGui::Checkbox(ICON_GLOBE "  Fleet", &showFleet);
        ImGui::Checkbox(ICON_FLASK "  Technology", &showTech);
        ImGui::Checkbox(ICON_BOMB "  Battles", &showBattles);
        ImGui::Checkbox(ICON_TROPHY "  Achievements", &medals().open);
        ImGui::Checkbox(ICON_FLAG "  Wars, clans, faiths", &showAffairs);
        ImGui::Checkbox(ICON_STAR "  Faiths and cultures", &showFaiths);
        ImGui::Checkbox(ICON_FLASK "  Creature traits", &showTraitEd);
        ImGui::Checkbox(ICON_LEAF "  Subspecies editor", &showStrainEd);
        ImGui::Checkbox(ICON_MAGIC "  Trait editor", &showTraits);
        ImGui::Checkbox(ICON_CROSSHAIRS "  Armoury", &showArmoury);
        ImGui::Checkbox(ICON_FLAG "  Quests and heroes", &showAdv);
        if (showStats) {
            auto plot = [&](const char* label, const std::vector<float>& h, ImU32 col) {
                ImGui::PushStyleColor(ImGuiCol_PlotLines, col);
                char now[32];
                std::snprintf(now, sizeof now, "%s %.0f", label, h.empty() ? 0.f : h.back());
                ImGui::PlotLines("##p", h.data(), int(h.size()), 0, now, 0, FLT_MAX, {mw, 46 * scale});
                ImGui::PopStyleColor();
            };
            ImGui::PushID(1), plot("People", histPeople, IM_COL32(236, 176, 72, 255)), ImGui::PopID();
            ImGui::PushID(2), plot("Land animals", histAnimals, IM_COL32(120, 200, 120, 255)), ImGui::PopID();
            ImGui::PushID(3), plot("Monsters", histMonsters, IM_COL32(230, 90, 90, 255)), ImGui::PopID();
        }
        for (size_t i = 0; i < favs.size();) { // favourites: click to find them; the dead are announced and dropped
            const Creature* alive = nullptr;
            for (const Creature& c : w.cr)
                if (c.id == favs[i].id) { alive = &c; break; }
            if (!alive) {
                toast = favs[i].name + " has died", toastUntil = ImGui::GetTime() + 5;
                favs.erase(favs.begin() + i);
                continue;
            }
            ImGui::PushID(int(favs[i].id));
            if (ImGui::Selectable((std::string(ICON_STAR "  ") + favs[i].name).c_str(), selected == favs[i].id)) selected = favs[i].id, follow = true, zoom = std::max(zoom, 10.f);
            ImGui::PopID();
            ++i;
        }
        const float leftY = topY + ImGui::GetWindowHeight() + pad;
        ImGui::End();

        // --- realm details: opened from the Realms list ------------------------------------------
        if (Kingdom* k = w.kingdom(selectedKingdom)) {
            ImGui::SetNextWindowPos({pad, leftY});
            ImGui::SetNextWindowSize({mw + 2 * ImGui::GetStyle().WindowPadding.x, 0});
            ImGui::SetNextWindowSizeConstraints({0, 0}, {FLT_MAX, std::max(160.f, disp.y - leftY - pad)});
            ImGui::Begin("realm", nullptr, scrolly);
            if (nameFor != k->id) nameFor = k->id, std::snprintf(nameBuf, sizeof nameBuf, "%s", k->name.c_str());
            { const ImVec2 bp = ImGui::GetCursorScreenPos(); drawBanner(ImGui::GetWindowDrawList(), bp, 2.6f * scale, *k); ImGui::Dummy({0, 38 * scale}); ImGui::SetItemTooltip("This realm's banner."); }
            float col[3] = {k->r / 255.f, k->g / 255.f, k->b / 255.f};
            if (ImGui::ColorEdit3("##colour", col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel)) k->r = uint8_t(col[0] * 255), k->g = uint8_t(col[1] * 255), k->b = uint8_t(col[2] * 255);
            ImGui::SetItemTooltip("Pick this realm's colour.");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::InputText("##name", nameBuf, sizeof nameBuf) && nameBuf[0]) k->name = nameBuf;
            ImGui::SetItemTooltip("Type to rename this realm.");
            ImGui::TextDisabled("%s realm, %lld years old", kKinds[k->kind].name, (long long)((w.tick - k->founded) / YEAR));
            ImGui::Text("%s", kAgeNames[k->age]);
            ImGui::SameLine(0, 14 * scale);
            ImGui::Text(ICON_STAR "  %s", k->faith && k->faith <= w.religions.size() ? w.religions[k->faith - 1].name.c_str() : kCreedNames[k->creed % CREEDS]);
            ImGui::SetItemTooltip("%s", kCreedHelp[k->creed % CREEDS]);
            ImGui::TextDisabled(ICON_FLAG "  Town plan: %s", kPlanNames[planOf(*k) % PLANS]);
            if (k->royal && k->royal <= w.families.size()) ImGui::TextDisabled(ICON_TROPHY "  Royal house: %s%s", w.families[k->royal - 1].name.c_str(), k->heir ? ("  (heir " + w.nameFor(k->heir, k->kind) + ")").c_str() : "");
            if (const uint16_t rc = w.realmCulture(k->id)) ImGui::TextDisabled(ICON_USERS "  %s culture", w.cultures[rc - 1].name.c_str());
            ImGui::TextDisabled(ICON_COG "  Technology: %s  (%.0f)", kTechNames[std::min<int>(k->tech, 5)], k->techPts), ImGui::TextDisabled(ICON_MAGIC "  Sorcery: %s  (%.0f)", kArcanaNames[std::min<int>(k->arcana, 5)], k->arcPts);
            ImGui::TextDisabled(ICON_ROCKET "  Alien tech: %s  (%.0f)", kAlienNames[std::min<int>(k->alien, 5)], k->alienPts), ImGui::SetItemTooltip("Salvaged from crashed UFOs. Villages near a wreck strip it for points (a laboratory and power plant speed it up); the top two tiers also need technology.");
            ImGui::TextDisabled("Leans toward %s", k->focus == 1 ? "technology" : k->focus == 2 ? "sorcery" : "neither: balanced");
            for (int cb = 0; cb < CUSTOMS; ++cb)
                if (k->customs >> cb & 1) ImGui::TextDisabled(ICON_FLAG "  %s", traitInfo(TS_REALM, cb).name), ImGui::SetItemTooltip("%s", traitInfo(TS_REALM, cb).help);
            ImGui::SetItemTooltip("Realms learn as their people live. Each new age makes their fighters hit a quarter harder.");
            if (w.supreme == k->id) ImGui::TextColored(ImVec4(1, 0.82f, 0.35f, 1), "SUPREME KINGDOM"), ImGui::SetItemTooltip("The strongest realm by far. It cannot form alliances, and the lesser realms may band together against it.");
            ImGui::TextDisabled("Power %d   Renown %d   Villages %d of %d", w.strength(k->id), w.renown(k->id), k->villages, w.maxVillages(*k));
            ImGui::SetItemTooltip("Power = warriors x 2 + villages x 5 + 1. Renown is prestige from age, villages, wars won and soldiers. Past the village limit (people, ruler's stewardship, age) every village loses loyalty and may break away.");
            ImGui::TextDisabled("Ruler's way: %s", kPersonaNames[k->persona]), ImGui::SetItemTooltip("%s", kPersonaHelp[k->persona]);
            drawRealmMottoW1(w, *k);
            if (ImGui::TreeNode("Opinions of other realms")) {
                for (const Kingdom& o : w.kingdoms)
                    if (o.alive && o.id != k->id) {
                        const int op = w.opinion(k->id, o.id);
                        ImGui::TextColored(op < 0 ? ImVec4(1, 0.5f, 0.4f, 1) : ImVec4(0.55f, 0.85f, 0.6f, 1), "%+4d  %s", std::max(-99, op), o.name.c_str());
                    }
                ImGui::TreePop();
                ImGui::SetItemTooltip("What this realm's court thinks of each other realm: the ruler's charm, shared people, faith and creed, old wars (they fade over twenty years), alliance, war. Under 20 and a war may be plotted; an alliance needs at least 0.");
            }
            if (k->king && ImGui::Selectable((std::string(ICON_TROPHY "  ") + k->kingName).c_str(), false)) selected = k->king, follow = true, zoom = std::max(zoom, 10.f);
            if (k->wars.empty()) ImGui::TextDisabled("At peace");
            for (uint16_t o : k->wars) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "At war with %s", w.kingdoms[o - 1].name.c_str());
            for (uint16_t o : k->allies) ImGui::TextColored(ImVec4(0.5f, 0.85f, 0.55f, 1), "Allied with %s  (bond %d)", w.kingdoms[o - 1].name.c_str(), w.pactLevel(k->id, o)), ImGui::SetItemTooltip("%s: %d years together. Each bond level adds a little to the army and to food from trade, and allies march to relieve a besieged partner.", w.pactName(k->id, o).c_str(), w.pactYears(k->id, o));
            drawRealmHistoryW1(w, *k);
            if (k->overlord) ImGui::TextColored(ImVec4(0.9f, 0.7f, 0.4f, 1), "Pays tribute to %s", w.kingdoms[k->overlord - 1].name.c_str());
            {
                int army = 0, vil[5] = {0, 0, 0, 0, 0};
                float food = 0, wood = 0, stone = 0;
                for (const Village& v : w.villages)
                    if (v.alive && !v.planned && v.kingdom == k->id) ++vil[v.tier], food += v.food, wood += v.wood, stone += v.stone;
                for (const Creature& c : w.cr)
                    if (!c.dead && c.job == J_SOLDIER && isFolk(c.kind) && w.kingdomOf(c) == k->id) ++army;
                ImGui::TextDisabled("%d cit%s (%d metropolis, %d world), %d town%s, %d village%s", vil[2] + vil[3] + vil[4], vil[2] + vil[3] + vil[4] == 1 ? "y" : "ies", vil[3], vil[4], vil[1], vil[1] == 1 ? "" : "s", vil[0], vil[0] == 1 ? "" : "s");
                ImGui::Text(ICON_BOMB "  Army %d", army);
                ImGui::SameLine(0, 14 * scale);
                ImGui::TextDisabled("food %.0f  wood %.0f  stone %.0f", food, wood, stone);
            }
            ImGui::Separator();
            ImGui::BeginChild("villages", {0, 132 * scale}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            for (const Village& v : w.villages) {
                if (!v.alive || v.planned || v.kingdom != k->id) continue;
                char line[96];
                std::snprintf(line, sizeof line, "%s  %s  %d", v.tier >= 2 ? ICON_STAR : v.tier == 1 ? ICON_FLAG : " ", v.name.c_str(), v.pop);
                ImGui::PushID(v.id);
                if (ImGui::Selectable(line, selectedVillage == v.id)) selectedVillage = v.id, selected = 0, follow = false, camX = v.x, camY = v.y;
                ImGui::PopID();
            }
            ImGui::EndChild();
            if (ImGui::Button(ICON_TIMES "  Close")) selectedKingdom = 0;
            ImGui::End();
        } else
            selectedKingdom = 0;
    }

    // --- records: the oldest, the deadliest, the biggest ----------------------------------------
    if (showTree) { // ancestors above, descendants below; click a living relative to go to them
        ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.4f}, ImGuiCond_Appearing, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({360 * scale, 420 * scale}, ImGuiCond_Appearing);
        if (ImGui::Begin(ICON_LIST "  Family tree", &showTree, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) {
            const Creature* root = nullptr;
            for (const Creature& c : w.cr)
                if (c.id == treeId) root = &c;
            const int kind = root ? root->kind : K_HUMAN;
            auto person = [&](uint32_t id, const char* role) {
                const Creature* who = nullptr;
                for (const Creature& c : w.cr)
                    if (c.id == id && !c.dead) who = &c;
                const std::string label = std::string(role) + w.nameFor(id, kind, who ? who->cult : uint16_t(0)) + (who ? "" : "  (gone)");
                if (who) {
                    if (ImGui::Selectable(label.c_str())) selected = id, camX = who->x, camY = who->y, follow = false;
                } else
                    ImGui::TextDisabled("%s", label.c_str());
            };
            std::function<void(uint32_t, int)> up = [&](uint32_t id, int depth) {
                const Lineage* l = w.parentsOf(id);
                if (!l) return;
                ImGui::Indent(14 * scale);
                for (uint32_t p : {l->mother, l->father})
                    if (p) {
                        person(p, depth == 0 ? "Parent  " : depth == 1 ? "Grandparent  " : "Forebear  ");
                        if (depth < 3) up(p, depth + 1);
                    }
                ImGui::Unindent(14 * scale);
            };
            std::function<void(uint32_t, int)> down = [&](uint32_t id, int depth) {
                int shown = 0;
                ImGui::Indent(14 * scale);
                for (const Lineage& l : w.lineage)
                    if (l.mother == id || l.father == id) {
                        if (++shown > 12) { ImGui::TextDisabled("and more"); break; }
                        person(l.id, depth == 0 ? "Child  " : "Grandchild  ");
                        if (depth == 0) down(l.id, 1);
                    }
                ImGui::Unindent(14 * scale);
            };
            ImGui::TextDisabled("Ancestors");
            up(treeId, 0);
            if (!w.parentsOf(treeId)) ImGui::TextDisabled("  A founder: no known parents.");
            ImGui::Separator();
            ImGui::PushFont(bold);
            ImGui::Text("%s the %s", w.nameFor(treeId, kind, root ? root->cult : uint16_t(0)).c_str(), kKinds[kind].name);
            ImGui::PopFont();
            ImGui::Separator();
            ImGui::TextDisabled("Descendants");
            down(treeId, 0);
        }
        ImGui::End();
    }
    if (showPlots) { // the schemes of the realms' rulers, with progress
        ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.4f}, ImGuiCond_Appearing, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({520 * scale, 360 * scale}, ImGuiCond_Appearing);
        if (ImGui::Begin(ICON_SITEMAP "  Plots", &showPlots, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) {
            if (!(w.rules.plots && w.rules.diplomacy)) ImGui::TextWrapped("Turn on the Plots and Diplomacy laws (L) and realms will scheme: alliances, wars and peace talks take years to ripen.");
            if (w.plots.empty()) ImGui::TextDisabled("No schemes afoot.");
            static const char* iconOf[PL_COUNT] = {"i_plot_alliance", "i_plot_war", "i_plot_peace", "i_plot_war", "i_plot_rebel", "i_plot_culture", "i_plot_divide", "i_plot_lang", "i_plot_book", "i_plot_pact"};
            for (const Plot& p : w.plots) {
                const ImVec2 o = ImGui::GetCursorScreenPos();
                PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), iconOf[p.type % PL_COUNT], {o.x + 18 * scale, o.y + 18 * scale}, 34 * scale);
                ImGui::Dummy({40 * scale, 38 * scale});
                ImGui::SameLine();
                ImGui::BeginGroup();
                if (p.type == PL_PACT) { // an alliance record: its bond level
                    ImGui::Text("%s  %s  +  %s", kPlotNames[p.type], w.kingdoms[p.kingdom - 1].name.c_str(), w.kingdoms[p.target - 1].name.c_str());
                    ImGui::TextDisabled("level %d, %d years together: %s", w.pactLevel(p.kingdom, p.target), w.pactYears(p.kingdom, p.target), w.pactName(p.kingdom, p.target).c_str());
                    ImGui::ProgressBar(clamp01(float(w.pactLevel(p.kingdom, p.target)) / 4.f), {260 * scale, 8 * scale}, "");
                } else if (p.type >= PL_REBEL) { // a village leader's scheme
                    const Creature* c = nullptr;
                    for (const Creature& x : w.cr) if (x.id == p.plotter) { c = &x; break; }
                    const Village* v = c && c->village && c->village <= w.villages.size() ? &w.villages[c->village - 1] : nullptr;
                    ImGui::Text("%s  %s  of  %s", kPlotNames[p.type], c ? w.nameOf(*c).c_str() : "?", v ? v->name.c_str() : "?");
                    ImGui::TextDisabled("%s, since year %lld", w.kingdoms[p.kingdom - 1].name.c_str(), (long long)(p.start / YEAR) + 1);
                    ImGui::ProgressBar(clamp01(p.progress / 60.f), {260 * scale, 8 * scale}, "");
                } else {
                    ImGui::Text("%s  %s  >  %s", kPlotNames[p.type % PL_COUNT], w.kingdoms[p.kingdom - 1].name.c_str(), w.kingdoms[p.target - 1].name.c_str());
                    ImGui::TextDisabled("%s, since year %lld", w.kingdoms[p.kingdom - 1].kingName.c_str(), (long long)(p.start / YEAR) + 1);
                    ImGui::ProgressBar(clamp01(p.progress / 60.f), {260 * scale, 8 * scale}, "");
                }
                ImGui::EndGroup();
                ImGui::Separator();
            }
        }
        ImGui::End();
    }
    { float fx = 0, fy = 0; if (worldWindows(w, scale, selectedVillage, fx, fy)) camX = fx, camY = fy, follow = false; }
    if (showBattles) { float bx = 0, by = 0; if (drawBattleWindow(w, showBattles, scale, watchWar, bx, by)) camX = bx, camY = by, follow = false, watchWar = false, zoom = std::max(zoom, 12.f); }
    if (showTech) drawTechWindow(w, showTech, scale, techPick, selectedVillage && selectedVillage <= w.villages.size() ? w.villages[selectedVillage - 1].kingdom : 0);
    if (showFleet) { // every boat: where it is going, how hurt it is; click a row to fly there
        ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.45f}, ImGuiCond_Appearing, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({760 * scale, 420 * scale}, ImGuiCond_Appearing);
        if (ImGui::Begin(ICON_GLOBE "  Fleet", &showFleet, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) {
            float fx = 0, fy = 0;
            if (fleetTable(w, scale, fx, fy)) camX = fx, camY = fy, follow = false;
        }
        ImGui::End();
    }
    if (showPeople) { // the gallery of notable people
        uint32_t pickId = 0;
        float px_ = 0, py_ = 0;
        if (drawPeopleWindow(w, showPeople, scale, selected, pickId, px_, py_)) selected = pickId, selectedBuilding = -1, camX = px_, camY = py_, follow = true;
    }
    if (showRoster) { // every person with their skills and kit: sort by any column, click a row to go there
        ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.45f}, ImGuiCond_Appearing, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({980 * scale, 560 * scale}, ImGuiCond_Appearing);
        if (ImGui::Begin(ICON_CROSSHAIRS "  Roster", &showRoster, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) {
            std::vector<const char*> names = {"All realms"};
            std::vector<uint16_t> ids = {0};
            for (const Kingdom& k : w.kingdoms)
                if (k.alive) names.push_back(k.name.c_str()), ids.push_back(k.id);
            rosterRealm = std::min<int>(rosterRealm, int(names.size()) - 1);
            ImGui::SetNextItemWidth(260 * scale);
            ImGui::Combo("Realm", &rosterRealm, names.data(), int(names.size()));
            struct Row { const Creature* c; };
            std::vector<Row> rows;
            for (const Creature& c : w.cr)
                if (!c.dead && isFolk(c.kind) && c.age >= w.kinds[c.kind].adultAge && (ids[size_t(rosterRealm)] == 0 || w.kingdomOf(const_cast<Creature&>(c)) == ids[size_t(rosterRealm)])) rows.push_back({&c});
            ImGui::SameLine(), ImGui::TextDisabled("%zu adults", rows.size());
            if (ImGui::BeginTable("roster", 12, ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit)) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_NoSort, 120 * scale);
                ImGui::TableSetupColumn("People", ImGuiTableColumnFlags_NoSort, 90 * scale);
                ImGui::TableSetupColumn("Age", 0, 40 * scale);
                ImGui::TableSetupColumn("Int", 0, 46 * scale);
                ImGui::TableSetupColumn("War", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending, 50 * scale);
                ImGui::TableSetupColumn("Stew", 0, 52 * scale);
                ImGui::TableSetupColumn("Dip", 0, 46 * scale);
                ImGui::TableSetupColumn("Kills", 0, 54 * scale);
                ImGui::TableSetupColumn("Weapon", 0, 250 * scale);
                ImGui::TableSetupColumn("Armour", 0, 210 * scale);
                ImGui::TableSetupColumn("Trinkets", 0, 104 * scale);
                ImGui::TableSetupColumn("Rank", 0, 52 * scale);
                ImGui::TableHeadersRow();
                auto trinkets = [](const Creature& c) { int n = 0; for (int s = 0; s < EXTRA_SLOTS; ++s) n += c.gear[s] ? c.gq[s] * 3 + itemTier(c.gear[s]) + 1 : 0; return n; };
                auto rank = [&](const Creature& c) { return int(c.wq) * 3 + int(c.aq) * 3 + (c.weapon ? itemTier(c.weapon) + 1 : 0) + (c.armor ? itemTier(c.armor) + 1 : 0) + trinkets(c); };
                if (ImGuiTableSortSpecs* sp = ImGui::TableGetSortSpecs()) {
                    const int col = sp->SpecsCount ? sp->Specs[0].ColumnIndex : 4;
                    const bool asc = sp->SpecsCount && sp->Specs[0].SortDirection == ImGuiSortDirection_Ascending;
                    auto key = [&](const Creature& c) -> int { switch (col) { case 2: return int(c.age * 10); case 3: return c.intel; case 5: return c.steward; case 6: return c.dip; case 7: return c.kills; case 8: return c.wq * 100 + (c.weapon ? itemTier(c.weapon) * 10 + itemDoctrine(c.weapon) : 0); case 9: return c.aq * 100 + (c.armor ? itemTier(c.armor) * 10 + itemDoctrine(c.armor) : 0); case 10: return trinkets(c); case 11: return rank(c); default: return c.warfare; } };
                    std::stable_sort(rows.begin(), rows.end(), [&](const Row& x, const Row& y) { return asc ? key(*x.c) < key(*y.c) : key(*x.c) > key(*y.c); });
                }
                static const ImVec4 qcol[Q_COUNT] = {{0.72f, 0.74f, 0.78f, 1}, {0.45f, 0.85f, 0.5f, 1}, {0.4f, 0.65f, 1.f, 1}, {0.75f, 0.5f, 1.f, 1}, {1.f, 0.62f, 0.2f, 1}};
                const size_t shown = std::min<size_t>(rows.size(), 300);
                for (size_t i = 0; i < shown; ++i) {
                    const Creature& c = *rows[i].c;
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    if (ImGui::Selectable((w.nameOf(c) + "##r" + std::to_string(c.id)).c_str(), c.id == selected, ImGuiSelectableFlags_SpanAllColumns)) selected = c.id, camX = c.x, camY = c.y, follow = false;
                    ImGui::TableNextColumn(), ImGui::TextUnformatted(kKinds[c.kind].name);
                    ImGui::TableNextColumn(), ImGui::Text("%.0f", c.age);
                    ImGui::TableNextColumn(), ImGui::Text("%d", c.intel);
                    ImGui::TableNextColumn(), ImGui::Text("%d", c.warfare);
                    ImGui::TableNextColumn(), ImGui::Text("%d", c.steward);
                    ImGui::TableNextColumn(), ImGui::Text("%d", c.dip);
                    ImGui::TableNextColumn(), ImGui::Text("%d", c.kills);
                    ImGui::TableNextColumn(), ImGui::TextColored(qcol[std::min<int>(c.wq, Q_COUNT - 1)], "%s", c.weapon ? itemLabel(c.weapon, c.wq, c.wseed, false, c.rune).c_str() : "-");
                    ImGui::TableNextColumn(), ImGui::TextColored(qcol[std::min<int>(c.aq, Q_COUNT - 1)], "%s", c.armor ? itemLabel(c.armor, c.aq, c.aseed, true, c.arune).c_str() : "-");
                    ImGui::TableNextColumn();
                    { // helm, boots, ring, amulet as small icons
                        const float bx = 22 * scale;
                        const ImVec2 p0 = ImGui::GetCursorScreenPos();
                        ImGui::Dummy({4 * bx, bx});
                        for (int s = 0; s < EXTRA_SLOTS; ++s) drawGearIcon(ImGui::GetWindowDrawList(), s + SL_HELM, c.gear[s], c.gq[s], {p0.x + (float(s) + 0.5f) * bx, p0.y + bx * 0.5f}, bx);
                        if (ImGui::IsItemHovered() && (c.gear[0] || c.gear[1] || c.gear[2] || c.gear[3])) {
                            ImGui::BeginTooltip();
                            for (int s = 0; s < EXTRA_SLOTS; ++s)
                                if (c.gear[s]) ImGui::TextColored(qcol[std::min<int>(c.gq[s], Q_COUNT - 1)], "%s: %s (%s)", kSlotNames[s + SL_HELM], gearLabel(s + SL_HELM, c.gear[s], c.gq[s], c.gseed[s]).c_str(), gearEffectText(s + SL_HELM, c.gear[s], c.gq[s]).c_str());
                            ImGui::EndTooltip();
                        }
                    }
                    ImGui::TableNextColumn(), ImGui::Text("%d", rank(c));
                }
                ImGui::EndTable();
            }
        }
        ImGui::End();
    }
    if (showBestiary) { // every kind that has ever lived in this world, with its stats; the rest are still mysteries
        ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.45f}, ImGuiCond_Appearing, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({640 * scale, 520 * scale}, ImGuiCond_Appearing);
        int found = 0;
        for (int k = 0; k < K_COUNT; ++k) found += int(w.seenKinds >> k & 1);
        if (ImGui::Begin((std::string(ICON_LIST "  Bestiary  ") + std::to_string(found) + "/" + std::to_string(int(K_COUNT))).c_str(), &showBestiary, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) {
            const float cw = 140 * scale, ch = 128 * scale;
            const int cols = std::max(1, int(ImGui::GetContentRegionAvail().x / (cw + 8 * scale)));
            for (int kind = 0; kind < K_COUNT; ++kind) {
                if (kind % cols) ImGui::SameLine();
                const bool seen = w.seenKinds >> kind & 1;
                const KindDef& kd = w.kinds[kind];
                ImGui::BeginChild(("bst" + std::to_string(kind)).c_str(), {cw, ch}, ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
                const ImVec2 o = ImGui::GetCursorScreenPos();
                ImDrawList* cl = ImGui::GetWindowDrawList();
                ImGui::Dummy({cw - 16 * scale, 64 * scale});
                if (seen) {
                    static const float day[3] = {1, 1, 1};
                    const float rs = std::min(11.f + 14.f * kd.size, 26.f) * scale;
                    drawCreature(cl, {o.x + (cw - 16 * scale) * 0.5f, o.y + 38 * scale}, rs, kind, IM_COL32(kd.r, kd.g, kd.b, 255), IM_COL32(214, 214, 214, 255), 1.f, float(ImGui::GetTime()), CF_NOSHADOW, day, 7u);
                    ImGui::Text("%s", kd.name);
                    ImGui::TextDisabled("HP %.0f  Bite %.0f", kd.maxHp, kd.attack);
                    ImGui::TextDisabled("%d alive", w.pop[kind]);
                } else {
                    cl->AddText({o.x + (cw - 16 * scale) * 0.5f - 6 * scale, o.y + 22 * scale}, IM_COL32(120, 126, 140, 255), "?");
                    ImGui::TextDisabled("Undiscovered");
                    ImGui::TextDisabled("Spawn or breed one");
                }
                ImGui::EndChild();
            }
        }
        ImGui::End();
    }
    if (showRecords) {
        ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.4f}, ImGuiCond_Appearing, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({520 * scale, 0}, ImGuiCond_Appearing);
        if (ImGui::Begin(ICON_TROPHY "  World records", &showRecords, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize)) {
            const Creature *oldest = nullptr, *deadliest = nullptr, *elder = nullptr;
            for (const Creature& c : w.cr) {
                if (!oldest || c.age > oldest->age) oldest = &c;
                if (isFolk(c.kind) && (!elder || c.age > elder->age)) elder = &c;
                if (c.kills && (!deadliest || c.kills > deadliest->kills)) deadliest = &c;
            }
            auto who = [&](const Creature& c) { return isFolk(c.kind) ? w.nameOf(c) + " the " + kKinds[c.kind].name : std::string(kKinds[c.kind].name); };
            auto row = [&](const char* label, const Creature* c, const std::string& detail) {
                ImGui::TextDisabled("%s", label);
                ImGui::SameLine(170 * scale);
                if (!c) return ImGui::TextDisabled("nobody yet");
                ImGui::PushID(label);
                if (ImGui::Selectable((who(*c) + ", " + detail).c_str(), false)) selected = c->id, follow = true, zoom = std::max(zoom, 10.f);
                ImGui::PopID();
            };
            char buf[64];
            std::snprintf(buf, sizeof buf, "%.0f years", oldest ? oldest->age : 0.f), row("Oldest creature", oldest, buf);
            std::snprintf(buf, sizeof buf, "%.0f years", elder ? elder->age : 0.f), row("Oldest person", elder, buf);
            std::snprintf(buf, sizeof buf, "%d kills", deadliest ? deadliest->kills : 0), row("Deadliest", deadliest, buf);
            const Village* big = nullptr;
            for (const Village& v : w.villages)
                if (v.alive && !v.planned && (!big || v.pop > big->pop)) big = &v;
            const Kingdom *wide = nullptr, *old = nullptr;
            for (const Kingdom& k : w.kingdoms) {
                if (!k.alive) continue;
                if (!wide || k.pop > wide->pop) wide = &k;
                if (!old || k.founded < old->founded) old = &k;
            }
            ImGui::TextDisabled("Largest settlement");
            ImGui::SameLine(170 * scale);
            if (!big) ImGui::TextDisabled("none yet");
            else if (ImGui::Selectable((big->name + ", " + std::to_string(big->pop) + " people").c_str(), false)) selectedVillage = big->id, selected = 0, follow = false, camX = big->x, camY = big->y;
            ImGui::TextDisabled("Largest realm");
            ImGui::SameLine(170 * scale);
            ImGui::Text("%s", wide ? (wide->name + ", " + std::to_string(wide->pop) + " people").c_str() : "none yet");
            ImGui::TextDisabled("Oldest realm");
            ImGui::SameLine(170 * scale);
            ImGui::Text("%s", old ? (old->name + ", " + std::to_string((w.tick - old->founded) / YEAR) + " years").c_str() : "none yet");
            ImGui::Separator();
            if (ImGui::BeginTable("counts", 4, ImGuiTableFlags_SizingStretchProp)) {
                ImGui::TableSetupColumn("Kind"), ImGui::TableSetupColumn("Alive"), ImGui::TableSetupColumn("Born"), ImGui::TableSetupColumn("Died");
                ImGui::TableHeadersRow();
                for (int k = 0; k < K_COUNT; ++k) {
                    if (!w.pop[k] && !w.deaths[k]) continue;
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn(), ImGui::Text("%s", kKinds[k].name);
                    ImGui::TableNextColumn(), ImGui::Text("%d", w.pop[k]);
                    ImGui::TableNextColumn(), ImGui::Text("%ld", w.births[k]);
                    ImGui::TableNextColumn(), ImGui::Text("%ld", w.deaths[k]);
                }
                ImGui::EndTable();
            }
        }
        ImGui::End();
    }

    // --- chronicle: everything that has happened, newest first ---------------------------------
    if (showChronicle) {
        ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.45f}, ImGuiCond_Appearing, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({560 * scale, disp.y * 0.6f}, ImGuiCond_Appearing);
        if (ImGui::Begin(ICON_HISTORY "  Chronicle", &showChronicle, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar)) {
            for (int c = 0; c < LC_COUNT; ++c) { // which kinds of news to show (the pop-up headlines follow the same choice)
                bool on = chronMask >> c & 1;
                if (c) ImGui::SameLine();
                if (ImGui::Checkbox(kLogCatNames[c], &on)) chronMask = on ? chronMask | 1u << c : chronMask & ~(1u << c);
            }
            ImGui::Separator();
            for (size_t i = w.log.size(); i-- > 0;) {
                const LogEntry& e = w.log[i];
                if (!(chronMask >> logCategory(e.text) & 1)) continue;
                ImGui::PushID(int(i));
                ImGui::TextDisabled("Year %lld", (long long)(e.tick / YEAR) + 1);
                ImGui::SameLine(90 * scale);
                ImGui::TextWrapped("%s", e.text.c_str());
                if (ImGui::IsItemHovered() && (e.x != 0 || e.y != 0)) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) camX = e.x, camY = e.y, zoom = std::max(zoom, 6.f), follow = false;
                }
                ImGui::PopID();
            }
        }
        ImGui::End();
    }

    if (people == 0 && nVillages == 0 && ImGui::GetTime() >= toastUntil) { // an empty world: say how to begin
        ImGui::SetNextWindowPos({disp.x * 0.5f, topY + 8 * scale}, 0, {0.5f, 0});
        ImGui::Begin("hint", nullptr, fixed | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
        ImGui::TextUnformatted(ICON_USERS "  Open the Peoples tab and drop a few people on land to start a civilisation.");
        ImGui::End();
    }
    if (ImGui::GetTime() < toastUntil) {
        ImGui::SetNextWindowPos({disp.x * 0.5f, topY + 8 * scale}, 0, {0.5f, 0});
        ImGui::Begin("toast", nullptr, fixed | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
        ImGui::TextUnformatted(toast.c_str());
        ImGui::End();
    }

    // --- history: the last things that happened, click to go there ------------------------------
    if (!w.log.empty() && panelHistory) {
        ImGui::SetNextWindowPos({pad, disp.y - pad}, 0, {0, 1});
        ImGui::SetNextWindowSize({std::max(260 * scale, (disp.x - pw) * 0.5f - 2 * pad), 0});
        ImGui::Begin("history", nullptr, fixed);
        ImGui::TextDisabled(ICON_HISTORY "  HISTORY");
        ImGui::SameLine();
        if (ImGui::SmallButton("Open chronicle")) showChronicle = !showChronicle;
        for (size_t i = w.log.size() > size_t(histLines) ? w.log.size() - size_t(histLines) : 0; i < w.log.size(); ++i) {
            const LogEntry& e = w.log[i];
            ImGui::PushID(int(i));
            ImGui::TextWrapped("Year %lld: %s", (long long)(e.tick / YEAR) + 1, e.text.c_str());
            if (ImGui::IsItemHovered() && (e.x != 0 || e.y != 0)) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) camX = e.x, camY = e.y, zoom = std::max(zoom, 6.f);
            }
            ImGui::PopID();
        }
        ImGui::End();
    }
    drawEvents();
    drawSearch();
    drawRelations();
    drawLaws();
    drawAffairs();
    if (float fx, fy; drawFaithsWindow(w, showFaiths, scale, faithTab, fx, fy)) camX = fx, camY = fy, follow = gliding = false;
    drawCreatureTraitEditor(w, showTraitEd, scale, selected, giftMask, opt.ctEd ? opt.ctTarget : -1, opt.ctTab);
    opt.ctEd = false;
    if (float fx, fy; drawStrainEditor(w, showStrainEd, scale, selected, fx, fy, selected, wantStrainTraits)) camX = fx, camY = fy, follow = gliding = false, zoom = std::max(zoom, 8.f);
    if (wantStrainTraits) showTraitEd = opt.ctEd = true, opt.ctTarget = 1, opt.ctTab = -1;
    if (selectedKingdom != lastSelK) lastSelK = selectedKingdom, traitEd.sel[TS_REALM] = selectedKingdom; // the editor follows what the god has selected
    if (selectedVillage != lastSelV) {
        lastSelV = selectedVillage;
        if (const Village* sv = w.village(selectedVillage)) traitEd.sel[TS_CULTURE] = sv->culture, traitEd.sel[TS_FAITH] = sv->faith, traitEd.sel[TS_REALM] = sv->kingdom;
    }
    if (selected != lastSelC) {
        lastSelC = selected;
        for (const Creature& c : w.cr)
            if (c.id == selected && c.fam) traitEd.sel[TS_CLAN] = c.fam;
    }
    if (float fx, fy; drawTraitEditor(w, showTraits, scale, traitEd, fx, fy)) camX = fx, camY = fy, follow = gliding = false;
    if (float fx, fy; drawArmoury(w, showArmoury, scale, armoury, fx, fy)) camX = fx, camY = fy, follow = gliding = false;
    if (float fx, fy; drawAdventureWindow(w, showAdv, scale, fx, fy)) camX = fx, camY = fy, follow = gliding = false;
}

// Who is at war or allied with whom, as a ring of realms joined by red (war) and green (alliance) lines.
void App::drawRelations() {
    if (!showRelations) return;
    std::vector<const Kingdom*> ks;
    for (const Kingdom& k : w.kingdoms)
        if (k.alive) ks.push_back(&k);
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({disp.x - 300 * scale, 90 * scale}, ImGuiCond_Appearing, {1, 0});
    ImGui::SetNextWindowSize({340 * scale, 380 * scale}, ImGuiCond_Appearing);
    bool open = true;
    ImGui::Begin("Relations", &open, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar);
    if (ks.size() < 2) ImGui::TextDisabled("Two realms are needed.");
    const ImVec2 o = ImGui::GetCursorScreenPos(), sz = ImGui::GetContentRegionAvail();
    const ImVec2 c(o.x + sz.x * 0.5f, o.y + sz.y * 0.5f);
    const float R = std::max(40.f, std::min(sz.x, sz.y) * 0.36f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    auto pos = [&](size_t i) { const float a = float(i) / std::max<size_t>(1, ks.size()) * TAU - PI * 0.5f; return ImVec2(c.x + std::cos(a) * R, c.y + std::sin(a) * R); };
    for (size_t i = 0; i < ks.size(); ++i)
        for (size_t j = i + 1; j < ks.size(); ++j) {
            if (w.atWar(ks[i]->id, ks[j]->id)) px::line(dl, pos(i), pos(j), IM_COL32(240, 90, 80, 230), 2.5f * scale);
            else if (w.allied(ks[i]->id, ks[j]->id)) px::line(dl, pos(i), pos(j), IM_COL32(110, 210, 120, 230), 2.5f * scale);
        }
    for (size_t i = 0; i < ks.size(); ++i) {
        const ImVec2 p = pos(i);
        const float rr = (7.f + std::min(14.f, std::sqrt(float(ks[i]->pop)) * 0.6f)) * scale;
        px::disc(dl, p, rr + 2, IM_COL32(20, 22, 30, 255)), px::disc(dl, p, rr, IM_COL32(ks[i]->r, ks[i]->g, ks[i]->b, 255));
        const ImVec2 ts = ImGui::CalcTextSize(ks[i]->name.c_str());
        dl->AddText({p.x - ts.x * 0.5f, p.y + rr + 2}, IM_COL32(230, 232, 240, 255), ks[i]->name.c_str());
        if (ImGui::IsMouseHoveringRect({p.x - rr, p.y - rr}, {p.x + rr, p.y + rr}) && ImGui::IsMouseClicked(0)) selectedKingdom = ks[i]->id;
    }
    ImGui::Dummy(sz);
    ImGui::End();
    showRelations = open;
}

// The world-laws window: every rule of the simulation as a switch, in categories, with a filter and three bulk buttons.
void App::drawLaws() {
    if (!showLaws) return;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize({640 * scale, 600 * scale}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.46f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    bool open = true;
    ImGui::Begin(ICON_BALANCE "  World laws", &open, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar);
    int on = 0;
    for (int i = 0; i < kLawCount; ++i) on += w.rules.*(kLaws[i].flag);
    ImGui::TextDisabled("%d of %d laws on. Changes apply at once and are saved with the world.", on, kLawCount);
    if (ImGui::Button("Enable all")) for (int i = 0; i < kLawCount; ++i) w.rules.*(kLaws[i].flag) = true;
    ImGui::SameLine();
    if (ImGui::Button("Disable all")) for (int i = 0; i < kLawCount; ++i) w.rules.*(kLaws[i].flag) = false;
    ImGui::SameLine();
    if (ImGui::Button("Defaults")) w.rules = Rules{};
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##lawfilter", "Filter laws...", lawFilter, sizeof lawFilter);
    ImGui::Separator();
    ImGui::BeginChild("lawlist", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
    // The two laws with a number: how many people the world may hold, and how Gaia treats disasters.
    ImGui::TextDisabled("WORLD SIZE AND GAIA");
    bool capped = w.rules.maxPeople > 0;
    if (ImGui::Checkbox("Population cap", &capped)) w.rules.maxPeople = capped ? std::max(w.rules.maxPeople, 200) : 0;
    ImGui::SetItemTooltip("Villages stop having children, and migrants stop arriving, once this many people are alive.");
    if (capped) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(220 * scale);
        ImGui::SliderInt("##maxpeople", &w.rules.maxPeople, 20, 5000, "max %d people", ImGuiSliderFlags_Logarithmic);
    }
    ImGui::SetNextItemWidth(300 * scale);
    static const char* gaia[] = {"Protected: disasters spare the land", "Normal", "Amplified: disasters hit harder"};
    ImGui::Combo("Gaia's covenant", &w.rules.gaia, gaia, 3);
    ImGui::SetItemTooltip("Damage to the world from explosions, fires, quakes and other disasters: spared, normal, or amplified.");
    std::string filter = lawFilter;
    for (auto& ch : filter) ch = char(tolower(ch));
    const char* cat = nullptr;
    bool table = false;
    for (int i = 0; i < kLawCount; ++i) {
        const LawDef& l = kLaws[i];
        if (!filter.empty()) {
            std::string hay = std::string(l.name) + " " + l.help + " " + l.category;
            for (auto& ch : hay) ch = char(tolower(ch));
            if (hay.find(filter) == std::string::npos) continue;
        }
        if (!cat || std::strcmp(cat, l.category) != 0) {
            if (table) ImGui::EndTable();
            cat = l.category;
            ImGui::Spacing();
            ImGui::TextDisabled("%s", cat);
            table = ImGui::BeginTable(("##cat" + std::to_string(i)).c_str(), 2);
        }
        if (!table) continue;
        ImGui::TableNextColumn();
        ImGui::PushID(i);
        ImGui::Checkbox(l.name, &(w.rules.*(l.flag)));
        ImGui::PopID();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", l.help);
    }
    if (table) ImGui::EndTable();
    ImGui::EndChild();
    ImGui::End();
    showLaws = open;
}

// Wars, clans, faiths and libraries: the records the simulation keeps, in four tabs. Click a row to fly there.
void App::drawAffairs() {
    if (!showAffairs) return;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize({620 * scale, 460 * scale}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.45f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    bool open = true;
    ImGui::Begin(ICON_FLAG "  Wars, clans and faiths", &open, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar);
    if (ImGui::BeginTabBar("##affairs")) {
        if (ImGui::BeginTabItem("Wars")) {
            ImGui::BeginChild("wars", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            if (w.wars.empty()) ImGui::TextDisabled("No wars yet.");
            else {
                int tally[3] = {0, 0, 0}, raging = 0;
                for (const War& x : w.wars) {
                    if (x.end < 0) ++raging;
                    else ++tally[w.warOutcome(x)[0] == 'a' ? 0 : w.warOutcome(x)[0] == 'd' ? 1 : 2];
                }
                ImGui::TextDisabled("%zu wars: %d raging, attackers prevailed %d, defenders held %d, ended in peace %d", w.wars.size(), raging, tally[0], tally[1], tally[2]);
            }
            for (size_t i = w.wars.size(); i-- > 0;) {
                const War& x = w.wars[i];
                if (x.a == 0 || x.a > w.kingdoms.size() || x.b == 0 || x.b > w.kingdoms.size()) continue;
                const Kingdom &ka = w.kingdoms[x.a - 1], &kb = w.kingdoms[x.b - 1];
                const bool live = x.end < 0;
                ImGui::PushID(int(i));
                ImGui::TextColored(live ? ImVec4(1, 0.5f, 0.4f, 1) : ImVec4(0.6f, 0.62f, 0.68f, 1), "%s %s", live ? ICON_BOMB : ICON_CHECK, x.name.c_str());
                ImGui::SameLine();
                ImGui::TextDisabled("%s  vs  %s", ka.name.c_str(), kb.name.c_str());
                ImGui::Text("   %s war, year %lld to %s, lost %d vs %d", kWarTypeNames[x.type % WT_COUNT], (long long)(x.start / YEAR) + 1, live ? "now" : std::to_string((long long)(x.end / YEAR) + 1).c_str(), x.lossA, x.lossB);
                ImGui::TextDisabled("   score %+d  (villages taken %d / %d, prisoners %d / %d)  %s", w.warScore(x), x.takenA, x.takenB, x.jailA, x.jailB, live ? (std::abs(w.warScore(x)) >= 10 ? (w.warScore(x) > 0 ? "attackers ahead" : "defenders ahead") : "undecided") : kWarOutcomeNames[x.outcome % WO_COUNT]);
                ImGui::TextDisabled("   %s", w.warOutcome(x).c_str());
                ImGui::PopID();
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Clans")) {
            ImGui::BeginChild("clans", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            int shown = 0;
            for (const Family& f : w.families)
                if (f.members >= 4) {
                    ++shown;
                    { const ImVec2 bp = ImGui::GetCursorScreenPos(); drawClanBanner(ImGui::GetWindowDrawList(), {bp.x, bp.y + 1 * scale}, 1.5f * scale, f, uint16_t(&f - w.families.data() + 1)); ImGui::Dummy({18 * scale, 0}); ImGui::SameLine(); }
                    ImGui::TextColored(f.clan ? ImVec4(0.99f, 0.82f, 0.25f, 1) : ImVec4(0.8f, 0.82f, 0.88f, 1), "%s House %s", f.clan ? ICON_TROPHY : " ", f.name.c_str());
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s, %d living%s", kKinds[f.kind].name, f.members, f.clan ? " (a clan: hits a tenth harder)" : "");
                    for (int t = 0; t < KTRAITS; ++t)
                        if (f.traits >> t & 1) ImGui::TextDisabled("      %s", traitInfo(TS_CLAN, t).name), ImGui::SetItemTooltip("%s", traitInfo(TS_CLAN, t).help);
                }
            if (!shown) ImGui::TextDisabled("Families appear as people are born. Ten living members make a clan.");
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Faiths")) {
            ImGui::BeginChild("faiths", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            for (const Religion& r : w.religions)
                if (r.followers > 0) {
                    ImGui::Text(ICON_STAR "  %s", r.name.c_str());
                    ImGui::SameLine();
                    ImGui::TextDisabled("%d followers", r.followers);
                    ImGui::TextDisabled("      %s: %s", kCreedNames[r.creed % CREEDS], kCreedHelp[r.creed % CREEDS]);
                }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Libraries")) {
            ImGui::BeginChild("libs", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            int total = 0;
            for (const Village& v : w.villages)
                if (v.alive && v.books > 0) {
                    total += v.books;
                    ImGui::PushID(v.id);
                    if (ImGui::Selectable((std::string(ICON_LIST "  ") + v.name + "  (" + std::to_string(v.books) + " books)").c_str())) camX = float(v.x), camY = float(v.y), follow = gliding = false;
                    ImGui::PopID();
                }
            if (!total) ImGui::TextDisabled("Towns raise libraries; scholars write books that keep a realm learning.");
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
    showAffairs = open;
}

// Big moments pop up as small banners under the top bar; click one to fly there.
void App::drawEvents() {
    const double now = ImGui::GetTime();
    std::vector<const LogEntry*> fresh;
    for (size_t i = w.log.size(); i > 0 && fresh.size() < 16; --i) {
        const LogEntry& e = w.log[i - 1];
        if (e.tick == evTick && e.text == evText) break;
        fresh.push_back(&e);
    }
    if (!w.log.empty()) evTick = w.log.back().tick, evText = w.log.back().text;
    for (size_t i = fresh.size(); i-- > 0;) {
        const LogEntry& e = *fresh[i];
        auto has = [&](const char* t) { return e.text.find(t) != std::string::npos; };
        const char* icon = nullptr;
        ImU32 col = kAccent;
        bool major = false;
        if (advToast(e.text, icon, col, major)) {}
        else if (has("declared war") || has("driven to war")) icon = ICON_BOMB, col = IM_COL32(240, 100, 90, 255), major = true;
        else if (has("broke away")) icon = ICON_FLAG, col = IM_COL32(240, 150, 70, 255), major = true;
        else if (has("grew into a city")) icon = ICON_STAR, col = IM_COL32(252, 208, 62, 255), major = true;
        else if (has("grew into")) icon = ICON_STAR, col = IM_COL32(252, 208, 62, 255);
        else if (has("joined the war")) icon = ICON_BOMB, col = IM_COL32(230, 120, 100, 255);
        else if (has("War began")) icon = ICON_BOMB, col = IM_COL32(240, 100, 90, 255), major = true;
        else if (has("grown into a clan") || has("takes up")) icon = ICON_TROPHY, col = IM_COL32(252, 208, 62, 255);
        else if (has("betrayed") || has("Assassins") || has("rat king")) icon = ICON_SKULL, col = IM_COL32(220, 90, 110, 255), major = true;
        else if (has("monolith")) icon = ICON_MAGIC, col = IM_COL32(130, 230, 255, 255);
        else if (has("descends on")) icon = ICON_WARNING, col = IM_COL32(240, 120, 70, 255), major = true;
        else if (has("held its")) icon = ICON_STAR, col = IM_COL32(190, 150, 240, 255);
        else if (has("royal marriage")) icon = ICON_HEART, col = IM_COL32(240, 140, 190, 255);
        else if (has("made peace") || has("swore an alliance")) icon = ICON_CHECK, col = IM_COL32(120, 210, 130, 255);
        else if (has("now rules")) icon = ICON_TROPHY, col = IM_COL32(252, 208, 62, 255);
        else if (has("lies abandoned") || has("destroyed") || has("fell")) icon = ICON_TIMES, col = IM_COL32(170, 170, 180, 255);
        else if (has("raised a wonder")) icon = ICON_STAR, col = IM_COL32(252, 208, 62, 255), major = true;
        else if (has("adopted the") || has("turned to the")) icon = ICON_MAGIC, col = IM_COL32(190, 150, 240, 255);
        else if (has("schism") || has("prophet")) icon = ICON_STAR, col = IM_COL32(190, 150, 240, 255), major = true;
        else if (has("celebrated") || has("festival")) icon = ICON_GIFT, col = IM_COL32(240, 190, 120, 255);
        else if (has("burned, and") || has("seized the books")) icon = ICON_FIRE, col = IM_COL32(240, 130, 70, 255);
        else if (has("Caravans")) icon = ICON_GIFT, col = IM_COL32(150, 200, 150, 255);
        else if (has("crossed the sea")) icon = ICON_SHARE, col = IM_COL32(110, 190, 230, 255);
        if (!icon || ((speed >= 2 && !paused) && !major) || !(chronMask >> logCategory(e.text) & 1)) continue; // fast forward: only the headlines; a category switched off in the chronicle stays quiet here too
        events.push_back({e.text, icon, col, e.x, e.y, now});
        if (has("declared war") || has("driven to war")) audio.play(Audio::HORN, 0.7f);
        else if (has("grew into a city") || has("raised a wonder")) audio.play(Audio::FANFARE, 0.6f);
        else if (has("made peace") || has("swore an alliance")) audio.play(Audio::CHIME, 0.4f);
    }
    std::erase_if(events, [&](const EventToast& t) { return now - t.t0 > 8; });
    if (events.size() > 4) events.erase(events.begin(), events.end() - 4);
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    int slotY = 0;
    for (size_t i = events.size(); i-- > 0;) { // newest at the top
        const EventToast& t = events[i];
        const float age = float(now - t.t0), a = std::min({1.f, age / 0.25f, (8.f - age) / 1.f});
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, std::max(0.f, a));
        ImGui::SetNextWindowPos({disp.x * 0.5f, 74 * scale + slotY * 40 * scale}, 0, {0.5f, 0});
        ImGui::Begin(("##event" + std::to_string(slotY)).c_str(), nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                         ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
        dl->AddRectFilled(wp, {wp.x + 4 * scale, wp.y + ws.y}, t.col);
        ImGui::PushStyleColor(ImGuiCol_Text, t.col);
        ImGui::TextUnformatted(t.icon);
        ImGui::PopStyleColor();
        ImGui::SameLine();
        ImGui::TextUnformatted(t.text.c_str());
        if (ImGui::IsWindowHovered() && (t.x != 0 || t.y != 0)) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) glideX = t.x, glideY = t.y, gliding = true, follow = false;
        }
        ImGui::End();
        ImGui::PopStyleVar();
        ++slotY;
    }
}

// Ctrl+K or "/": type a few letters, get any tool or power under the brush.
void App::drawSearch() {
    if (!searching) return;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.22f}, 0, {0.5f, 0});
    ImGui::SetNextWindowSize({480 * scale, 0});
    ImGui::Begin("##search", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
    if (focusSearch) ImGui::SetKeyboardFocusHere(), focusSearch = false;
    ImGui::SetNextItemWidth(-1);
    const bool enter = ImGui::InputTextWithHint("##q", "Find a tool, power or creature...", searchBuf, sizeof searchBuf, ImGuiInputTextFlags_EnterReturnsTrue);
    auto lower = [](std::string t) { for (auto& ch : t) ch = char(tolower(ch)); return t; };
    const std::string q = lower(searchBuf);
    static std::string lastQ;
    static int sel = 0;
    if (q != lastQ) lastQ = q, sel = 0;
    struct Hit { const Tool* t; int tab; };
    std::vector<Hit> hits;
    auto subseq = [](const std::string& hay, const std::string& needle) { // "fb" finds "Fireball": letters in order, gaps allowed
        size_t j = 0;
        for (char ch : hay) if (j < needle.size() && ch == needle[j]) ++j;
        return j == needle.size();
    };
    for (int pass = 0; pass < 3; ++pass) // names that match first, then descriptions, then letters-in-order on the name
        for (int i = 0; i < TAB_GENES && hits.size() < 12; ++i)
            for (const Tool& t : kTabs[i]) {
                if (hits.size() >= 12) break;
                const std::string nm = lower(t.name);
                const bool inName = q.empty() || nm.find(q) != std::string::npos;
                const bool inHelp = !inName && lower(t.help).find(q) != std::string::npos;
                if (pass == 0 ? !inName : pass == 1 ? !inHelp : (inName || inHelp || !subseq(nm, q))) continue;
                hits.push_back({&t, i});
            }
    const int nHits = int(hits.size());
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) sel = nHits ? (sel + 1) % nHits : 0;
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) sel = nHits ? (sel + nHits - 1) % nHits : 0;
    int shown = nHits;
    const Tool* pick = nullptr;
    int pickTab = 0;
    for (int h = 0; h < nHits; ++h) {
        const Tool& t = *hits[size_t(h)].t;
        const int i = hits[size_t(h)].tab;
        ImGui::PushID(&t);
        char line[160];
        std::snprintf(line, sizeof line, "%s   %s", t.name, kTabNames[i] + (std::strchr(kTabNames[i], ' ') ? std::strchr(kTabNames[i], ' ') - kTabNames[i] + 2 : 0));
        if (ImGui::Selectable(line, h == sel)) pick = &t, pickTab = i;
        if (enter && h == sel) pick = &t, pickTab = i;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", t.help);
        ImGui::PopID();
    }
    if (!shown) ImGui::TextDisabled("Nothing matches.");
    if (pick && lockWhy(*pick)) toast = lockWhy(*pick), toastUntil = ImGui::GetTime() + 4, searching = false;
    else if (pick) tool = *pick, tab = pickTab, searching = false;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) searching = false;
    ImGui::End();
}

void App::frame(float dt) {
    animNow = opt.run ? animNow + dt : double(SDL_GetTicks()) * 0.001, frameDt = dt;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    if (menu && !inGame) { // the backdrop world drifts by on its own
        menuClock += dt;
        zoom = 5.5f;
        camX = w.W * (0.5f + 0.28f * std::sin(menuClock * 0.045f)), camY = w.H * (0.5f + 0.22f * std::sin(menuClock * 0.031f + 1.f));
    }
    if (!menu && inGameOrScript()) {
        medals().scanLog(w), medals().seconds(dt);
        if (ImGui::GetTime() - achCheck > 1.0) achCheck = ImGui::GetTime(), medals().update(w);
    }
    audio.setAmbience((menu ? 0.35f : 0.12f + 0.7f * clamp01((zoom - 2.f) / 12.f)) * (paused ? 0.4f : 1.f));
    if (!menu && ImGui::IsKeyPressed(ImGuiKey_F10, false)) menu = true, menuPage = 0, wasPaused = paused, paused = true;
    if (!menu) input();
    if (!paused && (opt.screenshot.empty() || opt.run)) {
        static const double rate[] = {30, 90, 300, 1200, 1e6}; // Max: as many steps as fit in a frame
        acc = std::min(acc + rate[speed] * dt, rate[speed] * 0.25); // never queue more than a quarter second
        Uint64 t0 = SDL_GetTicksNS();
        int done = 0;
        const bool watch = pauseWar || pauseFall || pauseDisaster;
        while (acc >= 1 && SDL_GetTicksNS() - t0 < 12'000'000) {
            w.step(), scenarioTick(w), acc -= 1, ++done;
            if (watch && scanPause()) break;
        }
        tps = tps * 0.9 + (done / std::max(1e-4f, dt)) * 0.1;
    }
    if (autosaveYears > 0 && !menu && opt.screenshot.empty()) { // every N years into one of two rotating files
        const int64_t year = w.tick / YEAR;
        if (autosaveAt < 0) autosaveAt = year + autosaveYears;
        else if (year >= autosaveAt) autosave(), autosaveAt = year + autosaveYears;
    }
    if (ImGui::GetTime() - prefsCheck > 2.0) prefsCheck = ImGui::GetTime(), savePrefs(false); // options and open windows are remembered between runs
    if (spectate && !w.log.empty() && (w.log.size() != seenLog || w.log.back().tick != seenLogTick)) { // something new happened
        seenLog = w.log.size(), seenLogTick = w.log.back().tick;
        const LogEntry& e = w.log.back();
        if ((e.x != 0 || e.y != 0) && ImGui::GetTime() - lastJump > 6) glideX = e.x, glideY = e.y, gliding = true, follow = false, lastJump = ImGui::GetTime();
    }
    if (gliding) {
        const float k = std::min(1.f, dt * 2.5f);
        camX += (glideX - camX) * k, camY += (glideY - camY) * k, zoom += (std::max(zoom, 9.f) - zoom) * k;
        if (std::hypot(glideX - camX, glideY - camY) < 0.3f) gliding = false;
    }
    if (int& req = locateRequest(); req > 0) locateBuildings(req, locateRequestVillage()), req = 0; // a click in a village's building list
    drawWorld();
    px::cell = std::max(2.f, std::round(scale * 1.3f)); // the interface's own, smaller grid
    if (menu) drawMenu();
    else drawUi(), scenarioFlow();
    drawOverwrite();
    if (showHelp) drawHelpWindow(showHelp, scale);
    medals().drawWindow(scale), medals().drawToasts(scale);
    if (!menu) drawTips(scale);
    ImGui::Render();
    int fw, fh;
    SDL_GetWindowSizeInPixels(win, &fw, &fh);
    uploadWorld();
    glDisable(GL_SCISSOR_TEST), glDisable(GL_BLEND), glDisable(GL_DEPTH_TEST), glDisable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, mapW, mapH);
    renderMap(mapW, mapH, w.W * 0.5f, w.H * 0.5f, float(mapW) / w.W, true);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, fw, fh);
    renderMap(fw, fh, camX, camY, zoom * fw / ImGui::GetIO().DisplaySize.x, false);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    if (wantShot) { // F12: the picture goes next to the save files
        wantShot = false;
        const std::string file = saveBase + "demiurge-year" + std::to_string(w.tick / YEAR + 1) + "-" + std::to_string(SDL_GetTicks()) + ".png";
        toast = savePng(file, fw, fh) ? "Saved " + file : "Could not save the screenshot", toastUntil = ImGui::GetTime() + 4;
    }
}

static bool savePng(const std::string& path, int w, int h) {
    std::vector<uint8_t> px(size_t(w) * h * 4);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    SDL_Surface* s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
    if (!s) return false;
    for (int y = 0; y < h; ++y) {
        uint8_t* row = static_cast<uint8_t*>(s->pixels) + size_t(y) * s->pitch;
        std::memcpy(row, px.data() + size_t(h - 1 - y) * w * 4, size_t(w) * 4);
        for (int x = 0; x < w; ++x) row[x * 4 + 3] = 255;
    }
    bool ok = SDL_SavePNG(s, path.c_str());
    SDL_DestroySurface(s);
    return ok;
}

int runApp(const Options& o) {
    App app;
    if (!app.init(o)) return 1;
    Uint64 last = SDL_GetTicksNS();
    double frameMs = 0; // DM_PERF=1: average cost of a frame (sim + draw + glFinish) over the run, printed with the screenshot
    for (int frames = 0; app.running; ++frames) {
        const Uint64 f0 = SDL_GetTicksNS();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL3_ProcessEvent(&e);
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) app.running = false;
        }
        if (!o.clicks.empty() && frames >= 3 && (frames - 3) / 6 < int(o.clicks.size())) { // synthetic clicks (--click): real SDL mouse events, so the interface sees them as a person's
            auto ck = o.clicks[size_t((frames - 3) / 6)];
            ck.first /= SDL_GetWindowPixelDensity(app.win), ck.second /= SDL_GetWindowPixelDensity(app.win); // given in screenshot pixels
            SDL_Event ev{};
            switch ((frames - 3) % 6) {
                case 0: ev.type = SDL_EVENT_MOUSE_MOTION, ev.motion.windowID = SDL_GetWindowID(app.win), ev.motion.x = ck.first, ev.motion.y = ck.second; SDL_PushEvent(&ev); break;
                case 1: ev.type = SDL_EVENT_MOUSE_BUTTON_DOWN, ev.button.windowID = SDL_GetWindowID(app.win), ev.button.button = SDL_BUTTON_LEFT, ev.button.down = true, ev.button.clicks = 1, ev.button.x = ck.first, ev.button.y = ck.second; SDL_PushEvent(&ev); break;
                case 2: ev.type = SDL_EVENT_MOUSE_BUTTON_UP, ev.button.windowID = SDL_GetWindowID(app.win), ev.button.button = SDL_BUTTON_LEFT, ev.button.down = false, ev.button.clicks = 1, ev.button.x = ck.first, ev.button.y = ck.second; SDL_PushEvent(&ev); break;
                default: break;
            }
        }
        if (frames == 2 && !o.late.empty()) runScript(app.w, o.late);
        Uint64 now = SDL_GetTicksNS();
        app.frame(o.run ? 1.f / 60.f : float(now - last) * 1e-9f);
        last = now;
        if (!o.screenshot.empty() && o.burst > 0 && frames >= o.frames && (frames - o.frames) % std::max(1, o.burstStep) == 0) { // several pictures of a moving scene
            int fw, fh;
            SDL_GetWindowSizeInPixels(app.win, &fw, &fh);
            std::string name = o.screenshot;
            if (name.size() > 4 && name.substr(name.size() - 4) == ".png") name.resize(name.size() - 4);
            const int k = (frames - o.frames) / std::max(1, o.burstStep);
            savePng(name + "_" + std::to_string(k) + ".png", fw, fh);
            if (k + 1 >= o.burst) return 0;
        } else if (!o.screenshot.empty() && o.burst == 0 && frames >= o.frames) {
            int fw, fh;
            SDL_GetWindowSizeInPixels(app.win, &fw, &fh);
            bool ok = savePng(o.screenshot, fw, fh);
            std::printf("%s %s\n", ok ? "saved" : "FAILED to save", o.screenshot.c_str());
            if (std::getenv("DM_PERF")) std::printf("avg frame %.2f ms over %d frames, %zu creatures\n", frameMs / std::max(1, frames), frames, app.w.cr.size());
            return ok ? 0 : 1;
        }
        SDL_GL_SwapWindow(app.win);
        if (std::getenv("DM_PERF")) glFinish(), frameMs += double(SDL_GetTicksNS() - f0) * 1e-6;
    }
    app.savePrefs(true);
    app.audio.shutdown();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DestroyContext(app.gl);
    SDL_DestroyWindow(app.win);
    SDL_Quit();
    return 0;
}

} // namespace dm
