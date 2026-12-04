# Pixel art for items, crafting and equipment slots: an icon for every item family and tier (6 slots x 4 doctrines x 5 tiers = 120, i_it_<slot>_<doctrine>_<tier>),
# empty-slot silhouettes, the loot pile, the workshop building and the icons of the loot powers. Imported by pixel_art.py.
# Every icon is drawn on a 16 px canvas (the Cv class of pixel_world.py): the shape tells the item, the palette tells the doctrine and the tier
# (hide, bronze, iron, steel, starsteel; brass to chrome to titanium; lilac to star-white to aurora; teal to plasma to singularity), and gems and sparkles grow with the tier.
from pixel_buildings import BP, BART, BPAL
import pixel_icons
from pixel_world import Cv

SLOTS = ['weapon', 'armor', 'helm', 'boots', 'ring', 'amulet']
DOCS = ['martial', 'tech', 'arcane', 'alien']

# light, mid, dark metal for each doctrine and tier; gem and its highlight per doctrine
METAL = [
    [((176, 140, 96), (128, 94, 60), (84, 58, 38)), ((226, 160, 92), (190, 112, 56), (120, 70, 36)), ((200, 204, 214), (140, 146, 160), (84, 88, 104)), ((236, 244, 252), (170, 190, 214), (100, 116, 146)), ((255, 236, 170), (232, 190, 96), (150, 104, 48))],
    [((178, 150, 110), (130, 106, 76), (84, 66, 50)), ((224, 188, 110), (176, 136, 70), (110, 82, 44)), ((214, 224, 232), (150, 166, 180), (90, 104, 120)), ((250, 252, 255), (196, 214, 232), (120, 146, 176)), ((200, 244, 255), (110, 190, 232), (52, 110, 160))],
    [((204, 180, 236), (150, 120, 200), (96, 72, 148)), ((222, 196, 250), (170, 130, 224), (110, 76, 170)), ((236, 216, 255), (190, 150, 246), (126, 90, 196)), ((255, 244, 255), (226, 190, 255), (160, 116, 230)), ((255, 250, 255), (255, 214, 244), (196, 140, 255))],
    [((160, 226, 214), (96, 176, 164), (56, 116, 112)), ((176, 244, 226), (100, 204, 180), (60, 140, 128)), ((196, 255, 236), (110, 232, 196), (66, 160, 140)), ((236, 255, 246), (150, 255, 220), (80, 190, 160)), ((210, 255, 250), (255, 150, 240), (110, 60, 190))],
]
GEM = [((236, 70, 70), (255, 170, 160)), ((90, 220, 255), (210, 250, 255)), ((190, 110, 255), (244, 210, 255)), ((150, 255, 90), (230, 255, 190))]
WOOD = (122, 88, 52)


def pal(d, t):
    a, b, c = METAL[d][t]
    g, G = GEM[d]
    return dict(a=a, b=b, c=c, g=g, G=G, h=WOOD, l=(96, 66, 44), k=(40, 30, 34), w=(255, 255, 255))


def sparkle(c, t, x, y):
    if t >= 3:
        c.p(x, y, 'w'); c.p(x - 1, y, 'G'); c.p(x + 1, y, 'G'); c.p(x, y - 1, 'G'); c.p(x, y + 1, 'G')


# ---- weapon ------------------------------------------------------------------------------------------------------------------------------
def weapon(d, t):
    c = Cv()
    if d == 0:
        if t == 0:   # club
            c.line(4, 12, 11, 4, 'h'); c.line(5, 12, 12, 4, 'l'); c.disc(11, 4, 2.2, 'h'); c.p(10, 3, 'l'); c.p(12, 5, 'l'); c.line(3, 13, 4, 12, 'c')
        else:        # sword, a longer blade and a jewelled hilt with tier
            c.line(5, 10, 13 - 0, 2, 'b'); c.line(6, 10, 13, 3, 'a'); c.line(4, 8, 8, 12, 'c'); c.line(4, 9, 7, 12, 'b')
            c.line(2, 14, 5, 11, 'h'); c.p(1, 15, 'c')
            if t >= 2: c.p(6, 10, 'g'); c.p(3, 12, 'g')
            if t >= 3: c.line(6, 8, 11, 3, 'w')
            if t == 4: c.line(7, 9, 12, 3, 'G'); c.p(2, 13, 'g'); c.p(13, 1, 'w')
    elif d == 1:     # crossbow / musket / carbine / repeater: a stock and a barrel that grow longer
        n = 5 + min(t, 3) * 2
        c.rect(1, 9, 5, 11, 'h'); c.rect(2, 11, 4, 13, 'h'); c.rect(5, 9, 5 + n, 10, 'b'); c.rect(5, 8, 5 + n, 8, 'a'); c.rect(5, 11, 8, 11, 'c')
        if t == 0:
            c.line(11, 5, 11, 13, 'c'); c.line(11, 5, 14, 9, 'a'); c.line(11, 13, 14, 9, 'a')
        else:
            c.p(5 + n, 9, 'c'); c.rect(7, 6, 8, 7, 'g' if t >= 2 else 'c')
        if t >= 3: c.rect(9, 11, 11, 12, 'c')
        if t == 4: c.rect(5, 7, 5 + n, 7, 'g'); c.p(4, 9, 'G')
    elif d == 2:     # staves: a hedge staff to an archmage's staff with a great orb
        c.line(3, 14, 11, 5, 'h'); c.line(4, 14, 12, 5, 'l')
        r = 1.2 + min(t, 3) * 0.55
        c.disc(12, 4, r + 0.6, 'c'); c.disc(12, 4, r, 'g'); c.p(11, 3, 'G')
        if t >= 1: c.line(9, 6, 8, 3, 'a'); c.line(14, 7, 15, 4, 'a')
        if t == 4: c.p(8, 2, 'g'); c.p(15, 8, 'g'); c.p(9, 7, 'G')
        sparkle(c, t, 14, 1)
    else:            # plasma pistol to disintegrator
        n = 4 + min(t, 3) * 2
        c.rect(2, 8, 6, 12, 'b'); c.rect(3, 12, 5, 14, 'c'); c.rect(6, 8, 6 + n, 10, 'a'); c.rect(6, 11, 8, 11, 'c')
        c.rect(7, 9, 5 + n, 9, 'g'); c.p(6 + n, 9, 'G'); c.p(6 + n + 1, 9, 'g')
        if t >= 2: c.rect(9, 6, 10, 7, 'b')
        if t >= 3: c.rect(12, 6, 13, 7, 'g'); sparkle(c, t, 14, 12)
        if t == 4: c.rect(6, 12, 6 + n - 2, 12, 'g'); c.p(6 + n - 2, 9, 'w'); c.rect(3, 6, 5, 7, 'a')
    return c


# ---- armour ------------------------------------------------------------------------------------------------------------------------------
def armor(d, t):
    c = Cv()
    if d == 0:       # jerkin, then mail, plate, harness
        c.rect(4, 3, 11, 13, 'b'); c.rect(2, 3, 4, 6, 'a'); c.rect(11, 3, 13, 6, 'a'); c.rect(6, 2, 9, 3, 'k'); c.rect(4, 13, 11, 14, 'c')
        c.line(8, 4, 8, 13, 'c')
        if t >= 1:
            for y in (6, 9, 12): c.line(4, y, 11, y, 'a')
        if t >= 2: c.rect(2, 3, 3, 4, 'g'); c.rect(12, 3, 13, 4, 'g')
        if t >= 3: c.rect(7, 7, 9, 9, 'w'); c.p(8, 8, 'g')
        if t == 4: c.rect(2, 3, 3, 4, 'w'); c.rect(12, 3, 13, 4, 'w'); c.line(4, 14, 11, 14, 'g'); c.rect(7, 4, 9, 5, 'g')
    elif d == 1:     # padded vest, coat, composite, powered frame
        c.rect(4, 3, 11, 13, 'b'); c.rect(3, 3, 4, 6, 'a'); c.rect(11, 3, 12, 6, 'a'); c.rect(6, 2, 9, 3, 'k')
        c.line(5, 3, 10, 13, 'c'); c.line(10, 3, 5, 13, 'c'); c.rect(7, 7, 8, 8, 'g')
        for y in range(5, 13, 3): c.p(4, y, 'a'); c.p(11, y, 'a')
        if t >= 2: c.rect(2, 2, 5, 4, 'a'); c.rect(10, 2, 13, 4, 'a')
        if t >= 3: c.rect(1, 6, 2, 12, 'c'); c.rect(13, 6, 14, 12, 'c'); c.rect(7, 7, 8, 8, 'G')
        if t == 4: c.rect(7, 4, 8, 5, 'G'); c.line(1, 3, 1, 5, 'g'); c.line(14, 3, 14, 5, 'g'); c.rect(6, 10, 9, 11, 'g')
    elif d == 2:     # cloak, robe, mantle, aegis vestments
        c.rect(5, 3, 10, 12, 'b'); c.line(4, 13, 11, 13, 'c'); c.rect(3, 12, 12, 14, 'a')
        c.rect(4, 3, 4, 12, 'a'); c.rect(11, 3, 11, 12, 'a'); c.rect(6, 2, 9, 3, 'c')
        c.line(8, 4, 8, 13, 'c'); c.p(8, 5, 'g')
        if t >= 1: c.line(5, 13, 10, 13, 'g')
        if t == 4: c.rect(5, 3, 10, 3, 'g'); c.p(8, 8, 'w'); c.line(3, 14, 12, 14, 'g'); c.line(8, 6, 8, 12, 'w')
        if t >= 2: c.rect(3, 3, 5, 4, 'g'); c.rect(10, 3, 12, 4, 'g')
        sparkle(c, t, 13, 8)
    else:            # deflector vest to phase armour
        c.rect(4, 3, 11, 13, 'b'); c.rect(2, 3, 4, 5, 'a'); c.rect(11, 3, 13, 5, 'a'); c.rect(6, 2, 9, 3, 'c')
        c.disc(8, 8, 2.2 + 0.3 * t, 'c'); c.disc(8, 8, 1.4 + 0.3 * t, 'g'); c.p(7, 7, 'G')
        c.line(4, 13, 11, 13, 'c')
        if t >= 2: c.line(4, 5, 4, 12, 'g'); c.line(11, 5, 11, 12, 'g')
        if t == 4: c.disc(8, 8, 0.9, 'w'); c.line(2, 6, 2, 12, 'g'); c.line(13, 6, 13, 12, 'g')
        sparkle(c, t, 13, 9)
    return c


# ---- helmet ------------------------------------------------------------------------------------------------------------------------------
def helm(d, t):
    c = Cv()
    if d == 0:       # cap, helm, helm with a nasal and plume, greathelm
        c.disc(8, 8, 5, 'b'); c.rect(3, 9, 12, 13, 'b'); c.rect(3, 8, 12, 8, 'a'); c.rect(4, 14, 11, 14, 'c'); c.line(8, 6, 8, 13, 'c')
        c.rect(5, 9, 10, 10, 'k')
        if t >= 1: c.rect(3, 7, 12, 7, 'a')
        if t >= 2: c.line(8, 3, 8, 1, 'g'); c.p(9, 1, 'g'); c.p(7, 2, 'g')
        if t >= 3: c.rect(6, 3, 10, 4, 'w'); c.line(5, 11, 10, 11, 'k')
        if t == 4: c.rect(4, 5, 11, 5, 'g'); c.line(8, 2, 8, 0, 'g'); c.p(7, 1, 'G'); c.p(9, 1, 'G')
    elif d == 1:     # goggled cap to tactical helm with a visor
        c.disc(8, 8, 5, 'b'); c.rect(3, 9, 12, 12, 'b'); c.rect(3, 12, 12, 13, 'c')
        c.rect(3, 8, 12, 10, 'k'); c.disc(5.5, 9, 1.8, 'g'); c.disc(10.5, 9, 1.8, 'g'); c.p(5, 8, 'G'); c.p(10, 8, 'G')
        if t >= 1: c.rect(7, 6, 8, 7, 'a')
        if t >= 2: c.line(13, 6, 14, 2, 'c'); c.p(14, 1, 'g')
        if t >= 3: c.rect(3, 8, 12, 9, 'g'); c.rect(6, 4, 9, 4, 'w')
        if t == 4: c.line(2, 6, 3, 2, 'c'); c.p(2, 1, 'g'); c.rect(5, 12, 10, 12, 'g')
    elif d == 2:     # scholar's cap to the crown of insight
        c.rect(4, 7, 11, 13, 'b'); c.rect(3, 12, 12, 13, 'c'); c.rect(5, 5, 10, 6, 'b')
        c.disc(8, 10, 1.4 + 0.2 * t, 'g'); c.p(7, 9, 'G')
        if t >= 1: c.line(4, 5, 4, 3, 'a'); c.line(8, 4, 8, 2, 'a'); c.line(11, 5, 11, 3, 'a')
        if t >= 2:
            for x in (4, 8, 11): c.p(x, 2, 'g')
        if t == 4: c.line(2, 6, 2, 3, 'a'); c.line(13, 6, 13, 3, 'a'); c.p(2, 2, 'g'); c.p(13, 2, 'g'); c.line(4, 11, 11, 11, 'g')
        sparkle(c, t, 8, 1)
    else:            # filter mask, sensor crown, halo, mind-lens
        c.disc(8, 9, 4.5, 'b'); c.rect(4, 12, 11, 14, 'c'); c.disc(8, 8, 2.4, 'k'); c.disc(8, 8, 1.4, 'g'); c.p(7, 7, 'G')
        if t >= 1: c.line(4, 4, 2, 2, 'a'); c.line(11, 4, 13, 2, 'a')
        if t >= 2: c.line(3, 2, 12, 2, 'g')
        if t >= 3: c.line(4, 5, 11, 5, 'w'); sparkle(c, t, 8, 2)
        if t == 4: c.line(2, 4, 2, 9, 'g'); c.line(13, 4, 13, 9, 'g'); c.line(3, 1, 12, 1, 'g')
    return c


# ---- boots -------------------------------------------------------------------------------------------------------------------------------
def boots(d, t):
    c = Cv()
    c.rect(5, 2, 9, 11, 'b'); c.rect(5, 10, 13, 13, 'b'); c.rect(4, 13, 14, 14, 'c'); c.rect(5, 2, 9, 3, 'a'); c.rect(10, 11, 13, 11, 'a')
    if d == 0:
        if t >= 1: c.line(5, 6, 9, 6, 'a')
        if t >= 2: c.line(5, 8, 9, 8, 'a'); c.rect(5, 2, 9, 2, 'g')
        if t >= 3: c.line(5, 4, 9, 4, 'w')
        if t == 4: c.line(5, 5, 9, 5, 'g'); c.rect(2, 14, 3, 14, 'g'); c.line(10, 12, 13, 12, 'g')
    elif d == 1:     # spring and pistons
        c.line(3, 14, 3, 11, 'a'); c.p(2, 12, 'c'); c.p(4, 12, 'c'); c.p(2, 10, 'c'); c.p(4, 10, 'c')
        c.rect(6, 6, 8, 7, 'g')
        if t >= 2: c.line(10, 3, 12, 3, 'g')
        if t >= 3: c.rect(2, 14, 4, 15, 'g'); sparkle(c, t, 11, 5)
        if t == 4: c.line(6, 10, 12, 10, 'g'); c.line(12, 1, 13, 3, 'g')
    elif d == 2:     # wings
        c.line(10, 3, 14, 1, 'a'); c.line(10, 4, 14, 3, 'a'); c.line(10, 5, 13, 5, 'g')
        c.p(7, 6, 'g'); c.p(7, 8, 'G')
        if t >= 2: c.line(10, 7, 14, 6, 'a')
        if t == 4: c.line(10, 2, 15, 0, 'g'); c.line(10, 6, 15, 5, 'g'); c.line(6, 12, 6, 15, 'g')
        sparkle(c, t, 3, 5)
    else:            # glowing soles
        c.rect(4, 15, 14, 15, 'g'); c.p(8, 7, 'G'); c.rect(6, 6, 8, 7, 'g')
        if t >= 1: c.rect(10, 7, 12, 8, 'g')
        if t >= 2: c.line(2, 12, 3, 12, 'g'); c.line(1, 14, 3, 14, 'g')
        if t == 4: c.line(0, 10, 3, 10, 'g'); c.rect(11, 4, 13, 5, 'g')
        sparkle(c, t, 12, 4)
    return c


# ---- ring --------------------------------------------------------------------------------------------------------------------------------
def ring(d, t):
    c = Cv()
    c.disc(8, 10, 4.4, 'b'); c.disc(8, 10, 2.8, '.')
    c.line(5, 7, 4, 10, 'a'); c.line(11, 13, 12, 10, 'c'); c.line(6, 13, 10, 13, 'c')
    if d == 0:       # signet: a flat plate
        c.rect(6, 4, 9, 6, 'a'); c.rect(7, 5, 8, 5, 'c' if t < 2 else 'g')
    elif d == 1:     # lens
        c.disc(8, 5, 2.4, 'c'); c.disc(8, 5, 1.6, 'g'); c.p(7, 4, 'G')
    elif d == 2:     # a gem that grows
        r = 1.6 + 0.35 * t
        c.disc(8, 5, r + 0.5, 'a'); c.disc(8, 5, r, 'g'); c.p(7, 4, 'G')
    else:            # twin glow
        c.disc(6, 5, 1.6, 'g'); c.disc(10, 5, 1.6, 'g'); c.p(6, 4, 'G'); c.p(10, 4, 'G'); c.line(7, 6, 9, 6, 'c')
    if d != 2 and t >= 2: c.p(8, 2, 'g'); c.p(6, 2, 'g') if d == 0 else None
    if t == 4: c.line(8, 0, 8, 2, 'w'); c.p(4, 3, 'g'); c.p(12, 3, 'g')
    sparkle(c, t, 13, 3)
    return c


# ---- amulet ------------------------------------------------------------------------------------------------------------------------------
def amulet(d, t):
    c = Cv()
    c.line(3, 1, 7, 8, 'a'); c.line(12, 1, 8, 8, 'a'); c.p(4, 1, 'c'); c.p(11, 1, 'c')
    if d == 0:       # tooth / torque / royal torque
        if t == 0:
            c.rect(7, 8, 8, 12, 'w'); c.p(7, 13, 'w'); c.p(8, 11, 'w')
        else:
            c.disc(8, 10, 2.8, 'b'); c.disc(8, 10, 1.6, 'a'); c.p(8, 10, 'g' if t >= 2 else 'c')
        if t >= 3: c.line(6, 13, 10, 13, 'g')
    elif d == 1:     # vial pendant
        c.rect(6, 8, 9, 14, 'c'); c.rect(7, 9, 8, 13, 'g'); c.rect(7, 7, 8, 7, 'a'); c.p(7, 10, 'G')
        if t >= 2: c.rect(5, 11, 5, 12, 'a'); c.rect(10, 11, 10, 12, 'a')
    elif d == 2:     # crystal
        c.line(8, 8, 8, 14, 'g'); c.line(7, 9, 7, 12, 'g'); c.line(9, 9, 9, 12, 'g'); c.p(8, 15, 'c'); c.p(7, 8, 'c'); c.p(9, 8, 'c'); c.p(7, 10, 'G')
        if t >= 1: c.p(6, 10, 'a'); c.p(10, 10, 'a')
        if t >= 2: c.line(5, 11, 5, 12, 'a'); c.line(11, 11, 11, 12, 'a')
    else:            # orb in a cradle
        c.disc(8, 11, 3, 'c'); c.disc(8, 11, 2.2 + 0.2 * t, 'g'); c.p(7, 10, 'G')
        if t >= 1: c.line(4, 11, 4, 13, 'a'); c.line(12, 11, 12, 13, 'a')
    if t == 4: c.line(4, 15, 11, 15, 'g'); c.p(2, 3, 'g'); c.p(13, 3, 'g')
    sparkle(c, t, 13, 13)
    return c


MAKERS = {'weapon': weapon, 'armor': armor, 'helm': helm, 'boots': boots, 'ring': ring, 'amulet': amulet}

for si, sn in enumerate(SLOTS):
    for d in range(4):
        for t in range(5):
            cv = MAKERS[sn](d, t)
            if t == 4: sparkle(cv, t, 1, 1)   # the top tier twinkles at the corner too
            pixel_icons.icon('it_%s_%d_%d' % (sn, d, t), cv.art(), **pal(d, t))
    # the empty slot: the same shape in dim grey
    sil = MAKERS[sn](0, 1)
    art = ''.join(('s' if ch not in '.\n' else ch) for ch in sil.art())
    pixel_icons.icon('slot_' + sn, art, s=(74, 80, 92))

# ---- loot pile, tool icons ---------------------------------------------------------------------------------------------------------------
def lootpile(great):
    c = Cv()
    c.disc(8, 11, 4.6, 'l'); c.rect(4, 11, 12, 13, 'l'); c.disc(8, 8, 3.2, 'h'); c.line(6, 6, 10, 6, 'k'); c.rect(7, 7, 9, 7, 'a')
    c.p(5, 12, 'h'); c.p(10, 13, 'h')
    c.line(2, 14, 5, 12, 'a'); c.line(2, 13, 2, 15, 'c')   # a blade poking out
    c.disc(12, 12, 1.4, 'g'); c.p(11, 11, 'G')
    if great:
        for x, y in ((3, 4), (13, 3), (8, 1)): c.p(x, y, 'w'); c.p(x - 1, y, 'G'); c.p(x + 1, y, 'G'); c.p(x, y - 1, 'G'); c.p(x, y + 1, 'G')
    return c

lp = dict(a=(214, 218, 228), c=(130, 134, 150), g=(240, 90, 80), G=(255, 190, 180), h=(150, 108, 66), l=(104, 74, 48), k=(40, 30, 34), w=(255, 255, 255))
pixel_icons.icon('loot_pile', lootpile(False).art(), **lp)
pixel_icons.icon('loot_pile_great', lootpile(True).art(), **dict(lp, G=(255, 236, 150)))

c = Cv()   # loot drop: items falling to the ground
for x, y, col in ((3, 2, 'a'), (8, 5, 'g'), (12, 2, 'a')): c.disc(x, y, 1.6, col)
for x in (3, 8, 12): c.line(x, 4 if x != 8 else 7, x, 8 if x != 8 else 10, 'h')
c.disc(8, 13, 3.4, 'l'); c.rect(5, 13, 11, 14, 'l'); c.line(6, 12, 10, 12, 'k'); c.disc(8, 11, 2, 'h')
pixel_icons.icon('loot_drop', c.art(), **lp)

c = Cv()   # relic rain: a comet with a crowned blade
c.line(2, 2, 10, 10, 'G'); c.line(3, 1, 11, 9, 'g'); c.line(1, 3, 9, 11, 'g')
c.disc(11, 11, 3, 'w'); c.disc(11, 11, 2, 'G')
for x, y in ((14, 4), (4, 13), (13, 14)): c.p(x, y, 'w'); c.p(x - 1, y, 'G'); c.p(x + 1, y, 'G'); c.p(x, y - 1, 'G'); c.p(x, y + 1, 'G')
pixel_icons.icon('relic_rain', c.art(), **dict(lp, g=(255, 200, 80), G=(255, 244, 190)))

c = Cv()   # full kit: helm, sword, ring in a row of squares
c.disc(5, 4, 3, 'a'); c.rect(2, 4, 8, 6, 'a'); c.rect(3, 5, 7, 5, 'k')
c.line(11, 1, 14, 6, 'a'); c.line(12, 1, 15, 6, 'c'); c.line(10, 6, 14, 4, 'h'); c.line(12, 6, 12, 8, 'h')
c.rect(3, 9, 7, 14, 'c'); c.rect(2, 9, 3, 11, 'a'); c.rect(7, 9, 8, 11, 'a'); c.rect(4, 10, 6, 11, 'g')
c.disc(12, 12, 2.4, 'h'); c.disc(12, 12, 1.2, '.'); c.p(12, 9, 'g')
pixel_icons.icon('full_kit', c.art(), **lp)

# ---- the workshop ------------------------------------------------------------------------------------------------------------------------
w = Cv(22, 17)
w.rect(11, 0, 12, 4, 'c'); w.rect(11, 0, 11, 4, 'o')                                   # chimney
for i in range(6):                                                                      # a pitched roof: M is the realm's colour
    w.rect(7 - i, 4 + i, 12 + i, 4 + i, 'M')
    w.p(7 - i, 4 + i, 'n'); w.p(12 + i, 4 + i, 'm')
w.rect(0, 10, 19, 10, 'n'); w.rect(1, 10, 19, 10, 'M')
w.rect(0, 10, 0, 10, 'n'); w.rect(19, 10, 19, 10, 'm')
w.rect(2, 11, 17, 15, 'w'); w.rect(2, 15, 17, 16, 'x')
w.rect(3, 12, 8, 14, 'k'); w.rect(4, 13, 7, 14, 'f'); w.rect(5, 13, 6, 14, 'F'); w.p(5, 12, 'f')                  # the forge mouth
w.rect(11, 12, 13, 14, 'd'); w.p(13, 13, 'l')                                          # the door
w.rect(15, 12, 16, 13, 'z'); w.rect(15, 12, 15, 12, 'W')                               # a window
w.rect(18, 13, 21, 14, 'e'); w.rect(19, 12, 20, 12, 'g'); w.rect(19, 15, 20, 16, 'e')  # an anvil outside
w.line(0, 13, 1, 11, 'h'); w.p(0, 12, 'g')                                              # a hammer leaning on the wall
BART['b_workshop'] = w.art()
BPAL['b_workshop'] = dict(BP, f=(250, 130, 40), F=(255, 224, 100))
