# Pixel art for medals (achievements), scenarios and the first-run tips.
# Medals: one 24x27 picture per medal (i_ach_<id>): a ribbon, a ring in bronze, silver or gold (from the medal's rarity), a backdrop in the
# colours of its category (with a small pattern of its own) and a hand-drawn 10x10 motif. The list of medals is read from the table in
# src/app/Achievements.cpp, so a new medal only needs a line there (and a motif name from MOTIFS below or pixel_traits.MOTIFS).
# Scenario postcards (i_scn_<id>, 32x20) and a few small icons (lock, goal flag, bulb, stars) are drawn with the tiny canvas at the bottom.
import os, re
import pixel_traits

MOTIFS = dict(pixel_traits.MOTIFS)
MOTIFS.update({
 'hut': """
..........
....aa....
...aaaa...
..aaaaaa..
.aaaaaaaa.
..cccccc..
..cckkcc..
..cckkcc..
..bbbbbb..""",
 'globe': """
...zzzz...
..zvvzzz..
.zvvvzzzz.
.zzvvzvvz.
zzzzzzvvvz
zzvvzzzvvz
.zvvvzzzz.
.zzvvzzzz.
..zzzzzz..
...zzzz...""",
 'brush': """
.......ba.
......baaa
.....eaaa.
....eaa...
...ooe....
..oo......
.oo.......
oo........""",
 'cloud': """
...cccc...
..cccccc..
.cccccccc.
.aaaaaaaa.
..aaaaaa..
....yy....
...yy.....
..yyyy....
....y.....
...y......""",
 'egg': """
....aa....
...aaaa...
..acaaaa..
..aaabaa..
.aaaaaaaa.
.aabaaaba.
.aaaaaaaa.
..aaabaa..
...bbbb...""",
 'castle': """
a.a.aa.a.a
aaaaaaaaaa
.aaaaaaaa.
.aacaacaa.
.aaaaaaaa.
.aabbbbaa.
.aabkkbaa.
.aabkkbaa.
.aabkkbaa.
bbbbbbbbbb""",
 'dragon': """
a........a
aa......aa
aaa.aa.aaa
.aacaacaa.
..aaWaaa..
..aaaaaa..
...abba...
...a..a...
..aa..aa..""",
 'dagger': """
.........c
........cW
.......cWc
......cWc.
.....cWc..
.k..cWc...
..kcWc....
...kk.....
..o.kk....
.oo.......""",
 'meteor': """
f.........
.ff.......
..fyf.....
...fyfaa..
....faaaaa
.....aabaa
.....aaaab
......bbb.""",
 'bomb': """
......yy..
.....y.f..
....e.....
...kkkk...
..kkkkkk..
.kkWkkkkk.
.kWkkkkkk.
.kkkkkkkk.
..kkkkkk..
...kkkk...""",
 'volcano': """
..f.r.f...
...frf....
..ffyff...
...bbbb...
..bbbbbb..
..bbfbbb..
.bbbbbbbb.
.bbabbabb.
bbbbbbbbbb""",
 'tornado': """
cccccccccc
.cccccccc.
..cccccc..
...cccc...
..bbbbb...
...bbbb...
....bbb...
....bb....
...bb.....
...b......""",
 'pick': """
..aaaaa...
.aa...aa..
aa.o...a..
a..o......
...o......
...o......
...o......
...o......
...o......
...o......""",
 'ghost': """
...WWWW...
..WWWWWW..
.WWkWWkWW.
.WWkWWkWW.
.WWWWWWWW.
.WWWkkWWW.
.WWWWWWWW.
.WWWWWWWW.
.WW.WW.WW.
.W...W..W.""",
 'crab': """
.rr....rr.
.r......r.
..rrrrrr..
.rrWrrWrr.
rrrrrrrrrr
.rrrrrrrr.
r.r.rr.r.r
..r....r..""",
 'fish': """
...cccc...
..caaaaa.b
.caWkaaabb
caaaaaaabb
.caaaaaabb
..aaaaaa.b
...bbbb...""",
 'ufo': """
....ZZ....
...ZzzZ...
..ZzzzzZ..
.eeeeeeee.
eeeeeeeeee
.yeyeyeye.
..e....e..
.y......y.""",
 'ant': """
..k....k..
...k..k...
..kkkkkk..
.k.kkkk.k.
k..kkkk..k
...kkkk...
..kkkkkk..
.kkkkkkkk.
..kk..kk..""",
 'chest': """
..oooooo..
.obbbbbbo.
obbbbbbbbo
oyyyyyyyyo
ooooyyoooo
obbbyybbbo
obbbbbbbbo
obbbbbbbbo
oooooooooo""",
 'hat': """
.....a....
....aa....
....aaa...
...aaaa...
...abaaa..
..aaaaaa..
..aaaaaa..
.aaaaaaaa.
cccccccccc
.cccccccc.""",
 'rune': """
.eeeeeeee.
eeeaeeaeee
eeeaeeaeee
eeeeaaeeee
eeeeaaeeee
eeeeaaeeee
eeeeaaeeee
eeeeaaeeee
.eeeeeeee.""",
 'snowflake': """
....cc....
.c..cc..c.
..c.cc.c..
...cccc...
cccccccccc
cccccccccc
...cccc...
..c.cc.c..
.c..cc..c.
....cc....""",
 'compass': """
...eeee...
..eWWWWe..
.eWWWWrWe.
eWWWWrrWWe
eWWWrrWWWe
eWWaaWWWWe
eWaaWWWWWe
.eWWWWWWe.
..eWWWWe..
...eeee...""",
 'key': """
..aaaa....
.aa..aa...
.a....a...
.aa..aa...
..aaaab...
.....ab...
.....abb..
.....ab...
.....abb..""",
 'bulb': """
...yyyy...
..yFFFFy..
.yFFFFFFy.
.yFFFFFFy.
.yFFFFFFy.
..yFFFFy..
...yyyy...
...eeee...
...eeee...
....ee....""",
 'trophy': """
.aaaaaaaa.
a.aaaaaa.a
a.aaccaa.a
aaaaccaaaa
.aaaaaaaa.
..aaaaaa..
...aaaa...
....aa....
...bbbb...
..bbbbbb..""",
 'flag': """
.oaaaaaa..
.oaaaaaaa.
.oaaaaaa..
.oaaaaa...
.oaaaaaa..
.o........
.o........
.o........
.o........
.oo.......""",
})
HUE = dict(pixel_traits.MOTIF_HUE)
HUE.update(hut='brown', globe='blue', brush='orange', cloud='cyan', egg='white', castle='metal', dragon='green', dagger='metal', meteor='brown', bomb='metal', volcano='brown',
           tornado='white', pick='metal', ghost='white', crab='red', fish='cyan', ufo='metal', ant='brown', chest='brown', hat='purple', rune='metal', snowflake='cyan', compass='metal',
           key='gold', bulb='gold', trophy='gold', flag='red')
pixel_traits.MOTIFS = MOTIFS   # so pixel_traits-based frames could also use the new ones

# category: (backdrop dark, backdrop light, accent)
CATS = [((60, 52, 120), (92, 80, 170), (190, 170, 255)),   # creation: violet with sparkles
        ((116, 82, 46), (156, 114, 66), (220, 180, 110)),  # civilisation: ochre bricks
        ((120, 36, 40), (160, 54, 56), (230, 120, 110)),   # war: crimson stripes
        ((40, 100, 56), (62, 140, 78), (150, 220, 120)),   # nature: green with leaf dots
        ((70, 50, 44), (120, 70, 40), (250, 150, 50)),     # disasters: scorched with zigzag
        ((36, 100, 110), (56, 140, 150), (150, 230, 230)),  # creatures: teal with paw dots
        ((50, 66, 120), (70, 94, 160), (140, 190, 255)),   # tech and sorcery: blue grid
        ((112, 70, 104), (150, 98, 140), (240, 180, 220)),  # culture: plum rays
        ((46, 92, 130), (70, 130, 170), (170, 220, 250)),  # exploration: sky with compass dots
        ((92, 78, 40), (140, 120, 56), (255, 230, 120))]   # mastery: gold stars
TIERS = [((96, 56, 28), (186, 112, 56), (238, 172, 104), (60, 34, 20)),    # bronze: dark, mid, light, ribbon fold
         ((86, 94, 110), (166, 176, 194), (238, 244, 255), (50, 58, 74)),    # silver
         ((140, 92, 16), (234, 184, 46), (255, 238, 150), (88, 56, 10))]     # gold
RIBBON = [(150, 40, 48), (60, 100, 170), (60, 140, 80), (150, 60, 160), (200, 110, 40), (40, 130, 140), (80, 80, 180), (170, 70, 120), (60, 130, 170), (190, 150, 40)]
W, H = 24, 27
CX, CY, RO, RI = 11.5, 16.0, 10.4, 8.2

def medal(cat, rar, motif):
    tier = 0 if rar <= 1 else 1 if rar == 2 else 2
    g = [['.'] * W for _ in range(H)]
    for y in range(0, 9):   # ribbon: two strips that meet at the medal
        for x in range(W):
            for side in (0, 1):
                lo = 3 + y // 2
                xx = x if side == 0 else W - 1 - x
                if lo <= xx <= lo + 3 and (y < 7 or (xx - lo + y) % 2): g[y][x] = 'X' if (x + y) % 5 else 'T'
    for y in range(H):
        for x in range(W):
            d = ((x - CX) ** 2 + (y - CY) ** 2) ** 0.5
            if d <= RO:
                if d > RI: g[y][x] = 'Q' if (x - CX) + (y - CY) < -3 else 'O' if (x - CX) + (y - CY) > 4 else 'N'
                else:
                    g[y][x] = 'G' if y < CY else 'H'
                    # pattern
                    px, py = x - 2, y - 7
                    on = False
                    if cat == 0: on = (px * 3 + py * 5) % 11 == 0
                    elif cat == 1: on = py % 4 == 0 or (px + (py // 4) * 2) % 6 == 0
                    elif cat == 2: on = (px + py) % 6 == 0
                    elif cat == 3: on = (px * 2 + py * 3) % 9 == 0
                    elif cat == 4: on = (py + (px % 4 if (px // 4) % 2 == 0 else 3 - px % 4)) % 5 == 0
                    elif cat == 5: on = (px % 5 == 0 and py % 5 == 0) or (px % 5 == 2 and py % 5 == 3)
                    elif cat == 6: on = px % 4 == 0 or py % 4 == 0
                    elif cat == 7: on = abs((px - 9.5) * (py - 9.0) * 0.5) % 5 < 0.4 and (px + py) % 3 == 0
                    elif cat == 8: on = (px * 7 + py * 3) % 13 == 0
                    else: on = (px + py * 2) % 9 == 0 and px % 2 == 0
                    if on: g[y][x] = 'q'
    m = MOTIFS[motif].strip('\n').split('\n')
    assert len(m) <= 10 and all(len(r) <= 10 for r in m), motif
    for j, row in enumerate(m):
        for i, ch in enumerate(row):
            if ch != '.': g[11 + j][7 + i] = ch
    if rar >= 4:   # legendary: glints on the ring
        for x, y in ((5, 10), (18, 22), (3, 17)): g[y][x] = 'W'
    pal = {'O': TIERS[tier][0], 'N': TIERS[tier][1], 'Q': TIERS[tier][2], 'X': RIBBON[cat], 'T': tuple(int(c * 0.6) for c in RIBBON[cat])}
    return '\n'.join(''.join(r) for r in g) + '\n', pal

def load_table():
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'app', 'Achievements.cpp')).read()
    cats = ['CREATION', 'CIVIL', 'WAR', 'NATURE', 'DISASTER', 'CREATURE', 'TECH', 'CULTURE', 'EXPLORE', 'MASTERY']
    out = []
    for m in re.finditer(r'^\s*A\("(\w+)", "[^"]*", "[^"]*", (\w+), (\d), "(\w+)"', src, re.M):
        out.append((m.group(1), cats.index(m.group(2)), int(m.group(3)), m.group(4)))
    return out

# --- a tiny canvas for the scenario postcards -------------------------------------------------------------------------------------------------
class Cv:
    def __init__(s, w, h): s.w, s.h, s.g = w, h, [['.'] * w for _ in range(h)]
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
    def stamp(s, x, y, art):
        for j, row in enumerate(art.strip('\n').split('\n')):
            for i, ch in enumerate(row):
                if ch != '.': s.p(x + i, y + j, ch)
    def art(s): return '\n'.join(''.join(r) for r in s.g) + '\n'

def sky(c, top, bottom, ground=None, gy=14):
    for y in range(c.h):
        for x in range(c.w): c.p(x, y, top if y < c.h * 0.45 else bottom)
    if ground:
        for y in range(gy, c.h):
            for x in range(c.w): c.p(x, y, ground)

def postcards(icon):
    P = dict(s='s', S='S')
    def card(name, cv, **pal): icon('scn_' + name, cv.art(), **pal)
    SKY = dict(A=(120, 170, 220), B=(160, 200, 236), D=(70, 120, 60), E=(50, 90, 48), L=(120, 176, 90), N=(60, 52, 70))
    # arena: a wall down the middle, a banner each side
    c = Cv(32, 20); sky(c, 'A', 'B', 'D', 13)
    c.rect(14, 4, 17, 19, 'e'); c.rect(14, 4, 17, 5, 'h'); [c.p(x, 6 + y * 3, 'k') for x in (15, 16) for y in range(4)]
    c.line(6, 6, 6, 13, 'o'); c.rect(7, 6, 10, 8, 'r'); c.line(25, 6, 25, 13, 'o'); c.rect(21, 6, 24, 8, 'a')
    c.stamp(3, 12, "..o.\n.ooo\n..o."); c.stamp(27, 12, "..o.\n.ooo\n..o.")
    card('arena', c, **SKY)
    # last kingdom: a castle under a burning sky
    c = Cv(32, 20); sky(c, 'N', 'r', 'k', 15)
    for x, y in ((3, 3), (9, 6), (24, 2), (28, 7)): c.p(x, y, 'F')
    c.stamp(10, 4, "a.a.aa.a.a\naaaaaaaaaa\n.aaaaaaaa.\n.aacaacaa.\n.aaaaaaaa.\n.aabbbbaa.\n.aabkkbaa.\n.aabkkbaa.\n.aabkkbaa.\nbbbbbbbbbb".replace('a', 'M').replace('b', 'm').replace('c', 'k'))
    c.stamp(3, 9, "f.\nff\nfyf\nfyyf\nrfyr\n.rrr"); c.stamp(24, 8, ".f.\nfyf\nfyyf\nfyyf\nrffr\n.rr.")
    card('lastkingdom', c, N=(36, 28, 52), r=(150, 52, 40), k=(30, 22, 26))
    # island hop: islands and a boat
    c = Cv(32, 20); sky(c, 'A', 'B', 'z', 11)
    for cx, cy, r in ((6, 13, 4), (21, 12, 5), (29, 14, 3)): c.disc(cx, cy, r, 's'); c.disc(cx, cy - 1, r - 1.4, 'v')
    c.stamp(5, 6, ".v.\nvVv\n.o.\n.o."); c.stamp(21, 4, ".vv.\nvVVv\n.vv.\n..o.\n..o.")
    c.rect(11, 14, 17, 15, 'c'); c.line(14, 8, 14, 14, 'o'); c.rect(15, 8, 17, 12, 'W')
    for x in range(0, 32, 4): c.p(x, 18, 'W'); c.p(x + 2, 16, 'i')
    card('islandhop', c, A=(120, 190, 230), B=(180, 220, 244), z=(60, 140, 200))
    # dragon age: a dragon over mountains
    c = Cv(32, 20); sky(c, 'N', 'f', 'e', 15)
    for cx, h in ((4, 9), (14, 12), (27, 8)):
        for y in range(h):
            half = (h - y) * 6 // 10 + 0
            c.rect(cx - half, 19 - y, cx + half, 19 - y, 'W' if y >= h - 3 else 'e')
    c.stamp(10, 3, ".......aa..\n..a...aaaa.\n.aaa.aaaaaW\naaaaaaaaaaa\n.aaaaaaaaaa\n..aaaaaaaa.\n..ba.bb....\n..bb.bb....".replace('a', 'v').replace('b', 'V'))
    c.p(24, 4, 'F'); c.p(25, 5, 'f')
    card('dragonage', c, N=(52, 36, 70), f=(240, 140, 60), e=(110, 100, 112))
    # cold war: two blocs, snow between
    c = Cv(32, 20); sky(c, 'A', 'B', 'W', 13)
    c.line(5, 5, 5, 13, 'o'); c.rect(6, 5, 11, 8, 'r'); c.line(26, 5, 26, 13, 'o'); c.rect(20, 5, 25, 8, 'a')
    c.stamp(14, 3, "....cc....\n.c..cc..c.\n..c.cc.c..\n...cccc...\ncccccccccc\n...cccc...\n..c.cc.c..\n.c..cc..c.")
    for x, y in ((2, 2), (9, 9), (22, 3), (29, 10), (17, 12)): c.p(x, y, 'W')
    card('coldwar', c, A=(150, 176, 210), B=(210, 226, 240), c=(120, 220, 250))
    # tech race: gears and a rocket
    c = Cv(32, 20); sky(c, 'N', 'a', 'e', 16)
    c.disc(7, 11, 5, 'M'); c.disc(7, 11, 2, 'N'); c.disc(22, 6, 4, 'm'); c.disc(22, 6, 1.5, 'N')
    for a, b in ((7, 5), (7, 17), (1, 11), (13, 11), (18, 6), (26, 6), (22, 1), (22, 11)): c.disc(a, b, 1, 'M' if a < 14 else 'm')
    c.stamp(14, 2, "..W..\n.WWW.\n.WrW.\n.WWW.\n.WWW.\nfWWWf\n.fyf.\n..f..")
    card('techrace', c, N=(26, 30, 56), a=(60, 90, 150))
    # sorcerers' duel: two hats and a clash of sparks
    c = Cv(32, 20); sky(c, 'N', 'P', 'k', 17)
    c.stamp(2, 3, ".....a....\n....aa....\n....aaa...\n...aaaa...\n..aaaaaa..\n.aaaaaaaa.\ncccccccccc".replace('a', 'p').replace('c', 'P'))
    c.stamp(20, 3, ".....a....\n....aa....\n....aaa...\n...aaaa...\n..aaaaaa..\n.aaaaaaaa.\ncccccccccc".replace('a', 'f').replace('c', 'r'))
    c.line(12, 10, 19, 10, 'F'); c.line(13, 9, 18, 11, 'y'); c.line(13, 11, 18, 9, 'y'); c.disc(16, 10, 2, 'W')
    for x, y in ((11, 6), (21, 13), (15, 5), (17, 15)): c.p(x, y, 'z')
    card('duel', c, N=(30, 24, 60), P=(70, 46, 110), k=(24, 20, 34))
    # plague year: skull in green mist
    c = Cv(32, 20); sky(c, 'N', 'V', 'k', 17)
    for x, y, r in ((6, 6, 4), (26, 8, 4), (16, 4, 3), (4, 13, 3), (28, 14, 3)): c.disc(x, y, r, 'v')
    c.stamp(11, 4, "..WWWWWW..\n.WWWWWWWW.\nWWkkWWkkWW\nWWkkWWkkWW\n.WWWkkWWW.\n..WWWWWW..\n..WkWkWk..\n..........")
    card('plagueyear', c, N=(30, 40, 30), V=(50, 90, 50), v=(100, 170, 80), k=(24, 30, 24))
    # wilderness: trees and a deer
    c = Cv(32, 20); sky(c, 'A', 'B', 'D', 14)
    for x, h in ((3, 9), (9, 11), (22, 10), (28, 8)):
        c.rect(x, 14 - h // 3, x + 1, 14, 'o'); c.disc(x + 0.5, 14 - h // 2 - 1, h / 3 + 1.5, 'V'); c.disc(x, 14 - h // 2 - 2, h / 4 + 1, 'v')
    c.stamp(13, 9, "..a..a.\n..aaaa.\n.aaaaaaa\naaaaaaaaa\n.aaaaaaa\n.a.a.a.a".replace('a', 'u')); c.p(15, 9, 'W'); c.p(17, 9, 'W')
    card('wilderness', c, A=(130, 190, 230), B=(190, 226, 240), D=(80, 150, 70))
    # boss rush: crowned skull
    c = Cv(32, 20); sky(c, 'N', 'r', 'k', 17)
    c.stamp(9, 3, "y.y..y..y.y\nyyyyyyyyyyy\n.yyyyyyyyy.")
    c.stamp(10, 6, "..WWWWWWW..\n.WWWWWWWWW.\nWWkkWWWkkWW\nWWkkWWWkkWW\n.WWWWkWWWW.\n..WWWWWWW..\n..WkWkWkW..")
    c.disc(4, 14, 2, 'r'); c.disc(27, 14, 2, 'r'); c.line(2, 5, 2, 12, 'e'); c.line(29, 5, 29, 12, 'e')
    card('bossrush', c, N=(34, 24, 40), r=(140, 40, 44), k=(26, 22, 30), y=(240, 190, 50))
    # calamity: tornado, meteor, lightning
    c = Cv(32, 20); sky(c, 'N', 'e', 'k', 16)
    c.stamp(11, 2, "cccccccccc\n.cccccccc.\n..cccccc..\n...cccc...\n...bbbb...\n....bbb...\n....bb....\n...bb.....")
    c.line(3, 2, 7, 9, 'f'); c.disc(8, 10, 1.5, 'y'); c.line(26, 3, 24, 8, 'y'); c.line(24, 8, 27, 8, 'y'); c.line(27, 8, 23, 15, 'y')
    card('calamity', c, N=(40, 40, 60), e=(100, 100, 120), k=(30, 28, 34), c=(190, 200, 220), b=(120, 130, 160))
    # daily world: a calendar page with a sun
    c = Cv(32, 20); sky(c, 'A', 'B', 'D', 15)
    c.rect(9, 2, 22, 17, 'W'); c.rect(9, 2, 22, 5, 'r'); c.p(12, 1, 'e'); c.p(19, 1, 'e')
    c.disc(15.5, 11, 3, 'y')
    for a, b in ((15, 6), (15, 16), (10, 11), (21, 11)): c.p(a, b, 'F')
    card('daily', c, A=(120, 170, 220), B=(170, 210, 240), D=(80, 150, 70))

def small_icons(icon):
    c = Cv(12, 14)   # a padlock
    c.rect(3, 1, 8, 1, 'e'); c.rect(2, 2, 3, 6, 'e'); c.rect(8, 2, 9, 6, 'e'); c.rect(1, 6, 10, 12, 'y'); c.rect(1, 6, 10, 6, 'F'); c.rect(1, 12, 10, 12, 'Y')
    c.rect(5, 8, 6, 10, 'k'); icon('lock', c.art())
    c = Cv(16, 16); c.line(3, 1, 3, 15, 'o'); c.rect(4, 2, 12, 7, 'r'); c.rect(4, 2, 12, 3, 'f'); c.p(13, 3, 'r'); icon('goal', c.art())
    icon('tip_bulb', MOTIFS['bulb'].strip('\n') + '\n')
    c = Cv(9, 9)   # a star, full and empty
    c.stamp(0, 0, "....y....\n....y....\n...yFy...\nyyyyFyyyy\n.yyFFFyy.\n..yFFFy..\n..yFyFy..\n.yy...yy.\n.y.....y.")
    icon('star_on', c.art())
    c = Cv(9, 9); c.stamp(0, 0, "....e....\n....e....\n...eke...\neeeekeeee\n.ekkkkke.\n..ekkke..\n..eke.ke.\n.ee...ee.\n.e.....e.")
    icon('star_off', c.art())

def register(icon):
    for aid, cat, rar, motif in load_table():
        art, pal = medal(cat, rar, motif)
        extra = {'G': CATS[cat][0], 'H': CATS[cat][1], 'q': CATS[cat][2]}
        extra.update(pal)
        h = pixel_traits.HUES[HUE.get(motif, 'metal')]
        extra.update(a=h[0], b=h[1], c=h[2])
        icon('ach_' + aid, art, **extra)
    postcards(icon)
    small_icons(icon)
