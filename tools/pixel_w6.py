# Toolbar icon for the Anoint power (levels): three rising gold chevrons under a spark (16 px, exported as assets/sprites/i_anoint.png).
from pixel_tools import tool

@tool('anoint')
def _(c):
    for k, y0 in enumerate((12, 8, 4)):
        col = 'y' if k < 2 else 'F'
        c.line(2, y0, 7, y0 - 3, col); c.line(8, y0 - 3, 13, y0, col)
        c.line(2, y0 + 1, 7, y0 - 2, 'Y'); c.line(8, y0 - 2, 13, y0 + 1, 'Y')
    c.p(7, 0, 'W'); c.p(8, 0, 'W'); c.p(6, 1, 'F'); c.p(9, 1, 'F')
