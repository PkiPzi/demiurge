#!/usr/bin/env python3
"""Pixel art for Demiurge, drawn with shape primitives and finished the way a pixel artist would: light from the top left in
four tones with dithered edges between them, a darker selective outline, hand-placed eyes and details.
Every sprite faces right (the peoples face the viewer). The peoples' tunics are exported on a separate tint layer.
  python3 tools/pixel_art.py preview out.png [name]   contact sheet (or one sprite, large)
  python3 tools/pixel_art.py export                   writes assets/sprites/<name>.png (+ <name>_tint.png for peoples)
"""
import math, os, sys, zlib, struct

def cl(v): return max(0, min(255, int(v)))
def ramp(c):
    r, g, b = c
    return ((cl(r * 1.16 + 26), cl(g * 1.13 + 22), cl(b * 1.05 + 10)), c, (cl(r * .76), cl(g * .74), cl(b * .84)), (cl(r * .52), cl(g * .48), cl(b * .64)))
def edge(c): return (cl(c[0] * .30 + 8), cl(c[1] * .26 + 6), cl(c[2] * .34 + 12))

class Cv:
    def __init__(s, w, h): s.w, s.h, s.px, s.tint = w, h, {}, set()
    def put(s, x, y, col, tint=False):
        if 0 <= x < s.w and 0 <= y < s.h:
            s.px[(x, y)] = col
            (s.tint.add if tint else s.tint.discard)((x, y))
    def paint(s, pts, col, dim=1.0, tint=False, flat=False):
        pts = list(pts)
        if not pts: return
        xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
        cx, cy = (min(xs) + max(xs) + 1) / 2, (min(ys) + max(ys) + 1) / 2
        hx, hy = max(1.0, (max(xs) - min(xs) + 1) / 2), max(1.0, (max(ys) - min(ys) + 1) / 2)
        if dim != 1.0: col = tuple(cl(v * dim) for v in col)
        L, B, S, D = ramp(col)
        for x, y in pts:
            if flat: c = B
            else:
                v = ((x + .5 - cx) / hx) * -.55 + ((y + .5 - cy) / hy) * -.83 + (0.05 if (x + y) & 1 else -0.05)
                c = L if v > .52 else B if v > -.12 else S if v > -.62 else D
            s.put(x, y, c, tint)
    def ell(s, cx, cy, rx, ry, col, **k):
        s.paint([(x, y) for y in range(int(cy - ry) - 1, int(cy + ry) + 2) for x in range(int(cx - rx) - 1, int(cx + rx) + 2)
                 if ((x + .5 - cx) / rx) ** 2 + ((y + .5 - cy) / ry) ** 2 <= 1], col, **k)
    def poly(s, P, col, **k):
        xs = [p[0] for p in P]; ys = [p[1] for p in P]
        out = []
        for y in range(int(min(ys)), int(max(ys)) + 1):
            for x in range(int(min(xs)), int(max(xs)) + 1):
                px, py, ins, j = x + .5, y + .5, False, len(P) - 1
                for i in range(len(P)):
                    if (P[i][1] > py) != (P[j][1] > py) and px < (P[j][0] - P[i][0]) * (py - P[i][1]) / (P[j][1] - P[i][1]) + P[i][0]: ins = not ins
                    j = i
                if ins: out.append((x, y))
        s.paint(out, col, **k)
    def cap(s, x0, y0, x1, y1, r0, r1, col, **k):
        out = []
        for y in range(int(min(y0, y1) - max(r0, r1)) - 1, int(max(y0, y1) + max(r0, r1)) + 2):
            for x in range(int(min(x0, x1) - max(r0, r1)) - 1, int(max(x0, x1) + max(r0, r1)) + 2):
                dx, dy = x1 - x0, y1 - y0
                t = max(0, min(1, ((x + .5 - x0) * dx + (y + .5 - y0) * dy) / (dx * dx + dy * dy or 1)))
                if math.hypot(x + .5 - (x0 + dx * t), y + .5 - (y0 + dy * t)) <= r0 + (r1 - r0) * t: out.append((x, y))
        s.paint(out, col, **k)
    def tube(s, pts, rad, col, **k):  # a body that follows a path; radii per point
        seen = {}
        for i in range(len(pts) - 1):
            x0, y0 = pts[i]; x1, y1 = pts[i + 1]; r0, r1 = rad[i], rad[i + 1]
            for y in range(int(min(y0, y1) - max(r0, r1)) - 1, int(max(y0, y1) + max(r0, r1)) + 2):
                for x in range(int(min(x0, x1) - max(r0, r1)) - 1, int(max(x0, x1) + max(r0, r1)) + 2):
                    dx, dy = x1 - x0, y1 - y0
                    t = max(0, min(1, ((x + .5 - x0) * dx + (y + .5 - y0) * dy) / (dx * dx + dy * dy or 1)))
                    if math.hypot(x + .5 - (x0 + dx * t), y + .5 - (y0 + dy * t)) <= r0 + (r1 - r0) * t: seen[(x, y)] = 1
        s.paint(list(seen), col, **k)
    def line(s, x0, y0, x1, y1, col):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for i in range(n + 1):
            t = i / max(1, n); s.put(int(round(x0 + (x1 - x0) * t)), int(round(y0 + (y1 - y0) * t)), col)
    def dots(s, pts, col):
        for x, y in pts: s.put(x, y, col)
    def finish(s):  # selective outline: each outline pixel is a very dark version of the fill it hugs
        add = {}
        for (x, y), c in s.px.items():
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                q = (x + dx, y + dy)
                if q not in s.px and 0 <= q[0] < s.w and 0 <= q[1] < s.h and q not in add: add[q] = edge(c)
        s.px.update(add)
        return s

DK = (30, 22, 30)
WHITE = (252, 250, 244)

def rabbit(c):
    W = (236, 232, 224); PK = (240, 160, 172)
    c.poly([(18, 9), (16, 2), (19, 0), (22, 7)], W, dim=.88); c.poly([(19, 7), (18, 3), (19, 2), (21, 6)], PK, flat=True)
    c.ell(5, 27, 3.6, 3.6, WHITE); c.ell(13, 26, 8.5, 7, W); c.ell(17, 22, 10, 9, W); c.ell(23, 26, 5, 6, W)
    c.ell(12, 32, 6, 2.2, W); c.cap(25, 27, 25, 31, 2.4, 2.2, W); c.ell(26, 32, 3.8, 1.9, W)
    c.ell(25, 14, 7.5, 6.5, W)
    c.poly([(23, 9), (23, 1), (26, 0), (28, 9)], W); c.poly([(24, 8), (24, 3), (25, 2), (26, 8)], PK, flat=True)
    c.dots([(28, 12), (28, 13)], DK); c.put(28, 12, (255, 255, 255)); c.put(31, 15, PK); c.put(32, 15, PK); c.dots([(27, 16), (26, 16)], PK)
    c.dots([(14, 22), (15, 21), (17, 20)], (206, 200, 196))

def deer(c):
    T = (184, 126, 72); CR = (238, 214, 170); HV = (60, 40, 30)
    for x, d in ((18, .78), (36, .78)): c.cap(x, 36, x - 1, 53, 2.4, 1.5, T, dim=d); c.ell(x - 1, 54, 2, 1.5, HV, flat=True)
    c.poly([(10, 27), (6, 23), (8, 32)], CR, flat=True)
    c.ell(26, 32, 16, 8.5, T); c.ell(14, 32, 7.5, 8, T); c.ell(28, 38, 12, 3.4, CR, flat=False)
    c.cap(35, 28, 43, 15, 5, 3.4, T); c.ell(38, 30, 6, 6, CR)
    c.cap(37, 25, 42, 17, 2.4, 1.6, CR)
    c.cap(20, 37, 20, 54, 2.9, 1.7, T); c.ell(20, 55, 2.4, 1.6, HV, flat=True)
    c.cap(40, 37, 41, 54, 2.9, 1.7, T); c.ell(41, 55, 2.4, 1.6, HV, flat=True)
    c.ell(45, 13, 5.5, 4.2, T); c.cap(47, 14, 51, 17, 3, 2.2, CR); c.put(50, 15, (30, 22, 28)); c.put(51, 15, (30, 22, 28))
    c.poly([(40, 11), (36, 6), (38, 5), (43, 9)], T); c.poly([(41, 9), (38, 6), (39, 6), (42, 9)], (230, 170, 150), flat=True)
    c.put(46, 12, DK); c.put(47, 12, DK)
    ant = (140, 98, 60)
    for dx, d in ((0, .75), (4, 1.0)):
        for a in ((44 + dx - 6 * (dx == 0), 9), ):
            pass
    A = (110, 74, 44)
    c.line(44, 9, 41, 2, A); c.line(42, 6, 38, 4, A); c.line(43, 4, 45, 0, A); c.line(41, 2, 40, 0, A)
    c.line(47, 9, 49, 2, ant); c.line(48, 5, 51, 3, ant); c.line(49, 2, 47, 0, ant); c.line(49, 2, 50, 0, ant)
    for p in [(18, 28), (21, 30), (24, 27), (27, 30), (30, 28), (33, 31), (15, 31), (22, 33), (28, 33), (19, 25), (26, 25), (31, 26)]: c.put(p[0], p[1], CR)

def wolf(c):
    G = (124, 128, 140); LG = (196, 198, 208)
    for x in (22, 42): c.cap(x, 22, x - 1, 36, 2.8, 1.8, G, dim=.74); c.ell(x - 1, 37, 2.6, 1.5, G, dim=.7)
    c.tube([(10, 17), (5, 24), (3, 33)], [3.6, 4.4, 2.6], G); c.ell(3, 33, 2.8, 2.2, (60, 62, 74))
    c.ell(27, 21, 17, 8.5, G); c.ell(15, 22, 8, 8, G); c.ell(40, 22, 7, 8, LG)
    c.poly([(14, 14), (18, 9), (22, 14), (26, 8), (30, 14), (34, 9), (38, 14)], (88, 92, 104), dim=1)
    c.cap(38, 19, 44, 13, 6, 4.6, G); c.ell(40, 24, 5, 5, LG)
    c.cap(26, 24, 25, 37, 3, 1.9, G); c.ell(25, 38, 3, 1.6, G)
    c.cap(45, 24, 46, 37, 3, 1.9, G); c.ell(46, 38, 3, 1.6, G)
    c.ell(46, 11, 6, 5, G); c.cap(49, 12, 56, 15, 3.6, 2.2, LG); c.ell(56, 14, 1.6, 1.6, DK, flat=True)
    c.poly([(42, 8), (43, 1), (47, 7)], G); c.poly([(45, 7), (47, 2), (50, 8)], G); c.poly([(43, 7), (44, 3), (46, 7)], (90, 84, 96), flat=True)
    c.dots([(49, 10), (50, 10)], (236, 210, 70)); c.put(50, 11, DK)
    c.line(51, 16, 55, 17, DK)

def bear(c):
    B = (104, 68, 44); TN = (200, 156, 100)
    for x in (16, 38): c.cap(x, 30, x, 42, 5, 3.6, B, dim=.74); c.ell(x, 43, 4.4, 2.2, B, dim=.7)
    c.ell(24, 25, 19, 13, B); c.ell(14, 27, 9, 11, B); c.ell(36, 22, 8, 10, B)
    c.ell(22, 14, 9, 5, B)  # shoulder hump
    c.cap(22, 31, 20, 44, 5.2, 4, B); c.ell(20, 44, 5, 2.2, B)
    c.cap(41, 30, 42, 44, 5.2, 4, B); c.ell(42, 44, 5, 2.2, B)
    c.ell(44, 15, 8, 7.2, B)
    c.ell(40, 8, 2.8, 2.8, B); c.ell(40, 8, 1.3, 1.3, TN, flat=True)
    c.cap(47, 16, 52, 18, 4.3, 3, TN); c.put(52, 16, DK); c.put(53, 16, DK); c.put(52, 17, DK)
    c.dots([(45, 12), (46, 12)], DK); c.line(48, 20, 52, 20, (70, 44, 30))
    c.dots([(22, 31), (23, 31), (21, 32), (43, 44), (44, 44), (20, 44), (21, 44)], (240, 230, 210))
    c.dots([(14, 20), (18, 22), (28, 18), (31, 21), (10, 28)], (136, 96, 66))

def boar(c):
    B = (112, 86, 76); MN = (40, 32, 38); SN = (232, 150, 160)
    for x in (14, 36): c.cap(x, 24, x, 30, 3, 2.2, B, dim=.72); c.ell(x, 31, 3, 1.6, MN, flat=True)
    c.tube([(6, 14), (3, 11), (2, 8)], [1.4, 1.2, 1.0], B); c.dots([(1, 6), (2, 6), (0, 7)], MN)
    c.ell(24, 17, 18, 9.5, B); c.ell(12, 19, 8, 8, B); c.ell(35, 18, 9, 9, B)
    c.poly([(10, 9), (13, 3), (16, 8), (19, 2), (22, 8), (25, 2), (28, 8), (31, 3), (34, 9)], MN, flat=True)
    c.cap(19, 22, 19, 30, 3.3, 2.4, B); c.ell(19, 31, 3.3, 1.7, MN, flat=True)
    c.cap(39, 22, 40, 30, 3.3, 2.4, B); c.ell(40, 31, 3.3, 1.7, MN, flat=True)
    c.ell(42, 16, 7.5, 6.5, B); c.cap(46, 17, 50, 19, 4, 3.4, SN); c.dots([(50, 18), (50, 19)], MN)
    c.poly([(38, 10), (37, 3), (42, 8)], B); c.poly([(40, 9), (39, 5), (41, 8)], (150, 100, 106), flat=True)
    c.dots([(43, 14), (44, 14)], DK); c.put(44, 14, (255, 255, 255)); c.put(43, 14, DK)
    c.poly([(45, 20), (46, 26), (49, 21)], (248, 240, 214), flat=True); c.poly([(42, 20), (42, 25), (45, 20)], (248, 240, 214), flat=True)
    c.dots([(30, 22), (33, 24), (26, 20), (22, 23), (18, 15)], (146, 118, 104))

def fox(c):
    O = (234, 126, 52); CR = (252, 244, 224); BK = (60, 42, 40)
    for x in (20, 40): c.cap(x, 22, x, 35, 2.6, 1.7, BK, dim=.9); c.cap(x, 22, x, 30, 2.8, 2.2, O, dim=.74)
    c.tube([(10, 20), (5, 23), (3, 28)], [3.6, 5.2, 4.4], O); c.poly([(1, 29), (5, 24), (6, 29), (3, 33)], CR, flat=True)
    c.ell(26, 20, 16, 7.5, O); c.ell(15, 21, 7.5, 7, O); c.ell(36, 21, 6, 7, CR)
    c.cap(37, 19, 43, 13, 5.2, 4.2, O)
    c.cap(25, 24, 25, 36, 2.8, 1.8, O); c.cap(25, 32, 25, 36, 1.9, 1.8, BK, flat=True)
    c.cap(44, 24, 45, 36, 2.8, 1.8, O); c.cap(45, 32, 45, 36, 1.9, 1.8, BK, flat=True)
    c.ell(45, 13, 6.2, 5, O); c.cap(48, 14, 53, 16, 3.4, 1.8, CR); c.dots([(52, 15), (53, 15)], DK)
    c.poly([(41, 10), (40, 1), (46, 8)], O); c.poly([(46, 8), (49, 1), (50, 10)], O)
    c.poly([(42, 8), (42, 4), (45, 8)], BK, flat=True); c.poly([(47, 8), (48, 4), (49, 9)], BK, flat=True)
    c.dots([(47, 12), (48, 12)], DK); c.put(47, 12, (255, 255, 255))
    c.poly([(43, 16), (47, 18), (44, 22)], CR, flat=True)

def fish(c):
    O = (250, 164, 80)
    c.poly([(0, 6), (9, 13), (0, 20), (3, 13)], O, dim=.9)
    c.poly([(13, 3), (22, 0), (26, 5), (24, 9)], (240, 90, 60))
    c.ell(21, 13, 15, 8.8, O); c.poly([(15, 19), (21, 25), (24, 20)], (240, 90, 60), dim=.9)
    c.ell(29, 14, 6, 6.5, O, dim=1.06)
    c.line(14, 9, 17, 13, (214, 100, 52)); c.line(18, 8, 21, 13, (214, 100, 52)); c.line(22, 8, 24, 13, (214, 100, 52))
    c.ell(22, 18, 3.5, 2, (255, 214, 150)); c.poly([(19, 14), (24, 14), (20, 19)], (240, 100, 60), dim=1)
    c.ell(31, 11, 2.6, 2.6, (255, 255, 255), flat=True); c.dots([(32, 11), (32, 12), (31, 11), (31, 12)], DK)
    c.line(35, 16, 37, 16, (190, 80, 60))

def dragon(c):
    R = (196, 44, 44); BL = (236, 198, 120); WG = (150, 26, 40)
    c.poly([(26, 20), (16, 8), (3, 2), (9, 14), (2, 20), (10, 25), (14, 30), (24, 30)], WG)
    c.poly([(36, 18), (46, 4), (62, 0), (54, 13), (64, 19), (54, 25), (46, 27), (38, 27)], WG, dim=.88)
    for x0, y0, x1, y1 in ((26, 20, 3, 2), (26, 22, 2, 20), (26, 24, 10, 26), (38, 18, 62, 0), (38, 20, 64, 19), (40, 22, 54, 25)):
        c.line(x0, y0, x1, y1, (110, 18, 30))
    c.tube([(20, 32), (12, 40), (6, 42), (2, 38), (1, 33)], [5, 4.2, 3.2, 2.2, 1.0], R)
    for x, y in ((15, 36), (10, 41), (5, 41), (2, 36)): c.poly([(x - 1, y - 2), (x - 3, y - 4), (x + 1, y - 3)], BL, flat=True)
    c.ell(40, 30, 14, 8, R); c.ell(35, 35, 10, 5, BL)
    c.cap(48, 26, 55, 17, 4.6, 3.2, R); c.cap(52, 24, 56, 19, 2.4, 1.8, BL)
    c.ell(60, 15, 5.2, 4.2, R); c.cap(62, 17, 69, 20, 3.8, 2.6, R); c.cap(63, 20, 68, 21, 2, 1.6, BL, flat=True)
    c.poly([(57, 11), (53, 5), (50, 3), (56, 8)], (232, 214, 170)); c.poly([(60, 11), (57, 4), (54, 1), (62, 9)], (232, 214, 170))
    c.dots([(62, 14), (63, 14), (64, 14)], (250, 220, 70)); c.put(63, 14, DK); c.dots([(68, 18), (69, 18)], DK)
    c.cap(34, 36, 32, 44, 2.6, 1.8, R, dim=.8); c.dots([(31, 45), (32, 46), (33, 45)], DK)
    c.cap(44, 36, 46, 44, 2.6, 1.8, R); c.dots([(45, 45), (46, 46), (47, 45)], DK)
    for x, y in ((46, 21), (41, 22), (36, 23), (31, 24), (26, 26)): c.poly([(x - 1, y), (x, y - 3), (x + 2, y)], BL, flat=True)

def serpent(c):
    T = (58, 154, 146); BL = (200, 236, 210); FN = (240, 130, 100)
    c.tube([(4, 38), (9, 33), (16, 38), (22, 41)], [3, 4.6, 5.6, 5], T, dim=.85)
    c.tube([(18, 40), (26, 34), (34, 38), (42, 40)], [5, 6, 6, 5], T)
    c.tube([(40, 40), (47, 33), (50, 22), (50, 14)], [5, 5, 4.6, 4], T)
    c.tube([(44, 38), (49, 32), (51, 22), (51, 15)], [2.4, 2.4, 2, 1.6], BL, flat=True)
    c.ell(52, 9, 6.5, 5, T); c.cap(55, 11, 61, 13, 3.4, 2.4, T); c.cap(56, 13, 61, 14, 1.8, 1.4, BL, flat=True)
    c.poly([(47, 5), (43, 0), (50, 3)], FN); c.poly([(51, 4), (49, 0), (55, 3)], FN)
    c.poly([(44, 20), (40, 17), (46, 25)], FN, dim=.9); c.poly([(44, 27), (40, 26), (46, 31)], FN, dim=.9)
    c.dots([(54, 7), (55, 7)], (250, 220, 70)); c.put(55, 7, DK); c.put(61, 12, DK)
    for x in (27, 35, 20): c.poly([(x - 2, 33 if x != 20 else 36), (x, 29 if x != 20 else 32), (x + 2, 33 if x != 20 else 36)], FN, flat=True)
    c.dots([(12, 36), (26, 36), (34, 38), (14, 40)], (90, 190, 176))

def troll(c):
    G = (112, 146, 104); BR = (128, 90, 58)
    c.cap(18, 36, 17, 52, 6, 4.6, G, dim=.78); c.ell(16, 53, 5.6, 2.4, (78, 100, 76), dim=.8)
    c.ell(22, 26, 15, 14, G); c.ell(24, 18, 14, 9, G)
    c.poly([(8, 35), (36, 35), (34, 44), (10, 44)], BR); c.line(10, 36, 34, 36, (84, 56, 40))
    c.cap(28, 38, 29, 52, 6.4, 4.6, G); c.ell(30, 53, 6, 2.6, (78, 100, 76))
    c.ell(26, 30, 8, 6, (150, 184, 130), dim=1.04)
    c.cap(8, 18, 4, 32, 5, 4, G, dim=.85); c.ell(4, 34, 4, 3.6, G, dim=.85)
    c.cap(34, 18, 38, 32, 5.4, 4.6, G); c.ell(38, 34, 4.6, 4, G)
    c.tube([(40, 38), (38, 24), (34, 6)], [2.2, 3.6, 5.2], BR); c.dots([(36, 10), (35, 14), (33, 8)], (84, 56, 40))
    c.ell(24, 11, 8, 7.2, G); c.poly([(15, 9), (10, 5), (14, 13)], G); c.poly([(32, 9), (36, 6), (32, 14)], G, dim=.9)
    c.ell(29, 14, 5.6, 4.2, (140, 176, 124)); c.dots([(26, 9), (27, 9), (31, 9), (32, 9)], (255, 240, 120)); c.dots([(27, 9), (31, 9)], DK)
    c.line(23, 15, 29, 16, (60, 70, 56)); c.poly([(23, 15), (22, 12), (25, 15)], (248, 240, 214), flat=True); c.poly([(29, 15), (30, 12), (32, 15)], (248, 240, 214), flat=True)
    c.dots([(18, 24), (22, 28), (28, 22), (14, 20)], (86, 116, 82))

def golem(c):
    S = (154, 156, 168); MS = (96, 150, 84); CY = (110, 232, 250)
    c.cap(15, 34, 15, 47, 6, 5, S, dim=.78); c.cap(29, 34, 29, 47, 6, 5, S, dim=.78)
    c.poly([(9, 46), (22, 46), (22, 51), (8, 51)], S, dim=.9); c.poly([(23, 46), (36, 46), (37, 51), (23, 51)], S, dim=.9)
    c.poly([(10, 14), (34, 14), (37, 32), (30, 38), (14, 38), (7, 32)], S)
    c.ell(7, 18, 7, 6.4, S); c.ell(37, 18, 7, 6.4, S)
    c.cap(5, 22, 4, 34, 5, 4.4, S, dim=.85); c.poly([(0, 34), (9, 33), (8, 42), (1, 42)], S, dim=.9)
    c.cap(39, 22, 40, 34, 5, 4.4, S); c.poly([(35, 33), (44, 34), (43, 42), (36, 42)], S)
    c.poly([(14, 6), (30, 6), (32, 14), (12, 14)], S); c.poly([(15, 0), (29, 0), (30, 7), (14, 7)], S)
    c.poly([(4, 14), (11, 12), (13, 16), (6, 18)], MS, flat=False); c.poly([(31, 12), (40, 13), (38, 18), (31, 16)], MS)
    c.dots([(18, 4), (19, 4), (25, 4), (26, 4), (18, 3), (25, 3)], CY)
    c.poly([(20, 22), (22, 18), (25, 22), (22, 29)], CY, flat=True); c.dots([(22, 22)], (230, 255, 255))
    for a, b, d, e in ((16, 14, 14, 24), (30, 16, 28, 28), (12, 34, 22, 31), (8, 30, 9, 34)): c.line(a, b, d, e, (80, 82, 96))

def frog(c):
    G = (98, 182, 72); BL = (236, 240, 160)
    c.cap(6, 18, 4, 23, 2.6, 1.8, G, dim=.8); c.ell(10, 17, 7, 6, G, dim=.85)
    c.ell(16, 15, 11, 7.6, G); c.ell(17, 18, 8, 4.4, BL)
    c.ell(24, 14, 6.5, 5.4, G)
    c.ell(22, 7, 3.4, 3.4, G); c.ell(27, 8, 3.4, 3.4, G)
    c.ell(22, 7, 2.2, 2.2, (255, 255, 255), flat=True); c.ell(27, 8, 2.2, 2.2, (255, 255, 255), flat=True)
    c.dots([(23, 7), (23, 8), (28, 8), (28, 9)], DK)
    c.line(24, 17, 30, 16, (50, 90, 44)); c.cap(22, 19, 25, 22, 2.2, 1.6, G); c.cap(10, 21, 13, 23, 3, 2, G)
    c.dots([(14, 10), (18, 11), (12, 14)], (60, 120, 52)); c.dots([(14, 11), (19, 12)], (140, 220, 100))

def snake(c):
    G = (124, 164, 72); BL = (236, 222, 140)
    c.tube([(2, 24), (9, 20), (16, 25), (23, 22), (29, 24), (33, 18), (33, 12)], [1.2, 3, 4, 4.2, 3.8, 3.4, 3.4], G)
    c.tube([(9, 22), (16, 27), (23, 24), (29, 26)], [1, 1, 1, 1], BL, flat=True)
    c.ell(34, 8, 5.2, 4.2, G); c.cap(37, 9, 42, 10, 2.8, 1.6, G); c.put(41, 9, DK)
    c.line(42, 11, 44, 12, (220, 60, 60)); c.line(44, 12, 45, 11, (220, 60, 60)); c.line(44, 12, 45, 13, (220, 60, 60))
    c.dots([(35, 6), (36, 6)], (250, 220, 70)); c.put(36, 6, DK)
    for x, y in ((9, 19), (15, 22), (22, 19), (28, 21), (33, 14)): c.poly([(x - 2, y), (x, y - 2), (x + 2, y), (x, y + 2)], (82, 120, 52), flat=True)

def turtle(c):
    G = (88, 146, 88); SH = (122, 98, 66)
    c.cap(11, 20, 10, 26, 3, 2, G, dim=.75); c.cap(30, 20, 32, 26, 3, 2, G, dim=.75)
    c.tube([(3, 20), (0, 22)], [1.6, 0.8], G)
    c.ell(21, 15, 17, 11, SH); c.poly([(5, 20), (37, 20), (35, 24), (7, 24)], (216, 196, 140))
    for x, y, r in ((21, 8, 4), (14, 12, 3.4), (28, 12, 3.4), (10, 17, 2.6), (32, 17, 2.6), (21, 16, 4.4)): c.ell(x, y, r, r * .8, (150, 124, 82))
    c.cap(15, 22, 14, 27, 3.2, 2.2, G); c.cap(26, 22, 27, 27, 3.2, 2.2, G)
    c.cap(36, 16, 40, 10, 3.2, 2.8, G); c.ell(41, 9, 4, 3.4, G)
    c.dots([(42, 8), (43, 8)], DK); c.line(43, 11, 45, 10, (50, 80, 52))

def penguin(c):
    K = (44, 52, 76); OR = (246, 170, 50)
    c.ell(8, 36, 3.4, 1.8, OR, dim=.9); c.ell(19, 36, 3.4, 1.8, OR)
    c.tube([(7, 20), (4, 29), (6, 31)], [2.4, 2.2, 1.6], K, dim=.85)
    c.ell(14, 24, 10, 14, K); c.ell(16, 25, 7, 11.4, (244, 244, 248))
    c.tube([(20, 20), (23, 27), (21, 30)], [2.4, 2.2, 1.6], K)
    c.ell(14, 9, 8, 7.4, K); c.ell(17, 11, 5, 4.8, (244, 244, 248))
    c.poly([(19, 11), (27, 13), (19, 15)], OR); c.dots([(17, 8), (18, 8)], DK); c.put(18, 8, (255, 255, 255)); c.put(17, 8, DK)
    c.dots([(10, 18), (11, 17)], (90, 100, 130))

def crab(c):
    R = (232, 100, 78); D = (180, 60, 56)
    for x0, x1, y1 in ((9, 3, 22), (11, 6, 24), (29, 34, 24), (31, 37, 22)): c.line(x0, 17, x1, y1, D); c.line(x0, 18, x1, y1 + 1, D)
    c.cap(8, 13, 4, 6, 2.2, 1.8, R); c.cap(32, 13, 36, 6, 2.2, 1.8, R)
    c.poly([(1, 7), (4, 0), (8, 5), (7, 8), (4, 5)], R); c.poly([(31, 5), (35, 0), (39, 7), (36, 5), (33, 8)], R)
    c.ell(20, 15, 13, 8, R); c.ell(20, 18, 10, 4, (248, 170, 130))
    c.line(16, 9, 15, 5, DK); c.line(24, 9, 25, 5, DK)
    c.ell(15, 4, 2.2, 2.2, (255, 255, 255), flat=True); c.ell(25, 4, 2.2, 2.2, (255, 255, 255), flat=True); c.dots([(15, 4), (15, 5), (25, 4), (25, 5)], DK)
    c.line(17, 17, 23, 17, D); c.dots([(14, 12), (26, 12), (20, 11), (18, 20)], (250, 180, 150))

def butterfly(c):
    P = (248, 130, 200); P2 = (150, 110, 236)
    c.poly([(17, 14), (6, 1), (0, 6), (2, 14)], P, dim=.9); c.poly([(17, 15), (2, 15), (4, 22), (12, 26)], P2, dim=.9)
    c.poly([(17, 14), (28, 1), (34, 6), (32, 14)], P); c.poly([(17, 15), (32, 15), (30, 22), (22, 26)], P2)
    c.ell(6, 8, 2.2, 2.2, (255, 244, 250), flat=True); c.ell(28, 8, 2.2, 2.2, (255, 244, 250), flat=True)
    c.ell(7, 19, 1.6, 1.6, (255, 230, 120), flat=True); c.ell(27, 19, 1.6, 1.6, (255, 230, 120), flat=True)
    c.line(17, 14, 6, 3, (120, 60, 140)); c.line(17, 14, 28, 3, (120, 60, 140)); c.line(17, 15, 5, 21, (90, 60, 160)); c.line(17, 15, 29, 21, (90, 60, 160))
    c.ell(17, 17, 1.8, 7, (58, 40, 56), flat=True); c.ell(17, 8, 2.4, 2.4, (58, 40, 56), flat=True)
    c.line(16, 6, 13, 1, DK); c.line(18, 6, 21, 1, DK); c.dots([(13, 0), (21, 0)], (240, 200, 70))

def undead(c):
    G = (134, 168, 120); CL = (118, 98, 80); BN = (222, 216, 190)
    c.cap(10, 30, 9, 45, 3.2, 2.4, G, dim=.78); c.cap(19, 30, 20, 45, 3.2, 2.4, G); c.ell(9, 47, 3.4, 1.8, G); c.ell(21, 47, 3.4, 1.8, G)
    c.poly([(6, 18), (24, 18), (26, 38), (4, 36)], CL); c.poly([(5, 34), (8, 38), (10, 33), (13, 39), (16, 34), (19, 39), (22, 34), (26, 38), (26, 34)], CL, dim=.8)
    c.dots([(11, 24), (12, 24), (13, 24), (17, 27), (18, 27)], BN)
    c.cap(7, 19, 14, 24, 2.6, 2.2, G, dim=.9); c.cap(23, 19, 30, 22, 2.6, 2.2, G); c.ell(29, 22, 2.4, 2.4, G)
    c.ell(15, 10, 7, 7, G); c.dots([(12, 9), (13, 9), (18, 9), (19, 9), (12, 10), (18, 10)], (230, 60, 50)); c.put(13, 9, (255, 220, 120)); c.put(19, 9, (255, 220, 120))
    c.dots([(15, 12), (15, 13)], (80, 100, 70)); c.line(11, 15, 19, 15, DK); c.dots([(12, 14), (14, 14), (16, 14), (18, 14)], BN)
    c.dots([(10, 5), (11, 4), (20, 6)], (96, 120, 84))

# ---- the peoples ------------------------------------------------------------------------------------------------------
def person(c, skin, hair, kind):
    W, H = c.w, c.h
    cx = W // 2
    TN = (214, 214, 220)
    stocky = kind == 'deepwright'
    top = 14 if not stocky else 10
    # feet and legs
    lg = (96, 72, 54)
    c.cap(cx - 3, top + 24, cx - 3, H - 4, 2.4, 2.0, lg); c.cap(cx + 3, top + 24, cx + 3, H - 4, 2.4, 2.0, lg)
    c.ell(cx - 3, H - 2.4, 3.2, 2, (70, 50, 40)); c.ell(cx + 3, H - 2.4, 3.2, 2, (70, 50, 40))
    # tunic
    long = kind in ('dawnkin', 'sandstrider')
    bot = top + (30 if long else 26)
    c.poly([(cx - 6.5, top + 7), (cx + 6.5, top + 7), (cx + 8 + (2 if long else 0), bot), (cx - 8 - (2 if long else 0), bot)], TN, tint=True)
    c.line(cx - 7, top + 20, cx + 7, top + 20, (86, 60, 44)); c.put(cx, top + 20, (230, 200, 90))
    # arms
    c.cap(cx - 7, top + 8, cx - 9, top + 19, 2.4, 2.0, TN, tint=True); c.ell(cx - 9, top + 21, 2.2, 2.2, skin)
    c.cap(cx + 7, top + 8, cx + 9, top + 19, 2.4, 2.0, TN, tint=True); c.ell(cx + 9, top + 21, 2.2, 2.2, skin)
    # head
    c.ell(cx, top, 7.6, 7.4, skin)
    # hair / headgear per people
    if kind == 'human':
        c.ell(cx, top - 4.4, 8.2, 4.4, hair); c.poly([(cx - 8, top - 3), (cx - 5, top - 4), (cx - 8, top + 4)], hair); c.poly([(cx + 8, top - 3), (cx + 5, top - 4), (cx + 8, top + 4)], hair)
        c.cap(cx - 3, top - 2.4, cx + 5, top - 3.4, 1.2, 1.0, hair, dim=1.15)
    elif kind == 'mossborn':
        c.ell(cx, top - 4.4, 8.2, 4.2, hair)
        for dx in (-7, -3, 1, 5): c.poly([(cx + dx, top - 5), (cx + dx + 2, top - 10), (cx + dx + 4, top - 5)], (96, 170, 70))
        c.dots([(cx - 8, top + 1), (cx - 8, top + 2), (cx + 8, top + 1)], (96, 170, 70))
    elif kind == 'cinderfolk':
        c.poly([(cx - 7, top - 5), (cx - 9, top - 11), (cx - 4, top - 6)], (60, 30, 30)); c.poly([(cx + 7, top - 5), (cx + 9, top - 11), (cx + 4, top - 6)], (60, 30, 30))
        c.ell(cx, top - 4.4, 8, 4.2, hair); c.poly([(cx - 3, top - 7), (cx, top - 13), (cx + 3, top - 7)], (240, 140, 50)); c.poly([(cx, top - 8), (cx + 2, top - 12), (cx + 5, top - 7)], (250, 200, 70), flat=True)
    elif kind == 'deepwright':
        c.ell(cx, top - 3.4, 8.4, 4.6, (150, 154, 168)); c.poly([(cx - 8, top), (cx + 8, top), (cx + 8, top + 2), (cx - 8, top + 2)], (110, 114, 128), flat=True)
        c.poly([(cx - 1, top - 6), (cx + 1, top - 6), (cx + 1, top + 4), (cx - 1, top + 4)], (130, 134, 148), flat=True)
        c.poly([(cx - 8, top + 3), (cx + 8, top + 3), (cx + 6, top + 14), (cx, top + 17), (cx - 6, top + 14)], hair)
        c.cap(cx - 3, top + 13, cx - 3, top + 17, 1.2, 1, (230, 200, 90), flat=True)
    elif kind == 'dawnkin':
        c.ell(cx, top - 4.4, 8.2, 4.4, hair); c.poly([(cx - 8, top - 3), (cx - 5, top - 4), (cx - 9, top + 8)], hair); c.poly([(cx + 8, top - 3), (cx + 5, top - 4), (cx + 9, top + 8)], hair)
        for a in range(-3, 4):
            ang = a * .42
            c.line(cx + math.sin(ang) * 10, top - 8 - math.cos(ang) * 4 + 0, cx + math.sin(ang) * 13, top - 8 - math.cos(ang) * 6, (255, 224, 90))
        c.ell(cx, top - 10, 7, 1.6, (255, 232, 110), flat=True); c.cap(cx - 6, top - 10, cx + 6, top - 10, 0.9, 0.9, (255, 250, 190), flat=True)
    elif kind == 'tidecaller':
        c.ell(cx, top - 4.4, 8, 4.2, hair); c.poly([(cx - 3, top - 7), (cx, top - 14), (cx + 3, top - 7)], (96, 214, 230)); c.poly([(cx - 7, top - 4), (cx - 11, top - 9), (cx - 6, top - 8)], (96, 214, 230))
        c.poly([(cx + 7, top - 4), (cx + 11, top - 9), (cx + 6, top - 8)], (96, 214, 230)); c.poly([(cx - 8, top), (cx - 12, top + 3), (cx - 8, top + 4)], (96, 214, 230)); c.poly([(cx + 8, top), (cx + 12, top + 3), (cx + 8, top + 4)], (96, 214, 230))
        c.dots([(cx - 2, top + 9), (cx, top + 10), (cx + 2, top + 9)], (250, 244, 230))
    elif kind == 'frostborn':
        c.ell(cx, top - 1, 9.4, 7.6, (236, 240, 248)); c.ell(cx, top + 1, 6.2, 5.6, skin)
        c.dots([(cx - 8, top + 6), (cx - 6, top + 7), (cx - 3, top + 8), (cx, top + 8), (cx + 3, top + 8), (cx + 6, top + 7), (cx + 8, top + 6)], (236, 240, 248))
        c.poly([(cx - 7, top + 7), (cx + 7, top + 7), (cx + 8, top + 10), (cx - 8, top + 10)], (236, 240, 248), dim=.95)
    elif kind == 'sandstrider':
        c.ell(cx, top - 3.4, 9, 5.2, (240, 226, 190)); c.poly([(cx - 9, top + 1), (cx + 9, top + 1), (cx + 8, top + 3), (cx - 8, top + 3)], (210, 120, 70), flat=True)
        c.poly([(cx - 8, top - 6), (cx - 2, top - 10), (cx + 6, top - 8), (cx + 8, top - 4)], (240, 226, 190), dim=1.05)
        c.poly([(cx - 8, top + 5), (cx + 8, top + 5), (cx + 7, top + 11), (cx - 7, top + 11)], (240, 226, 190), dim=.92)
        c.poly([(cx + 8, top - 2), (cx + 12, top + 6), (cx + 9, top + 14)], (210, 120, 70))
    # face
    ey = top + 1
    c.dots([(cx - 4, ey), (cx - 4, ey + 1), (cx + 3, ey), (cx + 3, ey + 1)], DK)
    c.put(cx - 4, ey, (255, 255, 255)); c.put(cx + 3, ey, (255, 255, 255))
    c.dots([(cx - 1, ey + 4), (cx, ey + 4)], tuple(cl(v * .6) for v in skin))
    if kind in ('dawnkin',): c.put(cx, ey + 2, tuple(cl(v * .8) for v in skin))

def make(name):
    sizes = {'rabbit': (36, 34), 'deer': (53, 58), 'wolf': (58, 40), 'bear': (56, 47), 'boar': (53, 34), 'fox': (54, 38), 'fish': (40, 26), 'dragon': (70, 50),
             'serpent': (66, 48), 'troll': (45, 56), 'golem': (45, 52), 'frog': (32, 27), 'snake': (46, 31), 'turtle': (46, 30), 'penguin': (28, 40),
             'crab': (40, 26), 'butterfly': (34, 28), 'undead': (30, 50)}
    people = {'human': ((244, 206, 170), (104, 70, 42)), 'mossborn': ((150, 210, 140), (70, 140, 70)), 'cinderfolk': ((214, 96, 70), (60, 30, 30)),
              'deepwright': ((190, 172, 190), (150, 80, 50)), 'dawnkin': ((248, 220, 130), (252, 236, 160)), 'tidecaller': ((112, 198, 216), (60, 110, 190)),
              'frostborn': ((160, 206, 238), (214, 222, 236)), 'sandstrider': ((224, 180, 122), (60, 40, 30))}
    if name in people:
        w, h = (30, 38) if name == 'deepwright' else (30, 50)
        c = Cv(w, h); person(c, people[name][0], people[name][1], name)
    else:
        w, h = sizes[name]; c = Cv(w, h); globals()[name](c)
    return c.finish()

NAMES = ['rabbit', 'deer', 'wolf', 'bear', 'boar', 'fox', 'fish', 'dragon', 'serpent', 'troll', 'golem', 'frog', 'snake', 'turtle', 'penguin', 'crab', 'butterfly', 'undead',
         'human', 'mossborn', 'cinderfolk', 'deepwright', 'dawnkin', 'tidecaller', 'frostborn', 'sandstrider']
PEOPLE = NAMES[18:]

def png(path, w, h, px):
    raw = b''.join(b'\x00' + bytes(px[y * w * 4:(y + 1) * w * 4]) for y in range(h))
    def ch(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw, 9)) + ch(b'IEND', b''))

def image(c, tint_layer=False, tunic=None):
    px = bytearray(c.w * c.h * 4)
    for (x, y), col in c.px.items():
        t = (x, y) in c.tint
        if tint_layer and not t: continue
        if not tint_layer and t:
            if tunic is None: continue
            col = tuple(cl(a * b / 255) for a, b in zip(col, tunic))
        if tint_layer: col = (col[0], col[0], col[0]) if False else col
        px[(y * c.w + x) * 4:(y * c.w + x) * 4 + 4] = bytes(col) + b'\xff'
    return px

if __name__ == '__main__':
    if sys.argv[1] == 'preview':
        names = [sys.argv[3]] if len(sys.argv) > 3 else NAMES
        sc = 10 if len(names) == 1 else 5; pad = 6
        cs = {n: make(n) for n in names}
        cw = max(c.w for c in cs.values()) * sc + pad * 2; chh = max(c.h for c in cs.values()) * sc + pad * 2
        cols = 1 if len(names) == 1 else 6; rows = (len(names) + cols - 1) // cols
        W, H = cw * cols, chh * rows
        out = bytearray(W * H * 4)
        for i in range(W * H): out[i * 4:i * 4 + 4] = bytes((96, 150, 84, 255))
        for k, n in enumerate(names):
            c = cs[n]; ox, oy = (k % cols) * cw + pad, (k // cols) * chh + chh - pad - c.h * sc
            tun = (200, 70, 70)
            for (x, y), col in c.px.items():
                if (x, y) in c.tint: col = tuple(cl(a * b / 255) for a, b in zip(col, tun))
                for dy in range(sc):
                    for dx in range(sc):
                        d = ((oy + y * sc + dy) * W + ox + x * sc + dx) * 4
                        out[d:d + 4] = bytes(col) + b'\xff'
        png(sys.argv[2], W, H, out); print('wrote', sys.argv[2])
    elif sys.argv[1] == 'export':
        d = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'sprites'); os.makedirs(d, exist_ok=True)
        for n in NAMES:
            c = make(n); png(os.path.join(d, n + '.png'), c.w, c.h, image(c))
            if n in PEOPLE: png(os.path.join(d, n + '_tint.png'), c.w, c.h, image(c, tint_layer=True))
        print('exported', len(NAMES))
