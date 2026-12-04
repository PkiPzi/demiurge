"""Walk cycles and blinks for the hand-drawn sprites in pixel_art.py, made from the idle grids by moving whole pixels (so it is still pixel art).
Every sprite listed in WALK gets a six-frame sheet, <name>_sheet.png:  frame 0 idle, 1 blink, 2-5 the four steps of a walk cycle.
All six frames share one canvas (the idle grid plus PAD blank pixels around it, so a stride or a hop never leaves the frame).
Rigs:
  quad    side view, legs found from the bottom rows; diagonal pairs swing, the body bobs on the passing steps
  biped   front view (the peoples): one foot lifts at a time, the arms swing up and down, the body bobs
  waddle  like biped, plus a sway of the body from side to side (penguin)
  hop     squash on landing, stretch in the air (rabbit, frog)
  scuttle crab-like: the legs shuffle sideways under a bobbing body
To add a sprite: list it in WALK (name -> (rig, options)).  Options: legs=(top_row, [(x0, x1), ...]) overrides the leg detection (unpadded grid
coordinates); arms=((x0, x1), (x2, x3), y0, y1) swings the arms; d=N sets the stride in pixels.
Sprites that are not listed still animate: the game bends the single pose at run time (hops, a shuffling gait, tilts).
"""

PAD_L, PAD_T, PAD_R = 2, 2, 2


def to_grid(rows):
    return [list(r) for r in rows]


def padded(rows):
    w = max(len(r) for r in rows)
    g = [['.'] * (w + PAD_L + PAD_R) for _ in range(PAD_T)]
    for r in rows:
        g.append(['.'] * PAD_L + list(r) + ['.'] * (w - len(r) + PAD_R))
    return g


def nruns(row):
    n, prev = 0, False
    for c in row:
        cur = c != '.'
        if cur and not prev: n += 1
        prev = cur
    return n


def runs(row):
    out, x0 = [], None
    for x, c in enumerate(list(row) + ['.']):
        if c != '.' and x0 is None: x0 = x
        if c == '.' and x0 is not None: out.append((x0, x - 1)); x0 = None
    return out


def find_legs(g):
    yb = max(y for y, r in enumerate(g) if any(c != '.' for c in r))
    y = yb
    while y > 0 and nruns(g[y]) >= 2: y -= 1
    top = y + 1
    if top > yb: return yb, yb, runs(g[yb])
    return top, yb, runs(g[yb])


def band_of(x, bands):
    for i, (a, b) in enumerate(bands):
        if a - 1 <= x <= b + 1: return i
    return min(range(len(bands)), key=lambda i: abs(x - (bands[i][0] + bands[i][1]) / 2))


def blank_like(g):
    return [['.'] * len(g[0]) for _ in g]


def blink(g):
    out = [r[:] for r in g]
    for y, r in enumerate(g):
        for x, c in enumerate(r):
            if c != 'E': continue
            near = [g[y + dy][x + dx] for dx, dy in ((-1, 0), (1, 0), (0, 1), (0, -1)) if 0 <= y + dy < len(g) and 0 <= x + dx < len(r) and g[y + dy][x + dx] not in '.E']
            if near: out[y][x] = max(set(near), key=near.count)
    return out


def swing_legs(g, top, yb, bands, bob, lifts, dxs, sway=0, shift_body=0):
    """One walk frame: body rows above `top` rise by `bob`, each leg band is lifted by lifts[i] rows and kicked dxs[i] pixels at the foot."""
    H, W = len(g), len(g[0])
    out = blank_like(g)
    for y in range(top):
        for x in range(W):
            c = g[y][x]
            if c == '.': continue
            ny, nx = y - bob, x + sway
            if 0 <= ny < H and 0 <= nx < W: out[ny][nx] = c
    if bob:
        for x in range(W):
            c = g[top][x] if top <= yb else '.'
            if c == '.': c = g[top - 1][x]
            nx = x + sway
            if c != '.' and 0 <= nx < W and out[top - 1][nx] == '.': out[top - 1][nx] = c
    n = yb - top + 1
    pieces = [[] for _ in bands]
    for y in range(top, yb + 1):
        for x in range(W):
            if g[y][x] != '.': pieces[band_of(x, bands)].append((y, x, g[y][x]))
    order = sorted(range(len(bands)), key=lambda i: -lifts[i])  # lifted legs first, planted ones paint over them
    for i in order:
        for (y, x, c) in pieces[i]:
            r = y - top
            nx = x + int(round(dxs[i] * (r + 1) / n)) + (sway if r == 0 else 0)
            ny = y - lifts[i]
            if not (0 <= ny < H and 0 <= nx < W): continue
            if lifts[i] and out[ny][nx] != '.': continue
            out[ny][nx] = c
    return out


def gait(g, rig, opt):
    """Return the four walk steps for a padded grid."""
    top, yb, bands = find_legs(g)
    if 'legs' in opt:
        t, bnds = opt['legs']
        top = t + PAD_T
        bands = [(a + PAD_L, b + PAD_L) for a, b in bnds]
    if not bands: return [g] * 4
    d = opt.get('d', 1 if yb - top < 3 else 2)
    nb = len(bands)
    par = [i % 2 for i in range(nb)]
    steps = []
    for s in range(4):
        pass_step = s in (1, 3)
        if rig == 'biped' or rig == 'waddle':
            lifts = [0] * nb if pass_step else [1 if par[i] == (0 if s == 0 else 1) else 0 for i in range(nb)]
            dxs = [0] * nb
            sway = 0 if pass_step or rig == 'biped' else (-1 if s == 0 else 1)
        else:
            lifts = [0] * nb if pass_step else [1 if par[i] == (0 if s == 0 else 1) else 0 for i in range(nb)]
            fwd = d if s == 0 else -d
            dxs = [0] * nb if pass_step else [(-fwd if par[i] == 0 else fwd) for i in range(nb)]
            sway = 0
        f = swing_legs(g, top, yb, bands, 1 if pass_step else 0, lifts, dxs, sway)
        if rig in ('biped', 'waddle') and 'arms' in opt:
            f = swing_arms(f, g, opt['arms'], opt.get('arm_top', top), s, 1 if pass_step else 0)
        steps.append(f)
    return steps


def swing_arms(f, g, arms, ytop_limit, s, bob):
    """Arms (front view): the arm on the side of the lifted foot rises one pixel, the other drops one."""
    (lx0, lx1), (rx0, rx1), y0, y1 = arms
    lx0, lx1, rx0, rx1 = lx0 + PAD_L, lx1 + PAD_L, rx0 + PAD_L, rx1 + PAD_L
    y0, y1 = y0 + PAD_T - bob, y1 + PAD_T - bob   # the body rose with the bob, so the arms did too
    if s in (1, 3): return f
    up_left = (s == 0)
    out = [r[:] for r in f]
    for (xa, xb, inner, up) in ((lx0, lx1, 1, up_left), (rx0, rx1, -1, not up_left)):
        dy = -1 if up else 1
        cells = [(y, x, f[y][x]) for y in range(y0, y1 + 1) for x in range(xa, xb + 1) if f[y][x] not in '.']
        for (y, x, c) in cells:
            xi = x + inner
            out[y][x] = f[y][xi] if 0 <= xi < len(f[0]) and f[y][xi] in 'Mmn' else '.'
        for (y, x, c) in cells:
            ny = y + dy
            if 0 <= ny < len(out): out[ny][x] = c
    return out


def hop(g, opt):
    """Rabbit and frog: crouch, launch (stretched), peak, fall (stretched)."""
    H, W = len(g), len(g[0])
    ys = [y for y, r in enumerate(g) if any(c != '.' for c in r)]
    y0, yb = min(ys), max(ys)
    mid = opt.get('mid', (y0 + yb) // 2 + 1)

    def build(delta, rise):
        out = blank_like(g)
        rows = [g[y][:] for y in range(y0, yb + 1)]
        k = mid - y0
        if delta < 0: rows = rows[:k] + rows[k + 1:]
        elif delta > 0: rows = rows[:k] + [rows[k]] + rows[k:]
        base = yb - rise
        for i, r in enumerate(reversed(rows)):
            y = base - i
            if 0 <= y < H: out[y] = r
        return out
    return [build(-1, 0), build(1, 2), build(0, 2), build(1, 1)]


def scuttle(g, opt):
    top, yb, bands = find_legs(g)
    H, W = len(g), len(g[0])
    steps = []
    for s in range(4):
        out = blank_like(g)
        bob = 1 if s in (1, 3) else 0
        sh = (1 if s == 0 else -1) if s in (0, 2) else 0
        for y in range(H):
            for x in range(W):
                c = g[y][x]
                if c == '.': continue
                if y >= top: nx, ny = x + sh, y
                else: nx, ny = x, y - bob
                if 0 <= nx < W and 0 <= ny < H: out[ny][nx] = c
        if bob:
            for x in range(W):
                if out[top - 1][x] == '.' and g[top - 1][x] != '.': out[top - 1][x] = g[top - 1][x]
        steps.append(out)
    return steps


# name -> (rig, options). Coordinates in options are those of the unpadded grid in pixel_art.py.
PEOPLE_ARMS = dict(arms=((1, 2), (11, 12), 15 + 0, 17 + 0))
WALK = {
    'rabbit': ('hop', {}), 'frog': ('hop', {'mid': 5}),
    'deer': ('quad', {}), 'wolf': ('quad', {}), 'bear': ('quad', {}), 'boar': ('quad', {}), 'fox': ('quad', {}), 'sheep': ('quad', {}), 'cat': ('quad', {}),
    'hyena': ('quad', {}), 'raccoon': ('quad', {}), 'troll': ('biped', {}), 'golem': ('biped', {}), 'ape': ('quad', {}), 'croc': ('quad', {}),
    'ostrich': ('quad', {}), 'chicken': ('quad', {}), 'penguin': ('waddle', {}), 'crab': ('scuttle', {}), 'ant': ('quad', {}), 'antsoldier': ('quad', {}),
    'undead': ('biped', {}), 'turtle': ('quad', {}),
}
PEOPLE_NAMES = ['human', 'mossborn', 'cinderfolk', 'deepwright', 'dawnkin', 'tidecaller', 'frostborn', 'sandstrider', 'elf', 'dwarf', 'orc', 'magi', 'pondkin', 'whiskerkin', 'plumefolk']
for _n in PEOPLE_NAMES:
    WALK[_n] = ('biped', {'arms': ((1, 2), (11, 12), 15, 17)})
    for _s in (1, 2): WALK['%s_s%d' % (_n, _s)] = ('biped', {'arms': ((1, 2), (11, 12), 15, 17)})


def frames(rows, rig, opt):
    """Six padded grids: idle, blink, four steps."""
    g = padded(rows)
    if rig == 'hop': steps = hop(g, opt)
    elif rig == 'scuttle': steps = scuttle(g, opt)
    else: steps = gait(g, rig, opt)
    return [g, blink(g)] + steps
