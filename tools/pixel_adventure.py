# Pixel art for the adventure layer: ruins and dungeons (b_adv_*), the wandering merchant and his wagon, a quest-party pennant, and the icons
# for the adventure powers, quest kinds, hero ranks and mystery events (i_*). Drawn on the small canvas from pixel_world.py.
# pixel_art.py imports this file: register() adds the buildings, icons go through pixel_icons.icon().
from pixel_buildings import BP
from pixel_world import Cv
import pixel_icons

ADV = {}
APAL = {}
BUILDINGS = []

def put(name, cv, **extra):
    ADV[name] = cv.art(); APAL[name] = dict(BP, **extra); BUILDINGS.append(name)

def icon(name, cv, **extra): pixel_icons.icon(name, cv.art(), **extra)

# --- sites --------------------------------------------------------------------------------------------------------------------------------------
# crumbling temple: steps, a broken pediment and two columns, one of them snapped
c = Cv(18, 17)
c.rect(1, 14, 16, 15, 'h'); c.rect(1, 14, 16, 14, 'g'); c.rect(2, 12, 15, 13, 'g'); c.rect(2, 12, 15, 12, 'j')
c.rect(3, 4, 5, 11, 'g'); c.rect(3, 4, 3, 11, 'j'); c.rect(4, 4, 5, 11, 'g'); c.rect(5, 4, 5, 11, 'h')
c.rect(12, 8, 14, 11, 'g'); c.rect(12, 8, 12, 11, 'j'); c.rect(14, 8, 14, 11, 'h'); c.p(13, 7, 'g'); c.p(12, 7, 'h')
c.rect(2, 2, 8, 3, 'g'); c.rect(2, 2, 8, 2, 'j'); c.rect(3, 1, 7, 1, 'g'); c.rect(4, 0, 6, 0, 'j'); c.rect(7, 3, 8, 3, 'h')
c.rect(7, 6, 11, 11, 'd'); c.rect(8, 7, 10, 11, 'e'); c.p(9, 9, 'z'); c.p(9, 10, 'Z')
for x, y in ((1, 13), (15, 11), (10, 13), (11, 12), (6, 13)): c.p(x, y, 'h')
for x, y in ((3, 3), (14, 8), (2, 13), (4, 14)): c.p(x, y, 'v')
c.p(4, 12, 'V'); c.p(13, 12, 'v'); put('b_adv_temple', c)

# barrow mound: a grassy hump, a lintel doorway and two standing stones
c = Cv(18, 16)
c.disc(9, 13, 8, 'v'); c.rect(0, 14, 17, 15, 'V'); c.rect(0, 14, 17, 14, 'v')
for x, y in ((4, 9), (7, 7), (11, 8), (13, 10), (6, 11), (10, 11)): c.p(x, y, 'V')
for x, y in ((5, 8), (9, 6), (12, 9), (3, 11)): c.p(x, y, 'S')
c.rect(7, 9, 11, 14, 'g'); c.rect(7, 9, 11, 9, 'j'); c.rect(8, 10, 10, 14, 'd'); c.rect(8, 10, 10, 10, 'e'); c.p(7, 10, 'h'); c.p(11, 10, 'h')
c.p(9, 13, 'l'); c.p(9, 12, 'F')
c.rect(1, 5, 2, 12, 'g'); c.rect(1, 5, 1, 12, 'j'); c.rect(2, 5, 2, 12, 'h'); c.p(1, 4, 'g'); c.p(2, 4, 'h')
c.rect(15, 7, 16, 12, 'g'); c.rect(15, 7, 15, 12, 'j'); c.rect(16, 7, 16, 12, 'h')
c.p(1, 8, 'p'); c.p(16, 10, 'p')
put('b_adv_barrow', c)

# sunken vault: an iron-banded stone door set in a bank, half under water, a gold glint on the sill
c = Cv(18, 16)
c.rect(0, 2, 17, 12, 'g'); c.rect(0, 2, 17, 3, 'j'); c.rect(0, 11, 17, 12, 'h')
for y in (5, 8): c.line(0, y, 17, y, 'h')
for x in (3, 9, 15): c.line(x, 4, x, 7, 'h'); c.line(x + 3 if x < 15 else 12, 7, x + 3 if x < 15 else 12, 10, 'h')
c.rect(5, 4, 12, 12, 'e'); c.rect(6, 5, 11, 12, 'c'); c.rect(6, 5, 11, 5, 'b')
c.line(8, 5, 8, 12, 'd'); c.line(9, 5, 9, 12, 'd'); c.rect(6, 7, 11, 7, 'e'); c.rect(6, 10, 11, 10, 'e')
c.p(8, 8, 'y'); c.p(9, 8, 'Y'); c.p(8, 9, 'Y')
for x, y in ((1, 3), (15, 3), (3, 2), (12, 2)): c.p(x, y, 'v')
c.rect(0, 12, 17, 15, 'a'); c.rect(0, 12, 17, 12, 'z')
for x in range(0, 18, 3): c.p(x + (1 if x % 2 else 0), 13, 'W')
c.p(8, 14, 'Z'); c.p(9, 14, 'Z'); c.p(6, 11, 'y'); c.p(7, 11, 'y')
put('b_adv_vault', c)

# wizard tower ruin: a tall broken tower, a purple glow in the window, a few loose stones
c = Cv(16, 20)
c.rect(4, 5, 11, 17, 'g'); c.rect(4, 5, 5, 17, 'j'); c.rect(10, 5, 11, 17, 'h')
for y in (8, 11, 14): c.line(4, y, 11, y, 'h')
c.rect(3, 18, 12, 19, 'h'); c.rect(3, 18, 12, 18, 'g')
c.rect(4, 3, 6, 4, 'g'); c.rect(4, 3, 4, 4, 'j'); c.rect(9, 4, 11, 4, 'g'); c.p(8, 4, 'h'); c.p(5, 2, 'g'); c.p(4, 2, 'j'); c.p(10, 3, 'h')
c.rect(7, 7, 8, 10, 'P'); c.rect(7, 8, 8, 9, 'p'); c.p(7, 8, 'z')
c.rect(6, 14, 9, 17, 'd'); c.rect(7, 15, 8, 17, 'e')
for x, y in ((1, 17), (2, 18), (13, 18), (14, 17), (12, 16)): c.p(x, y, 'h')
c.p(1, 18, 'g'); c.p(13, 17, 'j'); c.p(3, 16, 'v'); c.p(11, 12, 'v'); c.p(5, 6, 'v'); c.p(9, 0, 'p'); c.p(8, 1, 'P')
put('b_adv_wizard', c)

# cursed shrine: a dark slab with watching eyes, a dead tree and a ring of bones
c = Cv(16, 17)
c.rect(1, 15, 14, 16, 'e'); c.rect(1, 15, 14, 15, 'h')
c.rect(5, 5, 10, 14, 'd'); c.rect(5, 5, 6, 14, 'e'); c.rect(6, 4, 9, 4, 'd'); c.rect(7, 3, 8, 3, 'e')
c.p(6, 8, 'r'); c.p(9, 8, 'r'); c.p(6, 7, 'f'); c.p(9, 7, 'f')
c.line(7, 11, 8, 11, 'P'); c.line(7, 12, 8, 12, 'p'); c.p(7, 10, 'p'); c.p(8, 10, 'p')
c.line(2, 14, 2, 8, 'c'); c.line(2, 10, 0, 7, 'c'); c.line(2, 9, 4, 6, 'c'); c.p(0, 6, 'c'); c.p(4, 5, 'c')
c.p(12, 14, 'W'); c.p(13, 14, 'W'); c.p(12, 13, 'i'); c.p(11, 15, 'W'); c.p(1, 15, 'W')
for x, y in ((11, 9), (12, 6), (3, 3), (13, 3)): c.p(x, y, 'P')
put('b_adv_shrine', c)

# fallen star: a scorched crater with a glowing shard of star-iron
c = Cv(16, 12)
c.disc(8, 9, 7, 'c'); c.rect(0, 10, 15, 11, 'c'); c.disc(8, 9, 5, 'e'); c.disc(8, 10, 4, 'd')
for x, y in ((1, 8), (14, 8), (3, 5), (12, 5), (2, 10)): c.p(x, y, 'S')
c.p(0, 9, 'f'); c.p(15, 9, 'f'); c.p(2, 6, 'F')
c.line(8, 3, 8, 10, 'z'); c.line(7, 6, 7, 9, 'Z'); c.line(9, 6, 9, 9, 'Z'); c.p(8, 2, 'W'); c.p(8, 1, 'z'); c.p(6, 7, 'z'); c.p(10, 7, 'z'); c.p(8, 6, 'W'); c.p(8, 7, 'W')
c.p(5, 3, 'W'); c.p(11, 2, 'z'); c.p(13, 6, 'W')
put('b_adv_star', c)

# --- people and things on the road ----------------------------------------------------------------------------------------------------------
c = Cv(12, 14)   # the wandering merchant: a broad hat, a big pack and a lantern staff
c.rect(3, 0, 8, 0, 'u'); c.rect(2, 1, 9, 1, 'u'); c.rect(4, 2, 7, 4, 'S'); c.p(5, 3, 'k'); c.p(7, 3, 'k')
c.rect(3, 5, 8, 10, 'r'); c.rect(3, 5, 8, 5, 'F'); c.rect(1, 4, 3, 11, 'b'); c.rect(1, 4, 3, 4, 't'); c.rect(1, 7, 3, 7, 'c')
c.rect(4, 11, 5, 13, 'c'); c.rect(7, 11, 8, 13, 'c'); c.line(10, 3, 10, 13, 'c'); c.disc(10, 2, 1, 'y'); c.p(10, 2, 'F')
put('b_adv_merchant', c)

c = Cv(18, 11)   # a caravan wagon with a canvas hood
c.rect(1, 3, 14, 4, 'w'); c.rect(2, 1, 13, 2, 'w'); c.rect(4, 0, 11, 0, 'x'); c.rect(1, 5, 14, 8, 'b'); c.rect(1, 5, 14, 5, 't'); c.rect(1, 8, 14, 8, 'c')
c.disc(4, 9, 2, 'c'); c.disc(12, 9, 2, 'c'); c.p(4, 9, 't'); c.p(12, 9, 't'); c.line(15, 7, 17, 7, 'c'); c.p(2, 3, 'x'); c.p(7, 2, 'x')
put('b_adv_wagon', c)

c = Cv(8, 9)     # a quest party's pennant: the flag takes the realm's colour on the tint layer
for y in range(2, 6): c.line(1, y, 6 - (y - 2) // 2, y, 'M')
c.line(1, 2, 1, 5, 'm'); c.line(0, 0, 0, 8, 'c'); c.p(0, 0, 'y')
put('b_adv_pennant', c)

c = Cv(6, 7)     # a tiny skull for site danger
c.rect(1, 0, 4, 3, 'W'); c.rect(0, 1, 5, 3, 'W'); c.p(1, 2, 'k'); c.p(4, 2, 'k'); c.rect(1, 4, 4, 5, 'W'); c.p(2, 5, 'k'); c.p(3, 5, 'k'); c.p(2, 4, 'i')
put('b_adv_skull', c)

# --- icons: powers --------------------------------------------------------------------------------------------------------------------------------
c = Cv()   # raise ruin: columns breaking out of the ground
c.rect(0, 13, 15, 15, 'S'); c.rect(0, 13, 15, 13, 's')
c.rect(2, 4, 4, 12, 'g'); c.rect(2, 4, 2, 12, 'j'); c.rect(4, 4, 4, 12, 'h'); c.rect(1, 3, 5, 3, 'j')
c.rect(10, 7, 12, 12, 'g'); c.rect(10, 7, 10, 12, 'j'); c.rect(12, 7, 12, 12, 'h'); c.p(11, 6, 'g')
c.rect(5, 5, 9, 6, 'g'); c.rect(5, 5, 9, 5, 'j'); c.p(7, 13, 'v'); c.p(1, 14, 'S')
for x, y in ((6, 2), (13, 3), (8, 1)): c.p(x, y, 'y')
icon('raise_ruin', c)

c = Cv()   # plant treasure: a spade over a buried chest with a glint
c.rect(0, 13, 15, 15, 'c'); c.rect(0, 13, 15, 13, 'b')
c.rect(3, 8, 11, 12, 'b'); c.rect(3, 8, 11, 8, 't'); c.rect(3, 10, 11, 10, 'c'); c.rect(7, 9, 7, 11, 'y'); c.p(7, 10, 'Y')
c.line(12, 1, 14, 6, 'c'); c.rect(11, 6, 15, 8, 'e'); c.rect(11, 6, 15, 6, 'g')
for x, y in ((2, 4), (4, 2), (1, 6)): c.p(x, y, 'F')
c.p(3, 4, 'y'); c.p(2, 3, 'y')
icon('plant_treasure', c)

c = Cv()   # summon wandering hero: a caped figure with a raised blade
c.disc(7, 4, 2, 'S'); c.rect(5, 2, 9, 2, 'u'); c.rect(4, 6, 10, 11, 'a'); c.rect(4, 6, 10, 6, 'z'); c.rect(3, 6, 4, 12, 'r')
c.rect(5, 12, 6, 14, 'c'); c.rect(8, 12, 9, 14, 'c'); c.line(11, 7, 14, 1, 'j'); c.p(14, 0, 'W'); c.line(10, 8, 12, 8, 'Y'); c.p(11, 7, 'Y')
c.p(1, 2, 'y'); c.p(13, 12, 'y'); c.p(2, 12, 'y')
icon('summon_wandering_hero', c)

c = Cv()   # curse a site: a purple glyph ring over a ruined arch
c.disc(8, 8, 6, 'P'); c.disc(8, 8, 4, 'e'); c.disc(8, 8, 2, 'd')
for x, y in ((8, 1), (8, 15), (1, 8), (15, 8), (3, 3), (13, 3), (3, 13), (13, 13)): c.p(x, y, 'p')
c.p(7, 7, 'r'); c.p(9, 7, 'r'); c.line(7, 10, 9, 10, 'p'); c.p(8, 11, 'p')
icon('curse_a_site', c)

# --- icons: quests, ranks, mysteries ------------------------------------------------------------------------------------------------------------------
c = Cv()   # clear a lair: crossed blades over a cave mouth
c.disc(8, 12, 6, 'e'); c.rect(0, 13, 15, 15, 'e'); c.disc(8, 12, 3, 'd'); c.rect(5, 12, 11, 15, 'd')
c.line(2, 1, 12, 11, 'j'); c.line(13, 1, 3, 11, 'g'); c.p(2, 1, 'W'); c.p(13, 1, 'W'); c.line(1, 11, 4, 8, 'Y'); c.line(14, 11, 11, 8, 'Y')
icon('quest_clear', c)

c = Cv()   # slay a beast: a horned skull
c.disc(8, 8, 4, 'W'); c.rect(5, 11, 10, 13, 'W'); c.rect(6, 7, 7, 8, 'k'); c.rect(9, 7, 10, 8, 'k'); c.p(8, 10, 'k')
for x in range(5, 11, 2): c.p(x, 13, 'k')
c.line(3, 6, 1, 2, 'S'); c.line(4, 5, 2, 1, 's'); c.line(12, 6, 14, 2, 'S'); c.line(11, 5, 13, 1, 's'); c.p(1, 1, 'W'); c.p(14, 1, 'W')
icon('quest_slay', c)

c = Cv()   # escort: a wagon and a spear
c.rect(1, 6, 11, 7, 'w'); c.rect(2, 4, 10, 5, 'w'); c.rect(1, 8, 11, 11, 'b'); c.rect(1, 8, 11, 8, 't'); c.disc(3, 12, 2, 'c'); c.disc(9, 12, 2, 'c')
c.p(3, 12, 't'); c.p(9, 12, 't'); c.line(14, 3, 14, 14, 'c'); c.rect(13, 1, 15, 3, 'j'); c.p(14, 0, 'W'); c.line(12, 10, 13, 10, 'c')
icon('quest_escort', c)

c = Cv()   # explore: a compass rose
c.disc(8, 8, 6, 'u'); c.disc(8, 8, 5, 't'); c.disc(8, 8, 4, 'w')
c.line(8, 2, 8, 14, 'k'); c.line(2, 8, 14, 8, 'k'); c.line(8, 3, 6, 8, 'r'); c.line(8, 3, 10, 8, 'r'); c.line(8, 13, 6, 8, 'a'); c.line(8, 13, 10, 8, 'a'); c.p(8, 8, 'y')
icon('quest_explore', c)

c = Cv()   # retrieve a relic: a glowing blade in a stone
c.rect(3, 12, 12, 14, 'g'); c.rect(3, 12, 12, 12, 'j'); c.rect(3, 14, 12, 14, 'h'); c.line(8, 1, 8, 11, 'W'); c.line(7, 3, 7, 10, 'j'); c.line(9, 3, 9, 10, 'i')
c.rect(5, 10, 10, 10, 'Y'); c.p(8, 11, 'Y'); c.p(8, 0, 'F'); c.p(5, 3, 'F'); c.p(11, 5, 'F'); c.p(4, 7, 'y'); c.p(12, 2, 'y')
icon('quest_relic', c)

for rk in range(5):   # ranks: a shield with 0-4 pips, from plain iron to gold
    base = ('h', 'g', 'z', 'y', 'F')[rk]; dark = ('e', 'h', 'Z', 'Y', 'y')[rk]
    c = Cv()
    c.rect(3, 1, 12, 8, base); c.rect(4, 9, 11, 10, base); c.rect(5, 11, 10, 11, base); c.rect(6, 12, 9, 12, base); c.rect(7, 13, 8, 13, base)
    c.rect(3, 1, 12, 1, 'W'); c.line(3, 1, 3, 8, dark); c.line(12, 1, 12, 8, dark); c.line(4, 9, 4, 10, dark); c.line(11, 9, 11, 10, dark)
    for k in range(rk): c.p(5 + 2 * k - (rk - 1) + 2, 5, dark if rk < 3 else 'r')
    for k in range(rk + 1): c.p(8 - rk + 2 * k, 4, dark)
    icon('rank_%d' % rk, c)

c = Cv()   # strange lights: three dancing lights over dark hills
c.rect(0, 12, 15, 15, 'V'); c.disc(4, 13, 4, 'V'); c.disc(12, 14, 5, 'V')
for x, y, col in ((4, 4, 'z'), (9, 2, 'p'), (12, 6, 'v')): c.disc(x, y, 1, col); c.p(x, y, 'W'); c.p(x, y + 2, col); c.p(x + 1, y + 3, col)
c.p(2, 8, 'z'); c.p(7, 8, 'p'); c.p(14, 10, 'v')
icon('mystery_lights', c)

c = Cv()   # fallen star: a streak and a crater
c.line(1, 1, 9, 9, 'z'); c.line(2, 1, 10, 9, 'W'); c.line(1, 2, 9, 10, 'Z'); c.disc(10, 10, 2, 'W'); c.disc(10, 10, 1, 'y')
c.rect(2, 14, 14, 15, 'c'); c.disc(11, 13, 3, 'e'); c.p(11, 13, 'z'); c.p(5, 4, 'y'); c.p(12, 3, 'y')
icon('mystery_star', c)

c = Cv()   # wandering merchant: a pack and a lantern
c.rect(2, 4, 9, 12, 'b'); c.rect(2, 4, 9, 4, 't'); c.rect(2, 8, 9, 8, 'c'); c.rect(5, 7, 6, 9, 'y'); c.rect(3, 2, 8, 3, 'u')
c.line(12, 3, 12, 14, 'c'); c.disc(12, 2, 1, 'y'); c.p(12, 2, 'F'); c.p(14, 1, 'F'); c.p(10, 0, 'F')
icon('mystery_merchant', c)

c = Cv()   # haunted hill: a hill, a bare tree, a pale ghost
c.disc(8, 16, 9, 'v'); c.rect(0, 14, 15, 15, 'V'); c.line(3, 13, 3, 7, 'c'); c.line(3, 9, 1, 6, 'c'); c.line(3, 8, 5, 5, 'c')
c.rect(9, 3, 12, 8, 'i'); c.rect(10, 2, 11, 2, 'i'); c.p(9, 9, 'i'); c.p(11, 9, 'i'); c.p(10, 9, 'i'); c.p(12, 9, 'i'); c.p(10, 4, 'k'); c.p(11, 4, 'k'); c.p(10, 6, 'k')
c.p(8, 2, 'z'); c.p(13, 1, 'z')
icon('mystery_haunt', c)

c = Cv()   # buried dungeon: a crack opening on a stair going down
c.rect(0, 0, 15, 15, 'S'); c.rect(0, 0, 15, 0, 's')
for k in range(6): c.rect(3 + k, 3 + k * 2, 12 - k, 4 + k * 2, 'd' if k % 2 else 'e')
c.line(0, 2, 4, 3, 'k'); c.line(15, 1, 12, 3, 'k'); c.p(8, 13, 'f'); c.p(7, 14, 'F')
icon('mystery_dungeon', c)

def register(ART, PAL):
    ART.update(ADV); PAL.update(APAL)
    return BUILDINGS
