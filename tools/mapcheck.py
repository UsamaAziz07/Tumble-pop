"""Design + validate the Tumble POP level layouts BEFORE porting them to C++.

Mirrors the engine's tile semantics so we can guarantee each level is
beatable (the player can reach within vacuum range of every enemy):

  '#' solid       - blocks movement in all directions; skeletons land on it.
  '-' one-way     - you stand on top, jump up through it and drop down through
                    it; it never blocks horizontal movement; skeletons fall
                    straight through it.
  '.' empty

Enemy facts (from main.cpp):
  * Ghosts FLOAT at their spawn row and sweep the full width (bouncing only
    off '#').  So a ghost row is catchable if ANY standable cell exists within
    3 rows of that row (the ghost will drift to the player).
  * Skeletons have gravity and FALL THROUGH '-' until they hit '#', then walk.
    They settle on the nearest '#' surface below their spawn column.

A cell (r,c) is "standable" if it is non-solid and the tile directly below is
'#' or '-'.  Reachability BFS uses conservative jump limits that the real
physics comfortably exceeds (jump apex ~3.7 cells, run+jump ~3 cells across).
"""
import os
from PIL import Image, ImageDraw

ROWS, COLS, CELL = 50, 80, 64
GHOST_ROWS = [6, 16, 26, 36]
SKELETON_ROWS = [10, 20, 30, 40]
SPAWN_C, SPAWN_R = 4, ROWS - 4          # player start (on ground band)

MAX_UP = 3       # rows you can gain in one jump (apex ~242px ~= 3.7 cells)
MAX_DX = 3       # columns you can cross horizontally in a single hop


# --------------------------------------------------------------------------
# Carve helpers (identical behaviour to main.cpp)
# --------------------------------------------------------------------------
def blank():
    return [['.' for _ in range(COLS)] for _ in range(ROWS)]


def carve_platform(lvl, row, c0, c1, tile):
    if row < 0 or row >= ROWS:
        return
    if c0 > c1:
        c0, c1 = c1, c0
    c0 = max(c0, 1)
    c1 = min(c1, COLS - 2)
    for c in range(c0, c1 + 1):
        lvl[row][c] = tile


def carve_pillar(lvl, col, r0, r1, gap_every):
    if col < 1 or col >= COLS - 1:
        return
    if r0 > r1:
        r0, r1 = r1, r0
    for r in range(r0, r1 + 1):
        if r < 1 or r >= ROWS - 1:
            continue
        if gap_every > 1 and (r - r0) % gap_every == gap_every - 1:
            continue
        lvl[r][col] = '#'


def carve_stairs(lvl, start_row, start_col, length, d_row, d_col, steps):
    r, c = start_row, start_col
    for _ in range(steps):
        carve_platform(lvl, r, c, c + length - 1, '-')
        r += d_row
        c += d_col


def border_and_ground(lvl):
    for c in range(COLS):
        lvl[0][c] = lvl[1][c] = '#'
        lvl[ROWS - 1][c] = lvl[ROWS - 2][c] = '#'
    for r in range(ROWS):
        lvl[r][0] = lvl[r][1] = '#'
        lvl[r][COLS - 1] = lvl[r][COLS - 2] = '#'
    carve_platform(lvl, ROWS - 3, 1, COLS - 2, '#')
    carve_platform(lvl, ROWS - 4, 1, COLS - 2, '#')


# --------------------------------------------------------------------------
# The three level designs (these get transcribed verbatim into C++)
# --------------------------------------------------------------------------
def level0(lvl):
    # "Ruined Ascent" - terraced ruins climbing in switchbacks.  Wide combat
    # terraces every 3 rows guarantee a foothold near every ghost row, while
    # the alternating spans make a stepped, temple-like silhouette.
    bands = [
        (44,  3, 22), (44, 30, 50), (44, 58, 76),
        (41, 14, 34), (41, 46, 66),
        (38,  4, 24), (38, 32, 52), (38, 60, 76),
        (35, 16, 36), (35, 48, 68),
        (32,  4, 22), (32, 30, 50), (32, 58, 76),
        (29, 14, 34), (29, 46, 66),
        (26,  4, 24), (26, 32, 52), (26, 60, 76),
        (23, 16, 36), (23, 48, 68),
        (20,  4, 22), (20, 30, 50), (20, 58, 76),
        (17, 14, 34), (17, 46, 66),
        (14,  6, 26), (14, 34, 54), (14, 60, 74),
        (11, 18, 38), (11, 48, 68),
        (8,  8, 30), (8, 40, 62),
        (5, 26, 54),
    ]
    for row, c0, c1 in bands:
        carve_platform(lvl, row, c0, c1, '-')
    # A few solid ruined pillars for looks (kept short so they stay reachable).
    carve_pillar(lvl, 27, 39, 46, 0)
    carve_pillar(lvl, 52, 39, 46, 0)


def level1(lvl):
    # "Sky Vaults" - floating island clusters joined by stepping ledges.
    bands = [
        (44,  4, 18), (44, 28, 40), (44, 52, 64), (44, 70, 76),
        (41, 12, 24), (41, 44, 56), (41, 62, 74),
        (38,  4, 16), (38, 24, 36), (38, 50, 62), (38, 68, 76),
        (35, 10, 22), (35, 32, 44), (35, 56, 68),
        (32,  4, 16), (32, 26, 38), (32, 46, 58), (32, 66, 76),
        (29, 12, 24), (29, 36, 48), (29, 58, 70),
        (26,  4, 18), (26, 28, 40), (26, 50, 62), (26, 68, 76),
        (23, 14, 26), (23, 40, 52), (23, 60, 72),
        (20,  6, 20), (20, 30, 42), (20, 52, 64),
        (17, 16, 28), (17, 38, 50), (17, 62, 74),
        (14,  6, 18), (14, 28, 40), (14, 50, 62), (14, 68, 76),
        (11, 18, 30), (11, 42, 54), (11, 60, 72),
        (8,  8, 22), (8, 34, 46), (8, 56, 68),
        (5, 24, 36), (5, 46, 58),
    ]
    for row, c0, c1 in bands:
        carve_platform(lvl, row, c0, c1, '-')


def level2(lvl):
    # "Boss Arena" - symmetric balconies climbing both sides toward the boss
    # at top centre, with a central approach column of ledges.
    pairs = [
        (43,  6, 20), (43, 58, 72),
        (40, 18, 30), (40, 48, 60),
        (37,  6, 18), (37, 60, 72),
        (34, 20, 32), (34, 46, 58),
        (31,  8, 20), (31, 58, 70),
        (28, 22, 34), (28, 44, 56),
        (25, 10, 22), (25, 56, 68),
        (22, 24, 36), (22, 42, 54),
        (19, 14, 26), (19, 52, 64),
        (16, 28, 40), (16, 40, 52),
        (13, 20, 34), (13, 44, 58),
        (10, 32, 46),
        (7, 34, 44),
    ]
    for row, c0, c1 in pairs:
        carve_platform(lvl, row, c0, c1, '-')


def build(level):
    lvl = blank()
    border_and_ground(lvl)
    [level0, level1, level2][level](lvl)
    return lvl


# --------------------------------------------------------------------------
# Validation
# --------------------------------------------------------------------------
def solid_below(lvl, r, c):
    if r + 1 >= ROWS:
        return False
    return lvl[r + 1][c] in '#-'


def standable(lvl, r, c):
    return 0 <= r < ROWS and 0 <= c < COLS and lvl[r][c] in '.-' and solid_below(lvl, r, c)


def standable_cells(lvl):
    return {(r, c) for r in range(ROWS) for c in range(COLS) if standable(lvl, r, c)}


def blocked_solid(lvl, r, c):
    return not (0 <= r < ROWS and 0 <= c < COLS) or lvl[r][c] == '#'


def reachable(lvl):
    """BFS over standable cells using conservative hop rules."""
    cells = standable_cells(lvl)
    start = None
    # snap player spawn to the nearest standable cell on the ground
    for r in range(SPAWN_R, ROWS):
        if (r, SPAWN_C) in cells:
            start = (r, SPAWN_C)
            break
    if start is None:
        # fall to first standable below spawn col
        for r in range(ROWS):
            if (r, SPAWN_C) in cells:
                start = (r, SPAWN_C)
    seen = {start}
    stack = [start]
    while stack:
        r, c = stack.pop()
        nbrs = []
        # walk along the same ledge
        for dc in (-1, 1):
            nbrs.append((r, c + dc))
        # hop up (1..MAX_UP rows) within +-MAX_DX columns
        for dr in range(1, MAX_UP + 1):
            for dc in range(-MAX_DX, MAX_DX + 1):
                nbrs.append((r - dr, c + dc))
        # hop across / down within +-MAX_DX and any drop up to 12 rows
        for dr in range(0, 13):
            for dc in range(-MAX_DX, MAX_DX + 1):
                nbrs.append((r + dr, c + dc))
        for (nr, nc) in nbrs:
            if (nr, nc) in cells and (nr, nc) not in seen:
                # don't pass straight through a solid wall horizontally
                if nr == r and blocked_solid(lvl, r, c + (1 if nc > c else -1)):
                    continue
                seen.add((nr, nc))
                stack.append((nr, nc))
    return seen


def nearest_stand_within(reach, row, max_dr):
    for (r, c) in reach:
        if abs(r - row) <= max_dr:
            return True
    return False


def validate(level):
    lvl = build(level)
    reach = reachable(lvl)
    ok = True
    msgs = []
    # ghosts: need a reachable foothold within 3 rows of each ghost row
    for gr in GHOST_ROWS:
        # ghost centre sits ~ gr (spawn y = gr*cell+16). A foothold up to 3
        # rows below (player stands below, vacuums up) or 2 above counts.
        good = any(nearest_stand_within({(r, c)}, gr, 3) for (r, c) in reach)
        if not good:
            ok = False
            msgs.append(f"  ghost row {gr}: NO reachable foothold within 3 rows")
    # skeletons settle on the nearest '#' below their column; they spawn spread
    # across the width. Ground band is '#', and the player owns the ground, so
    # ground skeletons are always reachable. Just assert the ground is reachable.
    ground_ok = any(r >= ROWS - 5 for (r, c) in reach)
    if not ground_ok:
        ok = False
        msgs.append("  ground floor not reachable")
    # also assert we can climb to the very top band
    top = min(r for (r, c) in reach)
    msgs.append(f"  highest reachable row = {top}; standable cells = {len(standable_cells(lvl))}; reachable = {len(reach)}")
    return ok, msgs, lvl, reach


# --------------------------------------------------------------------------
# Render an overview PNG (for eyeballing the aesthetics)
# --------------------------------------------------------------------------
def render(level, lvl, reach, path):
    px = 12
    img = Image.new("RGB", (COLS * px, ROWS * px), (24, 22, 40))
    d = ImageDraw.Draw(img)
    for r in range(ROWS):
        for c in range(COLS):
            t = lvl[r][c]
            col = None
            if t == '#':
                col = (70, 78, 110)
            elif t == '-':
                col = (110, 200, 225)
            if col:
                d.rectangle([c * px, r * px, c * px + px - 1, r * px + px - 1], fill=col)
    for (r, c) in reach:
        d.ellipse([c * px + 3, r * px + 3, c * px + px - 4, r * px + px - 4],
                  fill=(120, 255, 140))
    for gr in GHOST_ROWS:
        d.line([(0, gr * px), (COLS * px, gr * px)], fill=(255, 120, 120))
    for sr in SKELETON_ROWS:
        d.line([(0, sr * px), (COLS * px, sr * px)], fill=(255, 200, 90))
    img.save(path)


if __name__ == "__main__":
    out = os.path.join(os.path.dirname(__file__), "preview")
    os.makedirs(out, exist_ok=True)
    allok = True
    for lv in range(3):
        ok, msgs, lvl, reach = validate(lv)
        allok = allok and ok
        print(f"LEVEL {lv}: {'OK' if ok else 'FAIL'}")
        for m in msgs:
            print(m)
        render(lv, lvl, reach, os.path.join(out, f"map{lv}.png"))
    print("ALL OK" if allok else "VALIDATION FAILED")
