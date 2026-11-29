# Pixel-art toolbar icons for the original tools that had none (the toolbar fell back to a vector font glyph): Inspect, Pan, Hand, Raise/Lower land
# and the first wave of powers (Lightning ... Time warp). 16 px canvases, exported as assets/sprites/i_<lower-cased tool name>.png.
import math
from pixel_world import Cv
import pixel_icons
from pixel_ui import tri, ring

def tool(name):
    def deco(fn):
        c = Cv(16, 16); fn(c); pixel_icons.icon(name, c.art()); return fn
    return deco

def cloud(c, y=3, col='j', lo='g'):
    c.disc(5, y + 2, 3, col); c.disc(9, y + 1, 3.4, col); c.disc(12, y + 3, 2.4, col); c.rect(3, y + 3, 13, y + 5, col); c.rect(3, y + 5, 13, y + 5, lo)

@tool('inspect')
def _(c): ring(c, 6, 6, 5.2, 'W', 2); c.disc(6, 6, 3, 'z'); c.p(4, 4, 'W'); c.line(10, 10, 14, 14, 'o'); c.line(10, 11, 13, 14, 'b'); c.rect(5, 5, 7, 7, 'i')
@tool('pan')
def _(c):
    c.rect(7, 3, 8, 12, 'W'); c.rect(3, 7, 12, 8, 'W'); tri(c, [(7, 0), (4, 4), (11, 4)], 'W'); tri(c, [(7, 15), (4, 11), (11, 11)], 'W'); tri(c, [(0, 7), (4, 4), (4, 11)], 'W'); tri(c, [(15, 7), (11, 4), (11, 11)], 'W'); c.rect(6, 6, 9, 9, 'z')
@tool('hand')
def _(c):
    c.rect(4, 7, 11, 13, 's'); c.rect(4, 13, 11, 14, 'S')
    for x, top in ((4, 3), (6, 1), (8, 2), (10, 4)): c.rect(x, top, x + 1, 8, 's'); c.rect(x + 1, top, x + 1, 8, 'S')
    c.rect(1, 8, 4, 10, 's'); c.rect(1, 8, 3, 8, 'S'); c.p(0, 9, 's')
@tool('raise_land')
def _(c): c.rect(0, 12, 15, 15, 'b'); c.rect(0, 12, 15, 12, 'v'); tri(c, [(7, 3), (1, 12), (14, 12)], 'S'); tri(c, [(7, 3), (4, 8), (10, 8)], 'W'); c.rect(7, 0, 8, 1, 'v'); tri(c, [(7, 0), (5, 2), (10, 2)], 'v')
@tool('lower_land')
def _(c): c.rect(0, 3, 15, 4, 'v'); c.rect(0, 5, 15, 15, 'b'); c.rect(4, 5, 11, 11, 'c'); c.rect(5, 11, 10, 12, 'c'); c.rect(4, 5, 11, 5, 'k'); tri(c, [(7, 15), (3, 11), (12, 11)], 'r'); c.rect(6, 7, 9, 11, 'r')
@tool('whisper_of_war')
def _(c): c.rect(7, 1, 8, 14, 'o'); c.rect(2, 2, 7, 6, 'r'); c.rect(9, 7, 14, 11, 'a'); c.line(5, 8, 11, 5, 'y'); c.line(4, 6, 12, 10, 'F'); c.p(8, 7, 'W')
@tool('discord')
def _(c): ring(c, 4.5, 8, 3.6, 'a', 1.6); ring(c, 11.5, 8, 3.6, 'r', 1.6); c.line(6, 3, 9, 7, 'y'); c.line(9, 7, 6, 10, 'y'); c.line(6, 10, 9, 14, 'y'); c.p(8, 8, 'W')
@tool('unity')
def _(c): ring(c, 5.5, 8, 4.4, 'a', 1.8); ring(c, 10.5, 8, 4.4, 'v', 1.8); c.disc(8, 8, 1.6, 'F'); c.p(8, 7, 'W')
@tool('harmony')
def _(c): c.disc(7.5, 5, 3.6, 'W'); c.rect(2, 9, 13, 15, '.'); c.disc(7.5, 5, 2.3, 'i'); c.line(3, 11, 7, 14, 'v'); c.line(12, 11, 8, 14, 'v'); c.rect(7, 9, 8, 13, 'v'); c.p(3, 10, 'F'); c.p(12, 10, 'F'); c.rect(4, 11, 4, 11, 'v')
@tool('crown')
def _(c): c.rect(2, 8, 13, 13, 'y'); tri(c, [(2, 8), (2, 2), (6, 8)], 'y'); tri(c, [(5, 8), (7, 1), (10, 8)], 'y'); tri(c, [(9, 8), (13, 2), (13, 8)], 'y'); c.rect(2, 12, 13, 13, 'Y'); c.p(2, 2, 'F'); c.p(7, 1, 'F'); c.p(13, 2, 'F'); c.p(5, 10, 'r'); c.p(7, 10, 'z'); c.p(10, 10, 'r')
@tool('uprising')
def _(c): c.rect(7, 2, 8, 14, 'o'); c.rect(8, 2, 14, 7, 'r'); c.rect(8, 2, 14, 2, 'f'); c.rect(3, 9, 6, 13, 'e'); c.rect(2, 8, 7, 9, 'g'); c.line(9, 9, 13, 13, 'g'); c.line(12, 9, 8, 13, 'g')
@tool('gift_traits')
def _(c): c.rect(2, 6, 13, 14, 'p'); c.rect(1, 4, 14, 6, 'P'); c.rect(7, 4, 8, 14, 'y'); c.rect(4, 2, 6, 3, 'y'); c.rect(9, 2, 11, 3, 'y'); c.p(5, 1, 'F'); c.p(10, 1, 'F'); c.p(3, 9, 'W'); c.p(11, 11, 'W')
@tool('strip_traits')
def _(c): c.rect(2, 6, 13, 14, 'p'); c.rect(1, 4, 14, 6, 'P'); c.rect(7, 4, 8, 14, 'g'); c.line(2, 1, 13, 14, 'r'); c.line(3, 1, 14, 14, 'r'); c.line(13, 1, 2, 14, 'r'); c.line(12, 1, 1, 14, 'r')
@tool('lightning')
def _(c): cloud(c, 0, 'g', 'h'); tri(c, [(9, 5), (4, 11), (8, 11)], 'y'); tri(c, [(7, 10), (12, 10), (6, 15)], 'y'); c.p(8, 6, 'F'); c.p(7, 11, 'F')
@tool('fire')
def _(c): tri(c, [(8, 0), (3, 10), (13, 10)], 'f'); c.disc(8, 10, 5.2, 'f'); c.disc(8, 11, 3.8, 'F'); tri(c, [(8, 4), (5, 11), (11, 11)], 'F'); c.disc(8, 12, 2, 'W'); c.rect(2, 14, 13, 15, 'r')
@tool('rain')
def _(c):
    cloud(c, 0, 'j', 'g')
    for x, y in ((3, 9), (6, 11), (9, 9), (12, 11), (4, 13), (8, 14), (11, 14)): c.line(x, y, x - 1, y + 2, 'a'); c.p(x, y, 'z')
@tool('blessing')
def _(c):
    ring(c, 7.5, 3.5, 3.6, 'y', 1.6); c.rect(5, 7, 10, 15, 'W'); c.rect(4, 8, 11, 12, 'W'); c.rect(6, 7, 9, 8, 's'); c.rect(7, 13, 8, 15, 'i'); c.rect(1, 6, 3, 10, 'i'); c.rect(12, 6, 14, 10, 'i'); c.p(0, 5, 'W'); c.p(15, 5, 'W'); c.p(7, 0, 'F'); c.p(1, 2, 'F'); c.p(14, 2, 'F')
@tool('plague')
def _(c): c.disc(7.5, 8, 4.6, 'v'); c.disc(7.5, 8, 3, 'V'); [c.rect(x, y, x, y, 'v') for x, y in ((7, 1), (7, 2), (1, 7), (2, 7), (13, 7), (14, 7), (3, 3), (12, 3), (3, 12), (12, 12), (7, 14), (7, 15))]; c.p(6, 7, 'F'); c.p(9, 9, 'F')
@tool('madness')
def _(c): c.disc(7.5, 7.5, 6, 'p'); c.disc(7.5, 7.5, 4.5, 'P'); c.line(3, 7, 7, 3, 'z'); c.line(7, 3, 11, 8, 'z'); c.line(11, 8, 6, 12, 'z'); c.line(6, 12, 8, 8, 'z'); c.p(8, 8, 'W'); c.p(4, 11, 'F'); c.p(12, 4, 'F')
@tool('drought')
def _(c): c.rect(0, 10, 15, 15, 'S'); c.rect(0, 10, 15, 10, 's'); c.disc(7.5, 4, 3.3, 'y'); c.disc(7.5, 4, 2, 'F'); [c.p(round(7.5 + 5.5 * math.cos(a * math.pi / 4)), round(4 + 5.5 * math.sin(a * math.pi / 4)), 'y') for a in range(8)]; c.line(2, 11, 6, 15, 'b'); c.line(13, 11, 9, 15, 'b'); c.line(5, 13, 10, 13, 'b')
@tool('frost')
def _(c):
    for dx, dy in ((0, 1), (1, 0), (1, 1), (1, -1)): c.line(7 - 6 * dx, 7 - 6 * dy, 8 + 6 * dx, 8 + 6 * dy, 'i')
    c.disc(7.5, 7.5, 2, 'W'); c.disc(7.5, 7.5, 1, 'z')
    for x, y in ((7, 2), (8, 13), (2, 7), (13, 8)): c.rect(x - 1, y, x + 1, y, 'W')
@tool('acid_rain')
def _(c):
    cloud(c, 0, 'h', 'e')
    for x, y in ((3, 9), (6, 11), (9, 9), (12, 11), (4, 13), (8, 14), (11, 14)): c.line(x, y, x - 1, y + 2, 'v'); c.p(x, y, 'F')
@tool('smite')
def _(c):
    c.rect(0, 0, 15, 2, 'F'); c.rect(0, 0, 15, 0, 'W'); c.disc(3, 2, 2, 'y'); c.disc(12, 2, 2, 'y')
    tri(c, [(9, 2), (3, 9), (8, 9)], 'W'); tri(c, [(7, 8), (12, 8), (6, 15)], 'W'); c.line(8, 3, 4, 8, 'y'); c.line(9, 9, 8, 13, 'y'); c.p(3, 14, 'F'); c.p(11, 14, 'F'); c.p(1, 12, 'y'); c.p(14, 11, 'y')
@tool('meteor')
def _(c): c.line(14, 1, 5, 10, 'f'); c.line(15, 3, 7, 11, 'r'); c.line(13, 0, 4, 9, 'F'); c.disc(5, 11, 3.6, 'h'); c.disc(5, 11, 2.4, 'e'); c.p(4, 10, 'g'); c.p(6, 12, 'f'); c.p(3, 13, 'f'); c.p(8, 9, 'F')
@tool('bomb')
def _(c): c.disc(6.5, 9.5, 5.2, 'e'); c.disc(6.5, 9.5, 4.2, 'k'); c.p(4, 7, 'g'); c.p(5, 6, 'j'); c.rect(9, 3, 10, 5, 'g'); c.line(10, 3, 13, 1, 'o'); c.rect(13, 0, 15, 2, 'f'); c.p(14, 1, 'F'); c.p(12, 0, 'y'); c.p(15, 3, 'y')
@tool('earthquake')
def _(c):
    c.rect(0, 1, 6, 7, 'b'); c.rect(0, 1, 6, 1, 'v'); c.rect(9, 3, 15, 9, 'b'); c.rect(9, 3, 15, 3, 'v'); c.rect(0, 9, 5, 15, 'c'); c.rect(8, 11, 15, 15, 'c')
    c.line(7, 0, 8, 4, 'k'); c.line(8, 4, 6, 8, 'k'); c.line(6, 8, 7, 12, 'k'); c.line(7, 12, 6, 15, 'k'); c.rect(7, 1, 7, 14, 'k') if False else None
    c.p(7, 5, 'k'); c.p(8, 9, 'k'); c.p(7, 3, 'd'); c.p(2, 8, 'S'); c.p(12, 10, 'S'); c.p(6, 10, 'S')
@tool('volcano')
def _(c):
    tri(c, [(7, 4), (0, 15), (15, 15)], 'c'); tri(c, [(7, 4), (3, 12), (12, 12)], 'b'); c.rect(5, 4, 10, 5, 'f'); c.rect(6, 3, 9, 4, 'F'); c.line(7, 5, 6, 10, 'f'); c.line(9, 5, 10, 12, 'f')
    c.disc(7, 1.5, 1.6, 'f'); c.p(3, 2, 'r'); c.p(12, 1, 'r'); c.p(10, 0, 'F'); c.disc(11, 3, 1, 'f')
@tool('aegis')
def _(c): c.rect(2, 1, 13, 8, 'a'); tri(c, [(2, 8), (13, 8), (7, 15)], 'a'); c.rect(7, 1, 8, 14, 'z'); c.rect(2, 4, 13, 5, 'z'); c.rect(2, 1, 13, 1, 'W'); c.rect(2, 1, 2, 8, 'i')
@tool('fury')
def _(c): c.rect(7, 0, 8, 11, 'j'); c.rect(7, 0, 7, 11, 'W'); c.rect(4, 11, 11, 12, 'y'); c.rect(7, 12, 8, 15, 'o'); c.rect(2, 7, 4, 8, 'r'); c.rect(11, 7, 13, 8, 'r'); c.p(2, 6, 'f'); c.p(13, 6, 'f'); c.p(3, 5, 'F'); c.p(12, 5, 'F')
@tool('muse')
def _(c): c.rect(10, 2, 11, 11, 'y'); c.disc(8, 12, 2.6, 'y'); c.disc(8, 12, 1.3, 'F'); c.rect(10, 2, 14, 4, 'y'); c.p(13, 6, 'F'); c.p(2, 3, 'F'); c.p(4, 6, 'z'); c.p(1, 8, 'y')
@tool('venom')
def _(c): c.rect(5, 2, 10, 5, 'g'); c.rect(4, 5, 11, 14, 'j'); c.rect(5, 8, 10, 13, 'v'); c.rect(4, 14, 11, 14, 'h'); c.p(7, 10, 'F'); c.disc(7.5, 0, 1, 'v'); c.p(9, 11, 'V')
@tool('hex')
def _(c): c.disc(7.5, 7.5, 6.4, 'p'); c.disc(7.5, 7.5, 5.2, 'P'); c.rect(6, 3, 9, 12, 'F' if False else 'z'); c.rect(3, 6, 12, 9, 'z'); c.rect(6, 6, 9, 9, 'W'); c.p(4, 4, 'p'); c.p(11, 11, 'p')
@tool('monolith')
def _(c): c.rect(4, 2, 11, 14, 'e'); c.rect(4, 2, 5, 14, 'g'); c.rect(11, 2, 11, 14, 'k'); c.rect(4, 2, 11, 3, 'g'); c.rect(7, 5, 8, 11, 'z'); c.rect(6, 7, 9, 8, 'z'); c.rect(2, 14, 13, 15, 'h'); c.p(7, 6, 'W')
@tool('flood')
def _(c):
    c.rect(0, 9, 15, 15, 'a'); c.rect(0, 9, 15, 9, 'z')
    for x in (2, 6, 10, 14): c.p(x, 9, 'W'); c.rect(x - 1, 8, x, 8, 'z')
    c.rect(0, 3, 4, 8, 'b'); c.rect(0, 2, 4, 2, 'v'); c.rect(10, 4, 14, 8, 'S'); c.rect(11, 2, 13, 3, 'o'); c.line(1, 12, 6, 12, 'z'); c.line(8, 14, 13, 14, 'z')
@tool('tornado')
def _(c):
    for y, (x0, x1) in enumerate(((1, 14), (2, 13), (3, 12), (4, 11), (5, 10), (6, 9), (6, 9), (7, 9))):
        c.rect(x0 + (y % 2), y * 2, x1 - ((y + 1) % 2), y * 2, 'j' if y % 2 else 'W'); c.rect(x0 + 1, y * 2 + 1, x1 - 1, y * 2 + 1, 'g')
    c.p(7, 15, 'h'); c.p(12, 14, 'g')
@tool('locusts')
def _(c):
    for x, y in ((2, 3), (8, 2), (11, 8), (4, 9), (9, 12)):
        c.rect(x, y, x + 3, y + 1, 'v'); c.p(x + 4, y, 'V'); c.line(x + 1, y - 1, x + 2, y - 2, 'W'); c.p(x, y + 2, 'V'); c.p(x + 2, y + 2, 'V'); c.p(x + 4, y + 1, 'k')
@tool('verdant_surge')
def _(c): c.rect(0, 13, 15, 15, 'b'); c.rect(0, 13, 15, 13, 'V'); c.rect(7, 6, 8, 13, 'V'); c.disc(4.5, 6, 2.8, 'v'); c.disc(11, 5, 3, 'v'); c.disc(7.5, 3, 2.5, 'v'); c.p(4, 5, 'F'); c.p(10, 4, 'F'); c.p(7, 2, 'F')
@tool('oasis')
def _(c): c.rect(0, 11, 15, 15, 'S'); c.rect(2, 10, 13, 13, 'a'); c.rect(3, 10, 12, 10, 'z'); c.rect(3, 4, 3, 10, 'b'); c.rect(11, 5, 11, 10, 'b'); tri(c, [(3, 3), (0, 5), (6, 5)], 'v'); tri(c, [(3, 2), (1, 0), (6, 1)], 'v'); tri(c, [(11, 4), (8, 5), (14, 5)], 'v'); tri(c, [(11, 3), (9, 1), (14, 1)], 'v')
@tool('enchant')
def _(c): c.rect(7, 1, 8, 14, 'z'); c.rect(1, 7, 14, 8, 'z'); c.rect(6, 6, 9, 9, 'W'); c.rect(7, 4, 8, 11, 'W'); c.rect(4, 7, 11, 8, 'W'); c.p(3, 3, 'F'); c.p(12, 3, 'F'); c.p(3, 12, 'F'); c.p(12, 12, 'F'); c.p(2, 2, 'y'); c.p(13, 13, 'y')
@tool('cleanse')
def _(c): c.disc(7.5, 8, 5.5, 'z'); c.disc(7.5, 8, 4.2, 'W'); c.rect(7, 3, 8, 13, 'z'); c.rect(3, 7, 12, 8, 'z'); c.p(2, 2, 'F'); c.p(13, 2, 'F'); c.p(13, 13, 'F'); c.p(2, 13, 'F'); c.p(7, 0, 'W'); c.p(7, 15, 'W')
@tool('resurrect')
def _(c): c.rect(2, 8, 13, 15, 'h'); c.rect(2, 8, 13, 8, 'g'); c.rect(4, 11, 11, 15, 'k'); c.rect(7, 3, 8, 10, 'W'); c.rect(5, 5, 10, 6, 'W'); c.rect(7, 0, 8, 2, 'F'); c.p(3, 4, 'F'); c.p(12, 4, 'F'); c.p(4, 1, 'y'); c.p(11, 1, 'y')
@tool('shapeshift')
def _(c):
    c.disc(4.5, 7.5, 3.5, 'v'); c.disc(11, 7.5, 3.5, 'p'); tri(c, [(4, 12), (8, 15), (12, 12)], 'W'); c.rect(7, 6, 8, 9, 'F')
    tri(c, [(5, 1), (10, 1), (8, 4)], 'y'); c.p(3, 6, 'k'); c.p(5, 6, 'k'); c.p(10, 6, 'k'); c.p(12, 6, 'k')
@tool('banish')
def _(c): c.disc(7.5, 7.5, 6.4, 'r'); c.disc(7.5, 7.5, 4.8, 'k'); c.line(3, 12, 12, 3, 'r'); c.line(4, 12, 12, 4, 'r'); c.line(3, 11, 11, 3, 'r'); c.rect(6, 6, 9, 9, 'k') if False else None
@tool('stasis')
def _(c):
    tri(c, [(7, 1), (2, 7), (13, 7)], 'z'); tri(c, [(7, 14), (2, 8), (13, 8)], 'z'); c.rect(3, 7, 12, 8, 'Z'); c.rect(6, 3, 9, 5, 'W'); c.rect(6, 10, 9, 12, 'W'); c.rect(7, 5, 8, 10, 'i'); c.rect(1, 0, 14, 0, 'a'); c.rect(1, 15, 14, 15, 'a')
@tool('ward')
def _(c): c.disc(7.5, 7.5, 6.5, 'a'); c.disc(7.5, 7.5, 5.2, 'k'); ring(c, 7.5, 7.5, 5.2, 'z', 1); c.rect(7, 3, 8, 12, 'z'); c.rect(4, 6, 11, 6, 'z'); c.rect(5, 9, 10, 9, 'z'); c.p(7, 2, 'W'); c.p(4, 4, 'W')
@tool('charm')
def _(c): c.disc(5, 5, 3.3, 'P' if False else 'r'); c.disc(10.5, 5, 3.3, 'r'); tri(c, [(1.5, 6), (14, 6), (8, 14)], 'r'); c.rect(2, 5, 13, 7, 'r'); c.p(4, 3, 'W'); c.p(3, 4, 'W'); c.p(13, 1, 'y'); c.p(14, 3, 'y'); c.p(1, 1, 'y'); c.p(12, 12, 'y'); c.p(7, 8, 'F')
@tool('time_warp')
def _(c):
    c.rect(2, 0, 13, 1, 'y'); c.rect(2, 14, 13, 15, 'y'); tri(c, [(3, 2), (12, 2), (7, 8)], 'z'); tri(c, [(7, 8), (3, 13), (12, 13)], 'z'); c.rect(6, 7, 9, 8, 'z')
    tri(c, [(5, 3), (10, 3), (7, 6)], 'W'); tri(c, [(7, 10), (5, 12), (10, 12)], 'F'); c.rect(7, 8, 8, 10, 'F'); c.rect(2, 0, 2, 15, 'o'); c.rect(13, 0, 13, 15, 'o')
@tool('capital')
def _(c): c.rect(2, 8, 13, 13, 'y'); tri(c, [(2, 8), (2, 2), (6, 8)], 'y'); tri(c, [(5, 8), (7, 1), (10, 8)], 'y'); tri(c, [(9, 8), (13, 2), (13, 8)], 'y'); c.rect(2, 12, 13, 13, 'Y'); c.p(2, 2, 'F'); c.p(7, 1, 'F'); c.p(13, 2, 'F'); c.p(5, 10, 'r'); c.p(7, 10, 'z'); c.p(10, 10, 'r')
@tool('motto')
def _(c): c.rect(3, 2, 12, 13, 'x'); c.rect(2, 1, 13, 2, 'u'); c.rect(2, 13, 13, 14, 'u'); c.rect(1, 0, 2, 3, 'Y'); c.rect(13, 12, 14, 15, 'Y'); c.line(5, 5, 10, 5, 'c'); c.line(5, 7, 10, 7, 'c'); c.line(5, 9, 8, 9, 'c'); c.p(11, 10, 'r')
@tool('innovation')
def _(c): c.disc(7.5, 6, 4.6, 'y'); c.disc(7.5, 6, 3.2, 'F'); c.rect(5, 11, 10, 12, 'g'); c.rect(6, 13, 9, 14, 'h'); c.line(7, 4, 7, 8, 'W'); c.p(5, 3, 'W'); c.p(1, 6, 'y'); c.p(14, 6, 'y'); c.p(3, 1, 'y'); c.p(12, 1, 'y')

@tool('infernal_seeds')
def _(c): tri(c, [(8, 0), (3, 10), (13, 10)], 'k'); tri(c, [(8, 3), (5, 10), (11, 10)], 'r'); c.disc(8, 11, 4.2, 'k'); c.disc(8, 11, 2.6, 'f'); c.p(8, 10, 'F'); c.rect(2, 14, 13, 15, 'e'); c.p(4, 14, 'f'); c.p(10, 14, 'f')
@tool('corrupted_seeds')
def _(c): c.disc(8, 8, 6, 'P'); c.disc(8, 8, 4.5, 'p'); c.disc(8, 8, 2.2, 'k'); c.p(8, 8, 'r'); c.line(8, 0, 8, 3, 'p'); c.line(2, 3, 4, 5, 'p'); c.line(14, 3, 12, 5, 'p'); c.line(3, 14, 5, 12, 'P'); c.line(13, 14, 11, 12, 'P')
@tool('permafrost_seeds')
def _(c):
    c.line(8, 0, 8, 15, 'W'); c.line(1, 4, 14, 11, 'W'); c.line(14, 4, 1, 11, 'W'); c.disc(8, 8, 2, 'i'); c.p(8, 8, 'z')
    for x, y in ((8, 1), (8, 14), (2, 4), (13, 11), (13, 4), (2, 11)): c.p(x, y, 'i')
@tool('freeze')
def _(c): c.rect(3, 2, 12, 13, 'i'); c.rect(4, 3, 11, 12, 'z'); c.rect(4, 3, 6, 5, 'W'); c.rect(6, 6, 9, 11, 'b'); c.rect(6, 5, 9, 5, 's'); c.rect(3, 13, 12, 14, 'Z')
@tool('napalm')
def _(c): tri(c, [(8, 0), (1, 12), (15, 12)], 'f'); tri(c, [(8, 3), (4, 12), (12, 12)], 'F'); c.disc(5, 11, 2.8, 'r'); c.disc(11, 11, 2.8, 'r'); c.disc(8, 12, 3, 'f'); c.rect(1, 14, 14, 15, 'k')
@tool('atomic_bomb')
def _(c): c.disc(8, 4, 3.6, 'y'); c.disc(5, 6, 2.8, 'f'); c.disc(11, 6, 2.8, 'f'); c.rect(6, 7, 9, 13, 'f'); c.rect(7, 7, 8, 13, 'y'); c.rect(2, 13, 13, 15, 'g'); c.p(8, 3, 'W')
@tool('antimatter_bomb')
def _(c): c.disc(8, 8, 6.4, 'k'); c.disc(8, 8, 4.6, 'P'); c.disc(8, 8, 2.6, 'k'); ring(c, 8, 8, 7, 'p', 1); c.p(8, 8, 'W'); c.p(3, 3, 'p'); c.p(13, 13, 'p'); c.p(13, 3, 'p'); c.p(3, 13, 'p')
@tool('tsar_bomb')
def _(c): c.disc(8, 5, 5, 'r'); c.disc(8, 5, 3.4, 'f'); c.disc(8, 5, 1.8, 'F'); c.rect(5, 9, 10, 14, 'g'); c.rect(6, 9, 9, 14, 'M'); c.rect(7, 14, 8, 15, 'h'); c.p(4, 12, 'e'); c.p(11, 12, 'e'); c.line(0, 15, 15, 15, 'f')
@tool('infinity_coin')
def _(c): c.disc(7.5, 7.5, 6.6, 'Y'); c.disc(7.5, 7.5, 5.4, 'y'); ring(c, 4.6, 7.5, 2.1, 'k', 1); ring(c, 10.4, 7.5, 2.1, 'k', 1); c.p(2, 3, 'W'); c.p(3, 2, 'W')
@tool('crab_bomb')
def _(c): c.rect(4, 6, 11, 10, 'r'); c.rect(5, 5, 10, 5, 'r'); c.p(5, 4, 'W'); c.p(10, 4, 'W'); c.rect(1, 4, 3, 7, 'r'); c.rect(12, 4, 14, 7, 'r'); c.line(3, 11, 1, 13, 'r'); c.line(5, 11, 4, 14, 'r'); c.line(10, 11, 11, 14, 'r'); c.line(12, 11, 14, 13, 'r'); c.p(7, 7, 'k'); c.p(8, 7, 'k')
@tool('zombie_infection')
def _(c): c.disc(8, 6, 5, 'v'); c.disc(8, 6, 3.6, 'V'); c.rect(5, 5, 6, 6, 'k'); c.rect(9, 5, 10, 6, 'k'); c.rect(6, 9, 10, 9, 'k'); c.line(7, 9, 7, 10, 'W'); c.line(9, 9, 9, 10, 'W'); c.rect(4, 11, 11, 15, 'V'); c.rect(2, 11, 3, 13, 'v'); c.rect(12, 11, 13, 13, 'v')

from pixel_buildings import BART as _BART
for _tool, _sp in (('ice_tower', 'ice'), ('flame_tower', 'flame'), ('angle_tower', 'angle'), ('biomass', 'biomass'), ('super_pumpkin', 'pumpkin'), ('beehive', 'hive'),
                   ('desire_tower', 'desire'), ('golden_brain', 'goldbrain'), ('corrupted_brain', 'corrbrain')):
    pixel_icons.icon(_tool, _BART['b_sp_' + _sp])
@tool('reforge')
def _(c): c.rect(2, 9, 13, 11, 'g'); c.rect(4, 11, 11, 14, 'h'); c.rect(3, 14, 12, 15, 'e'); c.rect(9, 2, 10, 8, 'o'); c.rect(7, 1, 12, 3, 'M'); c.p(5, 7, 'F'); c.p(4, 5, 'y'); c.p(6, 4, 'F'); c.p(12, 6, 'f')
@tool('possess')
def _(c): c.disc(8, 7, 5.5, 'P'); c.disc(8, 7, 4, 'p'); c.rect(5, 6, 6, 7, 'r'); c.rect(9, 6, 10, 7, 'r'); c.rect(6, 10, 10, 10, 'k'); c.line(2, 14, 5, 12, 'p'); c.line(13, 14, 10, 12, 'p'); c.p(8, 1, 'P'); c.p(3, 3, 'p'); c.p(13, 3, 'p')
@tool('paradox_seeds')
def _(c): c.rect(3, 1, 12, 2, 'W'); c.rect(3, 13, 12, 14, 'W'); tri(c, [(3, 2), (12, 2), (8, 7)], 'y'); tri(c, [(3, 13), (12, 13), (8, 8)], 'p'); c.rect(8, 7, 8, 8, 'F')
@tool('singularity_seeds')
def _(c): c.disc(8, 8, 6.5, 'k'); c.disc(8, 8, 4.5, 'Z'); c.disc(8, 8, 2.6, 'k'); c.p(8, 8, 'z'); ring(c, 8, 8, 6, 'z', 1)
@tool('lemon_seeds')
def _(c): c.disc(7.5, 8, 5.5, 'y'); c.disc(7.5, 8, 4.2, 'F'); c.rect(7, 1, 8, 3, 'V'); tri(c, [(8, 2), (13, 1), (10, 4)], 'v'); c.p(5, 6, 'W'); c.p(6, 5, 'W')
@tool('arcane_desert_seeds')
def _(c): c.rect(0, 11, 15, 15, 's'); c.rect(0, 11, 15, 11, 'S'); tri(c, [(8, 1), (4, 11), (12, 11)], 'p'); tri(c, [(8, 3), (6, 11), (10, 11)], 'P'); c.p(8, 5, 'z'); c.p(3, 8, 'p'); c.p(13, 8, 'p')
@tool('grey_goo')
def _(c): c.disc(8, 9, 6, 'h'); c.disc(5, 6, 3, 'g'); c.disc(11, 7, 3, 'g'); c.disc(8, 10, 3.5, 'g'); c.p(6, 8, 'k'); c.p(10, 8, 'k'); c.rect(7, 12, 9, 12, 'k'); c.p(3, 14, 'h'); c.p(13, 14, 'h')
@tool('mush_spores')
def _(c): c.rect(4, 3, 11, 7, 'r'); c.rect(5, 2, 10, 2, 'r'); c.p(6, 4, 'W'); c.p(9, 5, 'W'); c.p(8, 3, 'W'); c.rect(6, 8, 9, 13, 'n'); c.p(2, 10, 'F'); c.p(13, 11, 'F'); c.p(3, 14, 'f'); c.p(12, 14, 'f')

@tool('dispel')
def _(c): c.disc(8, 8, 6, 'P'); c.disc(8, 8, 4.4, 'p'); c.line(3, 3, 13, 13, 'W'); c.line(4, 3, 13, 12, 'W'); c.line(13, 3, 3, 13, 'W'); c.line(12, 3, 3, 12, 'W'); c.p(8, 8, 'z')
@tool('divine_light')
def _(c):
    c.line(8, 0, 8, 15, 'y'); c.line(0, 8, 15, 8, 'y'); c.line(2, 2, 13, 13, 'F'); c.line(13, 2, 2, 13, 'F'); c.disc(8, 8, 3.6, 'W'); c.disc(8, 8, 2, 'F')

@tool('poke')
def _(c): c.rect(7, 6, 12, 14, 's'); c.rect(7, 5, 8, 8, 's'); c.rect(7, 2, 8, 8, 's'); c.rect(8, 6, 9, 14, 'S'); c.line(7, 2, 7, 6, 's'); c.rect(3, 6, 6, 8, 's'); c.p(1, 4, 'y'); c.p(3, 2, 'y'); c.p(5, 1, 'F'); c.p(1, 8, 'F')

# Worker 2 (creatures and reproduction): Hatch eggs, Seed spores, Uplift, Fertility.
@tool('hatch_eggs')
def _(c): c.disc(8, 9, 5, 'W'); c.rect(3, 9, 12, 12, 'W'); c.rect(4, 12, 11, 13, 'i'); c.line(3, 7, 5, 5, 'o'); c.line(5, 5, 7, 7, 'o'); c.line(7, 7, 9, 5, 'o'); c.line(9, 5, 11, 7, 'o'); c.line(11, 7, 13, 5, 'o'); c.disc(8, 4, 2, 'y'); c.p(9, 3, 'F'); c.p(10, 4, 'r')
@tool('seed_spores')
def _(c): c.disc(8, 6, 5, 'r'); c.rect(3, 6, 12, 8, 'r'); c.rect(6, 8, 9, 13, 'W'); c.rect(5, 13, 10, 14, 'i'); c.p(5, 4, 'W'); c.p(9, 3, 'W'); c.p(11, 6, 'W'); c.p(7, 6, 'W'); c.p(2, 1, 'v'); c.p(13, 2, 'v'); c.p(14, 10, 'v'); c.p(1, 11, 'v')
@tool('uplift')
def _(c): tri(c, [(8, 0), (2, 7), (14, 7)], 'y'); c.rect(6, 7, 9, 12, 'y'); c.rect(4, 14, 11, 15, 'W'); c.p(3, 2, 'F'); c.p(13, 3, 'F'); c.p(1, 9, 'F'); c.p(14, 10, 'F'); c.line(8, 2, 8, 6, 'F')
@tool('fertility')
def _(c): c.disc(5, 5, 3.2, 'r'); c.disc(10, 5, 3.2, 'r'); tri(c, [(2, 6), (13, 6), (7.5, 14)], 'r'); c.p(4, 4, 'F'); c.p(5, 3, 'F'); c.p(12, 11, 'y'); c.p(13, 12, 'y'); c.p(12, 13, 'y'); c.p(11, 12, 'y')
# --- Worker 3: items, crafting and economy ---
@tool('transmutation')
def _(c): c.rect(2, 10, 13, 11, 'g'); c.rect(4, 12, 11, 14, 'h'); c.rect(3, 14, 12, 15, 'e'); ring(c, 8, 5, 3.6, 'p', 1.4); c.disc(8, 5, 1.5, 'F'); c.p(3, 2, 'y'); c.p(13, 3, 'y'); c.p(8, 0, 'W')
@tool('divine_reforge')
def _(c): c.rect(2, 10, 13, 11, 'g'); c.rect(4, 12, 11, 14, 'h'); c.rect(3, 14, 12, 15, 'e'); c.line(8, 0, 8, 8, 'y'); c.line(4, 4, 12, 4, 'y'); c.disc(8, 4, 2, 'W'); c.p(8, 4, 'F'); c.p(3, 1, 'F'); c.p(13, 1, 'F'); c.p(3, 8, 'y'); c.p(13, 8, 'y')
@tool('mint')
def _(c): c.disc(6, 9, 5, 'Y'); c.disc(6, 9, 4, 'y'); c.rect(5, 6, 6, 12, 'F'); c.rect(4, 7, 7, 7, 'F'); c.rect(4, 11, 7, 11, 'F'); c.disc(12, 5, 3, 'Y'); c.disc(12, 5, 2.2, 'y'); c.p(12, 4, 'F'); c.p(12, 6, 'F')
@tool('thieves')
def _(c): c.disc(8, 8, 6, 'k'); c.rect(3, 6, 12, 9, 'W'); c.rect(4, 7, 6, 8, 'k'); c.rect(9, 7, 11, 8, 'k'); c.p(5, 7, 'y'); c.p(10, 7, 'y'); c.rect(5, 11, 10, 12, 'g'); c.line(6, 1, 9, 3, 'r')
