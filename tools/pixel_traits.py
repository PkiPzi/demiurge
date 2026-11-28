# Trait icons: one 14x14 icon per trait (i_trait_<set>_<id>) and per trait category (i_tcat_<name>), generated in a loop by pixel_icons.py:
# a rarity-coloured frame, a category-coloured backdrop and a 10x10 motif. The trait list is read from src/sim/Traits.hpp, so a new trait only
# needs its id added to MAP below. Motif letters: a main, b dark, c light; the rest come from the building palette (pixel_buildings.BP).
import os, re

MOTIFS = {
 'sword': """
.......ccW
......cWWc
.....cWWc.
....cWWc..
.b.cWWc...
.bbWWc....
..bbc.....
..obb.....
.oo.bb....
.o........""",
 'shield': """
.aaaaaaaa.
.aWWaaaca.
.aWaaacca.
.aaaaaccb.
.aaaaaccb.
..aaaaccb.
..abaaccb.
...abccb..
....abb...
.....b....""",
 'bow': """
..aa......
...aac....
....aac...
.....aac.W
.....a.cW.
.....a.WWW
.....aac.W
....aac...
...aac....
..aa......""",
 'axe': """
...aaa....
..aaacc...
.aaaacc...
.aaaaoc...
..aaoo....
....oo....
...oo.....
...oo.....
..oo......
..o.......""",
 'spear': """
........cW
.......cWc
......ocW.
.....oo...
....oo....
...oo.....
..oo......
.oo.......
oo........
o.........""",
 'hammer': """
.aaaaaa...
.aWccaa...
.aaaaab...
.bbbobb...
....oo....
....oo....
....oo....
....oo....
....oo....
....oo....""",
 'anvil': """
..........
.aaaaaaaa.
aaWWcaaaab
.aaaaaaabb
..bbaaab..
...baab...
...baab...
..bbaabb..
.bbbbbbbb.
..........""",
 'tower': """
.a.a.a.a..
.aaaaaaaa.
..aWaaab..
..aWaaab..
..aaokab..
..aaokab..
..aWaaab..
..aaaaab..
.aaaaaaab.
.bbbbbbbb.""",
 'house': """
....bb....
...baab...
..baaaab..
.baaWaaab.
bbbbbbbbbb
.aWWaaWWa.
.aWWaokaa.
.aaaaokaa.
.aaaaokaa.
.bbbbbbbb.""",
 'tent': """
....b.....
...baa....
..baWaa...
..baWaaa..
.baWaaaab.
.baWkkaab.
baaWkkaaab
baaaWkaaab
bbbbbbbbbb
..........""",
 'wheat': """
..a..a....
.aaa.aaa..
..aaaaa...
.aaa.aaa..
..aaaaa...
.aaa.aaa..
..aa.aa...
...bab....
....b.....
....b.....""",
 'wave': """
..........
...aaa....
..aWaaa...
.aWa..aa..
aWa....aa.
aa..bb..aa
a..bccb..a
..bc..cb..
.bc....cb.
bb......bb""",
 'boat': """
....b.....
....bbb...
....bWWbb.
....bWWWWb
....b.....
.oooooooo.
.occcccco.
..occccoo.
..oooooo..
aaaaaaaaaa""",
 'book': """
.bbbbbbbb.
baaaabWWWb
baWWabWkWb
baaaabWWWb
baWWabWkWb
baaaabWWWb
baWWabWkWb
baaaabWWWb
.bbbbbbbb.
..........""",
 'scroll': """
.bbbbbbbb.
baWWWWWWab
.bWkkkWWb.
..WWWWWW..
..WkkkkW..
..WWWWWW..
..WkkkWW..
.bWWWWWWb.
baWWWWWWab
.bbbbbbbb.""",
 'flask': """
...bbbb...
....aa....
....aa....
...aaaa...
..aaWaaa..
.aaWaaaaa.
.aaaaaaab.
.abbbbbbb.
..bbbbbb..
..........""",
 'star': """
....aa....
....aa....
....cc....
aaaacaaaaa
.aacccaab.
..acccab..
..aacaab..
.aaa..aab.
.aa....ab.
.a......b.""",
 'sun': """
...a..a...
.a..aa..a.
..acccca..
...cWWc...
aacWWWWcaa
aacWWWWcaa
...cWWc...
..acccca..
.a..aa..a.
...a..a...""",
 'moon': """
...aaaa...
..aacc....
.aac......
.ac.......
aac.......
aac.......
.aac......
.aaac.....
..aaacc.b.
....aaabb.""",
 'flame': """
....a.....
....aa....
...aaa.a..
..aaaaaa..
.aaacccaa.
.aaccWcaa.
.aacWWWca.
.aacWWWcb.
..aacccb..
...bbbb...""",
 'drop': """
....a.....
....a.....
...aa.....
...aac....
..aaacc...
.aaWaaac..
.aaWaaac..
.aaaaaab..
..aaaab...
...bbb....""",
 'leaf': """
.......aaa
.....aaaac
...aaaaacc
..aaWaaacc
.aaaWaacb.
.aaaaaabb.
aaaaabbb..
.oa.bb....
o.........
..........""",
 'tree': """
...aaaa...
..aaWaaa..
.aaaaaaaa.
.aaWaaaab.
..aaaaab..
...abab...
....oo....
....oo....
....oo....
...oooo...""",
 'mountain': """
..........
....cc....
...cWWc...
..aaWWaa..
..aaaWaab.
.aaaaaaabb
.aabaaaabb
aaaaaaaabb
aaabbaabbb
bbbbbbbbbb""",
 'skull': """
..aaaaaa..
.aaWWWWaa.
aaWWWWWWaa
aWkkWWkkWa
aWkkWWkkWa
aaWWWkWWaa
.aaWWWWaa.
..aWkWkWa.
..aWWWWWb.
...bbbbb..""",
 'heart': """
..........
.aa....aa.
aaWa..aaaa
aWaaaaaaab
aaaaaaaaab
.aaaaaaab.
..aaaaab..
...aaab...
....ab....
..........""",
 'crown': """
..........
a...a...a.
aa.aaa.aaa
aaaaaaaaaa
aWaaaaaaWa
aaaaWaaaaa
abbbbbbbbb
.yyyyyyyy.
..........
..........""",
 'eye': """
..........
...aaaa...
.aaWWWWaa.
aaWWccWWaa
aWWccbcWWa
aWWcbkbcWa
aaWWccWWaa
.aaWWWWaa.
...bbbb...
..........""",
 'hand': """
.....a....
..a..aa.a.
.aa..aaaaa
.aa.aaaaaa
.aaaaaaaab
.aaaaaaaab
..aaaaaab.
..aaaaaab.
...aaaab..
....bbb...""",
 'coin': """
...aaaa...
..aaccaa..
.aacWWcaa.
.acWbbWca.
.acWbbWcb.
.acWbbWcb.
.aacWWcab.
..aaccab..
...bbbb...
..........""",
 'bell': """
....aa....
...aaaa...
..aaWaaa..
..aaWaaa..
.aaaWaaaa.
.aaaaaaab.
aaaaaaaabb
bbbbbbbbbb
....yy....
..........""",
 'gear': """
...aaaa...
.aaaaaaaa.
.aaWaaWaa.
aaaaccaaab
aaWcbbcaab
aaWcbbcaab
aaaaccaaab
.aaaaaaab.
.aabaabab.
...bbbb...""",
 'bolt': """
......aa..
.....aac..
....aac...
...aac....
..aaaaaa..
....aac...
....ac....
...ac.....
...a......
..a.......""",
 'feather': """
.......aaa
.....aaaac
....aaaacc
...aaWaaab
..aaWaaab.
.aaWaaab..
.aaaaab...
.oaabb....
o.........
..........""",
 'cradle': """
..aaaaaa..
.aWWWWWWa.
.aWkWWkWa.
.aWWWWWWa.
oaaaaaaaao
obbbbbbbbo
.oaaaaaao.
..oooooo..
.o......o.
..........""",
 'hourglass': """
.bbbbbbbb.
.aWWWWWWa.
..aWWWWa..
...aWWa...
....aa....
....aa....
...acca...
..acccca..
.acccccca.
.bbbbbbbb.""",
 'banner': """
.oooooooo.
.oaaaaaab.
.oaWWaaab.
.oaWaaaab.
.oaaaaaab.
.oaaaaab..
.oaaaab...
.oaab.....
.oo.......
.o........""",
 'candle': """
....f.....
...fFf....
...fFf....
....w.....
...www....
...wWw....
...wWw....
...wWw....
..wwwww...
.bbbbbbb..""",
 'mask': """
..........
.aaaaaaaa.
aaWWaaWWaa
aWkkWWkkWa
aWkkaakkWa
aaWaaaaWaa
.aaWkkWaa.
..aaWWaab.
...aaaab..
....bb....""",
 'wing': """
a.........
aa........
aaa.......
aaWa...aa.
aaWaa.aaaa
aaWaaaaaab
.aWaaaaab.
..aaaabb..
...abbb...
....b.....""",
 'paw': """
.aa....aa.
aaaa..aaaa
aaaa..aaaa
.aa.aa.aa.
...aaaa...
..aaaaaa..
.aaaaaaaa.
.aaaWaaaa.
..aaaaab..
...bbbb...""",
 'gem': """
..........
..aaaaaa..
.aWWccaaa.
aaWcccaaab
.aaccaaab.
..aaaaab..
...aaab...
....ab....
..........
..........""",
 'chain': """
.aaa......
aa.aa.....
aa..aa....
.aaaaaa...
...aa.aa..
....aa.aa.
...aaaaaa.
....aa..aa
.....aa.aa
......aaa.""",
 'dice': """
.aaaaaaaa.
aWWWWWWWWa
aWkkWWWkWa
aWkkWWWkkW
aWWWkWWWWa
aWWWWWWWWa
aWkWWWkkWa
aWkkWWkkWa
aWWWWWWWWb
.bbbbbbbb.""",
 'grid': """
..........
.aaaaaaaa.
.aWaaWaab.
.aaaaaaab.
.aaaaaaab.
.aWaaWaab.
.aaaaaaab.
.aaaaaaab.
.bbbbbbbb.
..........""",
 'rings': """
...aaaa...
..aa..aa..
.aa.aa.aa.
.a.a..a.a.
.a.a..a.a.
.a.a..a.a.
.aa.aa.ab.
..aa..ab..
...bbbb...
..........""",
 'arrow': """
.....aa...
....aaaa..
...aaaaaa.
..aaaaaaaa
.....aab..
.....aab..
.....aab..
.....aab..
.....aab..
.....bb...""",
 'staff': """
...aaaa...
..aa..aa..
..a....a..
..aa..ab..
...aaab...
....oo....
....oo....
....oo....
....oo....
....oo....""",
 'cup': """
.aaaaaaaa.
aaWWcccaab
aa.WWccaab
.aaWcccab.
.aaaaaaab.
..aaaaab..
...aaab...
....ab....
..bbbbbb..
..........""",
 'cross': """
....aa....
....aa....
....aa....
.aaaaaaaa.
.aaaWcaab.
....aa....
....aa....
....aa....
....ab....
....bb....""",
 'speech': """
..........
.aaaaaaaa.
aaWWWWWWaa
aWkWkWkWWa
aWWWWWWWWa
aaWWWWWWab
.aaaaaabb.
...ab.....
..ab......
..b.......""",
 'horn': """
.........a
.......aaa
.....aaaac
...aaaaac.
..aaWaaac.
.aaaaaabb.
.aaaaabb..
.aaabb....
..bb......
..........""",
 'statue': """
....aa....
...aWWa...
...aaaa...
..aaaaaa..
...aWWa...
...aaaa...
...aaaa...
..aaaaaa..
.aaaaaaaa.
.bbbbbbbb.""",
}
HUES = {'metal': ((150, 156, 176), (90, 96, 116), (214, 220, 236)), 'red': ((220, 70, 60), (140, 40, 44), (255, 150, 120)), 'gold': ((236, 190, 60), (170, 120, 30), (255, 238, 150)),
        'green': ((92, 180, 80), (54, 116, 56), (170, 236, 130)), 'blue': ((84, 150, 230), (46, 92, 170), (160, 210, 255)), 'purple': ((170, 100, 230), (108, 60, 160), (220, 170, 255)),
        'orange': ((244, 140, 50), (180, 80, 30), (255, 210, 110)), 'teal': ((70, 200, 190), (40, 130, 130), (160, 240, 230)), 'brown': ((190, 140, 84), (120, 84, 50), (236, 200, 150)),
        'pink': ((240, 120, 160), (170, 70, 110), (255, 190, 210)), 'white': ((226, 230, 240), (150, 156, 176), (255, 255, 255)), 'cyan': ((110, 220, 250), (50, 140, 190), (200, 245, 255))}
RARITY_COL = {'COMMON': (176, 182, 196), 'UNCOMMON': (100, 206, 114), 'RARE': (86, 154, 244), 'EPIC': (184, 104, 240), 'LEGEND': (255, 204, 64)}
CAT_COL = {'HARMONY': ((40, 88, 108), (54, 110, 130)), 'ARCH': ((88, 72, 58), (110, 92, 72)), 'SUCCESSION': ((92, 58, 108), (116, 74, 132)),
           'KNOWLEDGE': ((48, 66, 118), (64, 86, 144)), 'WARFARE': ((108, 42, 42), (132, 56, 54)), 'WEAPONS': ((70, 72, 84), (92, 94, 106)),
           'HAPPINESS': ((118, 94, 38), (146, 118, 50)), 'WORLDVIEW': ((52, 80, 92), (68, 100, 114)), 'FATE': ((36, 40, 72), (52, 58, 98)),
           'ECONOMY': ((60, 100, 54), (76, 124, 68)), 'SPIRIT': ((112, 102, 72), (138, 126, 92)), 'KIN': ((108, 54, 78), (134, 70, 98))}
MAP = {
 'realm': dict(CLOSE='house', SPACIOUS='tent', TOWERS='tower', GRID='grid', RINGS='rings', DIPLOMAT='scroll', ELDER='hourglass', YOUTH='leaf', WARLORD='sword', SAGE='eye', ROYAL='crown',
               READERS='book', TINKERERS='gear', MYSTICS='star', QUICKWITS='bolt', DRILL='banner', BERSERK='axe', SHIELDWALL='shield', RAIDERS='horn', VETERANS='gem', SMITHS='anvil', ARCHERS='bow',
               BLADES='spear', SERENE='feather', PEACEMAKERS='hand', FESTIVE='mask', GOSSIPS='speech', STOIC='mountain', STATUES='statue', ANCESTORS='candle', MANDATE='sun', LUCKY='dice',
               CHOSEN='wing', DOOMED='skull', PLAGUEBORN='flask', EXPAND='arrow', MASONS='hammer', GRANARY='wheat', SEALORDS='boat', TRADERS='coin', CRADLES='cradle'),
 'culture': dict(HEARTH='flame', SEAFARERS='wave', LOREKEEPERS='book', MARTIAL='spear', CRAFT='hammer', PILGRIMS='staff', HOSPITABLE='hand', FESTIVE='cup', HERBWISE='leaf', PROUD='banner',
                 DENSE='grid', STEADERS='wheat', TEACHERS='scroll', STARGAZERS='star', INVENTORS='gear', WARBANDS='sword', FEARLESS='shield', BLOODSONG='horn', FORGELOVERS='anvil', BOWFOLK='bow',
                 STORYTELLERS='speech', DANCERS='mask', ANCESTORKEEP='candle', WANDERERS='arrow', HOMEBODIES='house', SOOTHSAYERS='eye', ORCHARDISTS='tree', PEACEABLE='feather', GOLDENAGE='crown',
                 PEPTALKS='speech', GOSSIPLOVERS='mask', ELDERREV='hourglass', YOUTHREV='cradle', TRAINPOT='bolt', ANCESTORK='candle', READLOVERS='book', ARMORSMITH='shield', WEAPONSMITH='anvil',
                 AXELOVERS='axe', BOWLOVERS='bow', HIVESOC='grid', SOLITUDE='mountain', XENOPHILES='hand', XENOPHOBIC='skull', JOINORDIE='banner', TINYLEGENDS='leaf', WHISPERERS='paw',
                 LEGACYKEEP='scroll', TRUEROOTS='tree'),
 'clan': dict(WARRIORS='sword', MERCHANTS='coin', SCHOLARS='book', HEALERS='heart', SMITHS='anvil', FARMERS='wheat', SAILORS='boat', MYSTICS='star', IRONWILL='shield', FERTILE='cradle',
              STONEKIN='mountain', PIOUS='candle', DEATHBOUND='skull', BLOODPACT='drop', DIPLOMATS='scroll', LUCKY='dice', GIANTS='paw', HEROLINE='crown'),
 'faith': dict(HARVEST='wheat', RAIN='drop', MARTYR='cross', HEALING='hand', TEXTS='book', WARD='shield', HEARTHVOWS='house', FASTING='leaf', WARSAINTS='sword', GENTLECREED='feather',
               ANCESTORCULT='candle', SUNRITES='sun', MOONMYSTERIES='moon', TITHES='coin', PILGRIMROAD='arrow', DIVINESCHOLARS='eye', PENANCE='chain', SACREDFIRE='flame', SEABLESSING='wave',
               JOYWORSHIP='bell'),
}
CAT_MOTIF = dict(HARMONY='feather', ARCH='house', SUCCESSION='crown', KNOWLEDGE='book', WARFARE='sword', WEAPONS='anvil', HAPPINESS='mask', WORLDVIEW='eye', FATE='dice', ECONOMY='coin', SPIRIT='sun', KIN='cradle')
MOTIF_HUE = dict(flame='orange', sun='gold', coin='gold', crown='gold', bell='gold', wheat='gold', leaf='green', tree='green', drop='blue', wave='blue', boat='brown', moon='white',
                 heart='red', skull='white', star='gold', gem='cyan', eye='purple', hand='pink', mask='orange', candle='white', cradle='pink', wing='white', paw='brown', dice='white',
                 sword='metal', shield='blue', axe='metal', spear='metal', anvil='metal', hammer='metal', bow='brown', gear='metal', chain='metal', banner='red', horn='orange',
                 feather='white', book='blue', scroll='brown', flask='green', bolt='cyan', cross='white', speech='white', house='brown', tent='brown', tower='metal', grid='metal', rings='metal',
                 hourglass='gold', arrow='orange', staff='brown', cup='gold', statue='metal', mountain='metal')


def _frame(motif):
    rows = ['.' + 'F' * 12 + '.']
    m = MOTIFS[motif].strip('\n').split('\n')
    assert len(m) <= 10 and all(len(r) <= 10 for r in m), motif
    m = [r.ljust(10, '.') for r in m] + ['.' * 10] * (10 - len(m))
    for y in range(12):
        inner = ['G' if y < 6 else 'g'] * 12
        if 1 <= y <= 10:
            for i, ch in enumerate(m[y - 1]):
                if ch != '.': inner[1 + i] = ch
        rows.append('F' + ''.join(inner) + 'F')
    rows.append('.' + 'F' * 12 + '.')
    return '\n'.join(rows)


def _one(icon, name, motif, rarity, cat):
    g, gl = CAT_COL[cat]
    hue = HUES[MOTIF_HUE[motif]]
    icon(name, _frame(motif), F=RARITY_COL[rarity], G=g, g=gl, a=hue[0], b=hue[1], c=hue[2])


def load_traits():
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'sim', 'Traits.hpp')).read()
    out = {}
    for macro, key in (('REALM_TRAITS', 'realm'), ('CULTURE_TRAITS', 'culture'), ('CLAN_TRAITS', 'clan'), ('FAITH_TRAITS', 'faith')):
        body = src[src.index('#define ' + macro + '(X)'):]
        body = body[:body.index('\n\n')]
        out[key] = [(m.group(1), m.group(2), m.group(3)) for m in re.finditer(r'X\((\w+), "[^"]*", "[^"]*", CAT_(\w+), R_(\w+)', body)]
    return out


def register(icon):
    for s, lst in load_traits().items():
        for tid, cat, rar in lst:
            _one(icon, 'trait_%s_%s' % (s, tid.lower()), MAP[s][tid], rar, cat)
        assert set(MAP[s]) == {t[0] for t in lst}, (s, set(MAP[s]) ^ {t[0] for t in lst})
    for cat, m in CAT_MOTIF.items():
        _one(icon, 'tcat_' + {'ARCH': 'architecture', 'WEAPONS': 'weaponry'}.get(cat, cat.lower()), m, 'LEGEND', cat)
