# W1 (civilisation and diplomacy): icons for the village plots, the alliance bond and the three god powers (Sow plot, Raise banner, Seal pact).
from pixel_world import Cv
import pixel_icons
from pixel_tools import tool
from pixel_ui import tri, ring

def icon(name, fn):
    c = Cv(16, 16); fn(c); pixel_icons.icon(name, c.art())

# --- plot icons (the Plots window) ---
def rebel(c):  # a torn banner on a broken chain
    c.rect(3, 1, 4, 14, 'o'); c.rect(5, 2, 13, 8, 'r'); c.rect(5, 2, 13, 2, 'f'); tri(c, [(13, 5), (9, 5), (13, 8)], '.'); c.line(7, 3, 11, 7, 'k'); c.line(11, 3, 7, 7, 'k')
    c.rect(1, 13, 7, 15, 'e')
icon('plot_rebel', rebel)
def culture(c):  # a rune tablet and a spark
    c.rect(3, 3, 12, 14, 'p'); c.rect(3, 3, 12, 4, 'P'); c.rect(5, 6, 6, 7, 'W'); c.rect(9, 6, 10, 7, 'W'); c.rect(5, 10, 10, 10, 'W'); c.p(7, 8, 'W'); c.p(8, 8, 'W')
    c.p(13, 1, 'F'); c.p(14, 2, 'y'); c.p(12, 2, 'y'); c.p(13, 3, 'y')
icon('plot_culture', culture)
def divide(c):  # one tablet split in two
    c.rect(1, 4, 6, 13, 'p'); c.rect(9, 4, 14, 13, 'P'); c.line(7, 3, 8, 14, 'W'); c.rect(2, 6, 4, 6, 'W'); c.rect(11, 8, 13, 8, 'W'); c.p(7, 8, 'F')
icon('plot_divide', divide)
def lang(c):  # a speech bubble with a glyph
    c.rect(2, 2, 13, 10, 'j'); c.rect(2, 2, 13, 2, 'W'); tri(c, [(4, 10), (8, 10), (4, 14)], 'j'); c.rect(5, 4, 6, 8, 'P'); c.rect(8, 4, 9, 5, 'P'); c.rect(8, 7, 11, 8, 'P'); c.rect(11, 4, 11, 5, 'P')
icon('plot_lang', lang)
def book(c):  # an open book and a quill
    c.rect(1, 5, 7, 13, 'w'); c.rect(8, 5, 14, 13, 'x'); c.rect(7, 4, 8, 13, 'c'); c.rect(2, 7, 6, 7, 'k'); c.rect(2, 9, 6, 9, 'k'); c.rect(9, 7, 13, 7, 'k'); c.rect(9, 9, 12, 9, 'k')
    c.line(11, 0, 14, 3, 'W'); c.line(10, 1, 13, 4, 'g'); c.p(10, 2, 'k')
icon('plot_book', book)
def pact(c):  # two clasped bands
    ring(c, 5.5, 8, 4.4, 'y', 1.8); ring(c, 10.5, 8, 4.4, 'Y', 1.8); c.disc(8, 8, 1.4, 'F'); c.p(8, 7, 'W')
icon('plot_pact', pact)

# --- god powers (toolbar) ---
@tool('sow_plot')
def _(c):  # a seed with a dagger: a scheme planted
    c.rect(7, 10, 8, 14, 'o'); c.disc(7.5, 6, 3.4, 'P'); c.disc(7.5, 6, 2, 'p'); c.rect(7, 2, 8, 2, 'F')
    c.line(2, 14, 6, 10, 'g'); c.line(3, 14, 6, 11, 'h'); c.rect(1, 13, 2, 15, 'c'); c.p(12, 4, 'r'); c.p(13, 5, 'r'); c.p(12, 6, 'r')
@tool('raise_banner')
def _(c):  # a standard planted in the ground
    c.rect(4, 1, 5, 14, 'o'); c.rect(6, 2, 13, 8, 'y'); c.rect(6, 2, 13, 2, 'F'); c.rect(6, 8, 13, 8, 'Y'); tri(c, [(13, 5), (10, 5), (13, 8)], '.'); c.disc(9, 5, 1.2, 'r')
    c.rect(1, 14, 8, 15, 'v'); c.p(4, 0, 'F')
@tool('seal_pact')
def _(c):  # a wax seal on a scroll
    c.rect(2, 2, 13, 11, 'w'); c.rect(2, 2, 13, 2, 'x'); c.rect(4, 4, 11, 4, 'k'); c.rect(4, 6, 9, 6, 'k'); c.disc(8, 11, 3.2, 'r'); c.disc(8, 11, 1.8, 'f'); c.p(8, 11, 'F'); tri(c, [(6, 13), (5, 15), (8, 14)], 'r'); tri(c, [(10, 13), (11, 15), (8, 14)], 'r')
