# Ideas gathered from the Official Worldbox Wiki (2026-11-28)

Sources read: Powers, Disasters, Ages, Religions, Villages, Kingdoms, Kings and Leaders, Armies, Alliances, War, Kingdom Opinions, Kingdom Traits.
Rule as always: implement the mechanic as original code, with our own names and pixel art, never the game's assets. "Have" = already in Demiurge.

## Status 2026-11-28: items 1, 3, 5 (partly), 6 (partly) are built (see PLAN.md); 2 and 4 are not.

## Not built yet, ranked by how much they would change the game

1. **World ages** (global eras, Ages page): Sun (heat, drought kills 5 trees a pulse, snowmen melt, fire elementals can spawn), Chaos (war and rage, rage turns into demons, tornadoes), Despair (endless winter, frosting kills plants, snow clouds turn children into Cold Ones, crops fail, "Greg" fears appear), Tears (rain puts out fires), Ash, Ice, Wonders, Moon, Hope. Each age has a slot length, changes the weather mix, crop growth, which disasters can happen and which creatures spawn. *Have: realm ages only.*
2. **Random world events that spawn monster hordes** (Disasters page; each has min population, min cities, rate, chance and an age gate): Ash bandits (15-30), Biomass monstrosity, Dragon from far lands (pop 3000), Wild mage, Garden surprise (super pumpkin + 50-100 lil pumpkins), Greg (30-55 fears, only in Despair), Ice Ones from dreams, Mad thoughts (20% of a village goes mad), Underground necromancer (+16 skeletons), Sudden snowman, Alien invasion (5-10 UFOs), Hellspawn demons, Moon horrors, Rat plague (14% when 20+ rats cluster), Unlucky meteorite. *Have: earthquake, tornado, meteor, a few raids.*
3. **Civilization powers**: Inspiration (a non-capital village becomes its own kingdom), Whisper of War, Discord (forces a realm out of an alliance), Unity (forces alliances), Friendship (have), Spite (have), Madness (have).
4. **Mass-destruction toys**: Napalm bomb, Atomic bomb, Antimatter bomb (annihilates tiles), Tsar Bomba, Infinity Coin (removes half of all creatures), Grey Goo, Crab bomb (rave), Zombie infection, MUSH spores, Robot Santa. *Have: bomb, meteor, volcano, plague, madness.*
5. **Villages**: settlers sent at 30 adults (6-12 people, family kept together, by boat if no land), village capital (gold banner, loyalty boost, never rebels, king lives there), abandoned villages that decay zone by zone, housing from buildings (dummies +3, statues +3, wells +3, temples +2), item storage cap per village, culture traits that change house caps (Hive Society x3, Dense Dwellings x2, Solitude Seekers /3). *Have: settlers, village limits, housing; not the capital concept or decay.*
6. **Religion depth** (Religions page): new-religion and schism plots by leaders, conversion through talks and reading books, Dream Weavers converting sleepers, passive spells for members, rites unlocked by faith, biomes spreading when a rite finishes. *Have: faiths, schisms, blessings, holy days, books.*
7. **Plots** (Plots page, partly done): Destroy Alliance (supreme or second realm breaks a pact it dislikes), Rebellion plot with leader stats, plot speed from the plotter's intelligence/warfare.
8. **Kings**: experience per year of rule, 1-4 month interregnum before the next crown, leader personality effects. *Have: personalities (new), succession.*
9. **Taxes and tribute**: Low/High Tax (20%/70%), Low/High Tribute rates as realm traits. *Have: tribute at 8%.*
10. **Armies**: captains slowed so the army keeps up, closest soldier becomes the new captain, watch towers alert armies, hire cooldown shortened by barracks and warfare. *Have: captains, muster (new).*

## Recommended order
World ages -> random world events (they plug into ages) -> civilization powers + destruction toys -> village capital and decay -> religion depth.

---
# Second sweep (2026-11-28): Biomes, Status Effects, Buildings, Languages, Clans
Pages read: Biomes, Status Effects, Buildings, Languages, Clans. "Subspecies" page had no mechanics text. Checked against the code: none of the items below exist yet (greps for infernal, corrupted, permafrost, lemon, singularity, paradox, tantrum, pregnancy, nightmare, beehive, angel, demon, desire tower, brain, deathbound, linguistic, caffeinated, budding, confused, possessed all came back empty).

## A. Biomes with real behaviour (we have savanna, jungle, crystal, candy as skins)
- **Infernal**: random fires start by themselves, but tiles cannot burn; fiery trees.
- **Corrupted**: creatures are cursed now and then, chopped trees come alive, anyone who dies there turns into a ghost.
- **Permafrost**: snow never melts, whatever the age or season.
- **Paradox**: creatures age a year now and then just by standing there.
- **Singularity swamp**: stepping on one teleports you to another singularity tile.
- **Lemon**: restores stamina; **Arcane desert**: restores mana, slows travel 30%; **Swamp**: 40% slower; **Enchanted**: enchants creatures that walk in it (we have glowwood: could share this).
- Pairs naturally with ages: Despair favours permafrost, Chaos infernal, Wonders singularity/arcane.

## B. Status effects (we have 13: burn, poison, shield, rage, inspired, enchant, curse, sleep, stun, outlaw, silence, spell/action recovery)
- **Frozen** (a block of ice for a few seconds), **Starving** (-40 mood, loses 5% health), **Tantrum** (hits the nearest creature, mood back after), **Festive Spirit** (launches fireworks after a war ends or on peace; costs 10 coins), **Confused** (wanders, comes with a stun), **Fell in Love** (+40 mood, hearts, ends if the lover dies), **Pregnant** (-20% speed, baby at the end), **Afterglow**.
- **Dreams**: Good dream +15 mood, Bad dream -15, Nightmare -30 (sleepers; seers/dream weavers can send them).
- **Caffeinated** (speed and intelligence boost), **Surprised / On Guard** (jump, flee), **Invincible**, **Slowness**, **Drowning**.
- **Cursed** details from the wiki: -50% damage and health, offspring -200%, dies as a skeleton. **Ash fever** disease: -60% health, +5 warfare, 500 s.
- **Soul Harvested**: when it ends the victim is metamorphosed into the species that harvested it (necromancer toy).
- **Budding / Taking Roots / Uprooting**: plant-people reproduce by budding, doubling the parents' civil stats meanwhile.
- **Possessed** + **Possessed Follower**: possessed units are followed by others (cults).

## C. Buildings
- **Watch towers are the real gate**: in war, enemy soldiers attack towers first and a village cannot be captured while its towers stand (we count towers as +10 occupation force; making them a hard requirement is a one-line rule).
- **Barracks** double the speed of training warriors; **Stockpile** variants: normal, fire-proof, acid-proof.
- **Mine** biome changes the ore it spawns; **Wells** put out fires and cannot burn.
- **Spawner buildings** that throw out monsters: Ice tower (Cold Ones), Flame tower (Demons), Angle tower (Angels), Tumor/Biomass/Super pumpkin/Cybercore (hordes).
- **Desire towers** (golden egg, ethereal harp, alien mold, evil computer): control the minds of creatures that walk near.
- **Golden brain** (attracts certain mobs) and **corrupted brain** (gives passers-by madness). **Beehive**: spawns bees and honey.
- **Handsome migrants** spawn near bonfires (max one per village); each **bonfire spreads its builder's culture**.

## D. Languages (we have tongues that drift, books, cultures)
- **New Language plot** (people with none get one) and **Linguistic Divergence plot** (a group splits its language); languages spread when two people of different tongues finish a talk, when a foreign book is read, via dream weavers.
- **Language traits**: passive stat boosts for speakers, and reading effects that only trigger when that language's book is read.

## E. Clans (we have clans, chiefs, traits, royal houses)
- **Chief choice by culture**: oldest, or youngest (Ultimogeniture), or highest diplomacy, warfare, renown or money; male or female preference (Patriarchy / Matriarchy).
- **Deathbound** clan trait: when a clan member is an enemy of their own chief (a citizen of a warring kingdom) the chief judges and kills the traitor; **Blood Pact**: the traitor is banished from the clan instead.
- **Clans span several kingdoms**: family ties across borders, betrayal only when kin fight kin.
- **Rite of Ascension** (an evil king-chief with a religion of change, 500+ people and 100 coins ascends, a big one-off event).
- **Attribute dice**: who becomes leader is partly luck (favourites roll three times).

## Suggested next picks from this sweep
1. Biomes with behaviour (permafrost, infernal, corrupted, paradox, singularity): visible, ties to ages, small code.
2. Statuses: Starving, Pregnant, Fell in Love, Tantrum, Festive Spirit, dreams: they make people feel alive.
3. Watch-tower rule and barracks speed: tiny change, makes defence matter.
4. Spawner towers (Ice, Flame, Angle) and desire towers: dramatic late-game threats.
