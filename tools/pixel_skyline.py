# Pixel art for the skyline buildings (Skyline.cpp): skyscrapers, factories, sorcerers' towers, cathedrals, keeps and the rest. Each is built on a small
# canvas (Cv from pixel_world.py) with flat tones and windows laid out by hand-written helpers; the exporter adds the dark outline. A sprite stands on
# the bottom edge of its tile, 16 source pixels to the tile, so a 56 px tower is three and a half tiles tall. Letters M/m/n are the realm colour.
# Frames: b_sky_<name> and b_sky_<name>_1 (the game flips between them for smoke, flame, beams and blinking lights).
from pixel_buildings import BP
from pixel_world import Cv

SKY = {}
SPAL = {}
BUILDINGS = []

def put(name, cv, **extra):
    name = 'b_sky_' + name
    SKY[name] = cv.art(); SPAL[name] = dict(BP, **extra); BUILDINGS.append(name)

def windows(c, x0, y0, x1, y1, sx=3, sy=4, lit='l', dark='e', seed=0, glass=None):
    """a lattice of 2x2 windows, some lit, filling the box"""
    for y in range(y0, y1 - 1, sy):
        for x in range(x0, x1 - 1, sx):
            on = (x * 7 + y * 13 + seed) % 5 < 2
            col = lit if on else (glass or dark)
            c.rect(x, y, x + 1, y + 1, col)

def shade(c, x0, y0, x1, y1, base, hi='j', lo='h'):
    c.rect(x0, y0, x1, y1, base); c.rect(x0, y0, x0, y1, hi); c.rect(x1, y0, x1, y1, lo)

def crenel(c, x0, x1, y, col, hi):
    for x in range(x0, x1 + 1):
        if (x - x0) % 2 == 0: c.p(x, y, col); c.p(x, y - 1, hi)

# --- apartment block: a plain tower of flats, a realm banner on the roof --------------------------------------------------------------------------
c = Cv(16, 27)
shade(c, 1, 5, 14, 26, 'g'); c.rect(1, 5, 14, 6, 'j'); c.rect(1, 6, 14, 6, 'h')
windows(c, 3, 8, 13, 22, 4, 4, seed=1)
c.rect(6, 22, 9, 26, 'd'); c.rect(7, 23, 8, 26, 'b'); c.rect(5, 21, 10, 21, 'h')
c.rect(0, 4, 15, 4, 'h'); c.rect(11, 0, 11, 4, 'h'); c.rect(12, 0, 14, 2, 'M'); c.rect(12, 0, 14, 0, 'n')
put('apartment', c)

# --- skyscraper: glass tower with setbacks, a band in the realm colour and a mast with a blinking light -------------------------------------------
def skyscraper(blink):
    c = Cv(18, 58)
    shade(c, 3, 36, 14, 57, 'e', 'g', 'k'); windows(c, 5, 38, 14, 54, 3, 3, 'l', 'e', 2, 'a')
    shade(c, 2, 56, 15, 57, 'h'); c.rect(7, 53, 10, 57, 'd')
    c.rect(2, 34, 15, 35, 'M'); c.rect(2, 34, 15, 34, 'n')
    shade(c, 4, 16, 13, 33, 'e', 'g', 'k'); windows(c, 6, 18, 13, 31, 3, 3, 'l', 'e', 4, 'a')
    c.rect(3, 14, 14, 15, 'h'); c.rect(3, 14, 14, 14, 'g')
    shade(c, 6, 5, 11, 13, 'e', 'g', 'k'); windows(c, 7, 6, 11, 12, 3, 3, 'l', 'e', 1, 'a')
    c.rect(5, 4, 12, 4, 'h'); c.rect(8, 0, 9, 3, 'g'); c.p(8, 0, 'r' if blink else 'k'); c.p(9, 0, 'k' if blink else 'r')
    for x in (4, 13): c.rect(x, 36, x, 56, 'j' if x == 4 else 'k')
    return c
put('skyscraper', skyscraper(True)); put('skyscraper_1', skyscraper(False))

# --- factory: brick sheds with a sawtooth roof, two chimneys and smoke ---------------------------------------------------------------------------
def factory(s):
    c = Cv(26, 26)
    c.rect(2, 12, 23, 24, 'r'); c.rect(2, 12, 2, 24, 'f'); c.rect(23, 12, 23, 24, 'c')
    for y in (15, 18, 21, 24): c.rect(3, y, 22, y, 'c')
    for x in range(3, 21, 6): c.p(x, 12, 'h'); c.rect(x, 9, x + 3, 11, 'h'); c.rect(x, 9, x + 3, 9, 'g'); c.rect(x + 3, 9, x + 3, 12, 'h')
    c.rect(2, 12, 23, 12, 'h')
    for x in range(4, 22, 6): c.rect(x, 16, x + 2, 18, 'l' if (x // 6) % 2 == 0 else 'z')
    c.rect(9, 20, 14, 24, 'd'); c.rect(10, 21, 13, 24, 'e'); c.rect(11, 21, 12, 24, 'h')
    for x in (4, 19): c.rect(x, 2, x + 1, 11, 'h' if x == 4 else 'g'); c.rect(x, 2, x, 11, 'g'); c.rect(x, 2, x + 1, 2, 'k')
    for k, (x, y) in enumerate(((4, 1), (5, 0), (7, 0), (19, 0))):
        c.disc(x + (1 if s else 0) + k % 2, y - (0 if s else 1), 1, 'W' if k % 2 == 0 else 'j')
    return c
put('factory', factory(0)); put('factory_1', factory(1))

# --- academy: a classical hall with a pediment, columns, steps and a banner ---------------------------------------------------------------------------
c = Cv(22, 22)
c.rect(1, 19, 20, 21, 'g'); c.rect(2, 19, 19, 19, 'j'); c.rect(3, 17, 18, 18, 'g'); c.rect(3, 17, 18, 17, 'j')
c.rect(2, 6, 19, 8, 'g'); c.rect(2, 6, 19, 6, 'j'); c.rect(4, 3, 17, 5, 'g'); c.rect(6, 1, 15, 2, 'g'); c.rect(8, 0, 13, 0, 'j'); c.rect(4, 3, 17, 3, 'j')
c.disc(10, 4, 1, 'y'); c.p(11, 4, 'y')
for x in (4, 8, 12, 16): c.rect(x, 9, x + 1, 16, 'w'); c.rect(x, 9, x, 16, 'n'); c.rect(x + 1, 9, x + 1, 16, 'x')
c.rect(9, 11, 12, 16, 'd'); c.rect(10, 12, 11, 16, 'c'); c.p(10, 14, 'y')
c.rect(1, 9, 1, 16, 'h'); c.rect(20, 9, 20, 16, 'h'); c.rect(18, 0, 18, 5, 'h'); c.rect(19, 0, 21, 2, 'M')
put('academy', c)

# --- observatory: a round tower with a slotted dome and a long telescope -------------------------------------------------------------------------
c = Cv(18, 28)
shade(c, 4, 12, 13, 27, 'x', 'w', 'S'); c.rect(8, 22, 10, 27, 'd'); c.rect(9, 23, 9, 27, 'c')
c.rect(5, 16, 7, 18, 'z'); c.rect(11, 16, 12, 18, 'z'); c.rect(3, 11, 14, 12, 'h'); c.rect(3, 11, 14, 11, 'g')
c.disc(8.5, 8, 5.5, 'j'); c.rect(2, 9, 15, 12, 'x'); c.rect(3, 11, 14, 12, 'h'); c.rect(3, 11, 14, 11, 'g')
c.rect(8, 2, 9, 11, 'd'); c.rect(9, 3, 9, 10, 'e')
c.line(10, 8, 16, 2, 'h'); c.line(10, 9, 16, 3, 'g'); c.rect(15, 1, 16, 3, 'z'); c.p(16, 1, 'W')
c.p(3, 5, 'F'); c.p(5, 3, 'F')
put('observatory', c)

# --- greenhouse: a glass house with a lattice frame and bright plants ------------------------------------------------------------------------------
c = Cv(22, 16)
c.rect(1, 6, 20, 15, 'z'); c.rect(1, 6, 20, 15, 'z'); c.rect(2, 3, 19, 5, 'z'); c.rect(5, 1, 16, 2, 'z'); c.rect(7, 0, 14, 0, 'W')
for x in (1, 6, 11, 16, 20): c.rect(x, 3 if 2 <= x <= 19 else 6, x, 15, 'W')
c.rect(1, 6, 20, 6, 'W'); c.rect(2, 3, 19, 3, 'W'); c.rect(1, 15, 20, 15, 'h')
for x, y, col in ((3, 12, 'v'), (8, 11, 'V'), (13, 12, 'v'), (18, 11, 'V')): c.rect(x, y, x + 2, 14, col); c.p(x + 1, y - 1, 'v')
for x, y in ((3, 10), (8, 9), (13, 10), (18, 9)): c.p(x, y, 'r')
c.rect(2, 14, 19, 14, 'b')
put('greenhouse', c)

# --- bank: a stone strongbox with columns, a gold coin over the door and barred windows ----------------------------------------------------------
c = Cv(20, 20)
c.rect(1, 17, 18, 19, 'g'); c.rect(2, 17, 17, 17, 'j')
c.rect(2, 5, 17, 16, 'x'); c.rect(2, 5, 2, 16, 'w'); c.rect(17, 5, 17, 16, 'S')
c.rect(1, 3, 18, 5, 'g'); c.rect(1, 3, 18, 3, 'j'); c.rect(3, 1, 16, 2, 'g'); c.rect(4, 0, 15, 0, 'j')
c.disc(9.5, 8, 2.5, 'y'); c.p(9, 7, 'F'); c.rect(9, 7, 10, 9, 'Y'); c.p(9, 7, 'F')
for x in (3, 14): c.rect(x, 11, x + 2, 14, 'd'); c.rect(x + 1, 11, x + 1, 14, 'h')
c.rect(7, 11, 12, 16, 'd'); c.rect(8, 12, 11, 16, 'h'); c.rect(9, 12, 9, 16, 'g'); c.p(10, 14, 'y')
c.rect(15, 0, 15, 2, 'h'); c.rect(16, 0, 19, 1, 'M')
put('bank', c)

# --- airfield: a barrel hangar, a control tower with glass, a windsock -----------------------------------------------------------------------------
c = Cv(28, 22)
c.rect(0, 20, 27, 21, 'h'); c.rect(0, 20, 27, 20, 'g')
for x in range(1, 12, 2): c.p(x, 21, 'j')
for r, col in ((9, 'g'), (8, 'e')): c.disc(10, 20, r, col)
c.rect(0, 20, 20, 21, 'h'); c.rect(0, 20, 20, 20, 'g')
for x in (3, 6, 9, 12, 15): c.line(x, 20, 10 + (x - 10) * 0.55 if False else x, 13 + abs(x - 10) // 2, 'g')
c.rect(5, 14, 15, 20, 'd'); c.rect(6, 15, 14, 20, 'h'); c.rect(10, 15, 10, 20, 'e')
c.rect(21, 7, 24, 20, 'j'); c.rect(21, 7, 21, 20, 'W'); c.rect(24, 7, 24, 20, 'g')
c.rect(20, 3, 25, 6, 'Z'); c.rect(21, 4, 24, 5, 'z'); c.rect(20, 2, 25, 2, 'h'); c.rect(22, 0, 23, 1, 'g'); c.p(22, 0, 'r')
c.rect(22, 12, 23, 14, 'l')
c.rect(26, 8, 26, 20, 'h'); c.rect(26, 8, 27, 9, 'f'); c.p(27, 8, 'F')
put('airfield', c)

# --- launch pad: a white rocket on a steel gantry; the second frame has the engines lit ---------------------------------------------------------
def pad(fire):
    c = Cv(20, 48)
    c.rect(0, 44, 19, 47, 'h'); c.rect(0, 44, 19, 44, 'g'); c.rect(2, 46, 17, 47, 'e')
    c.rect(8, 8, 11, 43, 'W'); c.rect(8, 8, 8, 43, 'n'); c.rect(11, 8, 11, 43, 'i'); c.rect(9, 4, 10, 7, 'W'); c.rect(9, 1, 10, 3, 'r'); c.p(9, 0, 'r'); c.p(10, 1, 'R' if False else 'f')
    c.rect(8, 16, 11, 17, 'r'); c.rect(8, 30, 11, 31, 'r'); c.disc(9.5, 22, 1.2, 'z'); c.p(9, 21, 'W'); c.p(10, 23, 'Z')
    c.rect(6, 36, 7, 43, 'r'); c.rect(12, 36, 13, 43, 'r'); c.p(5, 41, 'r'); c.p(5, 42, 'r'); c.p(14, 41, 'r'); c.p(14, 42, 'r')
    for y in range(6, 44, 4): c.line(1, y, 6, y + 4, 'g'); c.line(6, y, 1, y + 4, 'g')
    c.rect(1, 6, 1, 43, 'h'); c.rect(6 - 0, 6, 6, 8, 'h')
    c.rect(2, 22, 7, 22, 'g'); c.rect(2, 36, 7, 36, 'g')
    if fire:
        c.rect(8, 44, 11, 44, 'F'); c.rect(8, 45, 11, 46, 'f'); c.rect(9, 46, 10, 47, 'F'); c.rect(5, 44, 6, 45, 'f'); c.rect(13, 44, 14, 45, 'f')
    return c
put('launchpad', pad(False)); put('launchpad_1', pad(True))

# --- wizards' tower: a thin stone spire, a purple cone, arched windows and a gold moon; frame two has the windows blazing ------------------------
def wiz(glow):
    c = Cv(14, 44)
    shade(c, 3, 14, 10, 43, 'g'); c.rect(2, 13, 11, 14, 'h'); c.rect(2, 13, 11, 13, 'g')
    for y in range(18, 43, 4): c.rect(3, y, 10, y, 'h')
    for y in (17, 27, 35):
        c.rect(5, y, 8, y + 3, 'p' if not glow else 'W'); c.rect(6, y - 1, 7, y - 1, 'p'); c.rect(6, y + 1, 7, y + 3, 'z' if not glow else 'F')
    c.rect(5, 38, 8, 43, 'd'); c.rect(6, 39, 7, 43, 'P')
    c.rect(1, 10, 12, 12, 'P'); c.rect(1, 10, 12, 10, 'p')
    c.rect(3, 7, 10, 9, 'p'); c.rect(4, 4, 9, 6, 'p'); c.rect(5, 2, 8, 3, 'P'); c.rect(6, 0, 7, 1, 'P'); c.rect(3, 7, 3, 9, 'P'); c.rect(4, 4, 4, 6, 'P')
    c.p(6, 6, 'y'); c.p(7, 6, 'y'); c.p(6, 7, 'y'); c.p(5, 8, 'F') ; c.p(8, 5, 'F')
    return c
put('wiztower', wiz(False)); put('wiztower_1', wiz(True))

# --- alchemist's house: a thatched cottage with a bubbling green flask on the roof ------------------------------------------------------------------
c = Cv(18, 20)
c.rect(2, 9, 15, 19, 'x'); c.rect(2, 9, 2, 19, 'w'); c.rect(15, 9, 15, 19, 'S')
c.rect(1, 6, 16, 8, 't'); c.rect(3, 4, 14, 5, 't'); c.rect(5, 2, 12, 3, 'u'); c.rect(1, 8, 16, 8, 'u')
c.rect(7, 12, 10, 19, 'd'); c.rect(8, 13, 9, 19, 'c')
c.rect(3, 11, 5, 13, 'v'); c.rect(12, 11, 14, 13, 'p'); c.p(4, 12, 'z'); c.p(13, 12, 'W')
c.rect(13, 0, 14, 3, 'h'); c.disc(8, 2, 1.6, 'v'); c.rect(7, 0, 8, 0, 'W'); c.p(9, 1, 'W')
c.p(11, 1, 'z'); c.p(5, 1, 'p')
put('alchemist', c)

# --- crystal pylon: a dark plinth carrying a tall faceted crystal that glows ----------------------------------------------------------------------
def pylon(glow):
    c = Cv(14, 36)
    c.rect(1, 30, 12, 35, 'h'); c.rect(1, 30, 12, 30, 'g'); c.rect(3, 28, 10, 29, 'e'); c.rect(2, 33, 11, 35, 'e')
    pts = [(7, 0), (4, 8), (3, 18), (5, 27), (9, 27), (11, 18), (10, 8)]
    for y in range(0, 28):
        for x in range(2, 12):
            w = 1 + (y * 4) // 14 if y < 14 else max(1, 5 - (y - 14) // 5)
            if abs(x - 6.5) <= min(w, 4.5): c.p(x, y, 'z')
    for y in range(0, 28):
        for x in range(2, 12):
            if c.g[y][x] == 'z':
                if x < 6: c.p(x, y, 'W' if glow else 'i')
                elif x > 7: c.p(x, y, 'Z')
    c.rect(6, 0, 7, 27, 'z' if not glow else 'W')
    for y in (6, 13, 20): c.p(6, y, 'W'); c.p(5, y + 1, 'W' if glow else 'z')
    if glow:
        for x, y in ((1, 6), (12, 12), (0, 20), (13, 4)): c.p(x, y, 'z')
    return c
put('pylon', pylon(False)); put('pylon_1', pylon(True))

# --- cathedral: a long nave behind twin spires, a rose window and flying buttresses -----------------------------------------------------------------
c = Cv(34, 46)
c.rect(1, 43, 32, 45, 'g'); c.rect(2, 43, 31, 43, 'j')
c.rect(8, 20, 25, 42, 'g'); c.rect(8, 20, 8, 42, 'j'); c.rect(25, 20, 25, 42, 'h')
c.rect(7, 18, 26, 19, 'e'); c.rect(11, 14, 22, 17, 'e'); c.rect(14, 11, 19, 13, 'e'); c.rect(11, 14, 22, 14, 'h')
for xs in (1, 24):
    c.rect(xs, 16, xs + 8, 42, 'g'); c.rect(xs, 16, xs, 42, 'j'); c.rect(xs + 8, 16, xs + 8, 42, 'h')
    c.rect(xs - 1, 14, xs + 9, 15, 'h'); c.rect(xs, 10, xs + 8, 13, 'g'); c.rect(xs, 10, xs + 8, 10, 'j')
    c.rect(xs + 1, 6, xs + 7, 9, 'e'); c.rect(xs + 2, 3, xs + 6, 5, 'e'); c.rect(xs + 3, 1, xs + 5, 2, 'e'); c.rect(xs + 4, 0, xs + 4, 0, 'y')
    c.rect(xs + 3, 20, xs + 5, 26, 'p'); c.rect(xs + 4, 20, xs + 4, 26, 'z'); c.rect(xs + 3, 31, xs + 5, 36, 'p'); c.rect(xs + 4, 31, xs + 4, 36, 'z')
c.disc(16.5, 26, 4.5, 'h'); c.disc(16.5, 26, 3.5, 'p'); c.disc(16.5, 26, 1.6, 'y'); c.line(13, 26, 20, 26, 'z'); c.line(16, 22, 16, 30, 'z')
c.rect(13, 34, 20, 42, 'd'); c.rect(14, 35, 19, 42, 'c'); c.rect(16, 35, 17, 42, 'o'); c.rect(14, 33, 19, 33, 'g')
for y in range(28, 42, 3): c.rect(10, y, 11, y + 1, 'z'); c.rect(22, y, 23, y + 1, 'z')
c.rect(16, 6, 17, 10, 'y'); c.rect(15, 7, 18, 7, 'y')
c.rect(5, 24, 8, 24, 'h'); c.rect(25, 24, 28, 24, 'h')
put('cathedral', c)

# --- monastery: a low cloister, a bell tower and a gold cross ----------------------------------------------------------------------------------------
c = Cv(24, 24)
c.rect(1, 15, 22, 23, 'x'); c.rect(1, 15, 1, 23, 'w'); c.rect(22, 15, 22, 23, 'S')
c.rect(0, 13, 23, 15, 'b'); c.rect(2, 11, 21, 12, 'b'); c.rect(0, 15, 23, 15, 'c')
for x in range(3, 21, 4): c.rect(x, 18, x + 1, 23, 'd'); c.p(x, 17, 'd'); c.p(x + 1, 17, 'd')
c.rect(9, 3, 14, 12, 'g'); c.rect(9, 3, 9, 12, 'j'); c.rect(14, 3, 14, 12, 'h'); c.rect(8, 2, 15, 3, 'h'); c.rect(10, 0, 13, 1, 'b')
c.rect(10, 5, 13, 8, 'd'); c.rect(11, 6, 12, 7, 'y'); c.p(11, 9, 'y')
c.rect(11, 0, 12, 0, 'y')
put('monastery', c)

# --- keep: a stone castle with four corner towers, battlements, a gate and the realm's banner --------------------------------------------------------
c = Cv(32, 34)
c.rect(1, 31, 30, 33, 'h'); c.rect(1, 31, 30, 31, 'g')
c.rect(5, 14, 26, 30, 'g'); c.rect(5, 14, 5, 30, 'j'); c.rect(26, 14, 26, 30, 'h')
for y in range(16, 30, 3): c.rect(6, y, 25, y, 'h')
crenel(c, 5, 26, 14, 'g', 'j')
for xs in (0, 25):
    c.rect(xs, 8, xs + 6, 30, 'g'); c.rect(xs, 8, xs, 30, 'j'); c.rect(xs + 6, 8, xs + 6, 30, 'h')
    c.rect(xs, 8, xs + 6, 9, 'h'); crenel(c, xs, xs + 6, 7, 'g', 'j')
    c.rect(xs + 2, 13, xs + 4, 16, 'd'); c.rect(xs + 3, 14, xs + 3, 15, 'l'); c.rect(xs + 2, 21, xs + 4, 24, 'd'); c.rect(xs + 3, 22, xs + 3, 23, 'l')
c.rect(12, 20, 19, 30, 'd'); c.rect(13, 21, 18, 30, 'c'); c.rect(15, 21, 16, 30, 'o')
for y in (22, 25, 28): c.rect(13, y, 18, y, 'h')
c.rect(11, 18, 20, 19, 'h')
c.rect(15, 0, 15, 13, 'h'); c.rect(16, 0, 22, 4, 'M'); c.rect(16, 0, 22, 0, 'n'); c.rect(14, 12, 17, 14, 'g')
c.rect(9, 17, 10, 19, 'd'); c.rect(21, 17, 22, 19, 'd')
put('keep', c)

# --- colosseum: an oval arena of stone arches in tiers, with banners ------------------------------------------------------------------------------------
c = Cv(34, 22)
c.rect(1, 19, 32, 21, 'h'); c.rect(1, 19, 32, 19, 'g')
for y0, col, hi in ((4, 'x', 'w'), (10, 'x', 'w'), (15, 'S', 'x')):
    c.rect(2 + (y0 - 4) // 4, y0, 31 - (y0 - 4) // 4, y0 + 4, col); c.rect(2 + (y0 - 4) // 4, y0, 31 - (y0 - 4) // 4, y0, hi)
for x in range(4, 30, 3):
    for y0 in (5, 11):
        c.rect(x, y0 + 1, x + 1, y0 + 3, 'd')
for x in range(4, 30, 4): c.rect(x, 16, x + 1, 19, 'd'); c.p(x, 15, 'd'); c.p(x + 1, 15, 'd')
c.rect(2, 3, 31, 4, 'g'); c.rect(2, 3, 31, 3, 'j')
for x in range(3, 31, 2): c.p(x, 2, 'g')
for x in (8, 17, 26): c.rect(x, 0, x, 3, 'h'); c.rect(x + 1, 0, x + 3, 1, 'M')
put('colosseum', c)

# --- prison: a squat block with barred slits and a guard turret -------------------------------------------------------------------------------------
c = Cv(20, 22)
c.rect(1, 9, 18, 21, 'e'); c.rect(1, 9, 1, 21, 'g'); c.rect(18, 9, 18, 21, 'k')
for y in range(11, 20, 4):
    for x in (4, 9, 14): c.rect(x, y, x + 1, y + 2, 'd'); c.rect(x, y + 1, x + 1, y + 1, 'h'); c.p(x, y, 'h')
c.rect(7, 16, 12, 21, 'd'); c.rect(8, 17, 11, 21, 'h'); c.rect(9, 17, 9, 21, 'e'); c.rect(11, 17, 11, 21, 'e'); c.p(10, 19, 'y')
crenel(c, 1, 18, 9, 'e', 'g')
c.rect(13, 1, 18, 9, 'g'); c.rect(13, 1, 13, 9, 'j'); c.rect(18, 1, 18, 9, 'h'); crenel(c, 13, 18, 1, 'g', 'j'); c.rect(15, 4, 16, 6, 'd'); c.p(15, 5, 'l')
put('prison', c)

# --- lighthouse: a banded tower with a lantern; frame two throws the beam -----------------------------------------------------------------------------
def light(beam):
    c = Cv(26, 44)
    c.rect(4, 41, 21, 43, 'h'); c.rect(4, 41, 21, 41, 'g')
    for y in range(12, 41):
        w = 3 + (y - 12) // 6
        band = 'n' if ((y - 12) // 6) % 2 == 0 else 'r'
        c.rect(13 - w, y, 12 + w, y, band); c.p(13 - w, y, 'W' if band == 'n' else 'f'); c.p(12 + w, y, 'x' if band == 'n' else 'c')
    c.rect(8, 10, 17, 11, 'h'); c.rect(8, 10, 17, 10, 'g')
    c.rect(9, 5, 16, 9, 'Z'); c.rect(10, 6, 15, 8, 'y' if not beam else 'F'); c.rect(9, 5, 9, 9, 'h'); c.rect(16, 5, 16, 9, 'h'); c.rect(12, 5, 13, 9, 'h' if not beam else 'W')
    c.rect(8, 4, 17, 4, 'h'); c.rect(10, 2, 15, 3, 'r'); c.rect(12, 0, 13, 1, 'r')
    c.rect(11, 34, 14, 40, 'd'); c.rect(12, 35, 13, 40, 'c'); c.rect(11, 22, 14, 24, 'd'); c.rect(12, 23, 13, 23, 'l')
    if beam:
        for k in range(1, 6): c.rect(17 + k, 6 + (k > 3), 17 + k, 8 - (k > 3 and 0), 'F' if k % 2 else 'y'); c.rect(8 - k, 6, 8 - k, 8, 'F' if k % 2 else 'y')
    return c
put('lighthouse', light(False)); put('lighthouse_1', light(True))

# --- inn: a timber tavern with a hanging mug sign and a chimney; warm windows ---------------------------------------------------------------------
c = Cv(22, 20)
c.rect(1, 9, 20, 19, 'b'); c.rect(1, 9, 1, 19, 'u'); c.rect(20, 9, 20, 19, 'c')
for x in (6, 11, 16): c.rect(x, 9, x, 19, 'c')
c.rect(0, 5, 21, 8, 'M'); c.rect(2, 3, 19, 4, 'M'); c.rect(4, 1, 17, 2, 'm'); c.rect(0, 8, 21, 8, 'c')
c.rect(15, 0, 16, 4, 'h')
c.rect(3, 11, 5, 14, 'l'); c.rect(12, 11, 14, 14, 'l'); c.rect(17, 11, 19, 14, 'l'); c.rect(3, 12, 5, 12, 'F')
c.rect(8, 13, 10, 19, 'd'); c.rect(9, 14, 9, 19, 'c')
c.rect(0, 13, 0, 17, 'o'); c.rect(-0, 17, 2, 18, 'y')
c.line(1, 11, 1, 13, 'h'); c.rect(0, 14, 2, 16, 'y'); c.rect(0, 14, 2, 14, 'W'); c.p(3, 15, 'Y')
put('inn', c)

# --- theatre: a curved front with twin masks, a curtain door and lanterns --------------------------------------------------------------------------------
c = Cv(26, 22)
c.rect(1, 19, 24, 21, 'g'); c.rect(2, 19, 23, 19, 'j')
c.rect(2, 7, 23, 18, 'x'); c.rect(2, 7, 2, 18, 'w'); c.rect(23, 7, 23, 18, 'S')
c.rect(1, 5, 24, 6, 'M'); c.rect(3, 3, 22, 4, 'M'); c.rect(6, 1, 19, 2, 'm'); c.rect(9, 0, 16, 0, 'n')
c.disc(8, 10, 2.2, 'y'); c.p(7, 10, 'd'); c.p(9, 10, 'd'); c.line(7, 12, 9, 12, 'r')
c.disc(18, 10, 2.2, 'y'); c.p(17, 10, 'd'); c.p(19, 10, 'd'); c.line(17, 12, 19, 11, 'd'); c.line(19, 12, 19, 12, 'd')
c.rect(10, 11, 15, 18, 'r'); c.rect(11, 12, 14, 18, 'R' if False else 'c'); c.rect(12, 12, 13, 18, 'd'); c.rect(10, 11, 15, 11, 'y')
for x in (4, 21): c.rect(x, 14, x, 17, 'h'); c.p(x, 13, 'l')
put('theatre', c)

# --- granary: a round silo with a cone roof, wooden hoops and spilled grain ---------------------------------------------------------------------------
c = Cv(18, 22)
c.rect(3, 7, 14, 21, 'b'); c.rect(3, 7, 4, 21, 'u'); c.rect(13, 7, 14, 21, 'c')
for y in (10, 14, 18): c.rect(3, y, 14, y, 'c')
c.rect(2, 5, 15, 6, 'h'); c.rect(4, 3, 13, 4, 't'); c.rect(6, 1, 11, 2, 't'); c.rect(8, 0, 9, 0, 'u'); c.rect(4, 3, 13, 3, 'u')
c.rect(7, 15, 10, 21, 'd'); c.rect(8, 16, 9, 21, 'o')
c.rect(1, 20, 16, 21, 'y'); c.rect(3, 19, 14, 19, 'y'); c.p(5, 18, 'Y'); c.rect(11, 19, 13, 20, 'Y')
put('granary', c)

# --- sawmill: an open shed with a huge saw blade, a log stack and planks -------------------------------------------------------------------------------
c = Cv(24, 18)
c.rect(1, 6, 15, 17, 'b'); c.rect(1, 6, 1, 17, 'u'); c.rect(15, 6, 15, 17, 'c'); c.rect(0, 4, 16, 5, 'h'); c.rect(1, 3, 15, 3, 'g')
c.rect(3, 8, 13, 17, 'd')
c.disc(8, 12, 4, 'j'); c.disc(8, 12, 3, 'g'); c.p(8, 12, 'h')
for a in range(8):
    import math
    c.p(round(8 + 5 * math.cos(a * math.pi / 4)), round(12 + 5 * math.sin(a * math.pi / 4)), 'W')
c.rect(17, 12, 23, 17, 'b')
for k in range(3): c.disc(19 + (k % 2) * 3, 15 - k, 1.5, 'o'); c.p(19 + (k % 2) * 3, 15 - k, 'S')
c.rect(17, 10, 22, 11, 's'); c.rect(17, 10, 22, 10, 'S')
put('sawmill', c)

# --- quarry: a stepped pit of cut stone with a wooden crane and a block on a rope -------------------------------------------------------------------
c = Cv(24, 16)
c.rect(0, 12, 23, 15, 'h'); c.rect(0, 12, 23, 12, 'g')
for k, (x0, x1) in enumerate(((1, 22), (3, 20), (5, 18))):
    c.rect(x0, 8 - k * 3 + 4, x1, 11 - k * 3 + 4, 'g' if k % 2 == 0 else 'm'); c.rect(x0, 8 - k * 3 + 4, x1, 8 - k * 3 + 4, 'j')
c.rect(10, 2, 11, 13, 'o'); c.rect(10, 2, 17, 2, 'o'); c.line(10, 5, 15, 2, 'c'); c.line(16, 2, 16, 6, 'h'); c.rect(14, 6, 18, 8, 'g'); c.rect(14, 6, 18, 6, 'j')
for x, y in ((3, 10), (6, 13), (19, 12), (21, 10)): c.rect(x, y, x + 1, y + 1, 'S')
put('quarry', c)

# --- aqueduct: a run of tall stone arches carrying a channel of water ----------------------------------------------------------------------------------
c = Cv(32, 24)
c.rect(0, 2, 31, 4, 'h'); c.rect(0, 2, 31, 2, 'g'); c.rect(1, 3, 30, 3, 'a'); c.rect(1, 3, 30, 3, 'z')
for x in range(1, 30, 6): c.p(x, 3, 'W')
c.rect(0, 5, 31, 23, 'x')
for x in (0, 10, 20):
    c.rect(x, 5, x + 3, 23, 'x'); c.rect(x, 5, x, 23, 'w'); c.rect(x + 3, 5, x + 3, 23, 'S')
for x0 in (4, 14, 24):
    c.rect(x0, 11, x0 + 5, 23, 'd'); c.rect(x0 + 1, 9, x0 + 4, 10, 'd'); c.rect(x0 + 2, 8, x0 + 3, 8, 'd')
    c.rect(x0, 23, x0 + 5, 23, 'a')
c.rect(28, 5, 31, 23, 'x'); c.rect(28, 5, 28, 23, 'w')
put('aqueduct', c)

# ============================ the level-four and level-five works (Skyline.cpp): one capstone for each branch ============================

# --- fusion reactor (technology 5): a white containment sphere ringed with coils, a plasma core, cooling stacks and a mast; frame two burns brighter ----
def fusion(glow):
    c = Cv(30, 32)
    c.rect(0, 28, 29, 31, 'h'); c.rect(0, 28, 29, 28, 'g'); c.rect(2, 30, 27, 31, 'e')
    c.rect(1, 6, 4, 27, 'j'); c.rect(1, 6, 1, 27, 'W'); c.rect(4, 6, 4, 27, 'g'); c.rect(0, 4, 5, 5, 'h'); c.rect(1, 3, 4, 3, 'e')   # a cooling stack
    c.rect(25, 10, 28, 27, 'j'); c.rect(25, 10, 25, 27, 'W'); c.rect(28, 10, 28, 27, 'g'); c.rect(24, 8, 29, 9, 'h')
    for y in range(12, 27, 4): c.rect(1, y, 4, y, 'h'); c.rect(25, y + 2, 28, y + 2, 'h')
    c.disc(14.5, 17, 11, 'h'); c.disc(14.5, 17, 10, 'g'); c.disc(13.5, 15.5, 7, 'j')
    c.rect(3, 26, 26, 27, 'g')
    c.rect(3, 16, 26, 17, 'h'); c.rect(3, 16, 26, 16, 'e')                                  # the equatorial coil
    for x in range(5, 25, 4): c.rect(x, 15, x + 1, 18, 'y'); c.p(x, 15, 'F')
    c.disc(14.5, 17, 5.5, 'e'); c.disc(14.5, 17, 4.5, 'Z'); c.disc(14.5, 17, 3, 'z'); c.disc(14.5, 17, 1.6, 'W')
    if glow:
        c.disc(14.5, 17, 4.5, 'z'); c.disc(14.5, 17, 3, 'W'); c.disc(14.5, 17, 1.3, 'F')
        for x, y in ((9, 11), (20, 12), (8, 22), (21, 23), (14, 8)): c.p(x, y, 'z')
        c.p(7, 17, 'z'); c.p(22, 17, 'z')
    c.rect(14, 0, 14, 6, 'h'); c.rect(13, 0, 15, 0, 'e'); c.p(14, 0, 'r' if glow else 'f')
    c.rect(11, 6, 18, 7, 'h'); c.rect(11, 6, 18, 6, 'g')
    c.rect(11, 24, 18, 27, 'd'); c.rect(12, 25, 17, 27, 'k'); c.rect(14, 25, 15, 27, 'e')
    return c
put('fusion', fusion(False)); put('fusion_1', fusion(True))

# --- ley obelisk (sorcery 4): a tall dark monolith carved with glowing runes and a hovering shard; frame two pulses the runes -----------------------
def obelisk(glow):
    c = Cv(14, 46)
    c.rect(0, 42, 13, 45, 'e'); c.rect(0, 42, 13, 42, 'h'); c.rect(2, 40, 11, 41, 'h'); c.rect(2, 40, 11, 40, 'g')
    for y in range(12, 40):
        w = 3 + (y - 12) // 9
        c.rect(7 - w, y, 6 + w, y, 'e'); c.p(7 - w, y, 'h'); c.p(6 + w, y, 'd')
    c.rect(4, 8, 9, 11, 'e'); c.rect(5, 6, 8, 7, 'h'); c.rect(6, 5, 7, 5, 'h')
    run = 'W' if glow else 'z'
    for y, x in ((14, 6), (19, 7), (24, 6), (29, 7), (34, 6)):
        c.p(x, y, run); c.p(x + 1 if x == 6 else x - 1, y + 1, run); c.p(x, y + 2, 'Z' if not glow else 'z')
    if glow: c.line(7, 12, 7, 38, 'z')
    c.p(7, 3, 'p'); c.rect(6, 1, 7, 2, 'z' if not glow else 'W'); c.p(7, 0, 'W'); c.p(5, 2, 'p'); c.p(8, 2, 'p')
    if glow:
        c.p(3, 1, 'z'); c.p(10, 3, 'z'); c.p(4, 5, 'p'); c.p(9, 0, 'p')
    return c
put('leyobelisk', obelisk(False)); put('leyobelisk_1', obelisk(True))

# --- astral gate (sorcery 5): a great stone ring on two plinths holding a swirling violet portal; frame two spins the stars -------------------------
def gate(glow):
    c = Cv(32, 36)
    c.rect(2, 30, 29, 35, 'e'); c.rect(2, 30, 29, 30, 'h'); c.rect(4, 33, 27, 35, 'd')
    c.rect(0, 22, 6, 33, 'g'); c.rect(0, 22, 0, 33, 'j'); c.rect(6, 22, 6, 33, 'h'); c.rect(25, 22, 31, 33, 'g'); c.rect(25, 22, 25, 33, 'j'); c.rect(31, 22, 31, 33, 'h')
    c.rect(1, 20, 5, 21, 'h'); c.rect(26, 20, 30, 21, 'h')
    c.disc(15.5, 15, 15, 'h'); c.disc(15.5, 15, 14, 'g'); c.disc(14.5, 14, 11, 'j')
    c.disc(15.5, 15, 10, 'e'); c.disc(15.5, 15, 9, 'P'); c.disc(15.5, 15, 6.5, 'p'); c.disc(15.5, 15, 4, 'z'); c.disc(15.5, 15, 2, 'W')
    for a in range(0, 360, 45):
        import math
        r = 12.5; x = round(15.5 + r * math.cos(math.radians(a))); y = round(15 + r * math.sin(math.radians(a)))
        c.p(x, y, 'y'); c.p(x + 1, y, 'F')
    for k, (x, y) in enumerate(((9, 9), (21, 10), (8, 19), (22, 20), (15, 6), (15, 24))):
        if glow: x, y = 31 - x, y
        c.p(x, y, 'W' if (k + glow) % 2 else 'z')
    if glow: c.disc(15.5, 15, 3, 'W'); c.disc(15.5, 15, 1.2, 'F')
    c.rect(10, 28, 21, 31, 'e'); c.rect(11, 29, 20, 31, 'd')
    return c
put('astralgate', gate(False)); put('astralgate_1', gate(True))

# --- mothership dock (alien 5): a steel landing deck under a hovering saucer; frame two drops the tractor beam ---------------------------------------
def mother(beam):
    c = Cv(38, 36)
    c.rect(2, 30, 35, 35, 'h'); c.rect(2, 30, 35, 30, 'g'); c.rect(4, 33, 33, 35, 'e'); c.rect(15, 31, 22, 32, 'z' if beam else 'Z')
    for x in (3, 33): c.rect(x, 12, x + 1, 29, 'g'); c.rect(x, 12, x, 29, 'j'); c.rect(x - 1, 10, x + 2, 11, 'h'); c.p(x, 8, 'r'); c.rect(x, 9, x, 9, 'h')
    if beam:
        for y in range(15, 30):
            w = 3 + (y - 15) // 3
            c.rect(18 - w // 2, y, 18 + w // 2 + 1, y, 'z' if y % 2 else 'i')
        c.rect(14, 29, 23, 29, 'W')
    c.rect(11, 8, 26, 9, 'h'); c.rect(8, 10, 29, 12, 'g'); c.rect(8, 10, 29, 10, 'j'); c.rect(6, 12, 31, 14, 'h'); c.rect(8, 15, 29, 15, 'e')
    c.rect(13, 3, 24, 7, 'Z'); c.rect(14, 2, 23, 3, 'z'); c.rect(15, 3, 16, 5, 'W'); c.rect(13, 6, 24, 7, 'Z')
    c.rect(11, 8, 26, 8, 'j')
    for x in range(9, 30, 4): c.p(x, 13, 'F' if (x // 4 + beam) % 2 else 'y')
    c.rect(18, 15, 19, 15, 'z' if beam else 'e')
    return c
put('mothership', mother(False)); put('mothership_1', mother(True))

# --- seed vault (farming 5): a bunker dug into a green mound, a dark steel door, a glowing sprout window and a sign of grain ------------------------
c = Cv(26, 20)
c.disc(13, 19, 12.5, 'V'); c.disc(13, 19, 11.5, 'v'); c.rect(0, 19, 25, 19, 'V')
c.rect(4, 8, 21, 19, 'g'); c.rect(4, 8, 4, 19, 'j'); c.rect(21, 8, 21, 19, 'h'); c.rect(3, 7, 22, 8, 'h'); c.rect(3, 7, 22, 7, 'j')
c.rect(9, 11, 16, 19, 'd'); c.rect(10, 12, 15, 19, 'e'); c.rect(12, 12, 13, 19, 'h'); c.rect(11, 15, 14, 15, 'y')
c.rect(5, 10, 7, 12, 'Z'); c.rect(5, 10, 7, 10, 'z'); c.p(6, 11, 'W'); c.rect(18, 10, 20, 12, 'Z'); c.p(19, 11, 'W')
for x in (5, 8, 11, 14, 17, 20): c.p(x, 6, 'v'); c.p(x + 1, 5, 'V')
c.rect(12, 3, 13, 6, 'y'); c.rect(11, 2, 14, 3, 'F'); c.p(12, 1, 'y'); c.p(13, 1, 'y')
put('seedvault', c)

# --- palace (village tier 4): twin domed towers around a golden dome, a columned front and wide steps, realm pennants flying ---------------------------
c = Cv(44, 44)
c.rect(0, 41, 43, 43, 'g'); c.rect(2, 39, 41, 40, 'j'); c.rect(5, 37, 38, 38, 'g')
c.rect(12, 20, 31, 36, 's'); c.rect(12, 20, 12, 36, 'w'); c.rect(31, 20, 31, 36, 'S')
for xs in (1, 33):
    c.rect(xs, 14, xs + 9, 36, 's'); c.rect(xs, 14, xs, 36, 'w'); c.rect(xs + 9, 14, xs + 9, 36, 'S')
    c.rect(xs - 1, 12, xs + 10, 13, 'S'); c.rect(xs + 1, 8, xs + 8, 11, 'y'); c.rect(xs + 2, 5, xs + 7, 7, 'y'); c.rect(xs + 3, 3, xs + 6, 4, 'F'); c.rect(xs + 4, 1, xs + 5, 2, 'Y')
    c.rect(xs + 4, 0, xs + 4, 0, 'M'); c.rect(xs + 5, 0, xs + 7, 0, 'M')
    for y in (18, 25, 31): c.rect(xs + 3, y, xs + 6, y + 3, 'p'); c.rect(xs + 4, y, xs + 5, y + 1, 'z')
c.rect(11, 18, 32, 19, 'S'); c.rect(14, 15, 29, 17, 'S'); c.rect(16, 13, 27, 14, 'S')
c.disc(21.5, 12, 7, 'Y'); c.disc(21.5, 12, 6, 'y'); c.disc(20, 10.5, 3.5, 'F'); c.rect(14, 12, 29, 20, 's'); c.rect(14, 12, 14, 20, 'w')
c.rect(21, 0, 22, 5, 'Y'); c.rect(20, 1, 23, 1, 'y'); c.rect(22, 0, 26, 2, 'M'); c.rect(22, 0, 26, 0, 'n')
for x in range(13, 31, 3): c.rect(x, 22, x + 1, 36, 'j'); c.rect(x, 22, x, 36, 'W'); c.rect(x, 21, x + 1, 21, 'S')
c.rect(19, 28, 24, 36, 'd'); c.rect(20, 29, 23, 36, 'c'); c.rect(21, 29, 22, 36, 'o'); c.rect(18, 27, 25, 27, 'y')
for x in (14, 28): c.rect(x, 25, x + 1, 27, 'z')
c.rect(0, 41, 43, 41, 'h')
put('palace', c)

# --- scaffolds: the site of a building going up, three stages (poles and a foundation, a frame with the first walls, nearly done); small and tall --------
def scaffold(h, stage):
    c = Cv(20, h)
    c.rect(1, h - 2, 18, h - 1, 'x'); c.rect(1, h - 2, 18, h - 2, 's')            # a trodden foundation
    top = h - 6 - stage * ((h - 10) // 2)
    for x in (2, 17):                                                                 # poles
        c.rect(x, top, x, h - 3, 'o'); c.rect(x + 1, top, x + 1, h - 3, 'c')
    for y in range(h - 5, top, -4 if h < 20 else -6):                                 # cross beams
        c.rect(2, y, 18, y, 'b'); c.p(9, y - 1, 'c')
    c.line(2, h - 3, 17, top + 1, 'c')
    if stage >= 1:                                                                    # first wall boards
        c.rect(4, h - 9 if h < 20 else h - 14, 15, h - 3, 'w'); c.rect(4, h - 9 if h < 20 else h - 14, 15, h - 9 if h < 20 else h - 14, 'x')
    if stage >= 2:                                                                    # nearly finished: walls up, a banner of the realm on the top beam
        c.rect(4, top + 2, 15, h - 3, 'w'); c.rect(4, top + 2, 15, top + 2, 'x'); c.rect(8, h - 8, 11, h - 3, 'd')
        c.rect(9, top - 3, 9, top, 'k'); c.rect(10, top - 3, 13, top - 2, 'M')
    c.rect(15, h - 4, 17, h - 3, 'u'); c.p(16, h - 5, 'u')                            # a stack of planks
    return c
for st in range(3):
    put('scaffold_s_%d' % st, scaffold(16, st)); put('scaffold_t_%d' % st, scaffold(36, st))

# --- house tiers: a cloth tent for a young village, a two-storey townhouse (stone below, timber above) for a city; the village's own house is the middle step ----
c = Cv(16, 15)
c.line(1, 13, 8, 2, 'M'); c.line(14, 13, 8, 2, 'M')
for y in range(3, 14):
    half = round((y - 2) * 0.55)
    for x in range(8 - half, 8 + half + 1): c.p(x, y, 'M' if x < 8 else 'm')
for y in (5, 8, 11):
    for x in range(8 - round((y - 2) * 0.55), 8 + round((y - 2) * 0.55) + 1):
        if (x + y) % 4 == 0: c.p(x, y, 'n')
c.rect(6, 8, 9, 13, 'd'); c.line(6, 8, 7, 13, 'k'); c.rect(7, 9, 8, 13, 'c')
c.rect(8, 0, 8, 2, 'o'); c.rect(9, 0, 11, 1, 'r'); c.rect(0, 13, 15, 14, 's'); c.rect(0, 13, 15, 13, 'S')
put('tent', c)

TOWN_PAL = {'human': dict(x=(214, 184, 140), w=(236, 218, 180)), 'mossborn': dict(x=(150, 170, 110), w=(190, 205, 150)), 'cinderfolk': dict(x=(170, 110, 96), w=(210, 150, 130)),
            'deepwright': dict(x=(120, 134, 160), w=(170, 184, 206)), 'dawnkin': dict(x=(236, 210, 130), w=(252, 236, 180)), 'tidecaller': dict(x=(130, 170, 190), w=(180, 214, 226)),
            'frostborn': dict(x=(190, 210, 226), w=(232, 242, 250)), 'sandstrider': dict(x=(220, 186, 120), w=(244, 220, 160)),
            'elf': dict(x=(170, 200, 140), w=(222, 238, 196)), 'dwarf': dict(x=(160, 128, 100), w=(196, 168, 140)), 'orc': dict(x=(110, 128, 84), w=(150, 168, 112)), 'magi': dict(x=(170, 146, 214), w=(210, 190, 240)),
            'pondkin': dict(x=(110, 160, 110), w=(170, 206, 160)), 'whiskerkin': dict(x=(200, 160, 110), w=(236, 212, 170)), 'plumefolk': dict(x=(214, 190, 140), w=(246, 236, 206))}
for nm, pal in TOWN_PAL.items():
    c = Cv(16, 26)
    c.rect(1, 15, 14, 25, 'g'); c.rect(1, 15, 1, 25, 'j'); c.rect(14, 15, 14, 25, 'h')               # stone ground floor
    for y in (18, 21, 24): c.rect(2, y, 13, y, 'h')
    c.rect(1, 8, 14, 15, 'x'); c.rect(1, 8, 1, 15, 'w'); c.rect(14, 8, 14, 15, 'b')                  # timbered upper floor
    for x in (4, 8, 11): c.rect(x, 8, x, 15, 'c')
    c.rect(0, 14, 15, 15, 'o')                                                                       # the jetty between the floors
    c.rect(0, 5, 15, 8, 'M'); c.rect(2, 3, 13, 4, 'M'); c.rect(4, 1, 11, 2, 'm'); c.rect(0, 8, 15, 8, 'm')
    c.rect(11, 0, 12, 3, 'h')                                                                        # chimney
    c.rect(2, 10, 3, 12, 'l'); c.rect(9, 10, 10, 12, 'l'); c.rect(12, 10, 13, 12, 'z') if False else None
    c.rect(2, 17, 3, 19, 'l'); c.rect(11, 17, 12, 19, 'l')
    c.rect(6, 19, 9, 25, 'd'); c.rect(7, 20, 8, 25, 'b'); c.p(8, 22, 'y')
    put('townhouse_' + nm, c, **pal)

# --- a style per people: the same buildings in each people's own stone and timber (b_sky_<name>__<people>; the animated frame adds _1 after the people) ------
from pixel_buildings import WALLS
STONE = {  # g, j, h (light and shadow stone) and e (slate glass frames) where the house palette says nothing
    'mossborn': dict(g=(150, 164, 130), j=(190, 204, 168), h=(100, 116, 90), e=(78, 94, 74)),
    'frostborn': dict(g=(170, 192, 212), j=(214, 232, 246), h=(120, 146, 172), e=(92, 116, 142)),
    'sandstrider': dict(g=(200, 176, 134), j=(232, 212, 170), h=(150, 124, 90), e=(116, 94, 70)),
    'elf': dict(g=(190, 206, 186), j=(228, 240, 222), h=(130, 150, 126), e=(96, 118, 100)),
    'dwarf': dict(g=(150, 134, 120), j=(186, 168, 150), h=(100, 88, 78), e=(72, 62, 56)),
    'orc': dict(g=(116, 120, 100), j=(150, 156, 126), h=(76, 80, 66), e=(54, 58, 48)),
    'pondkin': dict(g=(140, 170, 140), j=(180, 206, 176), h=(96, 124, 98), e=(70, 98, 76)),
    'whiskerkin': dict(g=(190, 164, 130), j=(222, 200, 166), h=(140, 114, 86), e=(104, 82, 60)),
    'plumefolk': dict(g=(206, 196, 170), j=(236, 228, 206), h=(160, 148, 122), e=(120, 108, 86)),
    'magi': dict(g=(176, 166, 208), j=(216, 208, 240), h=(120, 108, 160), e=(86, 74, 124)),
}
def people_styles():
    out = {}
    for p, w in WALLS.items():
        if p == 'human': continue
        st = dict(w)
        for k, v in STONE.get(p, {}).items(): st.setdefault(k, v)
        st.setdefault('e', st.get('h', (86, 88, 100)))
        out[p] = st
    return out
PLAIN = ('scaffold', 'tent', 'townhouse')

def register(ART, PAL):
    styles = people_styles()
    names = list(BUILDINGS)
    for n in list(BUILDINGS):
        base = n[len('b_sky_'):]
        if base.startswith(PLAIN): continue
        stem, frame = (base[:-2], '_1') if base.endswith('_1') else (base, '')
        for p, st in styles.items():
            vn = 'b_sky_%s__%s%s' % (stem, p, frame)
            SKY[vn] = SKY[n]; SPAL[vn] = dict(SPAL[n], **st)
            names.append(vn)
    ART.update(SKY); PAL.update(SPAL)
    return names
