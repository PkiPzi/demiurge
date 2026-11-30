# Demiurge

An original god-sandbox: shape a world, drop life on it, and watch kingdoms rise and fall. C++20, SDL3, OpenGL, Dear ImGui.

## Getting started and keys

Start a world from the main menu (F10 brings it back). Pick a tool in the palette at the bottom and click or drag on the map: paint land, drop creatures or peoples, cast powers. Inspect (the default) selects whatever you click. Drop a few people on grass and they found a village. F1 opens the full Help window in game.

| Keys | |
|---|---|
| Space, 1-5 | pause, speed (1x to Max) |
| Wheel, right-drag, WASD, F | zoom, pan, fit the map |
| `[` `]`, Tab, Esc | brush size, next tab, back to Inspect |
| Ctrl+K or `/` | find any tool or power by name |
| Ctrl+Z | undo the last change to the land |
| Ctrl+S / Ctrl+L | save / load the current slot (asks before overwriting another world) |
| F5 / F9 | quick-save / quick-load; autosave rotates two slots (Options) |
| F1, L, H, M, F12 | help, world laws, hide interface, mute, screenshot |
| Ctrl+Plus / Minus | interface size (remembered) |

Options, open windows, the last tab, chronicle filters and "pause on war / realm falls / disaster" are remembered in `prefs.txt` beside the saves.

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
| Creatures | Rabbit, deer, wolf, bear, fish, boar, dragon, undead, sea serpent, troll, golem (a guardian that hunts monsters, never people), plus the menagerie: mimic (a chest that springs), dune wyrm (burrows, erupts), cloud spirit (waters dry land), lodestone (a golem that eats ore), frost wyrm, rootwalker (plants forests), blast beetle, mind leech (rides a host); powers Tame, Spawn horde, Evolution, Egg storm; the Hand picks creatures up and drops them |
| Peoples | Humans, Mossborn, Cinderfolk, Deepwrights, Dawnkin (healers), Tidecallers (shore dwellers, triple fish), Frostborn (stores swell in winter), Sandstriders (caravans carry double); Discord (force a war), Harmony (force peace), Crown (pick a ruler), Uprising (split a village off); Gift and Strip traits |
| Powers | Lightning, fire, rain, blessing, plague, madness, drought, frost, acid rain, smite |
| Sorcery | Verdant surge, Oasis, Enchant, Cleanse, Resurrect (raise the fallen from headstones), Shapeshift, Banish, Teleport (short blink, keeps home), Raise skeletons, Gene bomb, Stasis, Ward (a standing monster-proof dome), Charm, Time warp | Realm politics (power, renown, supreme kingdom, coalitions, rulers' personalities, village limits, occupation capture) are described in PLAN.md.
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

`--do` script verbs (`develop N` makes every realm level N and every village a rich city, handy for seeing the skyline buildings): `paint <terrain> x y r`, `spawn <kind> x y count`, `run <ticks>`, `trait <name>` (sets what `gift` and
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
- **Levels:** kills, blows, books and holding office give experience; each level adds 4% health, 3% damage and 1% critical chance (people stop at 20, monsters at 10). The inspector shows the bar, high-level creatures wear rank chevrons, critical blows knock the victim back, and the Anoint power (Peoples tab, script verb `anoint`) grants a level.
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
- **Colonies, bosses and the dragon life cycle (`src/sim/Beasts.cpp`, art in `tools/pixel_beasts.py`):** ten new kinds. **Ants** forage for a mound that grows in three stages (pixel mounds on the map), breeds more ants and, when great, sends a queen to found a new colony; **ant soldiers** swarm anything near the mound (frogs, raccoons and bears eat ants). The **brood mass** is a stationary tumour that turns the ground to mycelium, breeds **mutants** (whose victims are often remade as mutants) and buds new masses. **Acid blobs** dissolve the ground and buildings they crawl over, split in two, and die in water. **Dragons** build **nests** and lay **eggs** that hatch (3 years, half on a nest) into **drakes**, which grow into dragons in 6 years; a mother with eggs guards the nest and burns intruders (at most 10 in the lineage). **Leviathans** rule open deep ocean, sinking settlers' boats and docks and taking people on beaches. **Giant apes** (forests) pound the ground to stun everything near. **Bandit lords** camp by a village, shake it down for food and recruit outlaws (with the outlaws law an outlaw may rise to lord). New worlds seed mounds, leviathans, apes and acid blobs. All in the Creatures tab; the report prints `mound=` and `nest=` counts. Save format is now version 34.
- **Hero quests:** a named hero (one carrying a relic) rides up to 45 tiles after monsters, and slaying one steadies the village's loyalty and adds to the realm's lore. `DM_LOG=1` in headless mode prints the whole event log.
- **Cultures and languages:** a culture is a people's ways, separate from any realm (`Village::culture`). It has a tongue of ten syllables that names its villages and the folk born into it (a person keeps the name of the era they were born in while the language drifts), two to four culture traits (Hearth-keepers, Seafarers, Lorekeepers, Spear-proud, Stone-singers, Pilgrims, Hospitable, Feast-lovers, Herb-wise, Proud) and a festival. Bonfires and temples carry a culture to neighbouring villages of the same people; a village whose culture differs from its realm's chafes (loyalty falls), which makes conquered and mixed realms restless. Far-off settlers and the Babel power branch new cultures. Customs stay as the realm's laws; traits belong to the culture.
- **Faiths with blessings:** every faith has one or two blessings (Harvest, Rain Prayer, Martyrdom, Healing Hands, Sacred Texts, Holy Ward) that work all year and are cast on its holy day. Villages follow faiths individually: temples and shrines (new small building) spread them, schisms split new faiths, and a realm follows the faith most of its people hold. Prophet founds a faith by hand.
- **Festivals:** each culture keeps a seasonal festival (Seedtide, Summer Games, Harvest Home, Lantern Night) with its own effects; the Festival power holds one on the spot.
- **Books and knowledge:** libraries write named books on eight topics. Shelved books give bonuses (food, arms, healing, fish, technology, sorcery and lore research); caravans carry copies, soldiers seize libraries they capture, fire burns them. Tome drops a rare one.
- **Faiths and cultures window** (left panel; `--faiths N` opens tab N in screenshots): faiths and cultures with procedural pixel emblems, the festival calendar and the Library catalogue. Save format is now version 34.
- **Ships and sea trade:** docks launch real boats (`World::boats`, `src/sim/Navy.cpp`, saved) that sail over water along breadth-first routes. Fishing boats work the shoals and bring food home (triple for Tidecallers); trading ships carry food between allied or like-minded realms' docks (lore for both, and trade ties may grow into an alliance); ferries carry overseas settlers and follow them across the sea (the settlers drown if it sinks); warships hunt enemy boats, shell the coast and land marines who capture a village whose defenders are gone. Docks repair moored boats. Boats sink to storms, tornadoes, sea serpents, Crabzilla, dragons, shore towers and batteries, whirlpools and running aground, and leave wreckage that floats for four years. Pixel-art boats (three frames, left and right, sails in the realm's colour), a **Fleet** window (left panel; `--fleet` for screenshots) and two Disasters powers, **Shipwreck** and **Whirlpool**. Script verbs: `villages`, `boats`, `shipwreck x y r`, `whirlpool x y r`; options `--shape N` (0 continents, 1 islands...) and `--fleet`. Save format is now version 34.
- **Alien technology:** a fourth doctrine (item ids 13-16). Plasma pistol (burns), shock carbine (stuns), pulse rifle (beam pierces to a second foe) and disintegrator (halves the target's armour); deflector vest, shield harness, reflector suit and phase armour (reflect a tenth to forty percent of ranged fire back at the shooter; phase armour sometimes lets a blow pass). Shot-down UFOs crash and leave a **wreck** (also the **Crash site** power, script verb `crashsite x y r`); a village within 24 tiles strips it for alien research points (a laboratory doubles the rate, a power plant adds a quarter). Realms unlock four alien tiers at 80/200/400/700 points; the top two also need technology 2 and 3. Alien kit goes to quick minds (intellect 40+) and costs more arms to forge. Save format is version 34.
- **Advanced works:** Laboratory (technology 1: feeds both research schools), Radar (technology 1, needs a lab: villagers see 4 tiles further, raiders within 28 tiles raise an alert that speeds up the village's people and adds a tower shot) and Power plant (technology 2: labs x1.5, extra battery shot, more arms). Each technology breakthrough now has chronicle text. `DM_VILLAGES=1` prints per-village stock and building positions in the headless report. Fixed: temples, wells, markets and other civic building counts used to pile up every village step instead of being recounted.
- **Sorcery doctrine (spells, runes, rituals):** six callings (Lightweaver, Emberist, Wildkeeper, Seer, Stormcaller, Warden) now cast two or three active spells each (mend, fire bolt, root, hex, chain lightning, ward, banish...), in battle and in peace, with cooldowns and effects; higher spells need the realm's arcana (inspector lists them with cooldowns). Realms with arcana 2+ and a few sorcerers work a **great ritual** every few years (chronicle entry plus a rune circle on the map): Blessing of the Harvest, Great Enchantment (runes), Storm of Judgement and Spectral Host at war, Veil of the Realm at arcana 4. **Runes** (Flame, Frost, Vampiric, Ward) are graved on weapons and armour and shown in the inspector and Roster. Towns with a library raise an **enchanting forge** (tempers item quality, graves runes, feeds the armoury), a **summoning circle** (binds fire or storm elementals and golems to the realm, which fight its enemies and monsters) and an **arcane archive** (research, faster casting). New creatures: Fire elemental, Storm elemental, Spectre; new powers: Rune storm and Summon circle (Sorcery tab). Script: `arcana N [2]` sets every realm's sorcery level (2 as third argument tilts them to sorcery), `runestorm x y r`, `circle x y r`. Save format is now version 34.
- **World and civilisation pass (`src/sim/Extras.hpp`, one saved struct `World::ex`; art in `tools/pixel_world.py`; UI in `src/app/WorldUi.cpp`):**
  - **Temperature and weather** (`Weather.cpp`): every tile has a temperature (latitude, height, season, weather, god-made heat), shown by the new **Temperature** map overlay. **Heat** and **Cold** powers soak the ground: grass turns to desert, forest to grass, snow melts, shallows dry; or grass and forest turn to tundra and snow; it fades over years. Seasonal **weather events** (heat wave, cold snap, storm front, aurora; powers for each) hurt the unsheltered, scorch fields, send storms, or lift spirits; **hard winters** make villages burn wood; autumn brings a harvest. Laws: Seasons and weather, Hard winters.
  - **Named plagues** (`Disease.cpp`): Grey plague (the old one), Frostcough (winter crowds), Bogshake (swamp), Scarlet pox (deadly) and Hollow wasting (famine), each with its own reach, spread, severity and powers. Outbreaks start on their own (law Outbreaks); towns raise an **infirmary** that cures nearby; villages with many sick **quarantine** themselves. Plagues window (World tab).
  - **Roads** (`Roads.cpp`): villages link themselves to friendly neighbours with dirt roads and, once both are towns, pave them (walkers 1.4x and 1.85x faster). Powers Road and Pave; cobbles drawn by the map shader.
  - **City walls, gates and sieges** (`Walls.cpp`): towns at war and every city ring their hall with stone walls and four gates (new buildings; Raise walls power). Walls and shut gates stop everything on foot; gates shut when enemies or monsters come near; besiegers batter the wall (HP bars), breaches leave ruins, defenders mend in peace.
  - **Armies** (`Armies.cpp`): each village's soldiers get a captain (pennant on the map), morale that falls with casualties and breaks the host (it flees home), and a per-realm call to arms (volunteers, levy, total war) in the **Armies** window.
  - **Realm history and city overview**: yearly samples of population, wealth, soldiers and villages drawn as graphs for every realm with its wars (Realm history window); City overview window per village (people by age, stores, mood, army, quarantine, refugees, roads, buildings with pixel icons); World info window (terrain, populations, climate, counts).
  - **Society** (`Society.cpp`): refugees flee famine, siege, plague and unrest to a safer village; villagers pair off (hearts over couples), couples have the children (born beside their parents), small children trail grown-ups and are drawn smaller (growing as they age). Powers Famine and Cupid.
  - **Cataclysms** (`Cataclysm.cpp`): Meteor shower (streaking meteors), Tsunami (a wave sweeps the low coast), Eruption (lava bombs, drifting ash, ash fall), earthquake cracks. **Map tools**: Island, Mountain range, River powers; Fill and Mirror modes for terrain brushes (World tab); save slots store a **thumbnail** (`<save>.thumb`) shown in the load menu.
  - Script verbs: `hot cold heatwave coldsnap stormfront aurora cough fever pox wasting road pave walls famine cupid island range river shower tsunami erupt` as `<verb> x y r`, plus `policy 0|1|2`. Screenshot option `--win plague,armies,history,city,info`; the headless report prints a `WORLD` line. Save format is now version 39.

- **Living creatures (`src/app/Anim.cpp`):** units walk with real leg frames, blink and breathe, turn quickly, glide smoothly between simulation ticks and fall from the sky (spawn tool or letting go of the Hand) with a growing shadow, a squashy bounce, dust and sparkles. Fights show lunges, tool and weapon swings, hit flashes and shoves; the dead tip over or poof away and leave a wisp; newborns pop in; people wade and swim with ripples and leave footprints in sand and snow. Trees sway, grass shimmers in the wind, houses puff chimney smoke on cold evenings, boats leave ripples. Settings (World tab, View): **Animations** and **Animation quality** (Low/Medium/High). Screenshot options for checking it: `--run` (fixed 60 fps clock, the world keeps stepping), `--drop` (script-spawned creatures fall), `--burst N,STEP` (N pictures STEP frames apart), `--no-anim`.
- **Trait editor (`src/sim/Traits.hpp/.cpp`, `src/app/TraitUi.cpp`):** 41 realm customs, 29 culture traits, 16 clan traits and 21 faith traits, each with a category (Harmony, Architecture, Succession, Knowledge, Warfare, Weaponry, Happiness, Worldview, Fate, Economy, Spirit, Kin), a rarity (common to legendary) and numeric effects on food, fish, stone, learning, loyalty, mood, armoury, soldiers, damage, defence, war chance, settlers, houses, births, healing, towers, research and books. Succession customs (diplomat, elder, youth, warlord, sage) and town plans (grid, rings) exclude their own kind; Royal Blood keeps the crown in the royal clan. Families that become clans roll clan traits, have a chief and a seat village (traits work on members and in the seat), realms have a royal house and a yearly heir. The Trait editor window (left panel checkbox, `--traits N` in screenshots) lists realms, cultures, clans and faiths with tabs, rarity colours, tooltips with effects, search and a category filter: click a trait to add or remove it. Four Whisper powers (realm, culture, clan, faith) add a random rarity-weighted trait under the brush (`whisper_realm x y r` and so on). Every trait and category has a generated pixel icon (`tools/pixel_traits.py`). Save format is now version 40.
- **Items, crafting and equipment (`src/sim/Gear.cpp`, `Gear.hpp`, `src/app/GearUi.cpp`, art `tools/pixel_items.py`):** everyone carries up to six things: weapon and armour as before, plus a helmet, boots, ring and amulet. Every slot has sixteen items (martial, technology, sorcery and alien families, four tiers each) and the usual five qualities; the new slots give effects (speed boots, sight and intellect helmets and rings, regeneration and charisma amulets, crit, burn and poison resistance, luck; charisma raises the ruler's diplomacy, intellect adds to research). Towns raise workshops (`B_WORKSHOP`); idle villagers with a head for it become craftsmen (`J_CRAFT`) and work down a per-village queue that a foreman fills from what the village lacks, paying in stone, wood and rare metal; finished pieces wait in the village stock until someone better off for them is found. The fallen drop their kit as loot piles that any capable adult picks up if it beats what they wear (unclaimed piles rust away after six years); surplus travels by caravan between friendly villages with a market; epic and legendary pieces keep a history ("forged by X of Y in year N, taken up by ...", up to ten lines). The inspector has a paper doll with icons and tooltips, the village panel shows queue and stock, the Roster has a Trinkets column and the left-panel Armoury window lists notable items with their histories, workshops (with a commission form) and worn-kit statistics. Powers: Loot rain now gives all six slots, plus Loot drop, Relic rain and Full kit (script verbs `lootdrop`, `relicrain`, `fullkit`). Headless reports print a GEAR line.
- **Creature traits and strain genes (`src/sim/CreatureTraits.cpp`, `GeneFx.cpp`, `src/app/GeneUi.cpp`):** creatures now carry up to 64 traits in seven categories (Body, Combat, Mind, Life, Element, Fortune, Look) with rarity (common to legendary) and good/bad: Agile, Nimble, Heavy, Tiny, Colossal, Clumsy, Weightless, Thick-skinned, Thorny, Bloodlust, Berserker, Vampiric, Crushing, Carrier, Wise, Ambitious, Heroic, Charismatic, Eagle-eyed, Light-sleeper, Madness-proof, Peaceful, Pacifist, Mender, Long-lived, Timeless, Fertile, Frugal, Venom immunity, Trollblood, Cold-blooded, Undying, Volatile, Pyromaniac, Fire-breath, Frost-hardy, Lava-walker, Charmed, Fortune's favourite, Jinxed, Hexproof, Eyepatch, Scarred, Albino, Luminous and more, each with a real effect (the old sixteen are unchanged). Contradictory pairs replace each other. Strains now carry 31 genes in five categories (diet, habitat, body, life, metamorphosis): herbivore, carnivore, omnivore, scavenger, pollinator, aquatic, hovering, fins, cold and heat resistance, herd and solitary, exoskeleton, tough hide, fleet, keen senses, venom gland, aggressive, docile, bioluminescence, bee, frog and crab metamorphosis, plus the original six. Strain genes drift at breeding (the Genes tab's mutation rate scales it) and strains nobody belongs to any more are forgotten each year.
- **Creature trait editor and Subspecies editor** (left panel): the trait editor changes one creature, a strain, a whole species (and every newborn of it afterwards) or the Gift/Strip brush, with category tabs, search, rarity colours, tooltips with the numbers and a pixel icon per trait. The subspecies editor lists every strain with its colour, member count, name, genes and inherited traits: rename, recolour, switch genes on and off, mutate, go to a member, dissolve it, or split a new strain off the selected creature. Powers (Sorcery tab, pixel icons): Boon bomb, Bane bomb, Mutate gene, Clone strain, Purge strain (script verbs `boonbomb banebomb mutategene clonestrain purgestrain`). Screenshots: `--ctraits N` (0 creature, 1 strain, 2 species, 3 brush; `--cttab N` a category) and `--strains`. Save format is now version 41.
