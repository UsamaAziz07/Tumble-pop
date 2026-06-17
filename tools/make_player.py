"""Compose a pixel-perfect player spritesheet from the CC0 Pixel Adventure
'Ninja Frog' (by Pixel Frog, https://pixelfrog-assets.itch.io/pixel-adventure-1).

Output: Assets/Sprites/players.png  (RGBA, exact 32x32 grid)
Layout (cell = 32x32):
  Yellow popper : rows 0..3  (y   0..127)
  Green  popper : rows 4..7  (y 128..255)
Per character:
  row r+0 : Idle        (11 frames)
  row r+1 : Run         (12 frames)
  row r+2 : Jump(col0) Fall(col1) DoubleJump(col2..7)
  row r+3 : Hit         (7 frames)
Frames are flipped horizontally so the character faces LEFT, matching the
engine convention (get_current_frame negates width when facingRight).
"""
import os
from PIL import Image

CELL = 32
SRC = os.path.join(os.path.dirname(__file__), "pa", "ninja")
OUT = os.path.join(os.path.dirname(__file__), "..",
                   "Project1", "Project1", "Assets", "Sprites", "players.png")


def load_frames(name):
    im = Image.open(os.path.join(SRC, name + ".png")).convert("RGBA")
    n = im.size[0] // CELL
    out = []
    for i in range(n):
        fr = im.crop((i * CELL, 0, (i + 1) * CELL, CELL))
        fr = fr.transpose(Image.FLIP_LEFT_RIGHT)  # face LEFT
        out.append(fr)
    return out


def recolor_yellow(frame):
    """Shift the frog's green/teal body toward warm yellow, pixel-exact."""
    px = frame.load()
    w, h = frame.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            mx, mn = max(r, g, b), min(r, g, b)
            # Only retint colored (non-grey) pixels that lean green/cyan.
            if mx - mn > 18 and g >= r:
                # Map green-dominant -> yellow: pull red up to green, drop blue.
                nr = min(255, int(g * 0.95 + 40))
                ng = min(255, int(g * 0.92 + 30))
                nb = int(b * 0.35)
                px[x, y] = (nr, ng, nb, a)
    return frame


anims = {
    "idle": load_frames("Idle"),
    "run":  load_frames("Run"),
    "jump": load_frames("Jump"),
    "fall": load_frames("Fall"),
    "djmp": load_frames("Double_Jump"),
    "hit":  load_frames("Hit"),
}

# Body bounding box (union over idle+run) for hitbox tuning.
minx = miny = 999
maxx = maxy = 0
for fr in anims["idle"] + anims["run"]:
    bb = fr.getbbox()
    if bb:
        minx, miny = min(minx, bb[0]), min(miny, bb[1])
        maxx, maxy = max(maxx, bb[2]), max(maxy, bb[3])
print("body bbox in cell:", (minx, miny, maxx, maxy),
      "-> w", maxx - minx, "h", maxy - miny)

SHEET_W = 12 * CELL
SHEET_H = 8 * CELL
sheet = Image.new("RGBA", (SHEET_W, SHEET_H), (0, 0, 0, 0))


def place_row(frames, row, start_col=0):
    for i, fr in enumerate(frames):
        sheet.paste(fr, ((start_col + i) * CELL, row * CELL))


def build_character(base_row, tint):
    def t(fr):
        return recolor_yellow(fr.copy()) if tint else fr
    place_row([t(f) for f in anims["idle"]], base_row + 0)
    place_row([t(f) for f in anims["run"]],  base_row + 1)
    place_row([t(anims["jump"][0])], base_row + 2, 0)
    place_row([t(anims["fall"][0])], base_row + 2, 1)
    place_row([t(f) for f in anims["djmp"]], base_row + 2, 2)
    place_row([t(f) for f in anims["hit"]],  base_row + 3)


build_character(0, tint=True)   # yellow popper, rows 0..3
build_character(4, tint=False)  # green popper,  rows 4..7

os.makedirs(os.path.dirname(OUT), exist_ok=True)
sheet.save(OUT)
print("wrote", os.path.normpath(OUT), sheet.size)
