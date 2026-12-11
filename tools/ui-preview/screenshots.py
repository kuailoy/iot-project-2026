"""Make the README's screenshots from the preview's pages.

Each page is drawn on a light "paper" grey inside a dark frame with round
corners, so it looks like the display. The images go to docs/screens/ and are
kept in git (out/ is not). Only the Python standard library.

Usage: bash tools/ui-preview/build.sh, then python3 tools/ui-preview/screenshots.py
"""

import os
import struct
import sys
import zlib

sys.dont_write_bytecode = True  # No __pycache__ next to the scripts
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pbm2png import read_pbm  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
SCREENS = os.path.join(HERE, "..", "..", "docs", "screens")

# Preview page -> README image. framed=False: not a screen (the icon sheet)
PAGES = [
    ("home", True),
    ("home2-all", True),
    ("home2-claude", True),
    ("home2-github", True),
    ("home2-weather", True),
    ("home2-music", True),
    ("calendar-1-month", True),
    ("calendar-3-week", True),
    ("electricity", True),
    ("music-cover", True),
    ("pomodoro-2-focus", True),
    ("menu", True),
    ("setup", True),
    ("sleep", True),
    ("power-off", True),
    ("weather-icons", False),
]

BEZEL = 26     # Frame width, px
RADIUS = 22    # Outer corner radius, px
AA_LEVELS = 8  # Shades for the smooth corners

# Palette: 0 transparent, 1 frame, 2 inner edge, 3 paper, 4 ink, then the
# frame colour at growing opacity for the corners
FRAME = (38, 39, 43)
EDGE = (64, 66, 72)
PAPER = (236, 235, 230)
INK = (28, 28, 30)
TRANSPARENT, FRAME_I, EDGE_I, PAPER_I, INK_I, AA_FIRST = range(6)


def palette_chunks():
    colors = [(0, 0, 0), FRAME, EDGE, PAPER, INK] + [FRAME] * (AA_LEVELS - 1)
    alpha = [0, 255, 255, 255, 255] + [round(255 * k / AA_LEVELS) for k in range(1, AA_LEVELS)]
    return b"".join(bytes(c) for c in colors), bytes(alpha)


def corner_index(x, y, width, height, radius):
    """Frame pixel near a corner: frame, transparent or a shade in between."""
    cx = radius if x < radius else width - radius if x >= width - radius else None
    cy = radius if y < radius else height - radius if y >= height - radius else None
    if cx is None or cy is None:
        return FRAME_I
    dx, dy = x + 0.5 - cx, y + 0.5 - cy
    coverage = radius - (dx * dx + dy * dy) ** 0.5 + 0.5
    level = round(max(0.0, min(1.0, coverage)) * AA_LEVELS)
    if level >= AA_LEVELS:
        return FRAME_I
    if level == 0:
        return TRANSPARENT
    return AA_FIRST + level - 1


def render(name, framed):
    width, height, row_bytes, bitmap = read_pbm(os.path.join(OUT, name + ".pbm"))
    border = BEZEL if framed else 0
    full_w, full_h = width + 2 * border, height + 2 * border
    rows = []
    for y in range(full_h):
        row = bytearray(full_w)
        sy = y - border
        for x in range(full_w):
            sx = x - border
            if 0 <= sx < width and 0 <= sy < height:
                bit = bitmap[sy * row_bytes + sx // 8] >> (7 - sx % 8) & 1
                row[x] = INK_I if bit else PAPER_I
            elif -2 <= sx < width + 2 and -2 <= sy < height + 2:
                row[x] = EDGE_I  # A thin line where the frame meets the screen
            else:
                row[x] = corner_index(x, y, full_w, full_h, RADIUS)
        rows.append(b"\x00" + bytes(row))

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    plte, trns = palette_chunks()
    path = os.path.join(SCREENS, name + ".png")
    with open(path, "wb") as file:
        file.write(b"\x89PNG\r\n\x1a\n")
        file.write(chunk(b"IHDR", struct.pack(">IIBBBBB", full_w, full_h, 8, 3, 0, 0, 0)))  # 8-bit palette
        file.write(chunk(b"PLTE", plte))
        file.write(chunk(b"tRNS", trns))
        file.write(chunk(b"IDAT", zlib.compress(b"".join(rows), 9)))
        file.write(chunk(b"IEND", b""))


def main():
    missing = [name for name, _ in PAGES if not os.path.exists(os.path.join(OUT, name + ".pbm"))]
    if missing:
        sys.exit("Missing in out/: {}. Run tools/ui-preview/build.sh first.".format(", ".join(missing)))
    os.makedirs(SCREENS, exist_ok=True)
    for name, framed in PAGES:
        render(name, framed)
    print("Saved {} screenshots in docs/screens/".format(len(PAGES)))


if __name__ == "__main__":
    main()
