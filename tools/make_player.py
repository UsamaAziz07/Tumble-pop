"""Compose a pixel-perfect player spritesheet from CC0 'Pixel Adventure'
characters (by Pixel Frog, https://pixelfrog-assets.itch.io/pixel-adventure-1).

To make the poppers look cooler than the old frog, both heroes are now the
sleek cyber 'Virtual Guy', recoloured as a gold (Yellow Popper) and an emerald
(Green Popper) palette swap. Recolouring is a per-pixel HSV hue-set on the
coloured pixels only, so outlines, the visor glass and shading are preserved.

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
import colorsys
from PIL import Image

CELL = 32
PA = os.path.join(os.path.dirname(__file__), "pa")
OUT = os.path.join(os.path.dirname(__file__), "..",
                   "Project1", "Project1", "Assets", "Sprites", "players.png")


def load_frames(char_dir, name):
    im = Image.open(os.path.join(PA, char_dir, name + ".png")).convert("RGBA")
    n = im.size[0] // CELL
    out = []
    for i in range(n):
        fr = im.crop((i * CELL, 0, (i + 1) * CELL, CELL))
        fr = fr.transpose(Image.FLIP_LEFT_RIGHT)  # face LEFT
        out.append(fr)
    return out


def recolor(frame, hue_deg, sat_boost=1.1):
    """Set the hue of clearly-coloured pixels to `hue_deg` (keeping their
    saturation/value), leaving near-grey pixels (outlines, visor glass) alone.
    Pixel-exact, no blurring."""
    px = frame.load()
    w, h = frame.size
    hue = hue_deg / 360.0
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            hh, ss, vv = colorsys.rgb_to_hsv(r / 255.0, g / 255.0, b / 255.0)
            if ss > 0.15:
                hh = hue
                ss = min(1.0, ss * sat_boost)
            nr, ng, nb = colorsys.hsv_to_rgb(hh, ss, vv)
            px[x, y] = (int(nr * 255), int(ng * 255), int(nb * 255), a)
    return frame


# Both poppers are the cyber 'Virtual Guy'; recoloured to gold / emerald.
CHARS = [
    # (source folder, base row, hue in degrees)
    ("virtual_guy", 0, 48),    # Yellow Popper (gold)
    ("virtual_guy", 4, 135),   # Green Popper (emerald)
]

SHEET_W = 12 * CELL
SHEET_H = 8 * CELL
sheet = Image.new("RGBA", (SHEET_W, SHEET_H), (0, 0, 0, 0))


def place_row(frames, row, start_col=0):
    for i, fr in enumerate(frames):
        sheet.paste(fr, ((start_col + i) * CELL, row * CELL))


def build_character(char_dir, base_row, hue_deg):
    anims = {
        "idle": load_frames(char_dir, "Idle"),
        "run":  load_frames(char_dir, "Run"),
        "jump": load_frames(char_dir, "Jump"),
        "fall": load_frames(char_dir, "Fall"),
        "djmp": load_frames(char_dir, "Double_Jump"),
        "hit":  load_frames(char_dir, "Hit"),
    }
    def t(fr):
        return recolor(fr.copy(), hue_deg)
    place_row([t(f) for f in anims["idle"]], base_row + 0)
    place_row([t(f) for f in anims["run"]],  base_row + 1)
    place_row([t(anims["jump"][0])], base_row + 2, 0)
    place_row([t(anims["fall"][0])], base_row + 2, 1)
    place_row([t(f) for f in anims["djmp"]], base_row + 2, 2)
    place_row([t(f) for f in anims["hit"]],  base_row + 3)


for char_dir, base_row, hue_deg in CHARS:
    build_character(char_dir, base_row, hue_deg)

os.makedirs(os.path.dirname(OUT), exist_ok=True)
sheet.save(OUT)
print("wrote", os.path.normpath(OUT), sheet.size)
