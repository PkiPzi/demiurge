#include "app/Achievements.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"
#include "sim/Extras.hpp"
#include "app/PxDraw.hpp"

namespace dm {

const char* const kAchCatNames[AC_COUNT] = {"Creation", "Civilisation", "War", "Nature", "Disasters", "Creatures", "Tech and sorcery", "Culture", "Exploration", "Mastery"};
const char* const kRarityNames[5] = {"Common", "Uncommon", "Rare", "Epic", "Legendary"};

// One medal per line: id, name, how to earn it, category, rarity, motif (a hand-drawn picture in tools/pixel_achievements.py), stat, goal.
// tools/pixel_achievements.py parses these lines to draw each medal: keep the A("...") shape on one line.
#define A(id, name, how, cat, rar, motif, stat, goal) {id, name, how, AC_##cat, rar, motif, stat, goal}
#define USE(p) (int(SK_USE) + int(p))
#define POP(k) (int(SK_POP) + int(k))
const AchDef kAch[] = {
    // --- creation -----------------------------------------------------------------------------------------------------------------------
    A("people", "First steps", "A people founds a village", CREATION, 0, "hut", SK_VILLAGES, 1),
    A("firstworld", "Let there be land", "Create your first world", CREATION, 0, "star", SK_WORLDS, 1),
    A("worlds10", "World-builder", "Create 10 worlds", CREATION, 1, "globe", SK_WORLDS, 10),
    A("worlds50", "Pantheon", "Create 50 worlds", CREATION, 3, "crown", SK_WORLDS, 50),
    A("brush", "Brush strokes", "Paint the land 50 times", CREATION, 0, "brush", SK_STROKES, 50),
    A("sculptor", "Sculptor of lands", "Paint the land 500 times", CREATION, 2, "hammer", SK_STROKES, 500),
    A("palette", "A full palette", "Paint with 10 different terrains", CREATION, 1, "gem", SK_DTERRAIN, 10),
    A("spawner", "Hand of life", "Drop creatures 100 times", CREATION, 1, "hand", SK_SPAWNS, 100),
    A("breeder", "Cradle-keeper", "Drop creatures 1,000 times", CREATION, 2, "cradle", SK_SPAWNS, 1000),
    A("kindhand", "Menagerist", "Drop 20 different kinds of creature by hand", CREATION, 2, "paw", SK_DSPAWN, 20),
    A("powers100", "Power surge", "Use powers 100 times", CREATION, 1, "bolt", SK_POWERS, 100),
    A("powers1000", "Thunder on tap", "Use powers 1,000 times", CREATION, 3, "cloud", SK_POWERS, 1000),
    A("tinkerer", "Tinkerer", "Try 15 different powers", CREATION, 1, "gear", SK_DPOWERS, 15),
    A("omnipotent", "Omnipotent", "Try 60 different powers", CREATION, 4, "eye", SK_DPOWERS, 60),
    A("cradles", "Cradle of millions", "A hundred thousand births across your worlds", CREATION, 3, "egg", SK_BIRTHS, 100000),
    A("patient", "Patient god", "Watch for an hour in all", CREATION, 1, "hourglass", SK_SECONDS, 3600),
    A("watcher", "Eternal watcher", "Watch for twenty hours in all", CREATION, 3, "moon", SK_SECONDS, 72000),
    A("ages", "Ages pass", "Let a thousand years go by across your worlds", CREATION, 1, "hourglass", SK_YEARS, 1000),
    // --- civilisation -------------------------------------------------------------------------------------------------------------------
    A("village5", "Hamlets", "Five villages at once", CIVIL, 0, "house", SK_VILLAGES, 5),
    A("village20", "Countryside", "Twenty villages at once", CIVIL, 1, "house", SK_VILLAGES, 20),
    A("village60", "Patchwork land", "Sixty villages at once", CIVIL, 2, "tent", SK_VILLAGES, 60),
    A("town", "Market town", "A village grows into a town", CIVIL, 0, "coin", SK_TOWNS, 1),
    A("city", "The first city", "A village grows into a city", CIVIL, 0, "tower", SK_CITIES, 1),
    A("city5", "Metropolis", "Five cities at once", CIVIL, 2, "castle", SK_CITIES, 5),
    A("city12", "Cities of the plain", "Twelve cities at once", CIVIL, 3, "castle", SK_CITIES, 12),
    A("crowns", "Many crowns", "Five realms at once", CIVIL, 1, "crown", SK_REALMS, 5),
    A("realm12", "A hundred flags", "Twelve realms at once", CIVIL, 2, "banner", SK_REALMS, 12),
    A("thousand", "A thousand souls", "1,000 people alive at once", CIVIL, 1, "heart", SK_PEOPLE, 1000),
    A("people5000", "Teeming", "5,000 people alive at once", CIVIL, 2, "heart", SK_PEOPLE, 5000),
    A("people15000", "Anthill", "15,000 people alive at once", CIVIL, 3, "cradle", SK_PEOPLE, 15000),
    A("six", "Every people", "All eight peoples alive in one world", CIVIL, 3, "mask", SK_FOLKKINDS, 8),
    A("bigtown", "Great city", "One settlement of 150 people", CIVIL, 2, "tower", SK_BIGTOWN, 150),
    A("bigrealm", "Empire", "One realm of 1,200 people", CIVIL, 3, "crown", SK_BIGREALM, 1200),
    A("century", "A hundred years", "Reach year 100", CIVIL, 1, "hourglass", SK_YEAR, 100),
    A("yr300", "Three centuries", "Reach year 300", CIVIL, 2, "hourglass", SK_YEAR, 300),
    A("yr1000", "A millennium", "Reach year 1,000", CIVIL, 3, "sun", SK_YEAR, 1000),
    A("wonder", "Wonder of the world", "A realm raises a wonder", CIVIL, 1, "statue", SK_WONDERS, 1),
    A("wonder3", "Three wonders", "Three wonders standing at once", CIVIL, 3, "statue", SK_WONDERS, 3),
    A("bronze", "Bronze dawn", "A realm reaches the Bronze Age", CIVIL, 0, "axe", SK_AGE, 1),
    A("steel", "The Steel Age", "A realm reaches the Steel Age", CIVIL, 2, "anvil", SK_AGE, 3),
    A("roads", "Roadbuilders", "A hundred tiles of road", CIVIL, 0, "arrow", SK_ROADS, 100),
    A("allroads", "All roads", "A thousand tiles of road", CIVIL, 2, "arrow", SK_ROADS, 1000),
    A("walls", "Behind stone", "Forty tiles of city wall", CIVIL, 1, "shield", SK_WALLS, 40),
    A("harbour", "Harbour lights", "Five boats afloat at once", CIVIL, 1, "boat", SK_BOATS, 5),
    A("fleet", "Admiralty", "Thirty boats afloat at once", CIVIL, 2, "boat", SK_BOATS, 30),
    A("libraries", "Reading rooms", "Five libraries standing", CIVIL, 1, "book", SK_LIBRARIES, 5),
    A("temples", "Houses of worship", "Five temples standing", CIVIL, 1, "candle", SK_TEMPLES, 5),
    A("markets", "Bazaar", "Six markets standing", CIVIL, 1, "coin", SK_MARKETS, 6),
    A("founders", "Settlers", "Twenty new villages founded", CIVIL, 1, "tent", SK_L_FOUNDED, 20),
    A("refugees", "Open gates", "Refugees flee to safety twenty times", CIVIL, 1, "hand", SK_L_REFUGEE, 20),
    // --- war ----------------------------------------------------------------------------------------------------------------------------
    A("war", "The first war", "Two realms go to war", WAR, 0, "sword", SK_L_WARS, 1),
    A("wars10", "Drums of war", "Ten wars declared", WAR, 1, "horn", SK_L_WARS, 10),
    A("wars50", "Age of iron", "Fifty wars declared", WAR, 3, "spear", SK_L_WARS, 50),
    A("alliance", "Friends in high places", "Two realms swear an alliance", WAR, 0, "rings", SK_L_ALLIANCE, 1),
    A("allies10", "Web of treaties", "Ten alliances sworn", WAR, 2, "chain", SK_L_ALLIANCE, 10),
    A("marriage", "A royal wedding", "Peace is sealed with a marriage", WAR, 1, "rings", SK_L_MARRIAGE, 1),
    A("peace", "Peacemaker", "Five wars ended in peace", WAR, 1, "feather", SK_L_PEACE, 5),
    A("conqueror", "Conqueror", "A realm captures a village", WAR, 1, "banner", SK_L_CAPTURED, 1),
    A("warlord", "Warlord", "Twenty-five villages captured", WAR, 3, "banner", SK_L_CAPTURED, 25),
    A("fall", "Fall of a realm", "A realm falls", WAR, 1, "skull", SK_L_FALLEN, 1),
    A("empirebreaker", "Empire-breaker", "Ten realms fall", WAR, 3, "skull", SK_L_FALLEN, 10),
    A("rebel", "Breakaway", "A village breaks away from its realm", WAR, 0, "flag", SK_L_REBEL, 1),
    A("betray", "Backstabber", "A realm betrays its ally", WAR, 1, "dagger", SK_L_BETRAY, 1),
    A("tribute", "Pay up", "A loser pays tribute to the winner", WAR, 1, "coin", SK_L_TRIBUTE, 1),
    A("vassals", "Overlord", "Three vassal realms at once", WAR, 2, "crown", SK_VASSALS, 3),
    A("ageage", "Age after age", "Live through eight ages in one world", CREATION, 1, "hourglass", SK_AGESSEEN, 8),
    A("wheelages", "Wheel of ages", "Live through thirty ages in one world", CREATION, 3, "hourglass", SK_AGESSEEN, 30),
    A("horrortowers", "Towers of horror", "Three spawner towers standing at once", DISASTER, 2, "tower", SK_SPAWNERS, 3),
    A("hellbelow", "The hell below", "1,500 tiles of infernal ground", DISASTER, 3, "skull", SK_INFERNAL, 1500),
    A("foreverwinter", "Forever winter", "1,500 tiles of permafrost", NATURE, 2, "cloud", SK_PERMAFROST, 1500),
    A("tsar", "Do not click", "Drop the Tsar bomb", DISASTER, 3, "bolt", SK_USE + int(PX_TSAR), 1),
    A("infinity", "Perfectly balanced", "Use the Infinity coin", DISASTER, 3, "coin", SK_USE + int(PX_INFINITY), 1),
    A("goo", "Last resort", "Release the grey goo", DISASTER, 2, "gem", SK_USE + int(PY_GOO), 1),
    A("fallout", "Fallout", "Drop an atomic bomb", DISASTER, 2, "cloud", SK_USE + int(PX_ATOMIC), 1),
    A("faithmass", "Faith of the masses", "300 people follow one faith", CULTURE, 2, "candle", SK_BIGFAITH, 300),
    A("tonguepeople", "Tongue of the people", "300 people share one culture", CULTURE, 2, "scroll", SK_BIGCULTURE, 300),
    A("babelkids", "Babel's children", "Six kinds of language spoken in one world", CULTURE, 2, "book", SK_LANGS, 6),
    A("bloodthicker", "Blood is thicker", "A Deathbound chief judges a traitor", CIVIL, 2, "skull", SK_L_JUDGED, 1),
    A("ascended", "Rise above", "A ruler performs the Rite of Ascension", WAR, 3, "crown", SK_L_ASCENDED, 1),
    A("thefollowing", "The following", "Three possessions in your worlds", CULTURE, 2, "eye", SK_L_POSSESSED, 3),
    A("crownpieces", "Pieces of a crown", "A realm falls apart with no heir", CIVIL, 2, "crown", SK_L_FRACTURED, 1),
    A("respectelders", "Respect your elders", "Five weapons given to elders", CIVIL, 1, "heart", SK_L_GIFTED, 5),
    A("freshfaces", "Fresh faces", "Handsome migrants arrive five times", CIVIL, 1, "heart", SK_L_HANDSOME, 5),
    A("againsttide", "Against the tide", "Lesser realms band together against a giant", WAR, 2, "banner", SK_L_COALITION, 1),
    A("soulharvest", "Soul harvest", "Three souls harvested", TECH, 2, "skull", SK_L_SOULS, 3),
    A("doomedglyphs", "Doomed glyphs", "A cursed script brings down a meteor", CULTURE, 2, "scroll", SK_L_DOOMED, 1),
    A("risingtower", "Something rises", "A tower or mound rises in the wilds", DISASTER, 1, "tower", SK_L_TOWER, 1),
    A("crowned", "Kingmaker", "Crown a ruler with the Crown power", WAR, 0, "crown", SK_L_CROWNED, 1),
    A("hero", "A hero is born", "A villager takes fifteen kills", WAR, 1, "sword", SK_HEROES, 1),
    A("hero10", "Company of heroes", "Ten heroes alive at once", WAR, 3, "shield", SK_HEROES, 10),
    A("slayer", "Monster slayer", "Villagers slay a monster", WAR, 1, "dragon", SK_L_SLAIN, 1),
    A("slain25", "Beast-hunters", "Twenty-five monsters slain", WAR, 2, "bow", SK_L_SLAIN, 25),
    A("siege", "Breached!", "A city wall is breached", WAR, 1, "tower", SK_L_BREACH, 1),
    A("worldwar", "World war", "Four realms at war at once", WAR, 2, "flame", SK_ATWAR, 4),
    A("legends", "Legendary arms", "Five legendary weapons or armours", WAR, 3, "gem", SK_LEGENDS, 5),
    A("massgrave", "Mass grave", "Five thousand deaths across your worlds", WAR, 2, "skull", SK_DEATHS, 5000),
    // --- nature -------------------------------------------------------------------------------------------------------------------------
    A("forest", "Greenwood", "2,000 tiles of forest", NATURE, 0, "tree", SK_FORESTS, 2000),
    A("forest20k", "The great forest", "20,000 tiles of forest", NATURE, 2, "tree", SK_FORESTS, 20000),
    A("lava", "Lava lake", "200 tiles of lava", NATURE, 1, "flame", SK_LAVA, 200),
    A("biome", "Biome keeper", "A biome skin lies over the land", NATURE, 1, "leaf", SK_BIOMES, 1),
    A("biome4", "Every skin", "All four biome skins in one world", NATURE, 3, "leaf", SK_BIOMES, 4),
    A("terrains", "Patchwork world", "Fourteen kinds of terrain at once", NATURE, 2, "mountain", SK_TERRAINS, 14),
    A("ore", "Prospector", "Twenty ore deposits", NATURE, 1, "pick", SK_ORE, 20),
    A("ore200", "Mother lode", "Two hundred ore deposits", NATURE, 2, "gem", SK_ORE, 200),
    A("fire", "Great fire", "Two hundred tiles burning at once", NATURE, 1, "flame", SK_FIRES, 200),
    A("plague", "Pestilence", "A named plague breaks out", NATURE, 0, "flask", SK_L_PLAGUE, 1),
    A("plague10", "Plague years", "Ten outbreaks", NATURE, 2, "flask", SK_L_PLAGUE, 10),
    A("sick100", "Quarantine!", "A hundred sick at once", NATURE, 2, "cross", SK_SICK, 100),
    A("famine", "Hunger", "A famine strikes a village", NATURE, 1, "wheat", SK_L_FAMINE, 1),
    A("wilds", "Teeming wilds", "1,000 animals alive at once", NATURE, 1, "paw", SK_ANIMALS, 1000),
    A("ark", "Noah's ark", "5,000 animals alive at once", NATURE, 3, "boat", SK_ANIMALS, 5000),
    A("strains", "Branching", "Three animal strains in one world", NATURE, 1, "leaf", SK_STRAINS, 3),
    A("strains20", "Evolver", "Twenty strains in one world", NATURE, 3, "star", SK_STRAINS, 20),
    A("outlaw", "Gone bad", "A villager takes to the hills as an outlaw", NATURE, 0, "mask", SK_L_OUTLAW, 1),
    A("morph", "Change of shape", "An old animal changes into a troll, golem, dragon or sea serpent", NATURE, 2, "wing", SK_L_MORPH, 1),
    // --- disasters ----------------------------------------------------------------------------------------------------------------------
    A("meteor", "Rock from the sky", "Call a meteor", DISASTER, 0, "meteor", USE(P_METEOR), 1),
    A("meteor25", "Rain of rocks", "Call twenty-five meteors", DISASTER, 2, "meteor", USE(P_METEOR), 25),
    A("bomb", "Fire in the hole", "Drop a bomb", DISASTER, 0, "bomb", USE(P_BOMB), 1),
    A("quake", "Shaken", "Cause an earthquake", DISASTER, 0, "mountain", USE(P_QUAKE), 1),
    A("volcano", "Mount doom", "Raise a volcano", DISASTER, 1, "volcano", USE(P_VOLCANO), 1),
    A("tornado", "Twister", "Summon a tornado", DISASTER, 0, "tornado", USE(P_TORNADO), 1),
    A("flood", "The flood", "Flood the coast", DISASTER, 1, "wave", USE(P_FLOOD), 1),
    A("tsunami", "Tidal wave", "Raise a tsunami", DISASTER, 1, "wave", USE(PW_TSUNAMI), 1),
    A("shower", "Falling stars", "Call a meteor shower", DISASTER, 1, "meteor", USE(PW_SHOWER), 1),
    A("lightning100", "Zeus", "Strike with lightning a hundred times", DISASTER, 2, "bolt", USE(P_LIGHTNING), 100),
    A("smite100", "Wrath", "Smite a hundred times", DISASTER, 2, "skull", USE(P_SMITE), 100),
    A("disasters5", "Calamity tourist", "Use five different disasters", DISASTER, 1, "tornado", SK_DISASTERS, 5),
    A("apocalypse", "Apocalypse", "Use twelve different disasters", DISASTER, 4, "volcano", SK_DISASTERS, 12),
    A("ufocrash", "Close encounter", "A UFO crashes", DISASTER, 1, "ufo", SK_L_UFO, 1),
    // --- creatures ----------------------------------------------------------------------------------------------------------------------
    A("golem", "Guardian", "A golem stands in the world", CREATURE, 0, "statue", POP(K_GOLEM), 1),
    A("dragon", "Here be dragons", "A dragon lives in the world", CREATURE, 1, "dragon", POP(K_DRAGON), 1),
    A("dragons5", "Wyrmwood", "Five dragons alive at once", CREATURE, 3, "dragon", POP(K_DRAGON), 5),
    A("hatch", "Hatchling", "A dragon egg hatches", CREATURE, 1, "egg", SK_L_HATCH, 1),
    A("bestiary", "Naturalist", "Discover 25 kinds of creature in one world", CREATURE, 1, "book", SK_SEEN, 25),
    A("seen50", "Zoologist", "Discover 50 kinds of creature in one world", CREATURE, 3, "book", SK_SEEN, 50),
    A("menagerie", "Every beast", "Discover every kind of creature in one world", CREATURE, 4, "paw", SK_SEEN, K_COUNT),
    A("crabzilla", "Colossus", "Crabzilla walks the shore", CREATURE, 2, "crab", POP(K_CRABZILLA), 1),
    A("leviathan", "Deep terror", "A leviathan rules the deep", CREATURE, 2, "fish", POP(K_LEVIATHAN), 1),
    A("ape", "Ground-pounder", "A giant ape lives in the forest", CREATURE, 1, "paw", POP(K_APE), 1),
    A("ufo", "Not alone", "A UFO flies", CREATURE, 1, "ufo", POP(K_UFO), 1),
    A("necro", "Death speaks", "A necromancer walks the land", CREATURE, 1, "skull", POP(K_NECROMANCER), 1),
    A("undead100", "The horde", "A hundred undead at once", CREATURE, 2, "ghost", POP(K_UNDEAD), 100),
    A("ants", "A colony", "A hundred ants at once", CREATURE, 1, "ant", POP(K_ANT), 100),
    A("brood", "Brood mass", "A brood mass takes root", CREATURE, 1, "egg", POP(K_BROODMASS), 1),
    A("mimic", "Chest, anyone?", "A mimic is out there", CREATURE, 1, "chest", POP(K_MIMIC), 1),
    A("menag8", "The menagerie", "All eight menagerie kinds in one world", CREATURE, 3, "gem", SK_MENAGERIE, 8),
    A("bosses", "Boss party", "Five kinds of boss alive at once", CREATURE, 3, "crown", SK_BOSSES, 5),
    A("kinds20", "Biodiversity", "Twenty kinds alive at once", CREATURE, 1, "leaf", SK_KINDS, 20),
    A("kinds40", "Cornucopia", "Forty kinds alive at once", CREATURE, 3, "leaf", SK_KINDS, 40),
    A("elemental", "Bound spirit", "A fire or storm elemental walks the land", CREATURE, 2, "flame", POP(K_FIREEL), 1),
    A("spectre", "Spectral host", "A spectre is raised", CREATURE, 2, "ghost", POP(K_SPECTRE), 1),
    // --- tech and sorcery ---------------------------------------------------------------------------------------------------------------
    A("sorcerer", "The arcane arts", "A scholar takes up a calling and puts on the pointed hat", TECH, 0, "hat", SK_L_CALLING, 1),
    A("sorc10", "Conclave", "Ten sorcerers alive at once", TECH, 2, "staff", SK_SORCERERS, 10),
    A("arcana1", "Hedge sorcery", "A realm masters hedge sorcery", TECH, 1, "star", SK_ARCANA, 1),
    A("arcana2", "Rune-craft", "A realm masters rune-craft", TECH, 2, "rune", SK_ARCANA, 2),
    A("arcana3", "Stormcalling", "A realm masters stormcalling", TECH, 3, "bolt", SK_ARCANA, 3),
    A("arcana4", "High arcana", "A realm masters high arcana", TECH, 4, "hat", SK_ARCANA, 4),
    A("tech1", "Clockwork", "A realm builds clockwork crossbows", TECH, 1, "gear", SK_TECH, 1),
    A("tech2", "Black powder", "A realm learns black powder", TECH, 2, "bomb", SK_TECH, 2),
    A("tech4", "Repeating arms", "A realm fields repeating arms", TECH, 4, "gear", SK_TECH, 4),
    A("alien1", "Salvager", "A realm salvages alien circuitry", TECH, 2, "ufo", SK_ALIEN, 1),
    A("alien4", "Beyond the stars", "A realm masters phase engineering", TECH, 4, "ufo", SK_ALIEN, 4),
    A("lab", "Eureka", "A laboratory is built", TECH, 1, "flask", SK_LABS, 1),
    A("power", "Powered up", "A power plant is built", TECH, 2, "bolt", SK_POWERPLANTS, 1),
    A("radar", "Early warning", "A radar is built", TECH, 1, "eye", SK_RADARS, 1),
    A("battery", "Cannon fire", "A cannon battery is built", TECH, 1, "bomb", SK_BATTERIES, 1),
    A("spire", "Arcane spire", "An arcane spire is raised", TECH, 1, "tower", SK_SPIRES, 1),
    A("forge", "Runesmiths", "An enchanting forge is lit", TECH, 1, "anvil", SK_FORGES, 1),
    A("circle", "Summoners", "A summoning circle is drawn", TECH, 2, "rings", SK_CIRCLES, 1),
    A("archive", "Arcane archive", "An arcane archive opens", TECH, 2, "scroll", SK_ARCHIVES, 1),
    A("ritual", "The great working", "A realm works a great ritual", TECH, 2, "moon", SK_L_RITUAL, 1),
    A("ritual10", "High priests", "Ten great rituals", TECH, 3, "moon", SK_L_RITUAL, 10),
    A("scholars", "Scholars", "Ten breakthroughs in technology or sorcery", TECH, 1, "scroll", SK_L_MASTERY, 10),
    // --- culture ------------------------------------------------------------------------------------------------------------------------
    A("cultures5", "Many tongues", "Five cultures in one world", CULTURE, 1, "speech", SK_CULTURES, 5),
    A("cultures20", "Babel", "Twenty cultures in one world", CULTURE, 3, "speech", SK_CULTURES, 20),
    A("tongue", "Drifting speech", "A language drifts", CULTURE, 1, "speech", SK_L_TONGUE, 1),
    A("faith3", "Three faiths", "Three faiths in one world", CULTURE, 1, "candle", SK_FAITHS, 3),
    A("faith10", "Pantheon of prayer", "Ten faiths in one world", CULTURE, 3, "sun", SK_FAITHS, 10),
    A("prophet", "A prophet arises", "A prophet founds a faith", CULTURE, 1, "staff", SK_L_PROPHET, 1),
    A("schism", "Schism", "A faith splits in two", CULTURE, 1, "cross", SK_L_SCHISM, 1),
    A("festival", "Merrymaking", "A festival is held", CULTURE, 0, "mask", SK_L_FESTIVAL, 1),
    A("festival25", "Feast days", "Twenty-five festivals", CULTURE, 2, "cup", SK_L_FESTIVAL, 25),
    A("books", "Bookish", "Ten books shelved in one world", CULTURE, 0, "book", SK_BOOKS, 10),
    A("books100", "The great library", "A hundred books in one world", CULTURE, 2, "book", SK_BOOKS, 100),
    A("burned", "Burned books", "A library burns", CULTURE, 1, "flame", SK_L_BURNED, 1),
    A("clan", "A proud house", "A family becomes a clan", CULTURE, 1, "banner", SK_CLANS, 1),
    A("clan5", "Great houses", "Five clans in one world", CULTURE, 2, "banner", SK_CLANS, 5),
    A("statue", "In stone", "A village raises a statue to a fallen hero", CULTURE, 1, "statue", SK_STATUES, 1),
    A("statue10", "Hall of heroes", "Ten statues standing", CULTURE, 3, "statue", SK_STATUES, 10),
    A("lineage", "Four generations", "A villager has great-grandparents on record", CULTURE, 1, "cradle", SK_LINEAGE, 1),
    A("weddings", "Wedding bells", "Fifty couples wed", CULTURE, 2, "rings", SK_L_WEDDED, 50),
    // --- exploration --------------------------------------------------------------------------------------------------------------------
    A("shapes", "Four corners", "Create a world of every shape", EXPLORE, 1, "compass", SK_DSHAPES, 4),
    A("saves", "Safe keeping", "Save a world", EXPLORE, 0, "scroll", SK_SAVES, 1),
    A("loads", "Back again", "Load a saved world", EXPLORE, 0, "key", SK_LOADS, 1),
    A("scn1", "Challenger", "Start a scenario", EXPLORE, 0, "flag", SK_SCNPLAYED, 1),
    A("scn10", "Seasoned challenger", "Start ten scenarios", EXPLORE, 1, "flag", SK_SCNPLAYED, 10),
    A("daily1", "Daily bread", "Play the daily world", EXPLORE, 0, "sun", SK_DAILY, 1),
    A("daily7", "Habitual god", "Play the daily world seven times", EXPLORE, 2, "sun", SK_DAILY, 7),
    A("tips", "Willing student", "Read through the tips", EXPLORE, 0, "bulb", SK_TIPS, 1),
    A("atlas", "Atlas", "Create 25 worlds", EXPLORE, 2, "compass", SK_WORLDS, 25),
    // --- mastery ------------------------------------------------------------------------------------------------------------------------
    A("won1", "First victory", "Win a scenario", MASTERY, 1, "trophy", SK_SCNWON, 1),
    A("won5", "Champion", "Win five scenarios", MASTERY, 2, "trophy", SK_SCNWON, 5),
    A("won10", "Grand master", "Win ten scenarios", MASTERY, 3, "trophy", SK_SCNWON, 10),
    A("kinds10", "Every challenge", "Win ten different scenarios", MASTERY, 4, "crown", SK_SCNKINDS, 10),
    A("stars10", "Flawless", "Earn ten scenario stars", MASTERY, 2, "star", SK_SCNSTARS, 10),
    A("stars30", "Three-star legend", "Earn thirty scenario stars", MASTERY, 4, "star", SK_SCNSTARS, 30),
    A("scn_arena", "Arena victor", "Win the Arena", MASTERY, 1, "sword", int(SK_SCN) + 0, 1),
    A("scn_lastkingdom", "Last one standing", "Win Last Kingdom", MASTERY, 2, "crown", int(SK_SCN) + 1, 1),
    A("scn_islandhop", "Island hopper", "Win Island Hop", MASTERY, 1, "boat", int(SK_SCN) + 2, 1),
    A("scn_dragonage", "Dragonbane", "Win Dragon Age", MASTERY, 2, "dragon", int(SK_SCN) + 3, 1),
    A("scn_coldwar", "Cold peace", "Win Cold War", MASTERY, 2, "snowflake", int(SK_SCN) + 4, 1),
    A("scn_techrace", "First to the stars", "Win Tech Race", MASTERY, 2, "gear", int(SK_SCN) + 5, 1),
    A("scn_duel", "Duel of sorcerers", "Win Sorcerers' Duel", MASTERY, 2, "hat", int(SK_SCN) + 6, 1),
    A("scn_plagueyear", "Survivors", "Win Plague Year", MASTERY, 2, "flask", int(SK_SCN) + 7, 1),
    A("scn_wilderness", "Gardener of Eden", "Win Wilderness", MASTERY, 1, "tree", int(SK_SCN) + 8, 1),
    A("scn_bossrush", "Boss slayer", "Win Boss Rush", MASTERY, 3, "skull", int(SK_SCN) + 9, 1),
    A("scn_calamity", "After the storm", "Win Age of Calamity", MASTERY, 2, "tornado", int(SK_SCN) + 10, 1),
    A("medals10", "Collector", "Earn 10 medals", MASTERY, 0, "gem", SK_MEDALS, 10),
    A("medals25", "Medal case", "Earn 25 medals", MASTERY, 1, "gem", SK_MEDALS, 25),
    A("medals50", "Trophy wall", "Earn 50 medals", MASTERY, 2, "trophy", SK_MEDALS, 50),
    A("medals90", "Hall of fame", "Earn 90 medals", MASTERY, 3, "trophy", SK_MEDALS, 90),
    A("gold10", "Gold rush", "Earn 10 gold medals", MASTERY, 3, "coin", SK_GOLD, 10),
    A("allmedals", "Completionist", "Earn every other medal", MASTERY, 4, "crown", SK_MEDALS, -1),
};
#undef A
const int kAchCount = int(sizeof kAch / sizeof kAch[0]);

int Medals::find(const std::string& id) {
    for (int i = 0; i < kAchCount; ++i)
        if (id == kAch[i].id) return i;
    return -1;
}

Medals& medals() {
    static Medals m;
    return m;
}

// Progression mode: advanced tools and the medal that unlocks each (the tool's display name).
namespace {
struct Lock { const char* tool; const char* medal; };
const Lock kLocks[] = {
    {"Crown", "city"}, {"Discord", "war"}, {"Spite", "war"}, {"Friendship", "alliance"}, {"Uprising", "rebel"}, {"Plague", "plague"},
    {"Bomb", "bronze"}, {"Earthquake", "village5"}, {"Meteor", "city"}, {"Tornado", "crowns"}, {"Flood", "thousand"}, {"Volcano", "century"},
    {"Meteor shower", "wonder"}, {"Tsunami", "slayer"}, {"Eruption", "yr300"}, {"Famine", "famine"}, {"Crash site", "ufo"},
    {"Spawn horde", "bestiary"}, {"Evolution", "morph"}, {"Egg storm", "dragon"}, {"Crabzilla", "dragon"}, {"Leviathan", "dragon"},
    {"Resurrect", "hero"}, {"Banish", "sorcerer"}, {"Gene bomb", "lineage"}, {"Stasis", "arcana1"}, {"Ward", "arcana1"}, {"Charm", "arcana1"},
    {"Time warp", "arcana2"}, {"Rune storm", "arcana2"}, {"Summon circle", "arcana3"}, {"Forge legend", "steel"}, {"Loot rain", "tech1"},
    {"Clone rain", "thousand"}, {"Prophet", "faith3"}, {"Babel", "cultures5"}, {"Whisper realm", "tongue"}, {"Whisper culture", "tongue"},
    {"Whisper clan", "clan"}, {"Whisper faith", "prophet"}, {"Gold", "ore"}, {"Silver", "ore"}, {"Mythril", "ore200"}, {"Adamantine", "ore200"},
};
bool powerIsDisaster(int p) {
    static const int list[] = {P_METEOR, P_BOMB, P_QUAKE, P_VOLCANO, P_TORNADO, P_FLOOD, PW_TSUNAMI, PW_ERUPT, PW_SHOWER, P_PLAGUE, P_DROUGHT, P_LOCUST, PW_FAMINE, P_ACID, P_FROST};
    for (int q : list)
        if (q == p) return true;
    return false;
}
struct LogRule { int stat; const char* text; };
const LogRule kLogRules[] = {
    {SK_L_WARS, "declared war on"}, {SK_L_ALLIANCE, "swore an alliance"}, {SK_L_ALLIANCE, "grew into an alliance"}, {SK_L_PEACE, "made peace"}, {SK_L_PEACE, "ended their war"},
    {SK_L_MARRIAGE, "royal marriage"}, {SK_L_SLAIN, "slew a"}, {SK_L_CAPTURED, " captured "}, {SK_L_FALLEN, "has fallen"}, {SK_L_REBEL, "broke away from"},
    {SK_L_BETRAY, "betrayed its ally"}, {SK_L_TRIBUTE, "to pay tribute"}, {SK_L_WONDER, "raised a wonder"}, {SK_L_AGES, "entered the"},
    {SK_L_PLAGUE, " broke out"}, {SK_L_FAMINE, "Famine struck"}, {SK_L_UFO, "A UFO crashed"}, {SK_L_HATCH, "egg hatched"},
    {SK_L_MORPH, "twisted into a troll"}, {SK_L_MORPH, "hardened into a golem"}, {SK_L_MORPH, "became a dragon"}, {SK_L_MORPH, "into a sea serpent"},
    {SK_L_HERO, "is hailed as a hero"}, {SK_L_STATUE, "A statue of"}, {SK_L_CALLING, "took up the way of"}, {SK_L_MASTERY, " mastered "},
    {SK_L_RITUAL, "worked the"}, {SK_L_RITUAL, "called a Storm of Judgement"}, {SK_L_RITUAL, "Spectral Host"}, {SK_L_RITUAL, "drew the"},
    {SK_L_PROPHET, "A prophet arose"}, {SK_L_SCHISM, "A schism split"}, {SK_L_FESTIVAL, "celebrated"}, {SK_L_FESTIVAL, "A festival was proclaimed"},
    {SK_L_TONGUE, "tongue is changing"}, {SK_L_BOOK, " wrote \""}, {SK_L_BURNED, "burned, and"}, {SK_L_ABDUCT, "abducted by a UFO"},
    {SK_L_OUTLAW, "to live as an outlaw"}, {SK_L_WEDDED, " were wed in "}, {SK_L_FOUNDED, "s founded "}, {SK_L_STRAIN, "A new strain emerged"},
    {SK_L_BREACH, "were breached"}, {SK_L_REFUGEE, "refugees fled"}, {SK_L_CROWNED, "The gods crowned"}, {SK_L_SUMMON, "summoning circle was raised"},
    {SK_L_RUNE, "graved the"}, {SK_L_JUDGED, " a traitor: the Deathbound"}, {SK_L_ASCENDED, "Rite of Ascension"}, {SK_L_POSSESSED, "was possessed"}, {SK_L_FRACTURED, "fell apart"},
    {SK_L_GIFTED, "out of respect for their years"}, {SK_L_HANDSOME, "handsome migrant"}, {SK_L_COALITION, "rose together as"}, {SK_L_SOULS, "soul harvested"}, {SK_L_DOOMED, "doomed glyphs"},
    {SK_L_TOWER, "rose in the wilds"}, {SK_L_TOWER, "rose from the ground"},
};
} // namespace

const char* Medals::lockReason(int type, int arg, const char* name) const {
    if (!progression || (type != 3 && type != 2)) return nullptr;
    for (const Lock& l : kLocks)
        if (!std::strcmp(l.tool, name) && !has(l.medal)) {
            const int i = find(l.medal);
            std::snprintf(lockWhy_, sizeof lockWhy_, "Locked. Earn the medal \"%s\": %s", i >= 0 ? kAch[i].name : l.medal, i >= 0 ? kAch[i].how : "");
            return lockWhy_;
        }
    return nullptr;
}

// Consistency of the tables (for --selftest): unique ids, stats in range, every Progression lock names a real medal, the original 21 medals kept.
bool medalsSelfCheck() {
    std::set<std::string> ids;
    for (int i = 0; i < kAchCount; ++i) {
        const AchDef& a = kAch[i];
        if (!ids.insert(a.id).second || a.stat < 0 || a.stat >= SK_TOTAL || a.rar > 4 || a.cat >= AC_COUNT || !a.motif[0] || (a.goal <= 0 && a.goal != -1)) return false;
    }
    for (const Lock& l : kLocks)
        if (Medals::find(l.medal) < 0) return false;
    for (const char* legacy : {"people", "city", "war", "alliance", "marriage", "hero", "slayer", "wonder", "steel", "crowns", "thousand", "six", "golem", "century", "sorcerer", "statue", "bestiary", "morph", "outlaw", "lineage", "menagerie"})
        if (!ids.count(legacy)) return false;
    return kAchCount >= 100;
}

// --- file -------------------------------------------------------------------------------------------------------------------------------------
void Medals::load(const std::string& dir) {
    file_ = dir + "achievements.txt";
    std::ifstream in(file_);
    for (std::string line; std::getline(in, line);) {
        std::istringstream s(line);
        std::string a, b;
        double x = 0;
        s >> a;
        if (a.empty()) continue;
        if (a == "opt") { s >> b >> x; if (b == "progression") progression = x != 0; continue; }
        if (a == "mask") { unsigned long long m = 0; s >> b >> m; (b == "terr" ? terrMask_ : b == "spawn" ? spawnMask_ : shapeMask_) = m; continue; }
        if (a == "pop" || a == "use" || a == "scn") {
            int k = -1;
            s >> k >> x;
            const int base = a == "pop" ? SK_POP : a == "use" ? SK_USE : SK_SCN, n = a == "pop" ? K_COUNT : a == "use" ? 192 : 16;
            if (k >= 0 && k < n) v_[base + k] = x;
            continue;
        }
        if (a == "s") {
            s >> b >> x;
#define X(n, str, c) if (b == str) v_[SK_##n] = x;
            DM_STATS(X)
#undef X
            continue;
        }
        if (find(a) >= 0) got_.insert(a); // unlocked ids (the first twenty-one are the original ones)
    }
    v_[SK_MEDALS] = double(got_.size());
}

void Medals::flush() {
    if (file_.empty() || !dirty_) return;
    dirty_ = false;
    std::ofstream out(file_);
    for (const std::string& id : got_) out << id << "\n";
    out << "opt progression " << int(progression) << "\n";
    out << "mask terr " << terrMask_ << "\nmask spawn " << spawnMask_ << "\nmask shape " << shapeMask_ << "\n";
#define X(n, str, c) if (v_[SK_##n] != 0) out << "s " << str << " " << v_[SK_##n] << "\n";
    DM_STATS(X)
#undef X
    for (int k = 0; k < K_COUNT; ++k) if (v_[SK_POP + k] != 0) out << "pop " << k << " " << v_[SK_POP + k] << "\n";
    for (int p = 0; p < 192; ++p) if (v_[SK_USE + p] != 0) out << "use " << p << " " << v_[SK_USE + p] << "\n";
    for (int i = 0; i < 16; ++i) if (v_[SK_SCN + i] != 0) out << "scn " << i << " " << v_[SK_SCN + i] << "\n";
}

// --- tracking ---------------------------------------------------------------------------------------------------------------------------------
void Medals::newWorld(const World& w) {
    logTick_ = w.log.empty() ? -1 : w.log.back().tick, logSeen_ = 0;
    for (const LogEntry& e : w.log)
        if (e.tick == logTick_) ++logSeen_;
    prevTick_ = w.tick, prevBirths_ = prevDeaths_ = prevMon_ = 0;
    for (int k = 0; k < K_COUNT; ++k) {
        prevBirths_ += w.births[k];
        (isFolk(k) ? prevDeaths_ : prevMon_) += w.deaths[k];
    }
}

void Medals::seconds(double dt) {
    clock_ += dt;
    v_[SK_SECONDS] += dt;
    dirty_ = true;
}

void Medals::noteWorld(int shape) {
    v_[SK_WORLDS] += 1, dirty_ = true;
    if (shape >= 0 && shape < 8) shapeMask_ |= 1ull << shape, v_[SK_DSHAPES] = double(__builtin_popcountll(shapeMask_));
}

void Medals::noteTool(int type, int arg) {
    dirty_ = true;
    if (type == 1) {
        v_[SK_STROKES] += 1;
        if (arg >= 0 && arg < 64) terrMask_ |= 1ull << arg, v_[SK_DTERRAIN] = double(__builtin_popcountll(terrMask_));
    } else if (type == 2) {
        v_[SK_SPAWNS] += 1;
        if (arg >= 0 && arg < 64) spawnMask_ |= 1ull << arg, v_[SK_DSPAWN] = double(__builtin_popcountll(spawnMask_));
    } else if (type == 3 && arg >= 0 && arg < 192) {
        v_[SK_POWERS] += 1, v_[SK_USE + arg] += 1;
        int d = 0, dis = 0;
        for (int p = 0; p < 192; ++p) d += v_[SK_USE + p] > 0, dis += v_[SK_USE + p] > 0 && powerIsDisaster(p);
        v_[SK_DPOWERS] = d, v_[SK_DISASTERS] = dis;
    }
}

// New chronicle lines are matched against kLogRules. The log is trimmed now and then, so lines are told apart by tick and their order within it.
void Medals::scanLog(const World& w) {
    if (w.log.empty()) return;
    size_t first = w.log.size();
    int skip = 0;
    for (size_t i = w.log.size(); i-- > 0;) {
        if (w.log[i].tick < logTick_) break;
        first = i;
    }
    for (size_t i = first; i < w.log.size(); ++i) {
        const LogEntry& e = w.log[i];
        if (e.tick == logTick_ && skip++ < logSeen_) continue;
        for (const LogRule& r : kLogRules)
            if (e.text.find(r.text) != std::string::npos) { v_[r.stat] += 1, dirty_ = true; break; }
        if (e.tick != logTick_) logTick_ = e.tick, logSeen_ = 0, skip = 0;
        ++logSeen_;
    }
}

void Medals::update(const World& w) {
    auto gauge = [&](int key, double val) { if (val > v_[key]) v_[key] = val, dirty_ = true; };
    int villages = 0, towns = 0, cities = 0, realms = 0, atWar = 0, allies = 0, vassals = 0, kinds = 0, folkKinds = 0, monsters = 0, animals = 0, boss = 0, menag = 0;
    int bigTown = 0, sick = 0, sorc = 0, heroes = 0, legends = 0, tech = 0, arcana = 0, alien = 0, age = 0, bigRealm = 0;
    int people = 0;
    for (int k = 0; k < K_COUNT; ++k) {
        gauge(SK_POP + k, w.pop[k]);
        if (w.pop[k] > 0) ++kinds, folkKinds += isFolk(k);
        if (isFolk(k)) people += w.pop[k];
        else if (isMonster(k)) monsters += w.pop[k];
        else animals += w.pop[k];
        if (k >= K_MIMIC && k <= K_LEECH) menag += w.pop[k] > 0;
    }
    for (int k : {K_DRAGON, K_CRABZILLA, K_LEVIATHAN, K_APE, K_BANDITLORD, K_TROLL, K_SERPENT, K_NECROMANCER}) boss += w.pop[k] > 0;
    for (const Village& v : w.villages)
        if (v.alive && !v.planned) ++villages, towns += v.tier >= 1, cities += v.tier >= 2, bigTown = std::max(bigTown, v.pop);
    for (const Kingdom& k : w.kingdoms)
        if (k.alive) ++realms, atWar += !k.wars.empty(), allies = std::max<int>(allies, int(k.allies.size())), vassals += k.overlord != 0, age = std::max<int>(age, k.age), tech = std::max<int>(tech, k.tech), arcana = std::max<int>(arcana, k.arcana), alien = std::max<int>(alien, k.alien), bigRealm = std::max(bigRealm, k.pop);
    int bld[B_COUNT] = {}, wild = 0;
    for (uint8_t b : w.bld) if (b < B_COUNT) ++bld[b]; else if (!isSky(b)) ++wild;
    int forests = 0, lava = 0, terr = 0, tiles[T_COUNT] = {};
    for (uint8_t t : w.tile) ++tiles[t];
    for (int t = 0; t < T_COUNT; ++t) terr += tiles[t] > 0;
    forests = tiles[T_FOREST], lava = tiles[T_LAVA];
    uint16_t seenBiome = 0;
    int infernal = 0, perma = 0;
    for (uint8_t b : w.biome) seenBiome |= uint16_t(1u << (b & 15)), infernal += b == 5, perma += b == 7;
    int ore = 0;
    for (uint8_t o : w.ore) ore += o != 0;
    int roadTiles = w.ex.roadTiles;
    for (const Creature& c : w.cr) {
        if (c.dead) continue;
        if (!isFolk(c.kind)) continue;
        sick += c.sick != 0, sorc += c.calling != 0, heroes += c.kills >= 15;
        legends += c.wq == Q_LEGEND || c.aq == Q_LEGEND;
    }
    bool lineage = false;
    for (size_t i = w.lineage.size(); i-- > 0 && i + 400 > w.lineage.size() && !lineage;)
        if (const Lineage* p = w.parentsOf(w.lineage[i].mother))
            if (const Lineage* g = w.parentsOf(p->mother)) lineage = w.parentsOf(g->mother) != nullptr;
    int clans = 0;
    for (const Family& f : w.families) clans += f.clan;
    gauge(SK_PEOPLE, people), gauge(SK_VILLAGES, villages), gauge(SK_TOWNS, towns), gauge(SK_CITIES, cities), gauge(SK_REALMS, realms), gauge(SK_FOLKKINDS, folkKinds), gauge(SK_KINDS, kinds);
    int seen = 0;
    for (int k = 0; k < K_COUNT; ++k) seen += int(w.seenKinds >> k & 1);
    gauge(SK_SEEN, seen), gauge(SK_YEAR, double(w.tick / YEAR)), gauge(SK_AGE, age), gauge(SK_TECH, tech), gauge(SK_ARCANA, arcana), gauge(SK_ALIEN, alien);
    gauge(SK_WONDERS, bld[B_WONDER]), gauge(SK_SORCERERS, sorc), gauge(SK_HEROES, heroes), gauge(SK_ALLIES, allies), gauge(SK_ATWAR, atWar), gauge(SK_VASSALS, vassals);
    gauge(SK_ROADS, roadTiles), gauge(SK_BOATS, double(w.boats.size())), gauge(SK_LIBRARIES, bld[B_LIBRARY]), gauge(SK_TEMPLES, bld[B_TEMPLE]), gauge(SK_MARKETS, bld[B_MARKET]);
    gauge(SK_BOOKS, double(w.books.size())), gauge(SK_CULTURES, double(w.cultures.size())), gauge(SK_FAITHS, double(w.religions.size())), gauge(SK_CLANS, clans), gauge(SK_STRAINS, double(w.subspecies.size()));
    gauge(SK_BIOMES, double(__builtin_popcount(seenBiome & ~1u))), gauge(SK_TERRAINS, terr), gauge(SK_FORESTS, forests), gauge(SK_LAVA, lava), gauge(SK_FIRES, double(w.burning.size()));
    gauge(SK_ANIMALS, animals), gauge(SK_MONSTERS, monsters), gauge(SK_ORE, ore), gauge(SK_LEGENDS, legends), gauge(SK_BIGREALM, bigRealm), gauge(SK_BIGTOWN, bigTown), gauge(SK_SICK, sick);
    gauge(SK_WALLS, bld[B_CWALL]), gauge(SK_STATUES, bld[B_STATUE]), gauge(SK_LINEAGE, lineage), gauge(SK_MENAGERIE, menag), gauge(SK_BOSSES, boss);
    { // ages, towers, big faiths and cultures, kinds of language
        int bigFaith = 0, bigCulture = 0;
        unsigned langMask = 0;
        for (const Religion& r : w.religions) bigFaith = std::max(bigFaith, r.followers);
        for (const Culture& c : w.cultures) if (c.villages) bigCulture = std::max(bigCulture, c.people), langMask |= 1u << std::min<int>(c.lang, 15);
        gauge(SK_AGESSEEN, w.ex.agesSeen), gauge(SK_SPAWNERS, double(w.spawners.size())), gauge(SK_INFERNAL, infernal), gauge(SK_PERMAFROST, perma);
        gauge(SK_BIGFAITH, bigFaith), gauge(SK_BIGCULTURE, bigCulture), gauge(SK_LANGS, double(__builtin_popcount(langMask)));
    }
    gauge(SK_LABS, bld[B_LAB]), gauge(SK_POWERPLANTS, bld[B_POWER]), gauge(SK_RADARS, bld[B_RADAR]), gauge(SK_BATTERIES, bld[B_BATTERY]), gauge(SK_SPIRES, bld[B_SPIRE]);
    gauge(SK_FORGES, bld[B_FORGE]), gauge(SK_CIRCLES, bld[B_CIRCLE]), gauge(SK_ARCHIVES, bld[B_ARCHIVE]);
    // counters: what happened since the last look (a world that was replaced restarts from its own totals, see newWorld)
    long births = 0, deaths = 0, mon = 0;
    for (int k = 0; k < K_COUNT; ++k) births += w.births[k], (isFolk(k) ? deaths : mon) += w.deaths[k];
    if (births >= prevBirths_) v_[SK_BIRTHS] += double(births - prevBirths_);
    if (deaths >= prevDeaths_) v_[SK_DEATHS] += double(deaths - prevDeaths_);
    if (mon >= prevMon_) v_[SK_MONSTERDEATHS] += double(mon - prevMon_);
    prevBirths_ = births, prevDeaths_ = deaths, prevMon_ = mon;
    if (prevTick_ >= 0 && w.tick > prevTick_) v_[SK_YEARS] += double(w.tick - prevTick_) / YEAR;
    prevTick_ = w.tick;
    dirty_ = true;
    check();
    if (dirty_ && clock_ - lastSave_ > 15) lastSave_ = clock_, flush();
}

void Medals::unlock(int idx) {
    got_.insert(kAch[idx].id);
    recent_.push_back(kAch[idx].id);
    toasts_.push_back({idx, -1});
    dirty_ = true;
    flush();
}

void Medals::check() {
    for (int pass = 0; pass < 3; ++pass) {
        bool any = false;
        int gold = 0;
        for (const std::string& id : got_) { const int i = find(id); gold += i >= 0 && medalTier(kAch[i].rar) == 2; }
        v_[SK_MEDALS] = double(got_.size()), v_[SK_GOLD] = gold;
        for (int i = 0; i < kAchCount; ++i) {
            const AchDef& a = kAch[i];
            if (has(a.id)) continue;
            const double goal = a.goal < 0 ? double(kAchCount - 1) : a.goal;
            if (v_[a.stat] >= goal) unlock(i), any = true;
        }
        if (!any) break;
    }
}

// --- drawing ----------------------------------------------------------------------------------------------------------------------------------
static ImU32 rarityCol(int r) {
    static const ImU32 c[5] = {IM_COL32(176, 182, 196, 255), IM_COL32(100, 206, 114, 255), IM_COL32(86, 154, 244, 255), IM_COL32(184, 104, 240, 255), IM_COL32(255, 204, 64, 255)};
    return c[std::clamp(r, 0, 4)];
}

void Medals::drawMedal(ImDrawList* dl, const AchDef& a, ImVec2 centre, float box, bool locked) const {
    const std::string name = std::string("i_ach_") + a.id;
    if (!PixelBuildings::instance().drawIcon(dl, name, centre, box, locked ? IM_COL32(26, 28, 38, 255) : IM_COL32_WHITE)) { // no picture yet: a coloured disc
        px::disc(dl, centre, box * 0.4f, locked ? IM_COL32(40, 44, 58, 255) : rarityCol(a.rar));
        dl->AddText({centre.x - 4, centre.y - 7}, IM_COL32(20, 20, 30, 255), ICON_TROPHY);
    }
}

void Medals::drawToasts(float scale) {
    if (toasts_.empty()) return;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    const double now = ImGui::GetTime();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    float y = 8 * scale;
    for (size_t i = 0; i < toasts_.size();) {
        Toast& t = toasts_[i];
        if (t.t0 < 0) t.t0 = now + double(i) * 0.4;
        const double age = now - t.t0;
        if (age > 5.2) { toasts_.erase(toasts_.begin() + long(i)); continue; }
        if (age < 0 || i >= 3) { ++i; continue; }
        const AchDef& a = kAch[t.idx];
        const float slide = float(age < 0.4 ? 1 - age / 0.4 : age > 4.6 ? (age - 4.6) / 0.6 : 0);
        const float w = 330 * scale, h = 64 * scale;
        const ImVec2 p0((disp.x - w) * 0.5f, y - slide * (h + 12 * scale)), p1(p0.x + w, p0.y + h);
        const ImU32 rc = rarityCol(a.rar);
        dl->AddRectFilled({p0.x + 3, p0.y + 4}, {p1.x + 3, p1.y + 4}, IM_COL32(0, 0, 0, 90));
        dl->AddRectFilled(p0, p1, IM_COL32(20, 24, 36, 238));
        dl->AddRect(p0, p1, rc, 0.f, 0, 2.f);
        drawMedal(dl, a, {p0.x + 36 * scale, p0.y + h * 0.5f}, 54 * scale, false);
        dl->AddText({p0.x + 70 * scale, p0.y + 8 * scale}, rc, (std::string("MEDAL UNLOCKED  ") + kRarityNames[a.rar]).c_str());
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 1.2f, {p0.x + 70 * scale, p0.y + 24 * scale}, IM_COL32(246, 240, 224, 255), a.name);
        dl->AddText({p0.x + 70 * scale, p0.y + 44 * scale}, IM_COL32(150, 158, 176, 255), a.how);
        y += (h + 8 * scale) * (1 - slide);
        ++i;
    }
}

void Medals::drawWindow(float scale) {
    if (!open) return;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize({620 * scale, std::min(disp.y * 0.86f, 700 * scale)}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.5f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    bool keep = true;
    if (!ImGui::Begin(ICON_TROPHY "  Achievements", &keep, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoCollapse)) { ImGui::End(); open = keep; return; }
    int gold = 0, silver = 0, bronze = 0;
    for (const std::string& id : got_) { const int i = find(id); if (i >= 0) ++(medalTier(kAch[i].rar) == 2 ? gold : medalTier(kAch[i].rar) == 1 ? silver : bronze); }
    ImGui::Text("%d of %d medals", unlocked(), kAchCount);
    ImGui::SameLine(0, 16 * scale);
    ImGui::TextColored({1.f, 0.8f, 0.25f, 1}, "%d gold", gold);
    ImGui::SameLine(), ImGui::TextColored({0.78f, 0.84f, 0.95f, 1}, "%d silver", silver);
    ImGui::SameLine(), ImGui::TextColored({0.85f, 0.55f, 0.3f, 1}, "%d bronze", bronze);
    ImGui::ProgressBar(float(unlocked()) / float(kAchCount), {-FLT_MIN, 6 * scale}, "");
    if (ImGui::Checkbox("Progression mode", &progression)) dirty_ = true, flush();
    ImGui::SetItemTooltip("Advanced powers stay locked until you earn the medal named on their button. Off by default: everything is available.");
    ImGui::SameLine();
    ImGui::TextDisabled("(advanced powers unlock with medals)");
    if (ImGui::BeginTabBar("##medalcats")) {
        for (int c = -2; c < AC_COUNT; ++c) {
            const char* label = c == -2 ? "Stats" : c == -1 ? "All" : kAchCatNames[c];
            if (!ImGui::BeginTabItem(label)) continue;
            ImGui::BeginChild("##medallist", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            if (c == -2) {
                struct Row { const char* label; int key; };
                static const Row rows[] = {{"Worlds created", SK_WORLDS}, {"Years simulated", SK_YEARS}, {"Hours watched", SK_SECONDS}, {"Births", SK_BIRTHS}, {"Deaths of peoples", SK_DEATHS}, {"Monsters killed", SK_MONSTERDEATHS},
                                           {"Terrain strokes", SK_STROKES}, {"Creatures dropped", SK_SPAWNS}, {"Powers used", SK_POWERS}, {"Different powers tried", SK_DPOWERS}, {"Scenarios started", SK_SCNPLAYED}, {"Scenarios won", SK_SCNWON},
                                           {"Scenario stars", SK_SCNSTARS}, {"Most people at once", SK_PEOPLE}, {"Most villages at once", SK_VILLAGES}, {"Most realms at once", SK_REALMS}, {"Longest world (years)", SK_YEAR}, {"Wars declared", SK_L_WARS}};
                for (const Row& r : rows) {
                    ImGui::Text("%s", r.label);
                    ImGui::SameLine(300 * scale);
                    if (r.key == SK_SECONDS) ImGui::Text("%.1f", v_[r.key] / 3600.0);
                    else ImGui::Text("%.0f", v_[r.key]);
                }
                ImGui::EndChild(), ImGui::EndTabItem();
                continue;
            }
            for (int i = 0; i < kAchCount; ++i) {
                const AchDef& a = kAch[i];
                if (c >= 0 && a.cat != c) continue;
                const bool has_ = has(a.id);
                const ImVec2 o = ImGui::GetCursorScreenPos();
                const float rowH = 56 * scale, wfull = ImGui::GetContentRegionAvail().x;
                ImGui::Dummy({wfull, rowH});
                dl->AddRectFilled(o, {o.x + wfull, o.y + rowH - 4 * scale}, has_ ? IM_COL32(40, 46, 62, 255) : IM_COL32(26, 30, 42, 255));
                drawMedal(dl, a, {o.x + 30 * scale, o.y + rowH * 0.5f - 2 * scale}, 48 * scale, !has_);
                const ImU32 rc = rarityCol(a.rar);
                dl->AddText({o.x + 62 * scale, o.y + 5 * scale}, has_ ? IM_COL32(250, 236, 180, 255) : IM_COL32(130, 138, 156, 255), a.name);
                const char* rn = kRarityNames[a.rar];
                dl->AddText({o.x + wfull - ImGui::CalcTextSize(rn).x - 10 * scale, o.y + 5 * scale}, rc, rn);
                dl->AddText({o.x + 62 * scale, o.y + 22 * scale}, IM_COL32(150, 158, 176, 255), a.how);
                const double goal = a.goal < 0 ? double(kAchCount - 1) : a.goal;
                if (!has_ && goal > 1) { // progress
                    const float frac = float(std::min(1.0, v_[a.stat] / goal));
                    const ImVec2 b0(o.x + 62 * scale, o.y + 40 * scale), b1(o.x + wfull * 0.55f, o.y + 46 * scale);
                    dl->AddRectFilled(b0, b1, IM_COL32(14, 16, 24, 255));
                    dl->AddRectFilled(b0, {b0.x + (b1.x - b0.x) * frac, b1.y}, rc);
                    char buf[48];
                    std::snprintf(buf, sizeof buf, "%.0f / %.0f", std::min(v_[a.stat], goal), goal);
                    dl->AddText({b1.x + 8 * scale, o.y + 36 * scale}, IM_COL32(150, 158, 176, 255), buf);
                } else if (has_) dl->AddText({o.x + 62 * scale, o.y + 38 * scale}, IM_COL32(120, 200, 130, 255), ICON_CHECK "  earned");
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
    open = keep;
}

} // namespace dm
