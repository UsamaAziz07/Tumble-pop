"""
Generate cohesive, transparent game art for Tumble POP.

Outputs 64x64 tiles + atmospheric backgrounds as PNGs (RGBA where useful),
matching the formats the game already loads. Run with the repo's Python.
"""
import os
import math
import random
from PIL import Image, ImageDraw, ImageFilter

random.seed(7)

OUT = os.path.join(os.path.dirname(__file__), "..", "Project1", "Project1", "Assets", "Sprites")
OUT = os.path.abspath(OUT)
os.makedirs(OUT, exist_ok=True)


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))


def save(img, name):
    p = os.path.join(OUT, name)
    img.save(p)
    print("wrote", p, img.size, img.mode)


# ---------------------------------------------------------------------------
# Solid stone block tile (64x64, opaque) - beveled, with subtle cracks.
# ---------------------------------------------------------------------------
def make_block():
    S = 64
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    base_top = (78, 86, 120)
    base_bot = (34, 38, 60)
    for y in range(S):
        t = y / (S - 1)
        d.line([(0, y), (S, y)], fill=lerp(base_top, base_bot, t) + (255,))
    # speckle texture
    for _ in range(420):
        x = random.randint(0, S - 1)
        y = random.randint(0, S - 1)
        c = random.randint(-18, 18)
        px = img.getpixel((x, y))
        img.putpixel((x, y), (max(0, min(255, px[0] + c)),
                              max(0, min(255, px[1] + c)),
                              max(0, min(255, px[2] + c)), 255))
    # bevel highlight (top/left) + shadow (bottom/right)
    d.line([(0, 0), (S - 1, 0)], fill=(150, 160, 200, 255), width=2)
    d.line([(0, 0), (0, S - 1)], fill=(130, 140, 185, 255), width=2)
    d.line([(0, S - 1), (S - 1, S - 1)], fill=(16, 18, 30, 255), width=3)
    d.line([(S - 1, 0), (S - 1, S - 1)], fill=(20, 22, 36, 255), width=3)
    # a couple of cracks
    for _ in range(2):
        x = random.randint(14, 50)
        y = random.randint(8, 24)
        pts = [(x, y)]
        for _ in range(5):
            x += random.randint(-6, 6)
            y += random.randint(4, 9)
            pts.append((x, y))
        d.line(pts, fill=(20, 22, 34, 180), width=1)
    return img.convert("RGB")


# ---------------------------------------------------------------------------
# One-way platform tile (64x64, RGBA). A glowing crystal-stone ledge that
# occupies the top portion of the cell so it reads as a thin platform.
# ---------------------------------------------------------------------------
def make_platform():
    S = 64
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    top = 1
    h = 30
    # slab body
    body_top = (96, 196, 220)
    body_bot = (28, 84, 120)
    for y in range(top, top + h):
        t = (y - top) / (h - 1)
        d.line([(2, y), (S - 3, y)], fill=lerp(body_top, body_bot, t) + (255,))
    # rounded dark border
    d.rounded_rectangle([2, top, S - 3, top + h], radius=6, outline=(14, 40, 60, 255), width=2)
    # bright top glow line
    d.line([(5, top + 1), (S - 6, top + 1)], fill=(200, 255, 255, 255), width=2)
    # crystal facets
    for cx in range(10, S - 8, 16):
        d.polygon([(cx, top + 4), (cx + 6, top + 12), (cx, top + 20), (cx - 6, top + 12)],
                  fill=(170, 240, 255, 90))
    # soft under-glow fading down
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse([6, top + h - 8, S - 7, top + h + 20], fill=(90, 210, 240, 70))
    glow = glow.filter(ImageFilter.GaussianBlur(5))
    img = Image.alpha_composite(glow, img)
    return img


# ---------------------------------------------------------------------------
# Atmospheric gameplay background (parallax-friendly, opaque RGB).
# Deep gradient sky, stars, twin moons, distant mountains, fog band.
# ---------------------------------------------------------------------------
def make_bg(W=1600, H=900, palette="violet"):
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    if palette == "violet":
        sky_top = (18, 16, 40)
        sky_mid = (54, 32, 86)
        sky_bot = (120, 70, 120)
    else:  # teal
        sky_top = (10, 22, 40)
        sky_mid = (18, 54, 78)
        sky_bot = (40, 110, 120)
    for y in range(H):
        t = y / (H - 1)
        if t < 0.6:
            c = lerp(sky_top, sky_mid, t / 0.6)
        else:
            c = lerp(sky_mid, sky_bot, (t - 0.6) / 0.4)
        d.line([(0, y), (W, y)], fill=c)
    # stars
    for _ in range(260):
        x = random.randint(0, W - 1)
        y = random.randint(0, int(H * 0.6))
        b = random.randint(120, 255)
        r = random.choice([0, 0, 0, 1])
        d.ellipse([x, y, x + r, y + r], fill=(b, b, min(255, b + 20)))
    # glow moon
    moon = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    md = ImageDraw.Draw(moon)
    mx, my, mr = int(W * 0.78), int(H * 0.22), 70
    md.ellipse([mx - mr, my - mr, mx + mr, my + mr], fill=(255, 240, 210, 255))
    halo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    hd = ImageDraw.Draw(halo)
    hd.ellipse([mx - mr * 2, my - mr * 2, mx + mr * 2, my + mr * 2], fill=(255, 230, 190, 60))
    halo = halo.filter(ImageFilter.GaussianBlur(40))
    img = Image.alpha_composite(img.convert("RGBA"), halo)
    img = Image.alpha_composite(img, moon).convert("RGB")
    d = ImageDraw.Draw(img)
    # layered mountains
    def mountains(base_y, color, jag, step):
        pts = [(0, H)]
        x = 0
        y = base_y
        while x <= W:
            y = base_y + random.randint(-jag, jag)
            pts.append((x, y))
            x += step
        pts.append((W, H))
        d.polygon(pts, fill=color)
    mountains(int(H * 0.62), lerp(sky_mid, (0, 0, 0), 0.35), 60, 120)
    mountains(int(H * 0.72), lerp(sky_mid, (0, 0, 0), 0.55), 80, 90)
    mountains(int(H * 0.82), lerp(sky_bot, (0, 0, 0), 0.7), 50, 70)
    # fog band
    fog = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    fd = ImageDraw.Draw(fog)
    fd.rectangle([0, int(H * 0.66), W, int(H * 0.8)], fill=(200, 210, 240, 40))
    fog = fog.filter(ImageFilter.GaussianBlur(30))
    img = Image.alpha_composite(img.convert("RGBA"), fog).convert("RGB")
    return img


# ---------------------------------------------------------------------------
# Selection-screen background: clean vignette gradient with soft light rays.
# ---------------------------------------------------------------------------
def make_menu_bg(W=1280, H=960):
    img = make_bg(W, H, palette="violet")
    d = ImageDraw.Draw(img, "RGBA")
    # vignette
    vg = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    vd = ImageDraw.Draw(vg)
    vd.rectangle([0, 0, W, H], fill=(0, 0, 0, 0))
    vd.ellipse([-W * 0.2, -H * 0.2, W * 1.2, H * 1.2], fill=(0, 0, 0, 0),
               outline=(0, 0, 0, 0))
    # darken edges
    edge = Image.new("L", (W, H), 0)
    ed = ImageDraw.Draw(edge)
    ed.ellipse([int(W * 0.12), int(H * 0.10), int(W * 0.88), int(H * 0.95)], fill=255)
    edge = edge.filter(ImageFilter.GaussianBlur(120))
    dark = Image.new("RGBA", (W, H), (0, 0, 0, 150))
    inv = Image.eval(edge, lambda a: 150 - int(a * 150 / 255))
    dark.putalpha(inv)
    img = Image.alpha_composite(img.convert("RGBA"), dark).convert("RGB")

    # Bake the two character-card panels straight into the background so the
    # game can render the select screen with sprites + text only (no shapes).
    # These coordinates must match cardCX / CARD_Y / CARD_W / CARD_H in main.cpp.
    CARD_W, CARD_H, CARD_Y = 380, 470, 300
    card_cx = [330, 950]
    accent = [(255, 214, 90), (150, 240, 150)]
    panel = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    pd = ImageDraw.Draw(panel)
    for i, cx in enumerate(card_cx):
        x0, y0 = cx - CARD_W // 2, CARD_Y
        x1, y1 = cx + CARD_W // 2, CARD_Y + CARD_H
        pd.rounded_rectangle([x0, y0, x1, y1], radius=26, fill=(16, 14, 32, 210))
        # soft inner sheen
        pd.rounded_rectangle([x0 + 6, y0 + 6, x1 - 6, y1 - 6], radius=22,
                             outline=(70, 78, 120, 120), width=2)
        # coloured top accent bar
        ac = accent[i]
        pd.rounded_rectangle([x0 + 14, y0 + 14, x1 - 14, y0 + 30], radius=8,
                             fill=ac + (235,))
        # glowing pedestal disc under the preview
        cyf = y0 + 150
        pd.ellipse([cx - 92, cyf + 24, cx + 92, cyf + 70], fill=ac + (45,))
    panel = panel.filter(ImageFilter.GaussianBlur(0.6))
    img = Image.alpha_composite(img.convert("RGBA"), panel).convert("RGB")
    return img


# ---------------------------------------------------------------------------
# Selection frame drawn over the chosen card (transparent, neutral glow).
# ---------------------------------------------------------------------------
def make_selector(W=412, H=502):
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # outer glow
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.rounded_rectangle([6, 6, W - 6, H - 6], radius=30,
                         outline=(255, 255, 255, 255), width=10)
    glow = glow.filter(ImageFilter.GaussianBlur(7))
    img = Image.alpha_composite(glow, img)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([10, 10, W - 10, H - 10], radius=26,
                        outline=(255, 255, 255, 255), width=4)
    # corner ticks for a HUD feel
    for (cx, cy) in [(28, 28), (W - 28, 28), (28, H - 28), (W - 28, H - 28)]:
        d.line([(cx - 14, cy), (cx + 14, cy)], fill=(255, 255, 255, 255), width=4)
        d.line([(cx, cy - 14), (cx, cy + 14)], fill=(255, 255, 255, 255), width=4)
    return img


# ---------------------------------------------------------------------------
# Decorative glowing crystal (for world ambiance), transparent.
# ---------------------------------------------------------------------------
def make_crystal():
    S = 48
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    cx = S // 2
    pts = [(cx, 4), (cx + 10, 24), (cx + 5, 44), (cx - 5, 44), (cx - 10, 24)]
    d.polygon(pts, fill=(150, 240, 255, 235), outline=(220, 255, 255, 255))
    d.line([(cx, 6), (cx, 42)], fill=(230, 255, 255, 200), width=1)
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse([6, 6, S - 6, S - 6], fill=(90, 210, 255, 70))
    glow = glow.filter(ImageFilter.GaussianBlur(6))
    return Image.alpha_composite(glow, img)


if __name__ == "__main__":
    save(make_block(), "block1.png")
    save(make_platform(), "pillar.png")
    save(make_bg(1600, 900, "violet"), "bg.png")
    save(make_menu_bg(1280, 960), "bgs.png")
    save(make_selector(), "selector.png")
    save(make_crystal(), "crystal.png")
    print("done")
