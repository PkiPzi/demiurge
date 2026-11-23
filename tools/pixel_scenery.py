# Hand-built pixel art for the scenery and the big weather: trees (conifer, broadleaf in three seasons, glowwood, dead wood), cacti, toadstools, mountain
# peaks, cloud puffs, tornado funnels and tsunami crests. Everything is a small flat-toned sprite (b_scn_*, b_puff_*, b_tornado_*, b_wave_*) that the game
# draws with a whole-pixel scale; the old smooth vector atlas for trees and peaks is gone. Four variants of each tree and peak come from a seeded
# random hand (heights, tier widths, lumps) so a forest does not repeat itself. The tint layer is the exporter's M/m/n letters, not used here: weather
# sprites are drawn in grey tones and the game multiplies them by the cloud's colour.
import math, random
from pixel_buildings import BP
from pixel_world import Cv

SCN = {}
SPAL = {}
BUILDINGS = []

def put(name, cv, **extra):
    SCN[name] = cv.art(); SPAL[name] = dict(BP, **extra); BUILDINGS.append(name)

def jag(rng, n, amp):  # a list of n small random offsets
    return [rng.randint(-amp, amp) for _ in range(n)]

# --- conifer: stacked wedges of needles, light on the left and dark on the right, a short trunk ---------------------------------------------------
def conifer(var, snowy):
    rng = random.Random(100 + var)
    w, h = 18, 28 + (var % 2) * 2
    c = Cv(w, h)
    cx = w // 2
    c.rect(cx - 1, h - 5, cx, h - 1, 'b'); c.rect(cx, h - 5, cx, h - 1, 'c')
    tiers = 4 + (var // 2)
    top = 1
    for t in range(tiers):
        y0 = top + t * (h - 8 - top) // tiers
        y1 = y0 + (h - 5 - top) // tiers + 3
        wmax = 2 + t * (7 - tiers // 2) // max(1, tiers - 1) + rng.randint(0, 1)
        for y in range(y0, min(y1, h - 5)):
            half = round(1 + (y - y0) * wmax / max(1, y1 - y0))
            for x in range(cx - half, cx + half + 1):
                lit = x < cx
                col = 'v' if lit else 'V'
                if x == cx - half and (y + t) % 2 == 0: col = 'V' if lit else 'k' if False else col
                c.p(x, y, col)
            if (y - y0) % 3 == 1: c.p(cx - half, y, 'V')
        if snowy:
            for x in range(cx - wmax, cx + wmax + 1):
                if rng.random() < 0.7: c.p(x, y0 + (abs(x - cx) * 2) // max(2, wmax), 'W')
            c.p(cx, y0, 'W'); c.p(cx - 1, y0 + 1, 'i')
    if snowy: c.p(cx, top, 'W')
    for _ in range(4): c.p(cx - rng.randint(1, 4), rng.randint(top + 3, h - 7), 'F' if False else 'v')
    return c
for v in range(4):
    put('b_scn_conifer_0_%d' % v, conifer(v, False)); put('b_scn_conifer_1_%d' % v, conifer(v, True))

# --- broadleaf: a lumpy crown of overlapping discs in three tones on a forked trunk -----------------------------------------------------------------
def broad(var, pal):
    rng = random.Random(200 + var * 7 + pal)
    w, h = 22, 28
    c = Cv(w, h)
    cx = w // 2
    c.rect(cx - 1, h - 11, cx, h - 1, 'b'); c.rect(cx, h - 11, cx, h - 1, 'c'); c.p(cx - 2, h - 1, 'b'); c.p(cx + 1, h - 1, 'c')
    c.line(cx, h - 9, cx - 4, h - 14, 'b'); c.line(cx, h - 8, cx + 4, h - 13, 'c')
    if pal == 2:  # bare winter branches, frosted
        for dx, dy in ((-6, -11), (-3, -15), (0, -18), (3, -15), (6, -11), (-8, -7), (8, -7)):
            c.line(cx + (dx // 3), h - 12, cx + dx, h - 12 + dy + 4, 'o'); c.line(cx + (dx // 2), h - 14, cx + dx + (1 if dx > 0 else -1), h - 14 + dy // 2, 'b')
        for _ in range(22): c.p(cx + rng.randint(-8, 8), rng.randint(2, h - 11), 'W')
        return c
    blobs = [(cx, 9, 6), (cx - 5, 12, 5), (cx + 5, 12, 5), (cx - 2, 6, 4 + var % 2), (cx + 3, 7, 4), (cx, 14, 4)]
    for (bx, by, r) in blobs: c.disc(bx + rng.randint(-1, 1), by + rng.randint(-1, 1), r, 'b')
    for (bx, by, r) in blobs: c.disc(bx - 1, by - 1, r - 1.4, 'a')        # lit from the upper left
    for (bx, by, r) in blobs:                                               # shade low and on the right
        for y in range(by, by + r + 2):
            for x in range(bx, bx + r + 2):
                if 0 <= x < w and 0 <= y < h and c.g[y][x] == 'b' and (x - bx) + (y - by) > r * 0.9: c.p(x, y, 'c')
    for _ in range(14):
        x, y = rng.randint(cx - 8, cx + 8), rng.randint(3, 17)
        if c.g[y][x] == 'a': c.p(x, y, 'd')
    return c
BROAD_PAL = {0: dict(a=(118, 182, 74), b=(74, 140, 60), c=(46, 100, 50), d=(160, 212, 98)),
             1: dict(a=(240, 168, 58), b=(206, 108, 44), c=(150, 66, 40), d=(255, 210, 100)),
             2: dict(a=(170, 150, 120), b=(120, 100, 80), c=(80, 66, 56), d=(240, 244, 250))}
for v in range(4):
    for p in range(3): put('b_scn_broad_%d_%d' % (p, v), broad(v, p), **BROAD_PAL[p])

# --- glowwood: twisted, dark-barked trees under layered crowns that shine from the rim, hung with glowing fruit and vines (teal and violet) -----------
def glow(var, teal):
    rng = random.Random(300 + var + (50 if teal else 0))
    w, h = 24, 32
    c = Cv(w, h)
    cx = w // 2
    # twisted trunk with two root flares and a fork
    for y in range(h - 15, h):
        x = cx + round(math.sin(y * 0.45 + var) * 1.1)
        c.rect(x - 1, y, x + 1, y, 'o' if (y + var) % 4 else 'c'); c.p(x - 1, y, 'p'); c.p(x + 1, y, 'k')
    c.line(cx - 1, h - 3, cx - 5, h - 1, 'c'); c.line(cx + 1, h - 3, cx + 5, h - 1, 'c')
    c.line(cx, h - 14, cx - 6, h - 19, 'o'); c.line(cx, h - 14, cx + 6, h - 20, 'c')
    # three layers of foliage, widest at the bottom
    layers = [(cx, 6, 5), (cx - 3, 11, 6), (cx + 4, 12, 6), (cx, 16, 7), (cx - 7, 17, 4), (cx + 8, 18, 4)]
    for (bx, by, r) in layers: c.disc(bx + rng.randint(-1, 1), by + rng.randint(-1, 1), r, 'c')
    for (bx, by, r) in layers: c.disc(bx, by - 1, r - 1.2, 'b')
    for (bx, by, r) in layers: c.disc(bx - 1, by - 2, r - 2.6, 'a')
    # luminous rim and drifting lights
    for y in range(h):
        for x in range(w):
            if c.g[y][x] == 'a' and (x + y * 2 + var) % 7 == 0: c.p(x, y, 'd')
    for _ in range(5):
        x, y = rng.randint(4, w - 5), rng.randint(14, 24)
        if c.g[y][x] in 'cb': c.p(x, y, 'F'); c.p(x, y + 1, 'y')
    for x in (cx - 6, cx - 2, cx + 3, cx + 7):  # hanging vines under the lower crown
        for k in range(rng.randint(2, 5)): c.p(x, 22 + k, 'b' if k % 2 == 0 else 'c')
    return c
for v in range(4):
    put('b_scn_glow_pink_0_%d' % v, glow(v, False), a=(236, 170, 255), b=(150, 84, 210), c=(70, 38, 130), d=(255, 232, 255), o=(76, 52, 92), p=(120, 90, 150))
    put('b_scn_glow_teal_0_%d' % v, glow(v, True), a=(130, 250, 226), b=(44, 156, 170), c=(24, 74, 112), d=(236, 255, 250), o=(46, 62, 92), p=(88, 120, 150))

# --- dead wood: a twisted bare trunk with grasping branches ----------------------------------------------------------------------------------------
def dead(var):
    rng = random.Random(400 + var)
    c = Cv(18, 26)
    cx = 9
    for y in range(12, 25):
        x = cx + round(math.sin(y * 0.5 + var) * 1.2)
        c.rect(x - 1, y, x, y, 'c'); c.p(x - 1, y, 'o'); c.p(x, y, 'k')
    for k, (dx, dy) in enumerate(((-6, -9), (5, -11), (-4, -15), (7, -6), (2, -17))):
        y0 = 22 - (k * 2) % 8
        c.line(cx, y0, cx + dx, y0 + dy, 'c'); c.line(cx + 1, y0, cx + dx + 1, y0 + dy, 'o')
    for _ in range(3): c.p(rng.randint(3, 14), rng.randint(3, 20), 'h')
    return c
for v in range(4): put('b_scn_dead_0_%d' % v, dead(v))

# --- cactus: a ribbed green column with up-turned arms and pale spines -----------------------------------------------------------------------------------
def cactus(var):
    rng = random.Random(500 + var)
    c = Cv(14, 20)
    c.rect(5, 3, 8, 19, 'v'); c.rect(5, 3, 5, 19, 'a') if False else None; c.rect(8, 3, 8, 19, 'V'); c.rect(5, 2, 8, 2, 'V'); c.rect(6, 1, 7, 1, 'v')
    arms = ((-1, 6, 1), (1, 9, 1)) if var % 2 == 0 else ((-1, 10, 1), (1, 5, 1))
    for side, y, _ in arms:
        xa = 5 if side < 0 else 9
        c.rect(xa + side * 3 if side < 0 else xa, y + 2, xa + (-1 if side < 0 else 3), y + 3, 'v')
        ax = xa - 3 if side < 0 else xa + 3
        c.rect(ax, y - 2, ax + 1, y + 3, 'v'); c.p(ax + 1, y - 2, 'V'); c.p(ax + 1, y + 1, 'V')
    for _ in range(9): c.p(rng.randint(5, 8), rng.randint(3, 18), 'F' if rng.random() < 0.3 else 'W')
    c.p(7, 0, 'r') if var % 2 else None
    return c
for v in range(4): put('b_scn_cactus_0_%d' % v, cactus(v))

# --- mountain peaks: a ragged ridge with a lower shoulder, lit from the left; grey, snow and capped palettes ---------------------------------------------
def peak(var, pal):
    rng = random.Random(600 + var * 3 + pal)
    w, h = 32, 28
    c = Cv(w, h)
    a1 = 12 + rng.randint(-2, 3); a2 = a1 + 9 + rng.randint(0, 3)
    top = []
    for x in range(w):
        t1 = 2 + abs(x - a1) * 1.55
        t2 = 9 + abs(x - a2) * 1.7 + rng.random()
        top.append(int(min(t1, t2) + rng.randint(0, 1)))
    for x in range(w):
        for y in range(top[x], h):
            if top[x] >= h - 1: continue
            ridge = a1 + (y - 2) // 7 if x < a2 - 2 else a2 + (y - 9) // 7
            c.p(x, y, 'j' if x < ridge else 'h' if x > ridge + 2 else 'g')
    for _ in range(26):  # rocky cracks and ledges
        x, y = rng.randint(2, w - 3), rng.randint(6, h - 2)
        if c.g[y][x] in 'jgh': c.rect(x, y, x + rng.randint(0, 2), y, 'e' if c.g[y][x] != 'j' else 'g')
    c.rect(1, h - 1, w - 2, h - 1, 'h')
    if pal >= 1:  # snow: all of it, or only a cap
        for y in range(2, h):
            for x in range(w):
                if c.g[y][x] in 'jgh' and (pal == 1 or y < 9 + (x * 5 + var) % 4 - (3 if x > a2 - 3 else 0)):
                    c.p(x, y, 'W' if c.g[y][x] == 'j' else 'i' if c.g[y][x] == 'g' else 'z' if False else 'i')
        for x in range(w):
            for y in range(2, h - 1):
                if c.g[y][x] == 'i' and x > a1 + 4 and (x + y) % 3 == 0: c.p(x, y, 'a')
    return c
for v in range(4):
    for p in range(3): put('b_scn_peak_%d_%d' % (p, v), peak(v, p))

# --- giant toadstool: a pale stem and a spotted cap (red, and blue-violet) --------------------------------------------------------------------------------
def shroom(var, pal):
    rng = random.Random(700 + var + pal * 10)
    c = Cv(18, 22)
    c.rect(7, 11, 10, 21, 'j'); c.rect(7, 11, 7, 21, 'W'); c.rect(10, 11, 10, 21, 'x'); c.rect(6, 20, 11, 21, 'x')
    c.rect(5, 11, 12, 11, 'c')
    for y in range(2, 12):
        half = round(math.sqrt(max(0, 1 - ((y - 11) / 9.0) ** 2)) * 8)
        for x in range(9 - half, 9 + half + 1): c.p(x, y, 'a' if x < 9 else 'b')
    for x in range(1, 17): c.p(x, 11, 'c')
    for (x, y) in ((6, 5), (11, 4), (9, 8), (4, 9), (13, 8)): c.p(x + rng.randint(-1, 1), y, 'W'); c.p(x + 1, y, 'W') if rng.random() < 0.5 else None
    return c
for v in range(4):
    put('b_scn_shroom_0_%d' % v, shroom(v, 0), a=(238, 98, 92), b=(180, 56, 70), c=(120, 38, 56))
    put('b_scn_shroom_1_%d' % v, shroom(v, 1), a=(140, 150, 250), b=(96, 100, 200), c=(60, 64, 140))

# --- cloud puffs: no outline (stacked puffs must melt into one mass); three styles each in two shapes: 0-1 smooth (one broad swell), 2-3 lumpy, 4-5 fluffy
# (many small lumps with a ragged top). White crown, grey belly; the game tints them by the cloud's own colour. ----------------------------------------
def puff(var):
    rng = random.Random(800 + var)
    c = Cv(32, 18)
    style = var // 2
    if style == 0:    # smooth: one long swell, flat belly
        discs = [(9, 11, 6), (16, 9, 8), (23, 11, 6)] if var % 2 == 0 else [(10, 11, 5), (17, 10, 7), (24, 12, 5)]
    elif style == 1:  # lumpy
        discs = [(6, 12, 4), (11, 9, 5), (17, 7, 6), (23, 10, 5), (27, 12, 3), (15, 12, 5)] if var % 2 == 0 else [(7, 11, 4), (13, 8, 5), (19, 8, 5), (25, 11, 4), (16, 12, 5)]
    else:             # fluffy: lots of little lumps
        discs = [(4, 12, 3), (8, 9, 3), (12, 7, 4), (17, 6, 4), (22, 8, 4), (26, 10, 3), (29, 12, 2), (10, 13, 4), (18, 12, 5), (24, 13, 3)] if var % 2 == 0 else \
                [(5, 12, 3), (9, 10, 4), (14, 7, 3), (19, 7, 4), (24, 9, 4), (28, 12, 3), (12, 13, 4), (21, 13, 4), (16, 10, 4)]
    for x, y, r in discs: c.disc(x + rng.randint(-1, 1), y, r, 'j')
    for x, y, r in discs: c.disc(x, y - 1, max(1, r - 1.2), 'j')
    for x, y, r in discs: c.disc(x - 1, y - 2, max(1, r - 2.2), 'W')
    for y in range(18):   # a soft grey belly instead of a dark outline
        for x in range(32):
            if c.g[y][x] != '.' and (y == 17 or c.g[y + 1][x] == '.'): c.p(x, y, 'g')
            elif c.g[y][x] == 'j' and y >= 14 and (x + y) % 2 == 0: c.p(x, y, 'g')
    if style == 0: c.rect(2, 15, 29, 15, '.') if False else None
    return c
for v in range(6): put('b_puff_%d' % v, puff(v))

# --- tornado: a funnel of stacked, offset arcs of grey cloud; four frames spin -------------------------------------------------------------------------
def tornado(frame):
    c = Cv(24, 40)
    for y in range(0, 38, 3):
        t = y / 37.0
        half = round(11 - 9 * t)
        off = round(math.sin(y * 0.55 + frame * 1.6) * (3 - 2 * t))
        c.rect(12 + off - half, y, 12 + off + half, y + 1, 'W' if (y // 3 + frame) % 2 else 'j')
        c.rect(12 + off - half, y + 1, 12 + off + half, y + 2, 'g')
        c.p(12 + off - half, y, 'W'); c.p(12 + off + half, y + 1, 'h')
    c.rect(10, 37, 13, 39, 'h')
    for dx, dy in ((2, 14), (21, 22), (6, 30), (19, 6)): c.p((dx + frame * 3) % 24, dy, 'b')
    return c
for f in range(4): put('b_tornado_%d' % f, tornado(f))

# --- tsunami crest: a curling blue wave with a foam lip; three frames ----------------------------------------------------------------------------------------
def wave(frame):
    c = Cv(20, 10)
    for x in range(20):
        top = 2 + round(1.6 * math.sin(x * 0.55 + frame * 2.1)) + (1 if x > 14 else 0)
        for y in range(top, min(10, top + 5)): c.p(x, y, 'a' if y < top + 3 else 'Z')
        c.p(x, top, 'W'); c.p(x, top - 1, 'W') if x % 3 == frame % 3 else None
        c.p(x, top + 1, 'z')
    for x in (3, 9, 15): c.p((x + frame * 2) % 20, 5, 'W')
    return c
for f in range(3): put('b_wave_%d' % f, wave(f))

def register(ART, PAL):
    ART.update(SCN); PAL.update(SPAL)
    return BUILDINGS
