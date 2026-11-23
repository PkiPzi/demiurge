# Pixel-art UI glyphs: one coloured 16 px icon for every ICON_* constant in src/app/Icons.hpp (play, pause, save, eye, heart ...). They are exported
# as assets/sprites/i_ui_<name>.png and drawn by the font loader in src/app/UiGlyphs.cpp wherever the game prints an ICON_* in text, so every
# button, tab and window title carries pixel art instead of a vector font glyph. The list UI_NAMES is the single source for Icons.hpp.
import math
from pixel_world import Cv
import pixel_icons

UI_NAMES = ['play', 'pause', 'step', 'forward', 'fast', 'save', 'open', 'new', 'camera', 'crosshairs', 'eye', 'paw', 'leaf', 'bolt', 'fire', 'snow', 'sun',
            'tint', 'tree', 'globe', 'barchart', 'linechart', 'sitemap', 'list', 'cog', 'info', 'pointer', 'magic', 'bug', 'heart', 'flask', 'search', 'move',
            'up', 'down', 'users', 'gauge', 'clock', 'history', 'trash', 'copy', 'paste', 'random', 'refresh', 'expand', 'times', 'check', 'star', 'flag',
            'map', 'cube', 'cubes', 'plus_sq', 'warning', 'bomb', 'skull', 'link', 'filter', 'keyboard', 'trophy', 'rocket', 'arrows_h', 'male', 'balance',
            'comment', 'share', 'gift', 'bullseye']

ICONS = {}
def ui(name):
    def deco(fn):
        c = Cv(16, 16); fn(c); ICONS[name] = c; return fn
    return deco

def tri(c, pts, col):  # filled triangle by scanline
    ys = [p[1] for p in pts]
    for y in range(min(ys), max(ys) + 1):
        xs = []
        for i in range(3):
            (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % 3]
            if y0 == y1:
                if y == y0: xs += [x0, x1]
            elif min(y0, y1) <= y <= max(y0, y1): xs.append(x0 + (x1 - x0) * (y - y0) / (y1 - y0))
        if xs: c.rect(int(round(min(xs))), y, int(round(max(xs))), y, col)

def ring(c, cx, cy, r, col, t=1):
    for y in range(16):
        for x in range(16):
            d = math.hypot(x - cx, y - cy)
            if r - t < d <= r: c.p(x, y, col)

@ui('play')
def _(c): tri(c, [(4, 2), (4, 13), (13, 7)], 'v'); tri(c, [(5, 4), (5, 11), (10, 7)], 'F' if False else 'W')
@ui('pause')
def _(c): c.rect(3, 2, 6, 13, 'W'); c.rect(9, 2, 12, 13, 'W'); c.rect(6, 2, 6, 13, 'j'); c.rect(12, 2, 12, 13, 'j')
@ui('step')
def _(c): c.rect(2, 2, 4, 13, 'W'); tri(c, [(6, 2), (6, 13), (14, 7)], 'W'); c.rect(2, 13, 4, 13, 'j')
@ui('forward')
def _(c): tri(c, [(1, 2), (1, 13), (8, 7)], 'W'); tri(c, [(8, 2), (8, 13), (15, 7)], 'W')
@ui('fast')
def _(c): tri(c, [(0, 3), (0, 12), (5, 7)], 'y'); tri(c, [(5, 3), (5, 12), (10, 7)], 'y'); tri(c, [(10, 3), (10, 12), (15, 7)], 'F')
@ui('save')
def _(c):
    c.rect(2, 2, 13, 13, 'a'); c.rect(2, 2, 13, 2, 'z'); c.rect(4, 2, 11, 6, 'j'); c.rect(8, 3, 9, 5, 'h'); c.rect(4, 9, 11, 13, 'W'); c.rect(5, 10, 10, 10, 'j'); c.rect(5, 12, 10, 12, 'j')
@ui('open')
def _(c): c.rect(1, 3, 6, 5, 'Y'); c.rect(1, 5, 14, 13, 'y'); c.rect(1, 5, 14, 6, 'F'); c.rect(3, 8, 15, 13, 'Y'); c.rect(3, 8, 15, 8, 'F')
@ui('new')
def _(c): c.rect(2, 1, 11, 14, 'W'); c.rect(2, 1, 2, 14, 'j'); c.rect(8, 1, 11, 4, 'g'); c.rect(8, 1, 8, 4, 'h'); c.rect(4, 6, 9, 11, 'v'); c.rect(6, 7, 7, 10, 'W'); c.rect(5, 8, 8, 9, 'W')
@ui('camera')
def _(c): c.rect(1, 4, 14, 13, 'g'); c.rect(1, 4, 14, 5, 'j'); c.rect(4, 2, 8, 4, 'h'); c.disc(7.5, 8.5, 3.3, 'h'); c.disc(7.5, 8.5, 2, 'z'); c.p(7, 8, 'W'); c.rect(11, 6, 13, 6, 'r')
@ui('crosshairs')
def _(c):
    ring(c, 7.5, 7.5, 5.5, 'r', 1.4); c.rect(7, 0, 8, 15, 'r'); c.rect(0, 7, 15, 8, 'r'); c.rect(5, 5, 10, 10, '.'); c.disc(7.5, 7.5, 1, 'F')
@ui('eye')
def _(c):
    for x in range(1, 15):
        h = round(4.2 * math.sqrt(max(0, 1 - ((x - 7.5) / 7) ** 2)))
        c.rect(x, 8 - h, x, 7 + h, 'W')
    c.disc(7.5, 7.5, 3.2, 'a'); c.disc(7.5, 7.5, 1.4, 'k'); c.p(6, 6, 'W'); c.rect(1, 8, 2, 8, 'W')
@ui('paw')
def _(c):
    c.disc(7.5, 10, 3.6, 'o'); c.disc(3, 6, 1.8, 'o'); c.disc(6, 3, 1.8, 'o'); c.disc(10, 3, 1.8, 'o'); c.disc(13, 6, 1.8, 'o'); c.disc(7.5, 10, 2.4, 's')
    for x, y in ((3, 6), (6, 3), (10, 3), (13, 6)): c.p(x, y, 's')
@ui('leaf')
def _(c):
    c.disc(8, 8, 5.5, 'v'); c.rect(0, 0, 15, 15, '.') if False else None
    for y in range(16):
        for x in range(16):
            if c.g[y][x] == 'v' and abs((x - 8) + (y - 8) * 0.0) > 5 - abs(y - 8) * 0.55: c.p(x, y, '.')
    c.line(3, 13, 12, 3, 'V'); c.line(6, 9, 9, 10, 'V'); c.line(8, 7, 10, 8, 'V')
@ui('bolt')
def _(c): tri(c, [(9, 0), (3, 8), (8, 8)], 'y'); tri(c, [(7, 7), (12, 7), (6, 15)], 'y'); c.rect(7, 7, 8, 8, 'y'); c.p(9, 1, 'F'); c.p(8, 2, 'F'); c.p(5, 8, 'F')
@ui('fire')
def _(c):
    c.disc(8, 10, 4.5, 'r'); tri(c, [(8, 0), (4, 9), (12, 9)], 'f'); c.disc(8, 10, 3.4, 'f'); c.disc(8, 11, 2, 'F'); tri(c, [(8, 3), (6, 9), (10, 9)], 'f'); c.p(8, 12, 'W')
@ui('snow')
def _(c):
    for dx, dy in ((0, 1), (1, 0), (1, 1), (1, -1)): c.line(7 - 6 * dx, 7 - 6 * dy, 8 + 6 * dx, 8 + 6 * dy, 'W')
    for x, y in ((7, 1), (8, 14), (1, 7), (14, 8)): c.p(x, y, 'z')
    c.rect(7, 7, 8, 8, 'z')
@ui('sun')
def _(c):
    c.disc(7.5, 7.5, 3.5, 'y'); c.disc(8, 8, 2, 'F')
    for a in range(8): c.rect(round(7.5 + 6 * math.cos(a * math.pi / 4)), round(7.5 + 6 * math.sin(a * math.pi / 4)), round(7.5 + 6 * math.cos(a * math.pi / 4)), round(7.5 + 6 * math.sin(a * math.pi / 4)), 'y')
@ui('tint')
def _(c):
    tri(c, [(7, 0), (2, 9), (13, 9)], 'a'); c.disc(7.5, 10, 4.6, 'a'); c.rect(4, 7, 5, 11, 'z'); c.p(5, 6, 'z')
@ui('tree')
def _(c): c.rect(7, 10, 8, 15, 'b'); c.disc(7.5, 4.5, 4, 'v'); c.disc(4.5, 7.5, 3.2, 'v'); c.disc(10.8, 7.5, 3.2, 'v'); c.disc(7.5, 7.5, 3, 'V'); c.p(6, 3, 'F'); c.p(10, 7, 'F') if False else None
@ui('globe')
def _(c):
    c.disc(7.5, 7.5, 6.3, 'a')
    for x, y, w, h in ((3, 3, 3, 3), (7, 5, 4, 3), (5, 9, 3, 3), (10, 9, 2, 3)): c.rect(x, y, x + w - 1, y + h - 1, 'v')
    ring(c, 7.5, 7.5, 6.3, 'z', 1)
@ui('barchart')
def _(c):
    c.rect(1, 14, 14, 14, 'W'); c.rect(1, 1, 1, 14, 'W')
    for x, h, col in ((3, 5, 'z'), (6, 8, 'v'), (9, 6, 'y'), (12, 11, 'r')): c.rect(x, 13 - h, x + 1, 13, col)
@ui('linechart')
def _(c):
    c.rect(1, 14, 14, 14, 'W'); c.rect(1, 1, 1, 14, 'W')
    pts = [(2, 11), (5, 7), (8, 9), (11, 4), (14, 2)]
    for (a, b), (d, e) in zip(pts, pts[1:]): c.line(a, b, d, e, 'F')
    for x, y in pts: c.p(x, y, 'f')
@ui('sitemap')
def _(c):
    c.rect(5, 1, 10, 4, 'a'); c.rect(1, 11, 4, 14, 'z'); c.rect(6, 11, 9, 14, 'z'); c.rect(11, 11, 14, 14, 'z')
    c.rect(7, 5, 8, 7, 'W'); c.rect(2, 7, 13, 7, 'W'); c.rect(2, 8, 2, 10, 'W'); c.rect(7, 8, 8, 10, 'W'); c.rect(12, 8, 12, 10, 'W')
@ui('list')
def _(c):
    for y, col in ((2, 'z'), (7, 'v'), (12, 'y')): c.rect(1, y, 2, y + 1, col); c.rect(4, y, 14, y + 1, 'W')
@ui('cog')
def _(c):
    for a in range(8): ax, ay = 7.5 + 5.6 * math.cos(a * math.pi / 4), 7.5 + 5.6 * math.sin(a * math.pi / 4); c.disc(ax, ay, 1.4, 'g')
    c.disc(7.5, 7.5, 5, 'g'); c.disc(7.5, 7.5, 2.2, '.'); c.p(5, 5, 'j'); c.p(6, 4, 'j')
@ui('info')
def _(c): c.disc(7.5, 7.5, 6.5, 'a'); c.disc(7.5, 7.5, 5.4, 'z'); c.rect(7, 3, 8, 4, 'W'); c.rect(7, 6, 8, 11, 'W'); c.rect(6, 6, 6, 6, 'W'); c.rect(6, 11, 9, 11, 'W')
@ui('pointer')
def _(c): tri(c, [(3, 1), (3, 12), (12, 8)], 'W'); tri(c, [(5, 4), (5, 9), (8, 7)], 'j'); c.rect(7, 9, 9, 14, 'W'); c.line(7, 9, 12, 8, 'W'); c.rect(8, 10, 8, 14, 'j')
@ui('magic')
def _(c):
    c.line(2, 13, 10, 5, 'o'); c.line(3, 13, 11, 5, 'b'); c.rect(11, 4, 12, 5, 'y')
    for x, y in ((12, 1), (14, 4), (9, 2), (13, 7)): c.p(x, y, 'F')
    c.rect(12, 0, 12, 2, 'y'); c.rect(11, 1, 13, 1, 'y'); c.p(3, 8, 'F'); c.p(2, 9, 'y')
@ui('bug')
def _(c):
    c.disc(7.5, 9, 4.5, 'v'); c.disc(7.5, 4, 2.2, 'V'); c.line(7, 5, 7, 13, 'V'); c.p(5, 3, 'W'); c.p(9, 3, 'W')
    for y in (6, 9, 12): c.rect(1, y, 3, y, 'h'); c.rect(12, y, 14, y, 'h')
    c.line(5, 1, 6, 2, 'h'); c.line(10, 1, 9, 2, 'h')
@ui('heart')
def _(c): c.disc(5, 5, 3.3, 'r'); c.disc(10, 5, 3.3, 'r'); tri(c, [(1, 6), (14, 6), (7, 14)], 'r'); c.rect(2, 5, 13, 7, 'r'); c.p(4, 3, 'W'); c.p(3, 4, 'W'); c.rect(5, 8, 5, 8, 'f')
@ui('flask')
def _(c):
    c.rect(6, 1, 9, 5, 'W'); c.rect(5, 1, 10, 1, 'j'); tri(c, [(6, 5), (9, 5), (2, 14)], 'W'); tri(c, [(6, 5), (9, 5), (13, 14)], 'W'); c.rect(2, 14, 13, 14, 'W')
    for y in range(9, 14):
        for x in range(2, 14):
            if c.g[y][x] == 'W': c.p(x, y, 'v')
    c.rect(4, 12, 6, 12, 'F') if False else None; c.p(8, 10, 'F'); c.p(6, 12, 'F'); c.p(10, 12, 'F')
@ui('search')
def _(c): ring(c, 6, 6, 5, 'W', 2); c.disc(6, 6, 3, 'z'); c.line(10, 10, 14, 14, 'o'); c.line(10, 11, 13, 14, 'b'); c.p(4, 4, 'W')
@ui('move')
def _(c):
    c.rect(7, 2, 8, 13, 'W'); c.rect(2, 7, 13, 8, 'W'); tri(c, [(7, 0), (4, 4), (11, 4)], 'W'); tri(c, [(7, 15), (4, 11), (11, 11)], 'W'); tri(c, [(0, 7), (4, 4), (4, 11)], 'W'); tri(c, [(15, 7), (11, 4), (11, 11)], 'W')
@ui('up')
def _(c): tri(c, [(7, 1), (1, 8), (14, 8)], 'v'); c.rect(5, 8, 9, 14, 'v'); tri(c, [(7, 3), (4, 7), (7, 7)], 'F' if False else 'W')
@ui('down')
def _(c): tri(c, [(7, 14), (1, 7), (14, 7)], 'r'); c.rect(5, 1, 9, 7, 'r'); tri(c, [(7, 12), (4, 8), (7, 8)], 'W')
@ui('users')
def _(c):
    c.disc(5, 4.5, 2.6, 's'); c.rect(1, 8, 9, 14, 'a'); c.disc(5, 8, 3.6, 'a'); c.rect(1, 9, 9, 14, 'a')
    c.disc(11, 5.5, 2.3, 'S'); c.rect(9, 9, 15, 14, 'z'); c.disc(12, 9, 3, 'z'); c.rect(9, 10, 15, 14, 'z')
    c.rect(1, 14, 9, 14, 'Z')
@ui('gauge')
def _(c):
    c.disc(7.5, 10, 7, 'g'); c.disc(7.5, 10, 5.8, 'k'); c.rect(0, 11, 15, 15, '.')
    for x, y, col in ((2, 9, 'v'), (2, 6, 'v'), (4, 3, 'y'), (7, 2, 'y'), (10, 3, 'y'), (12, 6, 'r'), (13, 9, 'r')): c.p(x, y, col)
    c.line(7, 10, 11, 5, 'W'); c.rect(6, 9, 8, 10, 'W'); c.rect(0, 11, 15, 11, 'g')
@ui('clock')
def _(c): c.disc(7.5, 7.5, 6.5, 'W'); c.disc(7.5, 7.5, 5.4, 'n'); c.rect(7, 3, 7, 8, 'k'); c.rect(7, 8, 11, 8, 'k'); c.p(7, 2, 'r'); c.p(7, 13, 'g'); c.p(2, 8, 'g'); c.p(13, 8, 'g'); ring(c, 7.5, 7.5, 6.5, 'g', 1)
@ui('history')
def _(c):
    ring(c, 8.5, 7.5, 5.8, 'z', 1.6); c.rect(8, 4, 8, 8, 'W'); c.rect(8, 8, 11, 8, 'W'); c.rect(0, 0, 4, 6, '.'); tri(c, [(0, 5), (5, 5), (2, 9)], 'z'); c.rect(1, 3, 3, 6, 'z')
    c.rect(2, 6, 3, 8, 'z')
@ui('trash')
def _(c):
    c.rect(3, 4, 12, 14, 'g'); c.rect(3, 4, 3, 14, 'j'); c.rect(12, 4, 12, 14, 'h'); c.rect(2, 2, 13, 3, 'h'); c.rect(6, 0, 9, 1, 'h')
    for x in (5, 7, 9): c.rect(x, 6, x, 12, 'e')
@ui('copy')
def _(c): c.rect(1, 1, 8, 11, 'g'); c.rect(1, 1, 8, 1, 'j'); c.rect(6, 4, 14, 14, 'W'); c.rect(6, 4, 6, 14, 'j'); c.rect(8, 7, 12, 7, 'a'); c.rect(8, 9, 12, 9, 'a'); c.rect(8, 11, 11, 11, 'a')
@ui('paste')
def _(c): c.rect(2, 3, 13, 14, 'b'); c.rect(5, 1, 10, 4, 'h'); c.rect(6, 0, 9, 1, 'g'); c.rect(4, 6, 11, 13, 'W'); c.rect(5, 8, 10, 8, 'a'); c.rect(5, 10, 10, 10, 'a'); c.rect(5, 12, 8, 12, 'a')
@ui('random')
def _(c):
    c.line(1, 4, 6, 4, 'W'); c.line(6, 4, 10, 11, 'W'); c.line(10, 11, 12, 11, 'W'); c.line(1, 11, 5, 11, 'W'); c.line(5, 11, 7, 7, 'W'); c.line(9, 4, 12, 4, 'W')
    tri(c, [(15, 4), (11, 1), (11, 7)], 'z'); tri(c, [(15, 11), (11, 8), (11, 14)], 'z')
@ui('refresh')
def _(c):
    ring(c, 7.5, 7.5, 5.8, 'z', 1.8)
    for y in range(0, 6):
        for x in range(9, 16): c.p(x, y, '.')
    c.rect(11, 6, 12, 6, 'z') if False else None; tri(c, [(8, 0), (8, 7), (15, 3)], 'z'); c.rect(2, 5, 3, 6, 'z') if False else None
@ui('expand')
def _(c):
    for ox, oy, dx, dy in ((1, 1, 1, 1), (14, 1, -1, 1), (1, 14, 1, -1), (14, 14, -1, -1)):
        c.rect(min(ox, ox + 4 * dx), oy, max(ox, ox + 4 * dx), oy, 'W'); c.rect(ox, min(oy, oy + 4 * dy), ox, max(oy, oy + 4 * dy), 'W'); c.p(ox + dx, oy + dy, 'z')
    c.rect(6, 6, 9, 9, 'a'); c.rect(6, 6, 9, 6, 'z')
@ui('times')
def _(c): c.line(2, 2, 13, 13, 'r'); c.line(2, 3, 12, 13, 'r'); c.line(3, 2, 13, 12, 'r'); c.line(13, 2, 2, 13, 'r'); c.line(12, 2, 2, 12, 'r'); c.line(13, 3, 3, 13, 'r'); c.p(2, 2, 'f'); c.p(13, 2, 'f')
@ui('check')
def _(c): c.line(2, 8, 6, 12, 'v'); c.line(2, 7, 6, 11, 'v'); c.line(3, 8, 6, 11, 'v'); c.line(6, 12, 14, 3, 'v'); c.line(6, 11, 13, 3, 'v'); c.line(5, 12, 13, 4, 'v'); c.p(7, 11, 'F'); c.p(12, 4, 'F')
@ui('star')
def _(c):
    pts = []
    for i in range(10): a = -math.pi / 2 + i * math.pi / 5; r = 7 if i % 2 == 0 else 3; pts.append((7.5 + r * math.cos(a), 8 + r * math.sin(a)))
    for k in range(10):
        (a, b), (d, e) = pts[k], pts[(k + 1) % 10]
        tri(c, [(7, 8), (int(round(a)), int(round(b))), (int(round(d)), int(round(e)))], 'y')
    c.p(6, 5, 'F'); c.p(7, 4, 'F'); c.p(7, 8, 'F')
@ui('flag')
def _(c): c.rect(2, 1, 3, 15, 'o'); c.rect(4, 2, 14, 8, 'r'); c.rect(4, 2, 14, 2, 'f'); c.p(14, 5, '.'); c.p(14, 4, '.'); c.p(13, 5, '.'); c.rect(4, 7, 14, 8, 'R' if False else 'c')
@ui('map')
def _(c):
    c.rect(1, 2, 5, 13, 's'); c.rect(5, 3, 10, 14, 'S'); c.rect(10, 2, 14, 13, 's'); c.rect(2, 4, 4, 6, 'v'); c.rect(6, 6, 9, 9, 'a'); c.rect(11, 5, 13, 8, 'v'); c.rect(7, 11, 9, 12, 'v')
    c.line(5, 3, 5, 14, 'b'); c.line(10, 2, 10, 13, 'b'); c.p(12, 11, 'r')
@ui('cube')
def _(c): tri(c, [(7, 0), (0, 4), (14, 4)], 'W'); tri(c, [(7, 8), (0, 4), (14, 4)], 'i'); c.rect(1, 5, 7, 14, 'z'); c.rect(8, 5, 14, 14, 'Z'); c.rect(7, 5, 7, 14, 'W'); c.rect(1, 5, 1, 14, 'W')
@ui('cubes')
def _(c):
    for x, y in ((1, 8), (8, 8), (4, 2)):
        c.rect(x, y, x + 5, y + 5, 'z'); c.rect(x, y, x + 5, y, 'W'); c.rect(x + 5, y, x + 5, y + 5, 'Z'); c.rect(x, y + 5, x + 5, y + 5, 'Z')
@ui('plus_sq')
def _(c): c.rect(1, 1, 14, 14, 'a'); c.rect(1, 1, 14, 1, 'z'); c.rect(1, 14, 14, 14, 'Z'); c.rect(7, 3, 8, 12, 'W'); c.rect(3, 7, 12, 8, 'W')
@ui('warning')
def _(c): tri(c, [(7, 0), (0, 14), (15, 14)], 'y'); tri(c, [(7, 3), (3, 13), (12, 13)], 'F'); c.rect(7, 5, 8, 9, 'k'); c.rect(7, 11, 8, 12, 'k'); c.rect(0, 14, 15, 14, 'Y')
@ui('bomb')
def _(c): c.disc(6.5, 9.5, 5.2, 'e'); c.disc(6.5, 9.5, 4.2, 'k'); c.p(4, 7, 'g'); c.p(5, 6, 'j'); c.rect(9, 3, 10, 5, 'g'); c.line(10, 3, 13, 1, 'o'); c.p(14, 0, 'F'); c.p(13, 1, 'f'); c.p(14, 2, 'y'); c.p(12, 0, 'y')
@ui('skull')
def _(c):
    c.disc(7.5, 6.5, 5.6, 'W'); c.rect(4, 8, 11, 13, 'W'); c.rect(5, 11, 5, 13, 'j'); c.rect(7, 11, 7, 13, 'j'); c.rect(9, 11, 9, 13, 'j')
    c.rect(3, 5, 6, 8, 'k'); c.rect(9, 5, 12, 8, 'k'); c.p(7, 9, 'k'); c.p(8, 9, 'k'); c.p(4, 6, 'r'); c.p(10, 6, 'r')
@ui('link')
def _(c):
    c.rect(0, 2, 8, 6, 'W'); c.rect(2, 3, 6, 5, '.'); c.rect(7, 9, 15, 13, 'W'); c.rect(9, 10, 13, 12, '.')
    c.rect(5, 5, 10, 10, 'z'); c.rect(6, 6, 9, 9, 'a')
@ui('filter')
def _(c): tri(c, [(0, 1), (15, 1), (8, 8)], 'z'); c.rect(6, 7, 9, 14, 'z'); c.rect(0, 1, 15, 2, 'W'); c.rect(7, 8, 7, 13, 'Z') if False else None; c.rect(8, 9, 9, 14, 'Z')
@ui('keyboard')
def _(c):
    c.rect(0, 3, 15, 13, 'g'); c.rect(0, 3, 15, 3, 'j'); c.rect(0, 13, 15, 13, 'h')
    for y in (5, 8):
        for x in range(2, 14, 3): c.rect(x, y, x + 1, y + 1, 'W')
    c.rect(4, 11, 11, 11, 'W')
@ui('trophy')
def _(c):
    c.rect(4, 1, 11, 7, 'y'); c.rect(4, 1, 4, 7, 'F'); c.rect(11, 1, 11, 7, 'Y'); c.rect(5, 7, 10, 8, 'y'); c.rect(7, 9, 8, 11, 'Y'); c.rect(4, 12, 11, 14, 'y'); c.rect(4, 14, 11, 14, 'Y')
    c.rect(1, 2, 3, 5, 'y'); c.rect(1, 3, 2, 4, '.'); c.rect(12, 2, 14, 5, 'y'); c.rect(13, 3, 14, 4, '.'); c.rect(6, 3, 6, 4, 'W')
@ui('rocket')
def _(c):
    c.rect(6, 2, 9, 11, 'W'); c.rect(6, 2, 6, 11, 'n'); c.rect(9, 2, 9, 11, 'i'); tri(c, [(7, 0), (5, 4), (10, 4)], 'r'); c.rect(7, 0, 8, 3, 'r'); c.rect(6, 4, 9, 4, 'r')
    c.disc(7.5, 6.5, 1.3, 'z'); tri(c, [(5, 8), (5, 13), (2, 13)], 'r'); tri(c, [(10, 8), (10, 13), (13, 13)], 'r'); c.rect(6, 12, 9, 12, 'h'); c.rect(6, 13, 9, 14, 'f'); c.rect(7, 14, 8, 15, 'F')
@ui('arrows_h')
def _(c): c.rect(3, 7, 12, 8, 'W'); tri(c, [(0, 7), (5, 3), (5, 12)], 'W'); tri(c, [(15, 7), (10, 3), (10, 12)], 'W')
@ui('male')
def _(c): c.disc(7.5, 3.5, 2.7, 's'); c.rect(4, 7, 11, 11, 'a'); c.rect(4, 7, 4, 11, 'z'); c.rect(5, 11, 6, 15, 'h'); c.rect(9, 11, 10, 15, 'h'); c.rect(2, 7, 3, 11, 'a'); c.rect(12, 7, 13, 11, 'a')
@ui('balance')
def _(c):
    c.rect(7, 2, 8, 13, 'y'); c.rect(3, 13, 12, 14, 'Y'); c.rect(1, 3, 14, 3, 'y'); c.p(7, 1, 'F'); c.p(8, 1, 'F')
    for x in (1, 14): c.line(x, 3, x, 7, 'g')
    c.rect(0, 8, 3, 9, 'j'); c.rect(1, 10, 2, 10, 'j'); c.rect(12, 8, 15, 9, 'j'); c.rect(13, 10, 14, 10, 'j')
@ui('comment')
def _(c): c.rect(1, 2, 14, 10, 'W'); c.rect(1, 2, 14, 2, 'n'); tri(c, [(3, 10), (8, 10), (3, 14)], 'W'); c.rect(3, 5, 12, 5, 'a'); c.rect(3, 7, 9, 7, 'a')
@ui('share')
def _(c):
    c.line(4, 8, 11, 3, 'W'); c.line(4, 8, 11, 12, 'W'); c.disc(3.5, 8, 2.4, 'z'); c.disc(11.5, 3, 2.4, 'a'); c.disc(11.5, 12.5, 2.4, 'a'); c.p(3, 7, 'W')
@ui('gift')
def _(c):
    c.rect(2, 6, 13, 14, 'r'); c.rect(2, 6, 2, 14, 'f'); c.rect(1, 4, 14, 6, 'R' if False else 'f'); c.rect(7, 4, 8, 14, 'y'); c.rect(1, 5, 14, 5, 'F' if False else 'r')
    c.rect(4, 2, 6, 3, 'y'); c.rect(9, 2, 11, 3, 'y'); c.p(5, 1, 'y'); c.p(10, 1, 'y'); c.rect(7, 3, 8, 3, 'Y')
@ui('bullseye')
def _(c):
    c.disc(7.5, 7.5, 6.5, 'r'); c.disc(7.5, 7.5, 4.8, 'W'); c.disc(7.5, 7.5, 3.2, 'r'); c.disc(7.5, 7.5, 1.4, 'W'); c.line(8, 7, 14, 1, 'y'); c.p(13, 0, 'y'); c.p(15, 2, 'y')

assert set(ICONS) == set(UI_NAMES), set(UI_NAMES) ^ set(ICONS)
for _n in UI_NAMES: pixel_icons.icon('ui_' + _n, ICONS[_n].art())

# --- terrain swatches for the Terrain tab: one 16 px tile per ground type, three tones of the tile's own colour plus a feature or two -------------
TILES = [('Deep ocean', (22, 52, 104), 'water'), ('Shallows', (44, 100, 164), 'water'), ('Sand', (224, 206, 152), 'dunes'), ('Grassland', (116, 172, 82), 'grass'),
         ('Forest', (46, 110, 58), 'trees'), ('Hills', (146, 134, 104), 'hills'), ('Mountain', (108, 106, 112), 'peaks'), ('Snow peak', (236, 240, 246), 'peaks'),
         ('Lava', (242, 98, 24), 'lava'), ('Ash', (74, 68, 64), 'specks'), ('Tundra', (196, 206, 200), 'specks'), ('Swamp', (84, 112, 72), 'reeds'),
         ('Desert', (228, 190, 118), 'dunes'), ('Glowwood', (64, 150, 150), 'glow'), ('Blight', (92, 60, 104), 'spots'), ('Mycelium', (168, 108, 154), 'shrooms'), ('Great wall', (96, 90, 108), 'bricks')]

def _tone(c, k): return tuple(max(0, min(255, int(v * k))) for v in c)

def tile_icon(name, base, kind):
    c = Cv(16, 16)
    h = lambda x, y, s=0: ((x * 73856093) ^ (y * 19349663) ^ (s * 83492791)) & 255
    for y in range(16):
        for x in range(16):
            r = h(x, y)
            c.p(x, y, 'c' if r < 38 else 'b' if r < 90 else 'a')
    if kind == 'water':
        for y in (3, 8, 13):
            for x in range(16):
                if (x + y * 2) % 8 < 3: c.p(x, y, 'd')
    elif kind == 'grass':
        for x, y in ((2, 3), (7, 2), (12, 4), (4, 9), (10, 10), (14, 13), (1, 13)): c.p(x, y, 'd'); c.p(x, y + 1, 'd'); c.p(x - 1, y, 'd'); c.p(x + 1, y, 'd')
    elif kind == 'trees':
        for x, y in ((3, 8), (10, 6), (7, 13), (13, 12)):
            c.rect(x - 1, y, x + 1, y, 'd'); c.rect(x - 2, y + 1, x + 2, y + 2, 'd'); c.rect(x, y - 1, x, y - 1, 'd'); c.p(x, y + 3, 'b')
    elif kind == 'hills':
        for x, y in ((4, 5), (11, 9)): c.rect(x - 3, y + 1, x + 3, y + 2, 'd'); c.rect(x - 2, y, x + 2, y, 'd'); c.rect(x - 1, y - 1, x + 1, y - 1, 'd')
    elif kind == 'peaks':
        for x, y, w in ((4, 8, 4), (11, 11, 4), (8, 4, 3)):
            for i in range(w + 1): c.rect(x - w + i, y + i - w + 1 if False else y - w + i, x + w - i, y - w + i, 'd') if False else c.rect(x - i, y - w + i, x + i, y - w + i, 'd')
    elif kind == 'dunes':
        for y in (4, 9, 13):
            for x in range(16):
                if (x * 2 + y) % 9 < 4: c.p(x, y, 'd')
    elif kind == 'lava':
        for x, y in ((2, 2), (3, 3), (4, 3), (5, 4), (6, 5), (7, 5), (8, 6), (9, 7), (10, 7), (11, 8), (12, 9), (13, 9), (6, 9), (5, 10), (5, 11), (4, 12)): c.p(x, y, 'd')
    elif kind == 'specks':
        for x, y in ((2, 3), (9, 2), (5, 8), (12, 6), (3, 13), (10, 12), (14, 14)): c.p(x, y, 'd')
    elif kind == 'reeds':
        for x, y in ((3, 6), (9, 4), (12, 11), (6, 12)): c.rect(x, y, x, y + 3, 'd'); c.p(x, y - 1, 'c'); c.p(x + 1, y + 1, 'd')
        for x, y in ((6, 3), (1, 10), (12, 2)): c.rect(x, y, x + 2, y, 'c')
    elif kind == 'glow':
        for x, y in ((3, 3), (11, 4), (7, 8), (2, 12), (13, 12)): c.p(x, y, 'd'); c.p(x + 1, y, 'd'); c.p(x, y + 1, 'd')
    elif kind == 'spots':
        for x, y in ((4, 4), (11, 7), (6, 11)): c.disc(x, y, 1.6, 'd')
    elif kind == 'bricks':
        for y in range(16):
            for x in range(16): c.p(x, y, 'a')
        for y in (0, 4, 8, 12): c.rect(0, y + 3, 15, y + 3, 'd')
        for row, y in enumerate((0, 4, 8, 12)):
            for x in range(row % 2 * 4, 16, 8): c.rect(x + 3 if x + 3 < 16 else 15, y, x + 3 if x + 3 < 16 else 15, y + 2, 'd')
        for y in (0, 4, 8, 12): c.rect(0, y, 15, y, 'c')
    elif kind == 'shrooms':
        for x, y in ((4, 6), (11, 5), (8, 12)): c.rect(x - 2, y, x + 2, y + 1, 'd'); c.rect(x, y + 2, x, y + 3, 'c')
    key = 'i_t_' + name.lower().replace(' ', '_')
    pixel_icons.icon('t_' + name.lower().replace(' ', '_'), c.art(), a=base, b=_tone(base, 0.8), c=_tone(base, 1.18), d=_tone(base, 0.55 if sum(base) > 400 else 1.55))

for _n, _c, _k in TILES: tile_icon(_n, _c, _k)
