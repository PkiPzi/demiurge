# Demiurge

An original god-sandbox: shape a world, drop life on it, and watch kingdoms rise and fall. C++20, SDL3, OpenGL, Dear ImGui.

## Build and run

```sh
cmake -S . -B build && cmake --build build -j8
./run.sh                         # play (also in rofi as Demiurge; --nvidia for the GPU)
./build/demiurge --no-menu       # skip the main menu
./build/demiurge --selftest      # built-in checks
```

Needs SDL3 and libepoxy (same as Primordia).

## Playing

| Tab | What it does |
|---|---|
| Terrain | Paint ocean, shallows, sand, grass, forest, hills, mountain, snow, lava, tundra, swamp, desert; raise and lower land |
| Creatures | Rabbit, deer, wolf, bear, fish, boar, dragon, undead, sea serpent, troll, golem (a guardian that hunts monsters, never people); the Hand picks creatures up and drops them |
| Peoples | Humans, Mossborn, Cinderfolk, Deepwrights, Dawnkin (healers), Tidecallers (shore dwellers, triple fish), Frostborn (stores swell in winter), Sandstriders (caravans carry double); Discord (force a war), Harmony (force peace), Crown (pick a ruler), Uprising (split a village off); Gift and Strip traits |
| Powers | Lightning, fire, rain, blessing, plague, madness, drought, frost, acid rain, smite |
| Sorcery | Verdant surge, Oasis, Enchant, Cleanse, Resurrect (raise the fallen from headstones), Shapeshift, Banish, Gene bomb, Stasis, Ward (a standing monster-proof dome), Charm, Time warp |
| Disasters | Meteor, bomb, earthquake, volcano, tornado |
| Genes | Rewrite a whole kind: body size, speed, health, lifespan, attack, sight, and each people's war-hunger |
| World | Laws of nature and view toggles, new world (seed, size, shape, sea, forest, heat), three save slots |

Every creature has traits (Strong, Swift, Giant, Fireproof, Cursed and eight more). Children inherit a mix of their
parents' traits with the odd mutation. Click anyone with Inspect to see their name, kills and traits, toggle traits
one by one, or follow them with the camera. Each realm has a ruler (shown with a crown); click the ruler's name in
the Realms list to follow them. The minimap (top left) jumps the camera and holds the population graph.

Drop a few people on land and they found a village. Villages farm, fell trees, build houses, send settlers,
and grow into kingdoms that rebel, go to war, capture each other's villages and make peace.

Keys: Space pause, 1-4 speed, `[` `]` brush size, wheel zoom, right-drag or WASD pan, F fit map, Esc inspect,
Ctrl+S save, Ctrl+L load (one slot).

Civilisations: villages quarry stone and grow into towns and cities (stone towers by the hall). A crowded shore sends
settlers across deep water in boats. Realms learn over time and move through four ages, each making their fighters
stronger. Neighbours swear alliances and are pulled into each other's wars. Click a realm in the Realms list for its
details; "Open chronicle" in the History box lists everything that has happened. Star a creature in the inspector to
keep it in your favourites and be told when it dies.

The ground is drawn by a shader (`src/app/MapShader.hpp`), so frame time does not depend on map size.

Villages also build windmills (bigger harvests), docks (fish), mines (stone) and, once they are towns, watchtowers
that shoot raiders and monsters. Rain clouds drift over the map; Glowwood heals and glows at night, Blight sickens and
spreads until rain washes it out; locust swarms strip crops. Headstones mark where people fell. Zoomed out, a flag
marks each settlement. "World records" (under the minimap) lists the oldest, the deadliest and the biggest. Click a
realm to rename or recolour it. Spectate (World tab) sends the camera to whatever just happened. Tab cycles tabs and
F12 saves a screenshot next to the save files.

## Testing without the window

```sh
./build/demiurge --headless --seed 42 --ticks 90000 --do "spawn human 300 160 8; meteor 100 80 4"
./build/demiurge --seed 42 --warmup 30000 --zoom 12 --at 96,84 --tab 4 --screenshot shot.png
```

`--do` script verbs: `paint <terrain> x y r`, `spawn <kind> x y count`, `run <ticks>`, `trait <name>` (sets what `gift` and
`strip` hand out), and every power by name (`lightning fire rain bless plague madness smite meteor bomb quake volcano
tornado discord harmony raise lower acid gift strip crown uprising drought frost storm locusts`) as `<power> x y r`. Add `--inspect` to a screenshot to select the
creature nearest to `--at`.
The same seed and script always give the same world (the `hash` in the report).

## Layout

- `src/sim/World.cpp` terrain, fire, animals, the tick loop
- `src/sim/Civ.cpp` villages, jobs, settlers, kingdoms, war
- `src/sim/Powers.cpp` god powers and lasting disasters
- `src/sim/Save.cpp` save and load (bump `kSaveVersion` when a saved struct changes)
- `src/app/App.cpp` window, map rendering (`drawWorld` tiles, `drawScenery` trees and buildings, `drawCreature`, `drawFx`), interface
- `src/main.cpp` options, headless report, self-test

## More systems

- **Creeds:** every realm follows one of five faiths (Harvest Rites, War Cult, Tide Faith, Scholars' Way, Mercy), each with a bonus. Allies drift toward the larger realm's creed; rebels sometimes found a new one.
- **Trade:** allied realms send caravans from the fullest granary to the emptiest every season.
- **Wonders:** a city in the Iron Age or later spends 120 stone on one gold-tipped wonder, which keeps its realm learning.
- **Heroes:** fifteen kills makes a villager a hero (gold star, hits harder with every kill).
- **Interface:** event banners (click to fly there), Ctrl+K or `/` tool search, relations graph (Realms panel), map overlays (World tab), UI size (Ctrl+ / Ctrl-), `H` hides the interface, `F10` opens the main menu.
- **Mutation rate** (Genes tab) sets how often newborns' traits mutate.
- **Painted look:** creatures, trees, peaks and cacti are baked at start-up (about 1.5 s) from vector art into texture atlases with a painterly filter. A tint layer carries each realm's colour.
- **Sound:** all synthesised, no audio files: thunder, blasts, chimes, war horns, fanfares, a wind-and-surf bed. `M` mutes; the World tab has a volume slider. `DM_NOSOUND=1` disables it.
- **Undo:** Ctrl+Z puts back the land as it was before the last terrain stroke or power (eight steps).
- **Flood** (Disasters): the sea rises over low coast. **Royal marriages** can seal a peace and make allies.
- **Achievements:** twenty-one milestones, kept in `achievements.txt` beside the saves (Achievements checkbox under the minimap).
- **Buildings:** houses and halls of every people are painted too, with the realm colour on the roof. The inspector shows the creature's portrait.
- **World laws** (`L` or the Laws button): 48 switches in categories, with a filter, Enable all / Disable all / Defaults, a population cap and Gaia's covenant (spare, normal or amplify disasters). Included: diplomacy skill, betrayal, plots, rites, loyalty rebellions, border theft, noosphere drift, terramorphing, race wars, handsome migrants, gene spaghetti, mutant box, peaceful monsters, forever creep, animal spawn, clouds of life, flora laws, plant pranks, fungi (new Mycelium terrain), eternal lava, forever cold, invasions, rat king, monoliths, restless dead, metamorphosis (old bears, turtles, crocodiles and fish change shape). Laws are saved with the world.
- **Pan:** left-drag moves the map with the Inspect tool, and there is a Pan tool beside it.
- **Script verbs:** `law <id> 0|1`, `maxpeople N`, `gaia 0|1|2`.
- **Statuses and mood:** nine statuses (burning, poisoned, shielded, enraged, inspired, enchanted, cursed, asleep, stunned) with icons over heads and tooltips in the inspector; powers Aegis, Fury, Muse, Venom and Hex apply them. Every person has a mood that feeds village loyalty.
- **Subspecies:** animals now and then branch into named, tinted strains (a Crimson wolf, an Azure deer) that pass an extra trait to their young; the mutant box and gene spaghetti laws make it common.
- **Phenotypes (from the wiki's idea of colour sets):** every creature wears one of six colour sets for its kind and one of four marking patterns (plain, spots, stripes, pale belly), so a species comes in many looks. Peoples get six skin tones and, for humans, six hair styles and colours.
- **Strain genes:** new animal strains may carry a strain-wide gene: high fecundity, long lifespan, accelerated healing, Fenix born (often rises again), butterfly metamorphosis (reborn as a butterfly), or a small-population cap. Shown in the inspector.
- **Traits 14-16:** Regenerating, Venomous and Lucky join the 13 inheritable traits (gift, strip, mutate and the inspector chips all include them).
- **Weather clouds:** four new drifting clouds in the Disasters tab: snow (turns land to tundra and snow), acid (dissolves ground), hell (rains fire), life (heals, greens the land, scatters animals).
- **Outlaws law:** with it on, discontented or hungry villages lose the odd adult to banditry. Outlaws drift to the nearest hall and steal food (lowering its loyalty); every village fights them on sight.
- **Town plans:** each realm lays out its settlements by its own plan (free-growing, grid, rows, rings, cross, diagonals), so towns look different. Breakaways usually keep their parent's plan.
- **Bestiary:** a window (left panel) listing every kind that has ever lived in the world, with its portrait and stats; kinds not yet seen stay "Undiscovered".
- **Hero statues:** when a hero (one who took up a named relic) dies, their village raises a statue to them; statues make a village more loyal.
- **Mages:** evil mages hurl fireballs at people; white mages and plague doctors wander and mend everyone near (the plague doctor also cures sickness).
- **Necromancer, Snowman, Friendship, Spite:** a lone necromancer raises graves into undead; snowmen are harmless and melt away from the cold lands; Friendship allies and Spite sets at war the realm under the brush and its nearest neighbour.
- **Plots window:** with the Plots and Diplomacy laws on, rulers scheme: alliances, wars and peace talks are plots that take a few years to ripen (a skilled diplomat plots faster), listed with progress in the Plots window (left panel). Nothing reaches across a great wall.
- **Banners and bushes:** every realm has a pixel-art banner (pattern and emblem from its id) in the realm list and panel. Fruit bushes grow wild on grass and in forest; villages pick them for food and the bushes reseed.
- **Biomes:** four seed powers lay a living skin over the land: savanna (golden, acacias), jungle (everything grows), crystal (breeds ore in the hills) and candy (everyone is happier). They creep slowly and are wiped by painting terrain. Pixel-art decorations and icons.
- **More weather and vents:** rage, magic, ash and lava clouds, plus water and acid geysers (animated pixel plumes).
- **Ore and metals:** deposits of gold, silver, mythril and adamantine glint on the hills. Mines turn them up and miners carry them home; a village with rare metals forges better kit (Mossborn prize silver, Deepwrights mythril, Dawnkin and Humans gold, Cinderfolk adamantine, all double). Four powers scatter deposits; **Clone rain** gives everyone under the brush a twin. Tool buttons for new features use hand-drawn pixel icons.
- **Hyena, Bee, UFO:** hyenas hunt grasslands, bees green the land where they hover, UFOs snatch the nearest person and set them down far away (villagers shoot them).
- **Crabzilla:** a colossal pixel-art crab boss from the Creatures tab; slow, 4000 hp, tramples buildings and swallows people.
- **Gods and loot:** Loot rain gives everyone under the brush random kit; Forge legend arms the nearest person with a named legendary weapon and armour. With the rites law on, a realm at war may turn its yearly rite on the enemy (thorns, tornado, flood, lies).
- **New buildings:** every settlement can now raise a bonfire, well (puts out fires, mends), temple (calm and learning), barracks and training dummies (fighters get better), markets (up to three), and a stockpile (guards the stores); sorcery realms build Arcane Spires and technology realms Cannon Batteries that shoot enemies from afar. All buildings are hand-drawn pixel art (`tools/pixel_buildings.py`).
- **Arena (two walled realms):** New world > Arena creates a flat, mirrored box split by a great wall (nothing crosses it, even flyers), with one people on each side. Run at **Max** speed (key 5) for a century or two, open the **Roster** and inspect individuals, then **Remove every wall** (World tab) and watch them meet. Script: `arena human cinderfolk 6; run 90000; breach`.
- **Arms and arcana:** every person has Intellect, Warfare, Stewardship and Diplomacy, and carries a weapon and armour in one of three doctrines: martial, technology (clockwork crossbows to repeating rifles: ranged) or sorcery (hedge staves to archmage's staves: spells splash and burn). Realms research technology and sorcery (a focus tilts each realm), so some rise on sorcery and others on guns. Items come in five qualities up to Legendary (named, e.g. "Stormfang (iron sword)") and great ones pass on as heirlooms. The inspector edits skills and kit; the **Roster** window lists everyone sortable by skill and kit.
- **Sorcerers:** a scholar in a town with a library may take up one of four arts: Lightweaver (heals everyone near), Emberist (burns monsters), Wildkeeper (grows grass into forest), Seer (speeds the realm's learning). They wear a pointed hat in the colour of their art; the inspector names the calling.
- **Customs:** every realm has one or two culture traits that change how it plays: succession by diplomacy, age or youth, denser or roomier towns, more towers, faster settling, quicker learning, bigger armies, more stone, rare wars (Serenity), happier people (Festive Spirit), statues for kings (Statue Lovers). Shown in the realm panel; breakaway realms inherit them.
- **Family tree:** people born in villages remember their parents. The inspector's Family tree button shows four generations of ancestors (the dead greyed out) and children with grandchildren; click a living relative to jump to them.
- **Armoury:** villages with a mine or town status forge arms from spare stone and wood (rough tools, iron kit, forged arms). Better arms make their soldiers hit harder and take less damage; marching to war wears them out. Shown in the village inspector.
- **Raccoon, seal, ostrich:** raccoons forage in forests and raid frogs, crabs and chickens; seals laze on tundra (wolves hunt them); ostriches roam grassland and kick hard (attack 9).
- **Seven new species:** fox, frog, snake, turtle, penguin, crab and butterfly, all drawn from scratch and spawned by biome (crabs on beaches, penguins on tundra, frogs and snakes in swamps).
- **Gear:** straw hats for farmers, bandanas for woodcutters, lamp helmets for miners, and soldiers' helmets and armour that improve with the realm's age.
- **Records:** wars get names and casualty counts; families become clans at ten members (a tenth harder hitting); heroes take up named weapons; towns raise libraries whose scholars write books; faiths have names and followers. All in the Wars, clans, faiths window (under the minimap).
- **Pixel-art creatures:** all 29 creatures and peoples are pixel sprites made by `tools/pixel_art.py` (see `tools/SPRITES.md`), recoloured into six phenotypes, with the peoples' tunics tinted by realm.
- **Livestock and new animals:** sheep, chickens, cats and crocodiles. Farms draw sheep and chickens that graze nearby, and a village's flock adds to its stores. Wolves hunt sheep, foxes and cats hunt chickens, and crocodiles lurk in swamps and take anything that wades near. Save format is now version 14.
- **Tribute and vassals:** the clear loser of a bloody war (at least 8 dead and 1.6 times the winner's losses) becomes a vassal and sends 8% of its villages' surplus food to its overlord's poorest granary each year. A vassal that outgrows its overlord may throw off the yoke and fight again. Realm panels show who pays tribute to whom. Save format is now version 15.
- **Hero quests:** a named hero (one carrying a relic) rides up to 45 tiles after monsters, and slaying one steadies the village's loyalty and adds to the realm's lore. `DM_LOG=1` in headless mode prints the whole event log.
- **Cultures and languages:** a culture is a people's ways, separate from any realm (`Village::culture`). It has a tongue of ten syllables that names its villages and the folk born into it (a person keeps the name of the era they were born in while the language drifts), two to four culture traits (Hearth-keepers, Seafarers, Lorekeepers, Spear-proud, Stone-singers, Pilgrims, Hospitable, Feast-lovers, Herb-wise, Proud) and a festival. Bonfires and temples carry a culture to neighbouring villages of the same people; a village whose culture differs from its realm's chafes (loyalty falls), which makes conquered and mixed realms restless. Far-off settlers and the Babel power branch new cultures. Customs stay as the realm's laws; traits belong to the culture.
- **Faiths with blessings:** every faith has one or two blessings (Harvest, Rain Prayer, Martyrdom, Healing Hands, Sacred Texts, Holy Ward) that work all year and are cast on its holy day. Villages follow faiths individually: temples and shrines (new small building) spread them, schisms split new faiths, and a realm follows the faith most of its people hold. Prophet founds a faith by hand.
- **Festivals:** each culture keeps a seasonal festival (Seedtide, Summer Games, Harvest Home, Lantern Night) with its own effects; the Festival power holds one on the spot.
- **Books and knowledge:** libraries write named books on eight topics. Shelved books give bonuses (food, arms, healing, fish, technology, sorcery and lore research); caravans carry copies, soldiers seize libraries they capture, fire burns them. Tome drops a rare one.
- **Faiths and cultures window** (left panel; `--faiths N` opens tab N in screenshots): faiths and cultures with procedural pixel emblems, the festival calendar and the Library catalogue. Save format is now version 34.
