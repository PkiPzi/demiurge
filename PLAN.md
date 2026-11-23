# Demiurge improvement plan

Goal: the WorldBox genre's depth, done better, with original names, art and creatures. Ponytail is off for visuals, UI and features. Each phase ends with `--selftest`, a headless determinism check and a screenshot read.

## 0. Launch and hygiene
- [x] `run.sh`, rofi entries (`demiurge.desktop`, `-nvidia`), same as Primordia and Tavernfall
- [x] App icon `assets/demiurge.png`
- [x] Fix: two realms sharing one name (village names now unique)
- [x] Main menu over a live demo world (new world with shape/size/seed/dials, load slots, resume, F10 or Menu button in game)

## 1. Graphics (the biggest complaint: bland)
- [x] Ground shader: height-based hillshade from the elevation field, so hills and mountains have relief
- [x] Soft tile-edge blending: curved coastlines, wobbling biome edges
- [x] Water: glints, depth gradient, shoreline foam, animated waves
- [x] Tree and building drop shadows
- [x] Bloom around lava, fire and Glowwood (in the ground shader); vignette; colour grade; cloud shadows
- [x] Creature sprites with facing, walk bob, shadows, realm tint, health pips, hero stars
- [x] Particles: hall smoke, rain, snow, embers, magic sparkles

## 2. UI
- [x] Power bar with tabs, icons, tooltips and Ctrl+K search (no cooldowns: powers are free by design)
- [x] Event toasts, search palette, panel toggles, UI size
- [x] Realm window: creed, army, stores, tiers; relations graph
- [x] Minimap uses the same shader: realm borders and overlays included
- [x] Map overlays: elevation, vegetation (realm borders and names already on the map)

## 3. Gameplay depth
- [x] Gene editing: kind editor, trait gift/strip, gene bomb, mutation rate slider
- [x] Sorcery tab: 12 powers incl. ward, charm, stasis, time warp; golem summon
- [x] More good civilisations: Dawnkin (healers), Tidecallers (docks), creeds with bonuses; religion religion/faith, trade routes, caravans, scholars, healers, heroes
- [~] Heroes and wonders done; quests and a full tech tree not done (ages + creeds stand in)
- [~] Diplomacy: allied trade caravans and shared faith done; tribute and marriages not done

## 4. Performance
- [x] Profiled with gprof: a 90-village world costs about 1 ms per tick; Huge map with 23k animals draws at 119 fps
- [x] Spatial grid existed; added a hostile-creature list so peaceful villagers skip crowd scans, half-rate fish. Sprites are culled off-screen. Instanced sprite batching not done
- [-] Multithreading: not needed after profiling
- [x] Keep 60 FPS on Huge map with 20k creatures: measured 2026-11-23 on 512x320 with 15k creatures: sim 3.3 ms/tick, whole frame 8 ms zoomed out and 13-15 ms zoomed in (`DM_PERF=1`), so about 60-70 fps on this GPU; not tried above 15k

## Order
0 → 1 (shader first) → 2 → 3 → 4, committing nothing until asked.

## Sprites pass (2026-11-22)
- [x] Every creature redrawn in `src/app/Sprites.hpp`: shading, walk cycles, tails/ears, tools by job, soldier shield and sword, per-people features, bigger on screen
- [x] Painterly sprite atlas baked at startup from the vector art (soft lighting, grain, halo); 226 fps on a 4.8k-people world
- [x] Scenery atlas: trees, peaks, cacti baked with the same painterly filter
- [x] Procedural sound, terrain undo, Flood disaster, royal marriages, achievements
- [x] Buildings painted the same way; inspector portrait; Frostborn and Sandstriders (8 peoples, save v9)
- [x] Menagerie (`src/sim/Menagerie.cpp`, `tools/pixel_menagerie.py`): 8 new kinds `K_MIMIC..K_LEECH` (K_COUNT 63, the 64-bit masks leave room for one more) with their own behaviours (sleeping chest, burrowing worm, watering cloud, ore-eating golem, frost-breathing flyer, forest-planting tree, chain-exploding beetle, host-riding parasite), wildlife seeding, pixel art and four creature powers (Tame, Spawn horde, Evolution, Egg storm) with icons; save v39
- [ ] Next: sound polish after a listen; tribute; quests; paint mills, towers, docks, mines

## Wiki-inspired pass (2026-11-22)
Source of ideas: the public Worldbox wiki index (statuses, happiness, economy, equipment, books, clans, families, subspecies, metamorphosis, plots, religions, cultures, languages). Original implementations only.
- [x] Foundations first: world laws (48), statuses (9), mood, loyalty, diplomacy skill, subspecies
- [x] Wars (named, casualties), families and clans, hero relics, libraries and books, named faiths, records window
- [x] Graphics from wiki inspiration: phenotypes, markings, 7 new species, hair styles, hats and armour
- [x] Livestock (sheep, chickens), cats, crocodiles; tribute and vassal realms; hero quests
- [x] Raccoon (forest), seal (tundra, wolf prey), ostrich (grassland); save v16
- [x] Metamorphosis law (off by default): old bear→troll, turtle→golem, croc→dragon, fish→sea serpent; save v17
- [x] Armoury: towns and mining villages forge arms from stone+wood (`Village::arms`, `gear()` 0-2); soldiers hit +20%/level and take -12%/level; war wears arms out; save v18
- [x] Family tree: births record parents (`World::lineage`, save v19); inspector button opens ancestors and descendants, click a living relative to go to them; `--tree` screenshots it
- [x] Hairstyles for every people: `restyle()` in pixel_art.py writes `<people>_s1/_s2` (long hair + mohawk, or beard + braids for the hooded peoples); variant v wears style v%3
- [x] Customs (culture traits): each realm has 1-2 of 13 (Serenity, Festive Spirit, Statue Lovers added later; Close Quarters, Wide Hearths, Tower Lovers, Diplomat's/Elder's Seat, Young Blood, Expansionists, Attentive Readers, Iron Discipline, Stonewrights); shown in the realm panel; breakaways inherit; save v20
- [x] Sorcerers (`Creature::calling`): library towns produce Lightweavers (heal), Emberists (burn monsters), Wildkeepers (grow forest), Seers (learning); pointed hat in the colour of the art; save v21
- [x] Hero statues: when a relic-bearing hero dies, their village raises a `B_STATUE`; each statue (up to 5) adds loyalty
- [x] Bestiary window (`World::seenKinds`, `--bestiary` screenshots): every kind that has lived in the world, with stats; the rest are "Undiscovered"; save v22
- [x] Town plans (`Kingdom::plan`, `fitsPlan` in Civ.cpp): free-growing, grid, rows, rings, cross, diagonals; houses, mills, towers, libraries follow the plan; shown in the realm panel; save v23
- [x] Outlaws law (off by default): unhappy or hungry villages lose adults to banditry (`ST_OUTLAW`); outlaws steal food from the nearest hall, villagers hunt them; save v24. Sorcerers now act in one global pass (`sorcerersAct`)
- [x] Weather clouds (Disasters tab): snow (tundra then snow), acid, hell (fire), life (heal, green, new animals); `H_SNOWC..H_LIFEC` hazards, script verbs `snowcloud/acidcloud/hellcloud/lifecloud x y r`
- [x] Three more inheritable traits (16 total): Regenerating, Venomous (poisons what it bites), Lucky (survives one lethal blow); selftest covers Lucky
- [x] Seven new achievements (sorcerer, statue, naturalist, morph, outlaw, four generations, every beast)
- [x] Strain genes (`Subspecies::genes`, `GN_*`): high fecundity, long lifespan, accelerated healing, Fenix born (rise again), butterfly metamorphosis, small population cap; inspector lists them; save v25
- [x] Arms and arcana: per-person Intellect/Warfare/Stewardship (+Diplomacy), weapon and armour sets in three doctrines (martial, technology, sorcery) with five qualities up to Legendary (named), heirlooms; realms research technology and sorcery yearly (focus tilts them), unlocking crossbows to repeating rifles and hedge staves to archmage's staves; ranged and spell-splash combat; inspector edits skills and kit; sortable Roster window (`--roster`); save v26
- [x] Arena: walled box world, `T_WALL`, Remove every wall, Max speed, `arena`/`breach` script verbs
- [x] Pixel-art buildings: every building redrawn by hand (`tools/pixel_buildings.py` -> `assets/sprites/b_*.png`, drawn by `PixelBuildings`), per-people houses and halls, windmill and bonfire animation, realm-coloured roofs
- [x] New wiki buildings: bonfire, well, temple, barracks, market (x3), training dummies (x3), stockpile; plus doctrine buildings: Arcane Spire (sorcery realms) and Cannon Battery (technology realms); civic ones add house room
- [x] Wrathful war rites (rites law), Loot rain and Forge legend powers, Crabzilla boss (tramples buildings; save v27)
- [x] Roster creatures: Hyena (pack hunter), Bee (pollinates), UFO (abducts people), pixel art for all; save v28
- [x] Pixel icons on tool buttons (`tools/pixel_icons.py` -> `i_<name>.png`, matched by tool name; font glyph is the fallback). Every new feature gets one; converting the old SVG-style icons and adding images for everything else is a later task
- [x] Ore deposits (gold, silver, mythril, adamantine): mines turn them up, miners carry them home, rare metals raise odds of fine/epic/legendary kit; peoples prize their own metal double; four powers scatter them; Clone rain power; save v29
- [x] More weather clouds (rage, magic, ash, lava) and geysers (water, acid) with pixel icons and animated pixel plumes
- [x] Biome skins (`World::biome`, packed into the tile id for the shader): savanna, jungle (fast growth), crystal (breeds ore), candy (joy); creep slowly; pixel decorations and seed icons; save v30
- [x] Realm banners (pixel pennants from each realm's id and colour) in the realm list and panel; fruit bushes (power, wild bushes, villages pick and bushes reseed)
- [x] Plots (wiki): with the plots law on, alliances, wars and peace talks are plots that ripen over a few years (`World::plots`, Plots window, `--plots`, pixel icons); assassination plots and border theft can no longer reach across a great wall; save v31
- [x] Necromancer (raises graves), Snowman (melts away from the cold), Friendship and Spite powers (alliance / war between the realm under the brush and its nearest neighbour); save v32
- [x] Evil mage (fireballs), White mage and Plague doctor (healers); prey masks widened to 64 bits (with >32 kinds monsters had silently stopped hunting several peoples); save v33
- [x] Culture, religion and language (`Culture.cpp`): cultures as objects with drifting tongues, traits, spread and friction; faith blessings, holy days, shrines, schisms; seasonal festivals; books with topics, caravans, loot and fire; Faiths and cultures window with pixel emblems; powers Prophet, Festival, Tome, Babel; save v34. Also fixed building counters that piled up between village steps (a save/load divergence)
- [x] Ships and sea trade (`Navy.cpp`): fishing boats, traders, ferries for overseas settlers, warships (hunt boats, shell the coast, marines capture villages); sinking from storms, monsters, towers, whirlpools; wrecks; pixel boats (`b_boat_*`, `b_wreck_*`, `b_whirl_*`), Fleet window, Shipwreck and Whirlpool powers; save v34
- [x] Alien tech and advanced works: `DO_ALIEN` doctrine (4 weapons, 4 armours with stun, burn, pierce, reflect, phase), UFO wrecks (`B_WRECK`, `World::wrecks`, `Kingdom::alien/alienPts`), Crash site power, laboratory / power plant / radar buildings (`src/sim/Tech.cpp`), breakthrough text; pixel sprites and icon; save v34
- [x] Colonies, bosses and ecology (`Beasts.cpp`, `pixel_beasts.py`): ant mounds (3 stages) with workers and swarming soldiers, brood mass + mutants, acid blob, dragon nest/egg/drake/dragon life cycle, leviathan, giant ape, bandit lord; `B_MOUND1..B_NEST` in their own enum block; seeded in new worlds; save v34
- [ ] Next: more wiki ideas (creature discovery, plots, subspecies traits, more culture traits)
- [x] Sorcery doctrine (`src/sim/Arcane.cpp`, `Arcane.hpp`; art in `tools/pixel_arcane.py`): callings Stormcaller and Warden; 15 spells with cooldowns and FX (`sorcerersAct`); runes on kit (`Creature::rune/arune`, `runeStrike`); forge, summoning circle, arcane archive buildings (`arcaneBuild`); bound Fire/Storm elementals and Spectres (`Creature::bound`, `thinkBound`); great rituals (`greatRitual`, `Kingdom::ritualTick`); Rune storm and Summon circle powers; save v34
- [x] World and civilisation pass: temperature field with Heat/Cold powers and biome shifts, weather events and hard winters, five named plagues with infirmaries and quarantine, village roads (dirt and paved), city walls/gates/sieges, armies with captains, morale and call to arms, realm history graphs, city overview and world info windows, refugees, couples and visible children, meteor shower/tsunami/eruption/quake cracks, island/range/river/fill/mirror map tools, save thumbnails; save v39 (`Extras.hpp`, `WorldUi.cpp`, `pixel_world.py`)
- [x] Living world (animation layer, render side only, no save change): `src/app/Anim.{hpp,cpp}` keeps a record per creature id and gives each an `AnimPose` (SpriteAtlas.hpp): walk cycle keyed to real speed, blinks, breathing, look-arounds, quick turns, gliding between sim ticks, drop from the sky with shadow/bounce/dust/sparkles (spawn tool, Hand release; Hand-held creatures dangle), hit flash + shove, attack lunge and tool swings (hoe/axe/pick chips), grazing nod, wading/swimming (sunk sprite, ripples, splashes), footprints in sand/snow, walking dust, birth pop-in, death (tip over or poof, ghost wisp). Hand-made walk sheets come from `tools/pixel_walk.py` (`<name>_sheet.png`: idle, blink, 4 steps); sprites without a sheet get a generic leg bend / body wave / blob hop at run time, so new kinds animate on their own. Atlas packs a variable number of frames per kind and widens itself to stay under GL_MAX_TEXTURE_SIZE. Environment: tree sway, wind on the grass (shader), chimney smoke, waving map flags, rain-drop rings, boat ripples. Settings: Animations on/off and quality Low/Medium/High (saved in `anim.txt`).
- [x] Trait editor: ~107 traits in four sets (realm customs uint64, culture uint64, clan and faith uint32) in one X-macro catalogue with category, rarity, exclusive groups and `Mods` effects; clan traits, chiefs, royal houses, heirs; Trait editor window; Whisper realm/culture/clan/faith powers; icons generated from the catalogue; save v40
- [x] Items, crafting and equipment slots (save v43): six slots per person (`Creature::gear/gq/gseed` for helm, boots, ring and amulet; `itemRef/qualRef/seedRef` give uniform access), 96 item icons (`tools/pixel_items.py`), effects through `World::gearMod` (speed, sight, regen, crit, burn and poison resistance, luck, charisma, intellect) and `guardOf` (armour plus helm), workshop building 72 with `J_CRAFT` craftsmen and per-village queues and stock, loot piles, caravans, heirlooms for trinkets, notable-item histories, Armoury window, Loot drop / Relic rain / Full kit powers. Not done: item wear and durability, selling for coin, per-slot rune graving on trinkets.
- [x] Gene editing pass: 64 creature traits (`CreatureTraits.cpp`; rarity and category; specials in `GeneFx.cpp`), 31 strain genes with real effects (diet, habitat, body, life, metamorphosis), strain drift at breeding, `World::newStrain/strainFrom/removeStrain`, species-wide trait edits (`kindTraits`), Creature trait editor and Subspecies editor (`GeneUi.cpp`), five gene powers with icons, procedural trait and gene icons in `tools/pixel_icons.py` (read from the tables), selftest coverage; save v41
- [x] Skyline buildings (`src/sim/Skyline.{hpp,cpp}`, art `tools/pixel_skyline.py`, ids 80..103, save version unchanged): apartment blocks and skyscrapers (room for more people: `houseEq` in `stepVillage`, lit at night), factory, academy, observatory, greenhouse, bank, airfield, launch pad (technology); wizards' tower, alchemist, crystal pylon (sorcery); cathedral, monastery (faith); keep, colosseum, prison (war); lighthouse, inn, theatre, granary, sawmill, quarry, aqueduct. `skylineBuild` raises at most one per village step by realm level and what the town already has; `skylineWork` is what each does every 32 ticks; `World::razable(b)` is the new "burns into a ruin" test. Script verb `develop N` makes every realm level N and every village a rich city (test aid). Village window lists them. Not done: god powers to raise one by hand, per-people architecture variants, upgrades between tiers.
- [x] Font glyphs and vector UI art are now pixel art (2026-11-23): every `ICON_*` (Icons.hpp, private-use code points U+E000+) is served by a custom ImGui font loader (`src/app/UiGlyphs.cpp`) as a coloured glyph from `assets/sprites/i_ui_<name>.png` drawn in `tools/pixel_ui.py`; the Nerd font is no longer loaded. `tools/pixel_tools.py` adds the 45 toolbar icons that used to fall back to a glyph, and `pixel_ui.py` also draws the 17 terrain swatches (`i_t_<ground>`). To add a UI glyph: add the name to `UI_NAMES`, draw it, regenerate Icons.hpp (the list of names there must match). Note `cp -ru assets build/` after exporting sprites: the build copies assets only when it relinks.
- [x] Pending items done (2026-11-23): Build tab (tab 8, `PW_BUILD0 = 160`, `World::raiseBuilding`, `placeables()` in Skyline.cpp; script verb `build <name> x y`) lets the gods raise any village building by hand; item wear (`Creature::wear[6]`, `condMul`, `wearItem`: fights chip weapon, armour and helm, kit works at up to 40% less, breaks at 100; workshops mend a little stone per step; shelves over 10 pieces sell the plainest for stone; save v45; condition bar on the paper doll, Worn line in the tooltip; report prints WEAR and broken/mended/sold). Not done: per-people skyline variants, upgrades between building tiers, per-slot runes on trinkets, sound polish (needs a listen), 60 FPS on a huge map (not measured).
- [ ] Next (user order): more wiki features.
- [x] Vector drawing converted to pixel grid (2026-11-23): `src/app/PxDraw.hpp` rasterises discs, rings, ellipses, triangles, polygons and lines as hard-edged squares (`px::disc/ring/ellipse/tri/ngon/line/poly`, grid size `px::cell`: world = sprite pixel, UI = 2 px); every `AddCircle*/AddEllipse*/AddTriangle*/AddNgon*/AddQuad*/AddLine/AddPolyline` in the app files now calls it, rounded rectangles lost their rounding and ImGui's style rounding is 0, the dead vector building drawings (and their startup bake) are removed, creatures use the sprite atlas from 2 px radius. Still vector-origin: the code that bakes vector creature art into the atlas when a painted sprite is missing (`Sprites.hpp`, no kind uses it now), the map ground shader, the minimap texture and the Noto Sans text. Convention for new code: never call `dl->AddCircle*` and friends directly; use `px::`.
- [x] Scenery and weather are hand-drawn pixel sprites (2026-11-23, `tools/pixel_scenery.py`): trees (conifer x2 palettes, broadleaf x3, glowwood x2, dead), cacti, toadstools, mountain peaks (x3 palettes), each in 4 variants as `b_scn_<type>_<palette>_<variant>`; `b_puff_0..3` cloud puffs (rain/snow/acid/lava clouds, smoke, eruption plume, tinted per cloud), `b_tornado_0..3`, `b_wave_0..2` (tsunami crests). `SceneAtlas` now just maps type/palette/variant to a sprite (`PixelBuildings::drawAt/drawBox`); the vector scenery and building atlases and their startup bake are deleted (frame cost fell to about 5-7 ms with 15k creatures). Left procedural: sparks, rain streaks, lightning and meteor trails (drawn with `px::` on the sprite grid), the ground shader and the minimap.
- [x] Session 2026-11-23 (late): enchanted woods redesigned (glowwood sprites were named wrongly so no trees drew; new twisted trees with glowing fruit, density 50%, fireflies, darker mossy ground); cloud puffs have no outline and come in three styles (smooth 5 puffs, lumpy 9, fluffy 13), chosen per cloud; blank worlds (menu + World tab: Blank sea / Blank land, script verb `blank sea|land`, `World::generateBlank`); building inspector (click a building in Inspect: `BuildingUi.cpp` panel with what it does and live numbers; the city overview's building rows fly to and flash buildings: `locateRequest()`); People window (`PeopleUi.cpp`: Spotlight, Rulers, Heroes, Sorcerers, Champions, Scholars, Elders, Troubled, search, portrait cards); chromosome editor in the Subspecies editor (6x4 loci, side colours from `geneNode`, golden = double bonus, next to a harmful gene = half; `synergize`, `strainProd`; Subspecies::loci saved, save v46). QA: `traitfuzz` script verb gives every trait to every kind and checks for NaN/wild values (clean).
