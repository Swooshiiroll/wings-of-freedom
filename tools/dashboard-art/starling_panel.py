#!/usr/bin/env python3
"""Draws the XF-77 Starling's cockpit panel art (design/starling_panel.md).

The panel is our own pixel art, drawn by this script rather than converted from an owner PSD:
a dark gunmetal panel with steel bezels and amber/red CRT screens, a round radar, round speed
and altitude dials, a round attitude indicator, and the XF-77 STARLING plate. The frames, the
static labels and the dial faces are in the PNGs; the game draws the readings, needles, bars,
radar and damage into them (core/jet_panel.cpp, paint_starling_panel).

Run it from the repository root:

    python3 tools/dashboard-art/starling_panel.py

It writes assets/dashboard_starling/*.png and layout.txt: the same part names and face places as
the jet panel (design/jet_panel.md), with the runway lamps 4 px higher beside the Starling's RWY
label, so the cockpit's damage and crack maps fit it.
"""

from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "assets" / "dashboard_starling"

# The game's ink colours (core/panel_painter.hpp) and the Starling's steel and gunmetal.
INK = (230, 226, 204)
AMBER = (240, 188, 60)
RED = (232, 60, 44)
GOOD = (110, 220, 90)
CRT = (8, 10, 12)
SCAN = (11, 14, 17)
STEEL = (72, 80, 90)
STEEL_L = (150, 160, 172)
STEEL_D = (36, 40, 46)
PANEL = (24, 27, 31)
PANEL_D = (16, 18, 21)
PANEL_L = (34, 38, 44)
DIM = (166, 136, 86)
GRID = (92, 68, 34)
ORANGE = (255, 100, 44)
SKY = (44, 72, 100)
EARTH = (104, 68, 46)
STRIPE_CREAM = (244, 236, 210)
STRIPE_RED = (200, 52, 42)

# The 3 x 5 pixel font, as core/pixel_font.cpp has it (three bits a row, 4 = left, 1 = right).
FONT = {
    "0": [7, 5, 5, 5, 7], "1": [2, 6, 2, 2, 7], "2": [7, 1, 7, 4, 7], "3": [7, 1, 3, 1, 7],
    "4": [5, 5, 7, 1, 1], "5": [7, 4, 7, 1, 7], "6": [7, 4, 7, 5, 7], "7": [7, 1, 2, 2, 2],
    "8": [7, 5, 7, 5, 7], "9": [7, 5, 7, 1, 7], "A": [2, 5, 7, 5, 5], "B": [6, 5, 6, 5, 6],
    "C": [3, 4, 4, 4, 3], "D": [6, 5, 5, 5, 6], "E": [7, 4, 6, 4, 7], "F": [7, 4, 6, 4, 4],
    "G": [3, 4, 5, 5, 3], "H": [5, 5, 7, 5, 5], "I": [7, 2, 2, 2, 7], "J": [1, 1, 1, 5, 2],
    "K": [5, 5, 6, 5, 5], "L": [4, 4, 4, 4, 7], "M": [5, 7, 7, 5, 5], "N": [6, 5, 5, 5, 5],
    "O": [2, 5, 5, 5, 2], "P": [6, 5, 6, 4, 4], "Q": [2, 5, 5, 7, 3], "R": [6, 5, 6, 5, 5],
    "S": [3, 4, 2, 1, 6], "T": [7, 2, 2, 2, 2], "U": [5, 5, 5, 5, 7], "V": [5, 5, 5, 5, 2],
    "W": [5, 5, 7, 7, 5], "X": [5, 5, 2, 5, 5], "Y": [5, 5, 2, 2, 2], "Z": [7, 1, 2, 4, 7],
    ".": [0, 0, 0, 0, 2], ":": [0, 2, 0, 2, 0], "-": [0, 0, 7, 0, 0], "+": [0, 2, 7, 2, 0],
    " ": [0, 0, 0, 0, 0],
}


def text_width(words):
    return len(words) * 4 - 1 if words else 0


def text(img, x, y, words, colour):
    for i, ch in enumerate(words.upper()):
        glyph = FONT.get(ch, [0] * 5)
        for row, bits in enumerate(glyph):
            for col in range(3):
                if bits & (4 >> col):
                    px, py = x + i * 4 + col, y + row
                    if 0 <= px < img.width and 0 <= py < img.height:
                        img.putpixel((px, py), colour)


def text_centred(img, cx, y, words, colour):
    text(img, round(cx - text_width(words) / 2), y, words, colour)


def fill(img, x, y, w, h, colour):
    if w <= 0 or h <= 0:
        return
    for yy in range(max(0, y), min(img.height, y + h)):
        for xx in range(max(0, x), min(img.width, x + w)):
            img.putpixel((xx, yy), colour)


def line(img, x0, y0, x1, y1, colour):
    x0, y0, x1, y1 = round(x0), round(y0), round(x1), round(y1)
    n = max(abs(x1 - x0), abs(y1 - y0), 1)
    for i in range(n + 1):
        t = i / n
        x, y = round(x0 + (x1 - x0) * t), round(y0 + (y1 - y0) * t)
        if 0 <= x < img.width and 0 <= y < img.height:
            img.putpixel((x, y), colour)


def disc(img, cx, cy, r, colour):
    for y in range(max(0, int(cy - r) - 1), min(img.height, int(cy + r) + 2)):
        for x in range(max(0, int(cx - r) - 1), min(img.width, int(cx + r) + 2)):
            if (x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r:
                img.putpixel((x, y), colour)


def ring(img, cx, cy, r, colour, thick=1.0):
    for y in range(max(0, int(cy - r) - 2), min(img.height, int(cy + r) + 3)):
        for x in range(max(0, int(cx - r) - 2), min(img.width, int(cx + r) + 3)):
            d = ((x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2) ** 0.5
            if r - thick <= d <= r:
                img.putpixel((x, y), colour)


def polar(cx, cy, r, deg):
    import math

    a = math.radians(deg)
    return cx + r * math.sin(a), cy - r * math.cos(a)


def chamfer_mask(w, h, cut):
    """True for pixels inside a rectangle whose corners are cut by `cut` pixels."""
    keep = [[True] * w for _ in range(h)]
    for c in range(cut):
        for k in range(cut - c):
            for x, y in ((c, k), (w - 1 - c, k), (c, h - 1 - k), (w - 1 - c, h - 1 - k)):
                if 0 <= x < w and 0 <= y < h:
                    keep[y][x] = False
    return keep


def screen(img, x, y, w, h, cut=2):
    """A dark CRT screen in a chamfered steel bezel, over whatever the panel has behind it."""
    keep = chamfer_mask(w, h, cut)
    layers = [
        (0, 1, STEEL_D),   # outer edge
        (1, 2, STEEL),     # bezel
        (2, 3, STEEL_L),   # highlight
        (3, 4, CRT),       # screen
    ]
    for yy in range(h):
        for xx in range(w):
            if not keep[yy][xx]:
                continue
            edge = min(xx, yy, w - 1 - xx, h - 1 - yy)
            if edge < 1:
                colour = STEEL_D
            elif edge < 2:
                colour = STEEL
            elif edge < 3:
                colour = STEEL_L if (yy <= 2 or xx <= 2) else STEEL_D
            else:
                colour = CRT if (yy % 3) else SCAN
            img.putpixel((x + xx, y + yy), colour)


# --- The panel, its strip and the damage pictures ---------------------------------------------
def panel():
    img = Image.new("RGBA", (480, 80), PANEL + (255,))
    # A gunmetal texture: broad soft bands and seams every 32 px, with small rivets.
    for yy in range(80):
        for xx in range(480):
            c = PANEL
            if (xx // 16 + yy // 16) % 2 == 0:
                c = (26, 29, 33)
            if xx % 32 == 0 and yy > 2:
                c = PANEL_D
            if yy % 16 == 0 and yy > 2:
                c = PANEL_D
            img.putpixel((xx, yy), c + (255,))
    for xx in range(480):
        img.putpixel((xx, 0), STRIPE_CREAM + (255,))
        img.putpixel((xx, 1), STRIPE_RED + (255,))
    for xx, yy in ((57, 6), (57, 62), (103, 6), (103, 62), (170, 6), (170, 62), (309, 6),
                   (309, 62), (353, 6), (353, 62), (400, 6), (400, 60)):
        img.putpixel((xx, yy), STEEL_L + (255,))
        img.putpixel((xx + 1, yy), STEEL + (255,))
    img.save(OUT / "panel_background.png")


def strip():
    img = Image.new("RGBA", (398, 10), (0, 0, 0, 0))
    screen(img, 0, 0, 398, 10, cut=1)
    img.save(OUT / "message_background.png")


def damage():
    img = Image.new("RGBA", (76, 76), (0, 0, 0, 0))
    screen(img, 0, 0, 76, 76, cut=2)
    # A faint scan/grid inside the scope for the wireframe to sit on.
    for y in range(5, 71, 8):
        for x in range(5, 71, 8):
            img.putpixel((x, y), (18, 22, 26, 255))
    img.save(OUT / "damage_background.png")
    label = Image.new("RGBA", (19, 5), (0, 0, 0, 0))
    text(label, 0, 0, "PILOT", INK + (255,))
    label.save(OUT / "damage_pilot_label.png")
    light = Image.new("RGBA", (6, 6), STEEL_D + (255,))
    fill(light, 1, 1, 4, 4, CRT + (255,))
    light.putpixel((0, 0), STEEL_L + (255,))
    light.putpixel((1, 0), STEEL_L + (255,))
    light.putpixel((0, 1), STEEL_L + (255,))
    light.save(OUT / "damage_pilot_light.png")


def lamps():
    for name, glass in (("green", GOOD), ("yellow", AMBER), ("red", RED)):
        img = Image.new("RGBA", (6, 6), STEEL_D + (255,))
        fill(img, 1, 1, 4, 4, glass + (255,))
        fill(img, 1, 1, 2, 1, (255, 255, 235, 255))
        img.putpixel((0, 0), STEEL_L + (255,))
        img.putpixel((1, 0), STEEL_L + (255,))
        img.save(OUT / f"runway_lamp_{name}.png")


# --- The faces --------------------------------------------------------------------------------
def caution():
    img = Image.new("RGBA", (55, 65), (0, 0, 0, 0))
    screen(img, 0, 0, 55, 65)
    text_centred(img, 27.5, 5, "CAUTION", DIM)
    line(img, 5, 12, 50, 12, STEEL_D)
    # Small warning chevrons beside the header.
    for x, y in ((4, 5), (5, 6), (6, 7), (6, 8), (5, 9), (4, 10), (50, 5), (49, 6), (48, 7),
                 (48, 8), (49, 9), (50, 10)):
        img.putpixel((x, y), AMBER + (255,))
    img.save(OUT / "caution_face.png")


def engine():
    img = Image.new("RGBA", (44, 65), (0, 0, 0, 0))
    screen(img, 0, 0, 44, 65)
    text(img, 7, 5, "L", INK + (255,))
    text(img, 28, 5, "R", INK + (255,))
    text(img, 4, 43, "FUEL", INK + (255,))
    line(img, 4, 51, 39, 51, STEEL_D)
    img.save(OUT / "engine_face.png")


def radar():
    img = Image.new("RGBA", (65, 65), (0, 0, 0, 0))
    screen(img, 0, 0, 65, 65)
    cx, cy = 32.5, 32.5
    # Round bezel and black scope.
    disc(img, cx, cy, 27.0, CRT + (255,))
    ring(img, cx, cy, 30.0, STEEL_D + (255,), 3.0)
    ring(img, cx, cy, 29.5, STEEL + (255,), 2.0)
    ring(img, cx, cy, 27.8, STEEL_L + (255,), 0.8)
    ring(img, cx, cy, 26.5, DIM + (255,), 0.6)
    # Bezel ticks, N at the top.
    for deg in range(0, 360, 30):
        x0, y0 = polar(cx, cy, 27.4, deg)
        x1, y1 = polar(cx, cy, 28.8, deg)
        line(img, x0, y0, x1, y1, DIM + (255,))
    text_centred(img, cx, 3, "N", DIM + (255,))
    img.save(OUT / "radar_face.png")


def heading():
    img = Image.new("RGBA", (136, 11), (0, 0, 0, 0))
    screen(img, 0, 0, 136, 11, cut=1)
    # The centre readout's steel frame is drawn by the game over the tape; leave the CRT clear.
    img.save(OUT / "heading_face.png")


def speed():
    img = Image.new("RGBA", (35, 53), (0, 0, 0, 0))
    screen(img, 0, 0, 35, 53)
    cx, cy = 17.5, 16.5
    disc(img, cx, cy, 14.5, CRT + (255,))
    ring(img, cx, cy, 16.0, STEEL_D + (255,), 2.0)
    ring(img, cx, cy, 15.4, STEEL + (255,), 1.2)
    ring(img, cx, cy, 14.5, STEEL_L + (255,), 0.6)
    for v in range(0, 801, 100):
        a = -135.0 + 270.0 * (v / 800.0)
        major = v % 200 == 0
        x0, y0 = polar(cx, cy, 13.0, a)
        x1, y1 = polar(cx, cy, 10.2 if major else 11.4, a)
        line(img, x0, y0, x1, y1, (INK if major else DIM) + (255,))
    for v, label in ((0, "0"), (400, "4"), (800, "8")):
        x, y = polar(cx, cy, 7.4, -135.0 + 270.0 * (v / 800.0))
        text_centred(img, x, round(y) - 2, label, INK + (255,))
    text(img, 3, 2, "KT", DIM + (255,))
    # Digital window.
    fill(img, 5, 34, 25, 9, STEEL_D + (255,))
    fill(img, 6, 35, 23, 7, CRT + (255,))
    img.putpixel((5, 34), STEEL_L + (255,))
    for xx in range(6, 28):
        img.putpixel((xx, 34), STEEL + (255,))
    img.save(OUT / "speed_face.png")


def alt():
    img = Image.new("RGBA", (35, 53), (0, 0, 0, 0))
    screen(img, 0, 0, 35, 53)
    cx, cy = 17.5, 16.5
    disc(img, cx, cy, 14.5, CRT + (255,))
    ring(img, cx, cy, 16.0, STEEL_D + (255,), 2.0)
    ring(img, cx, cy, 15.4, STEEL + (255,), 1.2)
    ring(img, cx, cy, 14.5, STEEL_L + (255,), 0.6)
    for v in range(0, 71, 10):
        a = -135.0 + 270.0 * (v / 70.0)
        major = v % 20 == 0
        x0, y0 = polar(cx, cy, 13.0, a)
        x1, y1 = polar(cx, cy, 10.2 if major else 11.4, a)
        line(img, x0, y0, x1, y1, (INK if major else DIM) + (255,))
    for v, label in ((0, "0"), (20, "20"), (40, "40"), (60, "60")):
        x, y = polar(cx, cy, 7.4, -135.0 + 270.0 * (v / 70.0))
        text_centred(img, x, round(y) - 2, label, INK + (255,))
    text(img, 3, 2, "FT", DIM + (255,))
    fill(img, 3, 34, 29, 9, STEEL_D + (255,))
    fill(img, 4, 35, 27, 7, CRT + (255,))
    img.putpixel((3, 34), STEEL_L + (255,))
    for xx in range(4, 31):
        img.putpixel((xx, 34), STEEL + (255,))
    img.save(OUT / "alt_face.png")


def target():
    img = Image.new("RGBA", (64, 53), (0, 0, 0, 0))
    screen(img, 0, 0, 64, 53)
    for y in range(8, 45, 8):
        for x in range(8, 57, 8):
            img.putpixel((x, y), GRID + (255,))
    # Corner brackets.
    for x, y in ((4, 4), (59, 4), (4, 48), (59, 48)):
        img.putpixel((x, y), DIM + (255,))
    img.save(OUT / "target_face.png")


def horizon():
    img = Image.new("RGBA", (42, 65), (0, 0, 0, 0))
    screen(img, 0, 0, 42, 65)
    cx, cy = 21.0, 21.0
    disc(img, cx, cy, 17.5, CRT + (255,))
    ring(img, cx, cy, 19.5, STEEL_D + (255,), 2.0)
    ring(img, cx, cy, 18.7, STEEL + (255,), 1.2)
    ring(img, cx, cy, 17.8, STEEL_L + (255,), 0.6)
    img.save(OUT / "horizon_face.png")


def clocks():
    img = Image.new("RGBA", (45, 65), (0, 0, 0, 0))
    screen(img, 0, 0, 45, 65)
    text_centred(img, 22.5, 3, "TIME", DIM)
    fill(img, 5, 9, 35, 9, STEEL_D + (255,))
    fill(img, 6, 10, 33, 7, CRT + (255,))
    img.putpixel((5, 9), STEEL_L + (255,))
    for xx in range(6, 39):
        img.putpixel((xx, 9), STEEL + (255,))
    text_centred(img, 22.5, 19, "FLOWN", DIM)
    fill(img, 5, 25, 35, 9, STEEL_D + (255,))
    fill(img, 6, 26, 33, 7, CRT + (255,))
    img.putpixel((5, 25), STEEL_L + (255,))
    for xx in range(6, 39):
        img.putpixel((xx, 25), STEEL + (255,))
    text(img, 4, 35, "RWY", INK + (255,))
    line(img, 5, 48, 39, 48, STEEL_D)
    text_centred(img, 22.5, 50, "XF-77", AMBER + (255,))
    text_centred(img, 22.5, 56, "STARLING", DIM + (255,))
    img.save(OUT / "clocks_face.png")


def layout():
    parts = [
        # name x y w h R G B (main colour), as the art's layout.txt.
        ("alt_face", 273, 14, 35, 53, *CRT),
        ("caution_face", 2, 2, 55, 65, *CRT),
        ("clocks_face", 355, 2, 45, 65, *CRT),
        ("damage_background", 402, 2, 76, 76, *CRT),
        ("damage_pilot_label", 434, 70, 19, 5, *INK),
        ("damage_pilot_light", 426, 69, 6, 6, *STEEL),
        ("engine_face", 59, 2, 44, 65, *CRT),
        ("heading_face", 172, 2, 136, 11, *CRT),
        ("horizon_face", 311, 2, 42, 65, *CRT),
        ("message_background", 2, 69, 398, 10, *CRT),
        ("panel_background", 0, 0, 480, 80, *PANEL),
        ("radar_face", 105, 2, 65, 65, *CRT),
        ("runway_lamp_green", 388, 38, 6, 6, *GOOD),
        ("runway_lamp_red", 388, 38, 6, 6, *RED),
        ("runway_lamp_yellow", 388, 38, 6, 6, *AMBER),
        ("speed_face", 172, 14, 35, 53, *CRT),
        ("target_face", 208, 14, 64, 53, *CRT),
    ]
    lines = [
        "# The XF-77 Starling's panel (design/starling_panel.md), drawn by",
        "# tools/dashboard-art/starling_panel.py: name x y w h (game pixels), main colour r g b.",
        f"fill {PANEL[0]} {PANEL[1]} {PANEL[2]}",
    ]
    for name, x, y, w, h, r, g, b in parts:
        lines.append(f"{name} {x} {y} {w} {h} {r} {g} {b}")
    (OUT / "layout.txt").write_text("\n".join(lines) + "\n")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    panel()
    strip()
    damage()
    lamps()
    caution()
    engine()
    radar()
    heading()
    speed()
    alt()
    target()
    horizon()
    clocks()
    layout()
    print(f"wrote {len(list(OUT.glob('*.png')))} pictures and layout.txt to {OUT}")


if __name__ == "__main__":
    main()
