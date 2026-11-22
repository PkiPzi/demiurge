# Pixel art for the world and civilisation features: tool icons (i_*), city walls, gates, the infirmary, hearts and captains' pennants.
# Written with a tiny canvas (disc, line, rect, plot) so each picture is drawn deliberately, then turned into the same letter grids the other
# sprites use. pixel_art.py imports this file; icons go through pixel_icons.icon(name, art), buildings through register().
from pixel_buildings import BP
import pixel_icons

BUILDINGS = []
WART = {}
WPAL = {}

class Cv:
    def __init__(s, w=16, h=16): s.w, s.h, s.g = w, h, [['.'] * w for _ in range(h)]
    def p(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h: s.g[y][x] = c
    def rect(s, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): s.p(x, y, c)
    def disc(s, cx, cy, r, c):
        for y in range(int(cy - r) - 1, int(cy + r) + 2):
            for x in range(int(cx - r) - 1, int(cx + r) + 2):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r + 0.3: s.p(x, y, c)
    def line(s, x0, y0, x1, y1, c):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1): s.p(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)
    def art(s): return '\n'.join(''.join(r) for r in s.g).rstrip('.\n') + '\n'

def icon(name, cv): pixel_icons.icon(name, cv.art())

# --- weather and heat -------------------------------------------------------------------------------------------------------------------------
c = Cv(); c.disc(8, 8, 4, 'y'); c.disc(9, 9, 2, 'Y')
for a, b in ((8, 1), (8, 14), (1, 8), (14, 8), (3, 3), (12, 3), (3, 12), (12, 12)): c.p(a, b, 'f'); c.p(a + (1 if a < 8 else -1 if a > 8 else 0), b + (1 if b < 8 else -1 if b > 8 else 0), 'F')
c.p(7, 7, 'F'); icon('heat', c)

c = Cv()
for dx, dy in ((0, 1), (1, 0), (1, 1), (1, -1)): c.line(8 - 6 * dx, 8 - 6 * dy, 8 + 6 * dx, 8 + 6 * dy, 'W')
for x, y in ((8, 2), (8, 14), (2, 8), (14, 8)): c.p(x, y, 'i')
c.disc(8, 8, 1, 'z'); icon('cold', c)

c = Cv(); c.disc(8, 13, 4, 'y'); c.rect(0, 14, 15, 15, 'o')
for k, col in ((0, 'f'), (1, 'r'), (2, 'f')):
    for x in range(16): c.p(x, 3 + k * 3 + (1 if (x // 2 + k) % 2 else 0), col)
icon('heat_wave', c)

c = Cv(); c.disc(5, 5, 3, 'j'); c.disc(9, 4, 3, 'W'); c.disc(12, 6, 2, 'j'); c.rect(3, 5, 13, 7, 'W')
for x, h in ((4, 5), (6, 7), (8, 4), (10, 6), (12, 4)): c.line(x, 8, x, 8 + h, 'i'); c.p(x, 8 + h, 'z')
icon('cold_snap', c)

c = Cv(); c.disc(5, 5, 3, 'h'); c.disc(10, 4, 4, 'g'); c.disc(13, 7, 2, 'h'); c.rect(2, 5, 14, 8, 'g'); c.rect(2, 8, 14, 8, 'h')
for p in ((9, 9), (7, 11), (9, 11), (8, 12), (6, 14), (8, 13)): c.p(*p, 'y')
c.line(10, 9, 7, 13, 'y'); c.line(7, 13, 9, 13, 'y'); c.line(9, 13, 6, 15, 'F'); icon('storm_front', c)

c = Cv(); c.rect(0, 0, 15, 15, 'd')
for x in range(16):
    c.p(x, 3 + round(2 * __import__('math').sin(x / 2.2)), 'v'); c.p(x, 4 + round(2 * __import__('math').sin(x / 2.2)), 'z')
    c.p(x, 5 + round(2 * __import__('math').sin(x / 2.2)), 'v'); c.p(x, 6 + round(2 * __import__('math').sin(x / 2.2 + 0.6)), 'p')
for x, y in ((2, 1), (11, 1), (14, 3), (5, 10), (12, 12), (8, 13), (1, 14)): c.p(x, y, 'W')
c.rect(0, 14, 15, 15, 'V'); icon('aurora', c)

# --- plagues ----------------------------------------------------------------------------------------------------------------------------------
c = Cv(); c.disc(6, 9, 4, 'a'); c.disc(6, 9, 2, 'z'); c.p(5, 8, 'W')
for x, y in ((11, 4), (13, 6), (12, 8), (14, 3), (10, 7)): c.disc(x, y, 1, 'W')
c.line(10, 12, 14, 13, 'i'); icon('frostcough', c)

c = Cv(); c.rect(0, 11, 15, 15, 'e'); c.rect(0, 11, 15, 11, 'Z')
for x, y, r in ((4, 8, 2), (9, 6, 3), (12, 10, 1), (7, 11, 1)): c.disc(x, y, r, 'v')
c.p(9, 5, 'V'); c.p(4, 7, 'V'); c.line(2, 2, 5, 4, 'k'); c.line(5, 2, 2, 4, 'k'); c.p(3, 3, 'r'); icon('bogshake', c)

c = Cv(); c.disc(8, 8, 6, 'w'); c.disc(8, 8, 6, 'w')
for x, y in ((5, 5), (10, 5), (8, 8), (4, 9), (11, 9), (7, 11), (10, 12), (6, 7)): c.disc(x, y, 1, 'r')
c.p(6, 6, 'k'); c.p(10, 6, 'k'); icon('scarlet_pox', c)

c = Cv(); c.rect(2, 9, 13, 10, 'x'); c.rect(3, 11, 12, 12, 'S'); c.rect(4, 13, 11, 13, 'u')
c.line(4, 8, 11, 4, 'w'); c.disc(3, 8, 1, 'w'); c.disc(12, 3, 1, 'w'); c.line(6, 2, 9, 6, 'g'); icon('hollow_wasting', c)

# --- roads, walls, famine, love ---------------------------------------------------------------------------------------------------------------
c = Cv(); c.rect(0, 0, 15, 15, 'v')
for y in range(16):
    half = 1 + y // 3
    for x in range(8 - half, 8 + half): c.p(x, y, 't' if (x + y) % 5 else 'u')
for y in (2, 7, 12): c.p(8, y, 'w')
icon('road', c)

c = Cv(); c.rect(0, 0, 15, 15, 'h')
for y in range(0, 16, 4):
    for x in range(-2 * ((y // 4) % 2), 16, 5): c.rect(x, y, x + 3, y + 2, 'g'); c.line(x, y, x + 3, y, 'j')
icon('pave', c)

c = Cv(); c.rect(1, 5, 14, 14, 'g'); c.rect(1, 5, 14, 5, 'j'); c.rect(1, 13, 14, 14, 'h')
for x in (1, 4, 7, 10, 13): c.rect(x, 2, x + 1, 4, 'g'); c.p(x, 2, 'j')
for y in (8, 11): c.line(1, y, 14, y, 'h')
for x, y in ((4, 6), (10, 6), (7, 9), (3, 9), (12, 9), (5, 12), (11, 12)): c.p(x, y, 'h')
c.rect(6, 9, 9, 14, 'c'); c.rect(6, 9, 9, 9, 'd'); icon('raise_walls', c)

c = Cv(); c.rect(0, 12, 15, 15, 'u')
for x in range(1, 15, 3): c.line(x, 12, x + 1, 15, 'c')
c.rect(5, 8, 10, 8, 'x'); c.rect(6, 9, 9, 10, 'S'); c.rect(7, 11, 8, 11, 'u')
for x in (2, 12): c.line(x, 11, x, 5, 'Y'); c.p(x - 1, 6, 'u'); c.p(x + 1, 7, 'u'); c.p(x, 4, 'Y')
c.p(7, 4, 'k'); c.p(8, 5, 'k'); icon('famine', c)

c = Cv(); c.disc(5, 6, 3, 'r'); c.disc(10, 6, 3, 'r'); c.rect(3, 6, 12, 8, 'r')
for y in range(9, 13):
    for x in range(8 - (13 - y) + 1, 8 + (13 - y)): c.p(x, y, 'r')
c.p(4, 4, 'z' if False else 'W'); c.line(1, 14, 14, 1, 'y'); c.line(14, 1, 11, 1, 'Y'); c.line(14, 1, 14, 4, 'Y'); c.line(1, 14, 2, 11, 'b'); c.line(1, 14, 4, 13, 'b')
icon('cupid', c)

# --- map tools --------------------------------------------------------------------------------------------------------------------------------
c = Cv(); c.rect(0, 0, 15, 15, 'a')
for x in range(0, 16, 3): c.p(x, 14, 'z'); c.p(x + 1, 1, 'z')
c.disc(8, 10, 5, 't'); c.rect(0, 12, 15, 15, 'a'); c.disc(8, 9, 3, 'v')
c.line(8, 9, 8, 4, 'c'); c.line(8, 4, 5, 3, 'V'); c.line(8, 4, 11, 3, 'V'); c.line(8, 4, 7, 6, 'V'); c.line(8, 4, 10, 6, 'V'); icon('island', c)

c = Cv(); c.rect(0, 14, 15, 15, 'v')
for cx, top, w in ((4, 5, 5), (10, 2, 6), (14, 7, 4)):
    for y in range(top, 15):
        half = (y - top) * w // 11
        for x in range(cx - half, cx + half + 1): c.p(x, y, 'h' if x > cx else 'g')
    for y in range(top, top + 3):
        for x in range(cx - (y - top), cx + (y - top) + 1): c.p(x, y, 'W')
icon('mountain_range', c)

c = Cv(); c.rect(0, 0, 15, 15, 'v'); c.rect(0, 14, 15, 15, 'V')
pts = [(12, 0), (11, 3), (8, 4), (6, 7), (7, 10), (5, 13), (4, 15)]
for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
    c.line(x0, y0, x1, y1, 'a'); c.line(x0 + 1, y0, x1 + 1, y1, 'a'); c.line(x0 - 1, y0, x1 - 1, y1, 'z')
icon('river', c)

# --- cataclysms -------------------------------------------------------------------------------------------------------------------------------
c = Cv(); c.rect(0, 0, 15, 15, 'd')
for x0, y0, ln in ((13, 1, 8), (9, 0, 7), (15, 6, 8)):
    c.line(x0, y0, x0 - ln, y0 + ln, 'f'); c.line(x0 - 1, y0, x0 - ln - 1, y0 + ln, 'F' if False else 'f'); c.disc(x0 - ln, y0 + ln, 1, 'y'); c.p(x0 - ln, y0 + ln, 'W')
for x, y in ((1, 1), (6, 3), (3, 11), (12, 14)): c.p(x, y, 'W')
c.rect(0, 14, 15, 15, 'e'); icon('meteor_shower', c)

c = Cv(); c.rect(0, 12, 15, 15, 'a')
for y in range(0, 13):
    for x in range(0, 16):
        top = 12 - round(11 * (1 - ((x - 11) / 11) ** 2)) if x < 14 else 9
        if y >= max(0, top): c.p(x, y, 'a' if y > top + 1 else 'z')
for x in range(1, 14):
    top = 12 - round(11 * (1 - ((x - 11) / 11) ** 2)); c.p(x, max(0, top), 'W')
c.p(13, 4, 'W'); c.p(14, 5, 'W'); c.p(12, 3, 'W')
c.rect(0, 13, 15, 13, 'Z'); icon('tsunami', c)

c = Cv(); c.rect(0, 0, 15, 15, '.')
for y in range(7, 15):
    half = (y - 7) + 1
    for x in range(8 - half, 8 + half): c.p(x, y, 'e' if x < 8 else 'h')
for x in range(6, 10): c.p(x, 7, 'f')
c.line(8, 7, 8, 11, 'F'); c.line(7, 8, 6, 12, 'f'); c.line(9, 8, 10, 12, 'f')
for x, y, r in ((8, 4, 2), (6, 2, 2), (10, 2, 2), (8, 0, 1)): c.disc(x, y, r, 'g' if y > 1 else 'm')
for x, y in ((3, 4), (13, 4), (2, 8), (14, 7)): c.p(x, y, 'f')
icon('eruption', c)

# --- sprites for the map and windows ----------------------------------------------------------------------------------------------------------
HEART = """
.rr..rr.
rRRrrrrr
rRrrrrrr
rrrrrrrr
.rrrrrr.
..rrrr..
...rr...
"""
WART['b_heart'] = HEART; WPAL['b_heart'] = dict(BP, R=(255, 170, 170)); BUILDINGS.append('b_heart')
PENNANT = """
.kMMM
.kMMMm
.kMMm
.kM
.k
.k
.k
.k
"""
WART['b_pennant'] = PENNANT; WPAL['b_pennant'] = dict(BP); BUILDINGS.append('b_pennant')

# city walls: a stone course seen from the south, 16 px wide; arms reach toward the neighbours that are walls too (bit 1 N, 2 E, 4 S, 8 W)
def wall(mask):
    c = Cv(16, 16)
    n, e, s, w = mask & 1, mask >> 1 & 1, mask >> 2 & 1, mask >> 3 & 1
    x0, x1 = (0 if w else 4), (15 if e else 11)
    top = 3 if n else 6
    if n:  # a stretch of wall running away to the north: its flat top and left face
        c.rect(4, 0, 11, 8, 'g'); c.rect(4, 0, 11, 0, 'j'); c.rect(4, 0, 4, 8, 'j'); c.rect(11, 0, 11, 8, 'h')
        for y in range(1, 8, 3): c.line(5, y, 10, y, 'h')
    # the front face and its battlements
    c.rect(x0, 9, x1, 14, 'g'); c.rect(x0, 9, x1, 9, 'j'); c.rect(x0, 14, x1, 14, 'h'); c.rect(x0, 15, x1, 15, 'e')
    for x in range(x0, x1 + 1, 4): c.rect(x, 6 if not n else 8, min(x + 1, x1), 8, 'g'); c.p(x, 6 if not n else 8, 'j')
    for y in (11, 13): c.line(x0, y, x1, y, 'h')
    for x in range(x0 + 2, x1, 5):
        c.line(x, 10, x, 11, 'h'); c.line(x + 2, 12, x + 2, 13, 'h')
    if s:  # a stretch running south: continue the face to the bottom edge is already there; add a post
        c.rect(5, 14, 10, 15, 'g'); c.rect(5, 15, 10, 15, 'h')
    if not (e or w):  # a free-standing tower stub
        c.rect(3, 7, 12, 14, 'g'); c.rect(3, 7, 12, 7, 'j'); c.rect(3, 14, 12, 14, 'h'); c.rect(3, 15, 12, 15, 'e')
        for x in (3, 6, 9, 12 - 1): c.rect(x, 4, x + 1, 6, 'g'); c.p(x, 4, 'j')
        c.rect(7, 10, 8, 12, 'd')
    return c
for m in range(16):
    nm = 'b_cwall_%d' % m; WART[nm] = wall(m).art(); WPAL[nm] = dict(BP); BUILDINGS.append(nm)

def gate(horizontal, shut):
    c = Cv(16, 16)
    # flanking towers and an arch; vertical gates are the same seen end on, a little narrower
    c.rect(0, 5, 3, 14, 'g'); c.rect(12, 5, 15, 14, 'g'); c.rect(0, 5, 15, 8, 'g')
    c.rect(0, 5, 15, 5, 'j'); c.rect(0, 15, 15, 15, 'e'); c.rect(0, 14, 15, 14, 'h')
    for x in (0, 4, 8, 12): c.rect(x, 2, x + 2, 4, 'g'); c.p(x, 2, 'j')
    c.rect(4, 8, 11, 14, 'd'); c.line(4, 8, 5, 7, 'g'); c.line(11, 8, 10, 7, 'g'); c.rect(5, 7, 10, 7, 'g')
    if shut:
        for x in range(4, 12, 2): c.line(x, 8, x, 14, 'b');
        for y in (9, 12): c.line(4, y, 11, y, 'c')
        c.p(8, 11, 'y')
    else:
        c.rect(5, 9, 10, 14, 'd'); c.rect(7, 13, 8, 14, 't')
    if not horizontal:
        for y in range(6, 15): c.p(2, y, 'h'); c.p(13, y, 'h')
    for y in (10, 12): c.line(0, y, 3, y, 'h'); c.line(12, y, 15, y, 'h')
    return c
for hz in (True, False):
    for sh in (False, True):
        nm = 'b_gate_%s_%s' % ('h' if hz else 'v', 'shut' if sh else 'open'); WART[nm] = gate(hz, sh).art(); WPAL[nm] = dict(BP); BUILDINGS.append(nm)

INFIRMARY = """
.........rr.....
.........rr.....
......rr.rrrr...
.....rrrrrrrr...
.nnnnnMMMMMMmmm.
nnMMMMMMMMMMMMmm
nMMMMMMMMMMMMMMm
nnnnnnnnnnnnnnnn
.wwwwwwwwwwwwww.
.wwllwwwrrwwllw.
.wwllwwrrrrwwlw.
.wwwwwwwrrwwwww.
.wwwwwwwddwwwww.
.xxxxxxxddxxxxx.
"""
WART['b_infirmary'] = INFIRMARY; WPAL['b_infirmary'] = dict(BP); BUILDINGS.append('b_infirmary')

def register(ART, PAL):
    ART.update(WART); PAL.update(WPAL)
    return BUILDINGS
