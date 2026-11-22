# Hand-drawn pixel art for the menagerie (mimic, dune wyrm, cloud spirit, lodestone, frost wyrm, rootwalker, blast beetle, mind leech) and the icons of
# the four creature powers. Same letter-grid style as pixel_art.py, which imports this file. The shapes are laid down with a tiny canvas (ellipses,
# rectangles, lines) and then touched up pixel by pixel; every sprite is a few flat tones plus an outline that build() adds. Creatures face right.
import pixel_icons


class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.g = [['.'] * w for _ in range(h)]

    def put(self, x, y, ch):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.g[y][x] = ch

    def rect(self, x0, y0, x1, y1, ch):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.put(x, y, ch)

    def ell(self, cx, cy, rx, ry, ch):
        for y in range(int(cy - ry - 1), int(cy + ry + 2)):
            for x in range(int(cx - rx - 1), int(cx + rx + 2)):
                if ((x - cx) / (rx + .3)) ** 2 + ((y - cy) / (ry + .3)) ** 2 <= 1:
                    self.put(x, y, ch)

    def line(self, x0, y0, x1, y1, ch):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            self.put(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), ch)

    def poly(self, pts, ch):
        for y in range(self.h):
            for x in range(self.w):
                inside, j = False, len(pts) - 1
                for i in range(len(pts)):
                    xi, yi = pts[i]
                    xj, yj = pts[j]
                    if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
                        inside = not inside
                    j = i
                if inside:
                    self.put(x, y, ch)

    def text(self, x0, y0, rows):
        for dy, r in enumerate(rows):
            for dx, ch in enumerate(r):
                if ch != ' ':
                    self.put(x0 + dx, y0 + dy, ch)

    def rows(self):
        return '\n'.join(''.join(r) for r in self.g)


MART = {}
MPAL = {}

# ---- mimic: a chest with its lid thrown back, teeth, a lolling tongue and two stubby legs ----------------------------------------------------
c = Canvas(24, 22)
c.rect(2, 1, 21, 8, 'D')              # lid, seen from inside
c.rect(3, 2, 20, 7, 'B')
c.rect(2, 1, 21, 1, 'L')
c.rect(5, 1, 6, 8, 'G'); c.rect(17, 1, 18, 8, 'G')   # iron straps
c.rect(8, 3, 10, 4, 'Y'); c.rect(13, 3, 15, 4, 'Y')   # slit eyes
c.put(9, 3, 'E'); c.put(14, 3, 'E')
c.rect(2, 9, 21, 20, 'D')             # body
c.rect(3, 9, 20, 19, 'B')
c.rect(2, 9, 21, 12, 'K')             # the maw
c.rect(3, 12, 20, 12, 'R')
for x in range(3, 21, 2):
    c.put(x, 9, 'W'); c.put(x, 10, 'W')             # upper teeth
for x in range(4, 21, 4):
    c.put(x, 11, 'W'); c.put(x, 12, 'W')            # lower teeth
c.rect(5, 13, 6, 19, 'G'); c.rect(17, 13, 18, 19, 'G')
c.rect(10, 13, 13, 17, 'R'); c.rect(11, 14, 12, 17, 'P')   # tongue
c.rect(10, 18, 13, 19, 'R')
c.rect(2, 19, 21, 19, 'D')
c.rect(4, 20, 7, 21, 'D'); c.rect(16, 20, 19, 21, 'D')
c.rect(3, 13, 3, 18, 'L')
c.put(11, 15, 'Y')
MART['mimic'] = c.rows()
MPAL['mimic'] = {'B': (170, 112, 62), 'D': (104, 66, 40), 'L': (214, 156, 92), 'G': (112, 116, 132), 'Y': (252, 214, 70), 'W': (250, 246, 230), 'R': (200, 56, 70), 'P': (244, 130, 140), 'K': (50, 18, 30), 'E': (40, 20, 20)}

# ---- dune wyrm: a ringed worm rising from a sand mound, a round maw full of teeth ------------------------------------------------------------
c = Canvas(36, 24)
c.ell(8, 21, 8, 2.4, 'S'); c.ell(28, 21, 7, 2.4, 'S')                  # mounds of sand at both ends
path = [(6, 20), (8, 16), (11, 12), (15, 9), (19, 8), (23, 9), (26, 12), (28, 15), (29, 18)]
pts = []
for (x0, y0), (x1, y1) in zip(path, path[1:]):
    for i in range(6):
        pts.append((x0 + (x1 - x0) * i / 6, y0 + (y1 - y0) * i / 6))
for i, (x, y) in enumerate(pts):
    c.ell(x, y, 3.6, 3.6, 'D')
for i, (x, y) in enumerate(pts):
    c.ell(x - .5, y - .6, 2.8, 2.8, 'B' if i % 5 else 'L')                 # plated rings
c.ell(28, 20, 7, 2, 'S'); c.ell(8, 22, 8, 1.6, 'S')
c.ell(8, 21, 8, 1.6, 'S')
c.rect(1, 22, 34, 23, 'S')
c.ell(31, 11, 4.2, 4.6, 'D'); c.ell(30.5, 10.5, 3.6, 4, 'B')            # head, turned toward the viewer's right
c.ell(33, 11, 2.4, 3, 'K'); c.ell(33, 11, 1.4, 2, 'R')                  # the maw
for y in (8, 10, 12, 14):
    c.put(31, y, 'W')
c.put(34, 9, 'W'); c.put(34, 13, 'W'); c.put(35, 11, 'W')
c.put(29, 8, 'Y'); c.put(30, 8, 'E')
for x, y in ((14, 6), (19, 5), (24, 6)):
    c.put(x, y, 'L'); c.put(x, y - 1, 'L')                                   # spines
MART['dunewyrm'] = c.rows()
MPAL['dunewyrm'] = {'B': (214, 172, 104), 'D': (140, 102, 62), 'L': (244, 214, 150), 'S': (232, 208, 152), 'K': (48, 20, 26), 'R': (196, 60, 60), 'W': (250, 246, 232), 'Y': (252, 226, 90), 'E': (40, 24, 20)}

# ---- cloud spirit: a plump cloud with a face and three drops of rain -------------------------------------------------------------------------
c = Canvas(22, 20)
c.ell(6, 9, 4.6, 4.2, 'D'); c.ell(11, 6, 5.4, 5, 'D'); c.ell(16, 9, 4.6, 4.2, 'D'); c.rect(4, 9, 18, 13, 'D')
c.ell(6, 8, 4, 3.6, 'B'); c.ell(11, 5, 4.8, 4.4, 'B'); c.ell(16, 8, 4, 3.6, 'B'); c.rect(5, 8, 17, 12, 'B')
c.ell(9, 4, 2.4, 1.8, 'L'); c.ell(5, 7, 1.6, 1.2, 'L')
c.rect(5, 13, 17, 13, 'D')
c.rect(7, 8, 8, 9, 'E'); c.rect(14, 8, 15, 9, 'E'); c.put(7, 8, 'W'); c.put(14, 8, 'W')   # eyes
c.rect(5, 11, 6, 11, 'P'); c.rect(16, 11, 17, 11, 'P')                                     # blush
c.rect(10, 11, 12, 11, 'N'); c.put(9, 10, 'N'); c.put(13, 10, 'N')                         # smile
for x, y in ((6, 15), (11, 16), (16, 15), (8, 18), (14, 18)):
    c.put(x, y, 'C'); c.put(x, y + 1, 'C')
MART['nimbus'] = c.rows()
MPAL['nimbus'] = {'B': (232, 238, 250), 'D': (156, 176, 214), 'L': (255, 255, 255), 'C': (96, 164, 240), 'E': (40, 50, 90), 'W': (255, 255, 255), 'P': (250, 176, 190), 'N': (60, 70, 110)}

# ---- lodestone: a hulking stone golem studded with veins of gold, silver, mythril and adamantine ----------------------------------------------
c = Canvas(26, 30)
c.ell(13, 5, 4.4, 3.6, 'D'); c.ell(13, 5, 3.6, 3, 'B')                  # head
c.rect(4, 9, 21, 20, 'D'); c.rect(5, 9, 20, 19, 'B')                    # torso
c.ell(4, 11, 3.4, 3, 'D'); c.ell(4, 11, 2.6, 2.3, 'B'); c.ell(21, 11, 3.4, 3, 'D'); c.ell(21, 11, 2.6, 2.3, 'B')   # shoulders
c.rect(0, 13, 4, 23, 'D'); c.rect(1, 13, 4, 22, 'B'); c.rect(21, 13, 25, 23, 'D'); c.rect(21, 13, 24, 22, 'B')     # arms
c.rect(0, 22, 5, 25, 'D'); c.rect(20, 22, 25, 25, 'D')                  # fists
c.rect(6, 20, 11, 28, 'D'); c.rect(7, 20, 11, 27, 'B'); c.rect(14, 20, 19, 28, 'D'); c.rect(14, 20, 18, 27, 'B')   # legs
c.rect(5, 8, 20, 8, 'L'); c.rect(6, 9, 6, 18, 'L')
c.rect(10, 5, 11, 5, 'Y'); c.rect(15, 5, 16, 5, 'Y')                    # glowing eyes
c.rect(11, 8, 15, 8, 'K')
for x, y in ((3, 10), (4, 11), (3, 12), (5, 10)):
    c.put(x, y, 'Y')                                                        # gold nuggets on the left shoulder
for x, y in ((21, 10), (22, 11), (21, 12), (22, 9)):
    c.put(x, y, 'C')                                                        # mythril crystals on the right
c.line(9, 12, 13, 16, 'V'); c.line(13, 16, 12, 19, 'V'); c.put(14, 15, 'V')  # a silver vein across the chest
c.put(16, 13, 'R'); c.put(17, 13, 'R'); c.put(17, 14, 'R')                   # adamantine
c.put(2, 17, 'Y'); c.put(23, 18, 'V'); c.put(8, 24, 'C'); c.put(16, 25, 'Y')
MART['lodestone'] = c.rows()
MPAL['lodestone'] = {'B': (118, 112, 128), 'D': (70, 66, 82), 'L': (166, 160, 178), 'Y': (252, 208, 72), 'C': (110, 232, 250), 'V': (226, 230, 240), 'R': (232, 70, 80), 'K': (36, 32, 44)}

# ---- frost wyrm: a long ice-blue wyrm, wings spread, icicle spines, a breath of frost --------------------------------------------------------
c = Canvas(36, 24)
body = [(3, 20), (6, 18), (9, 17), (13, 17), (17, 16), (21, 15), (24, 14)]
pts = []
for (x0, y0), (x1, y1) in zip(body, body[1:]):
    for i in range(5):
        pts.append((x0 + (x1 - x0) * i / 5, y0 + (y1 - y0) * i / 5))
c.poly([(15, 15), (8, 7), (9, 2), (13, 5), (15, 0), (19, 5), (22, 3), (22, 8), (21, 14)], 'D')       # wing, outline tone
c.poly([(15, 14), (10, 7), (10, 3), (13, 6), (15, 2), (18, 6), (21, 5), (21, 8), (20, 13)], 'I')
c.poly([(16, 12), (14, 8), (17, 9), (19, 11)], 'L')
c.line(15, 14, 10, 3, 'D'); c.line(15, 14, 15, 2, 'D'); c.line(15, 14, 21, 5, 'D')                   # the wing's fingers
for i, (x, y) in enumerate(pts):
    c.ell(x, y, 3.2 - i * .03, 3.2 - i * .03, 'D')
for i, (x, y) in enumerate(pts):
    c.ell(x, y - .4, 2.4 - i * .03, 2.4 - i * .03, 'B')
for x, y in pts[2::3]:
    c.put(int(x), int(y) + 2, 'W')
c.put(1, 22, 'W'); c.put(2, 22, 'W'); c.put(0, 23, 'W')                                              # icicle tail tip
c.ell(27, 12, 3.4, 3, 'D'); c.ell(27.4, 11.6, 2.8, 2.4, 'B')                                         # head
c.poly([(29, 11), (34, 12), (29, 14)], 'D'); c.poly([(29, 11), (33, 12), (29, 13)], 'B')
c.rect(30, 13, 33, 13, 'K')
c.put(28, 10, 'C'); c.put(29, 10, 'E')
c.poly([(25, 9), (23, 4), (27, 8)], 'W'); c.poly([(28, 9), (30, 5), (30, 9)], 'W')                   # horns of ice
for x, y in ((8, 16), (12, 15), (16, 14)):
    c.put(x, y, 'W'); c.put(x, y - 1, 'W')
for x, y in ((33, 16), (35, 15), (35, 18), (34, 20), (31, 17)):
    c.put(x, y, 'W')
c.put(32, 18, 'L'); c.put(34, 17, 'L')
MART['frostwyrm'] = c.rows()
MPAL['frostwyrm'] = {'B': (122, 190, 238), 'D': (64, 112, 188), 'L': (200, 234, 255), 'W': (242, 250, 255), 'I': (156, 206, 244), 'C': (255, 255, 255), 'E': (20, 40, 90)}

# ---- rootwalker: a walking tree: leafy crown, a face in the bark, branch arms and root legs ------------------------------------------------
c = Canvas(28, 34)
c.ell(14, 7, 8.5, 6, 'g'); c.ell(7, 10, 5, 4.4, 'g'); c.ell(21, 10, 5, 4.4, 'g')
c.ell(14, 6, 7.5, 5, 'G'); c.ell(7, 9, 4.2, 3.6, 'G'); c.ell(21, 9, 4.2, 3.6, 'G')
for x, y in ((10, 3), (16, 2), (6, 8), (22, 8), (13, 6), (19, 6)):
    c.put(x, y, 'l'); c.put(x + 1, y, 'l')                                  # light leaves
c.put(14, 12, 'g'); c.put(9, 13, 'g'); c.put(19, 13, 'g')
c.rect(9, 12, 18, 26, 'D'); c.rect(10, 12, 17, 26, 'U')                   # trunk
c.rect(10, 12, 11, 26, 'A'); c.rect(16, 14, 17, 26, 'D')
c.line(9, 16, 3, 20, 'D'); c.line(9, 17, 3, 21, 'U'); c.line(3, 20, 1, 24, 'U'); c.line(1, 24, 0, 26, 'D')   # left arm
c.line(18, 16, 24, 19, 'D'); c.line(18, 17, 24, 20, 'U'); c.line(24, 19, 26, 15, 'U'); c.put(26, 14, 'l'); c.put(25, 14, 'l'); c.put(27, 15, 'l')  # right arm raised
c.put(1, 26, 'U'); c.put(0, 27, 'U')
c.rect(11, 15, 12, 17, 'K'); c.rect(15, 15, 16, 17, 'K'); c.put(11, 16, 'Y'); c.put(15, 16, 'Y')   # knothole eyes
c.rect(12, 20, 15, 22, 'K'); c.put(13, 21, 'N')                          # a mouth in the bark
c.line(10, 26, 6, 33, 'U'); c.line(11, 26, 8, 33, 'U'); c.line(8, 33, 5, 33, 'D'); c.line(17, 26, 21, 33, 'U'); c.line(16, 26, 18, 33, 'U'); c.line(21, 33, 24, 33, 'D')
c.rect(13, 27, 14, 33, 'U'); c.rect(12, 33, 15, 33, 'D')
c.put(11, 21, 'D'); c.put(16, 22, 'U'); c.put(12, 18, 'D'); c.put(14, 24, 'D')
MART['rootwalker'] = c.rows()
MPAL['rootwalker'] = {'G': (84, 156, 66), 'g': (54, 110, 52), 'l': (140, 206, 98), 'U': (132, 92, 56), 'D': (82, 56, 40), 'A': (170, 124, 78), 'K': (34, 24, 20), 'Y': (252, 226, 90), 'N': (110, 40, 40)}

# ---- blast beetle: a round black shell banded with warning red, a lit fuse on its back --------------------------------------------------------
c = Canvas(22, 16)
c.ell(10, 9, 8, 5.4, 'D'); c.ell(10, 8.6, 7.2, 4.8, 'B')                 # shell
c.rect(9, 4, 11, 13, 'R'); c.rect(4, 6, 5, 11, 'R'); c.rect(15, 6, 16, 11, 'R')   # warning bands
c.ell(7, 6, 1.6, 1.2, 'L')
c.ell(19, 8, 2.8, 2.6, 'D'); c.ell(19.3, 7.8, 2.2, 2, 'B')                # head
c.put(20, 7, 'Y'); c.put(21, 6, 'E'); c.put(21, 9, 'W')
c.line(20, 5, 21, 2, 'K'); c.line(18, 5, 18, 2, 'K')                       # feelers
for x in (5, 9, 13):
    c.line(x, 13, x - 1, 15, 'K')                                          # legs
c.line(2, 6, 0, 3, 'K'); c.put(0, 2, 'F'); c.put(1, 2, 'Q'); c.put(0, 1, 'Q'); c.put(1, 3, 'F')   # the fuse and its spark
MART['blastbeetle'] = c.rows()
MPAL['blastbeetle'] = {'B': (74, 78, 96), 'D': (38, 40, 56), 'L': (132, 138, 164), 'R': (232, 84, 52), 'K': (30, 28, 36), 'Y': (252, 226, 90), 'E': (255, 255, 255), 'W': (250, 246, 230), 'F': (252, 150, 50), 'Q': (255, 236, 110)}

# ---- mind leech: a pink, brain-ridged slug with a ring of tiny teeth ----------------------------------------------------------------------------
c = Canvas(16, 10)
c.ell(7, 6, 6.4, 3.2, 'D'); c.ell(7, 5.6, 5.6, 2.8, 'B')
for x in (3, 6, 9):
    c.line(x, 3, x + 1, 8, 'D')                                              # ridges
c.ell(13, 5, 2.4, 2.4, 'D'); c.ell(13.3, 4.8, 1.8, 1.8, 'B')
c.put(14, 4, 'Y'); c.put(15, 6, 'W'); c.put(15, 4, 'W'); c.put(15, 5, 'K')
c.put(5, 3, 'L'); c.put(6, 3, 'L'); c.put(12, 3, 'L')
c.line(0, 7, 2, 6, 'D'); c.put(0, 8, 'P')
MART['leech'] = c.rows()
MPAL['leech'] = {'B': (214, 120, 150), 'D': (140, 64, 100), 'L': (246, 180, 196), 'Y': (252, 226, 90), 'W': (250, 246, 232), 'K': (60, 20, 40), 'P': (240, 150, 170)}

CREATURES = ['mimic', 'dunewyrm', 'nimbus', 'lodestone', 'frostwyrm', 'rootwalker', 'blastbeetle', 'leech']

# ---- icons for the creature powers (16 px) -------------------------------------------------------------------------------------------------------
_P = {'k': (40, 34, 44), 'h': (236, 176, 72), 'H': (252, 214, 120), 'p': (240, 130, 150), 'P': (252, 190, 200), 'w': (248, 246, 240), 'g': (96, 168, 84), 'G': (146, 210, 110),
      'b': (110, 80, 52), 'o': (240, 130, 50), 'O': (252, 200, 80), 'e': (222, 130, 64), 'E': (250, 188, 120), 'c': (110, 232, 250), 'a': (150, 150, 164)}
pixel_icons.icon('tame', """
................
..pp....pp......
.pPPp..pPPp.....
.pPPPppPPPp.....
..pPPPPPPp......
...pPPPPp.......
....pPPp........
.....pp.........
................
.bbb.......bbb..
.b.bbbbbbbbb.b..
.bbbbbbbbbbbbb..
.bhbbbbbbbbbhb..
..bbbbbbbbbbb...
................
""", **_P)
pixel_icons.icon('spawn_horde', """
................
.a.a....a.......
aaaa...aaa.a....
aaaka.aaaaaaa...
.aaa..aaaka.a...
.a.a..aaaa.a....
......a.a.a.....
..bb.....bb.....
.bbbb.bb.bbbb...
.bkbbbbbbbkbb...
.bbbbbbbbbbbb...
..b.b.b.b.b.b...
..b.b.b.b.b.b...
................
""", **_P)
pixel_icons.icon('evolution', """
.......GG.......
......GggG......
.....GgggGG.....
....GggwggGG....
.....GgggG......
......GgG.......
.......g........
......ccc.......
.....cccc.......
..hh..cc..hh....
.hHHh.cc.hHHh...
..hh..cc..hh....
.......c........
.......c........
................
""", **_P)
pixel_icons.icon('egg_storm', """
.o......o.......
.oO....oO...o...
..oO..oO...oO...
...oO.oO..oO....
....e.e...e.....
...eEEe..eEEe...
..eEEEEe.eEEEe..
..eEoEEe.eEEEe..
..eEEEEe..eEEe..
...eeee....ee...
.oOoooOoooOooo..
..oooooooooooo..
................
""", **_P)


def register(ART, PAL):
    for n, g in MART.items():
        ART[n] = g
        PAL[n] = dict(MPAL[n])
    return list(CREATURES)
