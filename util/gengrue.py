#!/usr/bin/env python3
"""Generate the two Grue's Cavern variants (medusa-5, medusa-6) for dat/medusa.des.

  python3 util/gengrue.py            print the two levels on stdout
  python3 util/gengrue.py --write    replace the block between the
                                     "# BEGIN grue" / "# END grue" markers in
                                     dat/medusa.des

Each cavern is a dark cellular-automaton cave, 75 x 20, built from a fixed seed
so the maps are reproducible.  The up stairs are in a chamber at the west edge
and the down stairs (with a sleeping grue) in a chamber at the east edge;
a dry route always joins them.  Moat pools, fountains, and one or two treasure
chambers (one cut off by a moat) are carved into the rock.
"""
import os, random, sys
from collections import deque

W, H = 75, 20
ROCK, FLOOR, MOAT, FOUNT = ' ', '.', '}', '{'


def neighbors8(x, y):
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            if dx or dy:
                yield x + dx, y + dy


def inside(x, y, m=1):
    return m <= x < W - m and m <= y < H - m


def walkable(c):
    return c in (FLOOR, FOUNT)


def bfs(g, start):
    seen = {start}
    q = deque([start])
    while q:
        x, y = q.popleft()
        for nx, ny in neighbors8(x, y):
            if inside(nx, ny, 0) and (nx, ny) not in seen and walkable(g[ny][nx]):
                seen.add((nx, ny))
                q.append((nx, ny))
    return seen


def cave(rng):
    g = [[FLOOR if (inside(x, y, 2) and rng.random() < 0.47) else ROCK
          for x in range(W)] for y in range(H)]
    for _ in range(4):
        n = [row[:] for row in g]
        for y in range(1, H - 1):
            for x in range(1, W - 1):
                r = sum(1 for a, b in neighbors8(x, y) if g[b][a] == ROCK)
                n[y][x] = ROCK if r >= 5 else FLOOR
        g = n
    for y in range(H):
        for x in range(W):
            if not inside(x, y, 2):
                g[y][x] = ROCK
    return g


def carve_box(g, x1, y1, x2, y2, ch=FLOOR):
    for y in range(y1, y2 + 1):
        for x in range(x1, x2 + 1):
            g[y][x] = ch


def carve_walk(g, a, b, rng):
    """drunken walk from a toward b, carving floor"""
    x, y = a
    while (x, y) != b:
        if rng.random() < 0.65:
            x += (b[0] > x) - (b[0] < x) if abs(b[0] - x) >= abs(b[1] - y) else 0
            y += (b[1] > y) - (b[1] < y) if abs(b[1] - y) > abs(b[0] - x) else 0
        else:
            x += rng.choice((-1, 0, 1))
            y += rng.choice((-1, 0, 1))
        x = min(max(x, 2), W - 3)
        y = min(max(y, 2), H - 3)
        g[y][x] = FLOOR
        if rng.random() < 0.3:
            for nx, ny in neighbors8(x, y):
                if inside(nx, ny, 2) and rng.random() < 0.3:
                    g[ny][nx] = FLOOR


def region_free(g, x1, y1, x2, y2):
    return all(inside(x, y, 1) and g[y][x] == ROCK
               for y in range(y1, y2 + 1) for x in range(x1, x2 + 1))


def build(seed, variant):
    rng = random.Random(seed)
    g = cave(rng)
    wy = rng.randint(7, 11)
    ey = rng.randint(7, 11)
    # stair chambers
    carve_box(g, 2, wy - 1, 5, wy + 1)
    carve_box(g, 69, ey - 1, 72, ey + 1)
    up = (3, wy)
    down = (71, ey)
    # join them
    comp = bfs(g, up)
    if down not in comp:
        mid = (37, rng.randint(6, 13))
        carve_walk(g, up, mid, rng)
        carve_walk(g, mid, down, rng)
    comp = bfs(g, up)
    assert down in comp
    for y in range(H):                  # drop disconnected pockets
        for x in range(W):
            if walkable(g[y][x]) and (x, y) not in comp:
                g[y][x] = ROCK
    # moat pools
    for _ in range(rng.randint(4, 6)):
        cx, cy = rng.randint(12, 62), rng.randint(3, 16)
        rx, ry = rng.randint(2, 4), rng.randint(1, 3)
        trial = [r[:] for r in g]
        for y in range(H):
            for x in range(W):
                if (((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0
                        and trial[y][x] == FLOOR
                        and abs(x - up[0]) > 4 and abs(x - down[0]) > 4):
                    trial[y][x] = MOAT
        if down in bfs(trial, up):
            g = trial
    # treasure chambers, cut into the rock (clearing a little cave round them)
    spots = {}

    def prune(t):
        comp = bfs(t, up)
        for y in range(H):
            for x in range(W):
                if walkable(t[y][x]) and (x, y) not in comp:
                    t[y][x] = ROCK
        return comp

    def chamber(name, w, h, moat):
        for _ in range(4000):
            x0 = rng.randint(9, W - 9 - w)
            y0 = rng.randint(3, H - 3 - h)
            if any(abs(x0 - o[0]) < w + 12 and abs(y0 - o[1]) < h + 10
                   for o in spots.values()):
                continue
            for dx, dy in rng.sample([(1, 0), (-1, 0), (0, 1), (0, -1)], 4):
                t = [r[:] for r in g]
                # clear the surroundings (margin 2) down to bare rock
                for y in range(y0 - 3, y0 + h + 3):
                    for x in range(x0 - 3, x0 + w + 3):
                        if inside(x, y, 1):
                            t[y][x] = ROCK
                if dx:
                    sx = x0 + w if dx > 0 else x0 - 1
                    sy = y0 + h // 2
                else:
                    sx = x0 + w // 2
                    sy = y0 + h if dy > 0 else y0 - 1
                x, y = sx + (dx if moat else 0), sy + (dy if moat else 0)
                path = []
                target = None
                for _ in range(16):
                    if not inside(x, y, 1):
                        break
                    if walkable(t[y][x]):
                        target = (x, y)
                        break
                    if t[y][x] != ROCK:
                        break
                    path.append((x, y))
                    x += dx
                    y += dy
                if target is None or not path:
                    continue
                # the channel must lead out of the cleared area
                if moat:
                    carve_box(t, x0 - 1, y0 - 1, x0 + w, y0 + h, MOAT)
                carve_box(t, x0, y0, x0 + w - 1, y0 + h - 1, FLOOR)
                for px, py in path:
                    t[py][px] = MOAT if moat else FLOOR
                if moat:
                    t[sy][sx] = MOAT
                comp = bfs(t, up)
                if down not in comp or target not in comp:
                    continue
                if not moat and (x0, y0) not in comp:
                    continue
                g[:] = t
                prune(g)
                spots[name] = (x0, y0, w, h)
                return True
        return False

    assert chamber('zork', 5, 3, True)
    assert chamber('remains', 5, 3, variant == 1)
    # fountains
    cells = [(x, y) for y in range(H) for x in range(W)
             if g[y][x] == FLOOR and 8 < x < 66
             and all(g[b][a] in (FLOOR, ROCK) for a, b in neighbors8(x, y))]
    rng.shuffle(cells)
    for x, y in cells[:3]:
        g[y][x] = FOUNT
    assert down in bfs(g, up)
    return g, up, down, spots, rng


def floor_cells(g, x1=0, x2=W - 1):
    return [(x, y) for y in range(H) for x in range(x1, x2 + 1)
            if g[y][x] == FLOOR]


def moat_cells(g):
    return [(x, y) for y in range(H) for x in range(W) if g[y][x] == MOAT
            and all(inside(a, b, 0) and g[b][a] in (MOAT, FLOOR, ROCK, FOUNT)
                    for a, b in neighbors8(x, y))]


def level(num, seed, variant):
    g, up, down, spots, rng = build(seed, variant)
    out = []
    p = out.append
    p('LEVEL:"medusa-%d"' % num)
    p('FLAGS: noteleport,mazelevel')
    p("INIT_MAP:solidfill,' '")
    p('GEOMETRY:center,center')
    p('MAP')
    for row in g:
        p(''.join(row))
    p('ENDMAP')
    p('WALLIFY')
    p('# Everything is dark here: no REGION is lit, and the grue likes it so.')
    p('TELEPORT_REGION:(02,%02d,05,%02d),(0,0,0,0),down' % (up[1] - 1, up[1] + 1))
    p('TELEPORT_REGION:(69,%02d,72,%02d),(0,0,0,0),up' % (down[1] - 1, down[1] + 1))
    p('STAIR:(%02d,%02d),up' % up)
    p('STAIR:(%02d,%02d),down' % down)
    p('BRANCH:levregion(20,00,60,20),(0,0,0,0)')
    p('# The Zork pile, on an island in the moat')
    zx, zy, zw, zh = spots['zork']
    zc = (zx + zw // 2, zy + zh // 2)
    p('OBJECT:(\'(\',"brass lantern"),(%02d,%02d)' % zc)
    p('CONTAINER:(\'(\',"sack"),(%02d,%02d) {' % zc)
    p('  # (create_object() makes this a saber of thunder, or Sunsword 1 time in 10)')
    p('  OBJECT:(\')\',"silver saber"),blessed,+3')
    p("  OBJECT:'?'")
    p('  OBJECT:(\'$\',"gold piece"),quantity:1000 + 400d10')
    p('}')
    p('# The remains of an earlier adventurer')
    rx, ry, rw, rh = spots['remains']
    rc = (rx + rw // 2, ry + rh // 2)
    p('OBJECT:(\'%%\',"corpse"),(%02d,%02d),montype:"Elvenking"' % rc)
    p('OBJECT:(\'/\',"light"),(%02d,%02d)' % rc)
    if variant == 1:
        p('OBJECT:(\')\',"elven broadsword"),(%02d,%02d),uncursed,+5' % rc)
        p('OBJECT:(\'[\',"cloak of displacement"),(%02d,%02d),uncursed,+1' % rc)
        p('OBJECT:(\'!\',"healing"),(%02d,%02d)' % rc)
        p('OBJECT:(\'!\',"extra healing"),(%02d,%02d)' % rc)
    else:
        p('OBJECT:(\')\',"elven broadsword"),(%02d,%02d),uncursed,+4' % rc)
        p('OBJECT:(\'[\',"cloak of invisibility"),(%02d,%02d),cursed,-1' % rc)
        p("MONSTER:('L',\"lich\"),(%02d,%02d),asleep" % (rc[0] + 1, rc[1]))
    p('# A few candles for those who would rather not stumble in the dark')
    fl = floor_cells(g, 8, 66)
    rng.shuffle(fl)
    p('OBJECT:(\'(\',"wax candle"),(%02d,%02d),quantity:1d3' % fl[0])
    p('OBJECT:(\'(\',"tallow candle"),(%02d,%02d),quantity:1d3' % fl[1])
    p('OBJECT:(\'(\',"tallow candle"),(%02d,%02d),quantity:1d2' % fl[2])
    for _ in range(9):
        p('OBJECT:random,random')
    for _ in range(rng.randint(9, 11)):
        p('TRAP:random,random')
    mc = moat_cells(g)
    rng.shuffle(mc)
    for i, name in enumerate(('giant eel', 'giant eel', 'electric eel',
                              'jellyfish', 'jellyfish')):
        if i < len(mc):
            p('MONSTER:(\';\',"%s"),(%02d,%02d)' % ((name,) + mc[i]))
    p('# The grue sleeps by the way down')
    p('MONSTER:(\'z\',"grue"),(%02d,%02d),asleep' % down)
    for _ in range(2):
        p('MONSTER:(\'z\',"moonbeast"),random')
    for _ in range(10):
        p('MONSTER:random,random')
    return '\n'.join(out) + '\n'


def main():
    text = '# BEGIN grue\n' + level(5, 5, 1) + '\n' + level(6, 11, 2) + '# END grue\n'
    if '--write' in sys.argv:
        p = os.path.join(os.path.dirname(__file__), '..', 'dat', 'medusa.des')
        s = open(p).read()
        if '# BEGIN grue' in s:
            a = s.index('# BEGIN grue')
            b = s.index('# END grue\n') + len('# END grue\n')
            s = s[:a] + text + s[b:]
        else:
            s = s.rstrip('\n') + '\n\n' + text
        open(p, 'w').write(s)
    else:
        sys.stdout.write(text)


main()
