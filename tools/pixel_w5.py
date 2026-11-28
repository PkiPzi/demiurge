# Toolbar icons for worker W5's war powers: Raise levy, Send spy, Call ceasefire, Land host, Rally host (16 px, exported as assets/sprites/i_<name>.png).
from pixel_tools import tool, tri, ring

@tool('raise_levy')
def _(c):
    c.rect(7, 1, 8, 15, 'o'); c.rect(8, 2, 14, 7, 'r'); tri(c, [(14, 2), (14, 7), (11, 5)], 'i'); c.rect(8, 2, 14, 2, 'F'); c.p(9, 4, 'y'); c.rect(3, 12, 12, 14, 'g')
@tool('send_spy')
def _(c):
    c.rect(3, 2, 12, 4, 'i'); c.rect(1, 4, 14, 5, 'i'); c.rect(4, 6, 11, 11, 's'); c.rect(4, 7, 11, 8, 'i'); c.p(5, 7, 'y'); c.p(9, 7, 'y'); c.rect(3, 11, 12, 15, 'i'); c.rect(6, 11, 9, 12, 'S')
@tool('call_ceasefire')
def _(c):
    c.rect(3, 1, 4, 15, 'o'); c.rect(5, 2, 13, 8, 'W'); c.line(5, 8, 13, 8, 'j'); c.line(7, 3, 11, 7, 'j'); c.line(7, 7, 11, 3, 'j'); c.rect(1, 14, 8, 15, 'g')
@tool('land_host')
def _(c):
    c.rect(0, 12, 15, 15, 'b'); c.rect(0, 12, 15, 12, 'v'); tri(c, [(2, 9), (13, 9), (11, 13)], 'o'); c.rect(2, 9, 13, 10, 'o'); c.rect(7, 1, 7, 9, 'o'); tri(c, [(8, 2), (8, 8), (13, 8)], 'W'); c.p(3, 7, 'r'); c.p(3, 8, 'r'); c.p(4, 7, 'g')
@tool('rally_host')
def _(c):
    tri(c, [(1, 2), (14, 2), (7, 15)], 'a'); c.rect(1, 2, 14, 3, 'W'); c.line(7, 5, 7, 11, 'y'); c.line(4, 6, 10, 6, 'y'); c.p(7, 8, 'W'); c.line(5, 4, 5, 6, 'y')
