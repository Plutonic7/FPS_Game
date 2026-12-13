"""Draws PRESSURE's own font and writes two TTFs into Content/Pressure/Fonts.

PressureTech-Solid   cut-corner solid, for HUD, menus and most signs.
PressureTech-Title   the same letters hollowed out, with small triangle and hatch marks, for big titles.
PressureTech-Brush-0..3  the same letters leaning, with rough painted edges and spikes, one per combo rank (D..A/S), for the rank words (user, 2026-12-12).

Original letterforms in the style of Voxen (no outlines copied). Caps only: lowercase maps to caps.
Run with any Python 3 (stdlib only):  python -I build_font.py
"""
import math
import os
import string
import struct

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content", "Pressure", "Fonts")
UNIT = 104            # font units per grid unit: 14 grid rows = Roboto's cap height
EM, ASCENT, DESCENT = 2048, 1900, 500   # Roboto's line box, so hand-tuned HUD positions still hold
BEARING = 0.8         # grid units each side
OUTLINE = 0.6         # wall thickness of the title weight

# One glyph = contours split by "|", points "x,y" on a 9 wide x 14 tall grid. Contours never overlap;
# which ones are holes is worked out from nesting, so winding order doesn't matter here.
GLYPHS = {
    "A": "0,0 0,11 3,14 6,14 9,11 9,0 6.2,0 6.2,5 2.8,5 2.8,0|2.8,7.6 6.2,7.6 6.2,10.4 5.4,11.2 3.6,11.2 2.8,10.4",
    "B": "0,0 0,14 7,14 9,12 9,8.6 7.8,7 9,5.4 9,2 7,0|2.8,2.8 6.2,2.8 6.2,5.6 2.8,5.6|2.8,8.4 6.2,8.4 6.2,11.2 2.8,11.2",
    "C": "0,3 0,11 3,14 9,14 9,11.2 3.8,11.2 2.8,10.2 2.8,3.8 3.8,2.8 9,2.8 9,0 3,0",
    "D": "0,0 0,14 6,14 9,11 9,3 6,0|2.8,2.8 5.2,2.8 6.2,3.8 6.2,10.2 5.2,11.2 2.8,11.2",
    "E": "0,2 0,14 9,14 9,11.2 2.8,11.2 2.8,8.4 7.5,8.4 7.5,5.6 2.8,5.6 2.8,2.8 9,2.8 9,0 2,0",
    "F": "0,0 0,14 9,14 9,11.2 2.8,11.2 2.8,8.4 7.5,8.4 7.5,5.6 2.8,5.6 2.8,0",
    "G": "0,3 0,11 3,14 9,14 9,11.2 3.8,11.2 2.8,10.2 2.8,3.8 3.8,2.8 6.2,2.8 6.2,5.6 4.5,5.6 4.5,8 9,8 9,2 7,0 3,0",
    "H": "0,0 0,14 2.8,14 2.8,8.4 6.2,8.4 6.2,14 9,14 9,0 6.2,0 6.2,5.6 2.8,5.6 2.8,0",
    "I": "0,0 0,13 1,14 3,14 3,1 2,0",
    "J": "0,2 0,5 2.8,5 2.8,2.8 6.2,2.8 6.2,14 9,14 9,3 6,0 2,0",
    "K": "0,0 0,14 2.8,14 2.8,8.4 5.8,14 9,14 5.4,7 9,0 5.8,0 2.8,5.6 2.8,0",
    "L": "0,2 0,14 2.8,14 2.8,2.8 9,2.8 9,0 2,0",
    "M": "0,0 0,14 3,14 5.5,10 8,14 11,14 11,0 8.2,0 8.2,9 5.5,5 2.8,9 2.8,0",
    "N": "0,0 0,14 3,14 6.2,7.5 6.2,14 9,14 9,0 6,0 2.8,6.5 2.8,0",
    "O": "0,3 0,11 3,14 6,14 9,11 9,3 6,0 3,0|2.8,3.8 3.8,2.8 5.2,2.8 6.2,3.8 6.2,10.2 5.2,11.2 3.8,11.2 2.8,10.2",
    "P": "0,0 0,14 7,14 9,12 9,7.6 7,5.6 2.8,5.6 2.8,0|2.8,8.4 6.2,8.4 6.2,11.2 2.8,11.2",
    "Q": "0,3 0,11 3,14 6,14 9,11 9,3 8,2 10,0 3,0|2.8,3.8 3.8,2.8 5.2,2.8 6.2,3.8 6.2,10.2 5.2,11.2 3.8,11.2 2.8,10.2",
    "R": "0,0 0,14 7,14 9,12 9,7.6 7.4,6 9,0 6,0 4.6,5.6 2.8,5.6 2.8,0|2.8,8.4 6.2,8.4 6.2,11.2 2.8,11.2",
    "S": "0,0 0,2.8 6.2,2.8 6.2,5.6 2,5.6 0,7.6 0,12 2,14 9,14 9,11.2 2.8,11.2 2.8,8.4 7,8.4 9,6.4 9,2 7,0",
    "T": "0,11.2 0,14 9,14 9,11.2 5.9,11.2 5.9,0 3.1,0 3.1,11.2",
    "U": "0,3 0,14 2.8,14 2.8,3.8 3.8,2.8 5.2,2.8 6.2,3.8 6.2,14 9,14 9,3 6,0 3,0",
    "V": "0,6 0,14 2.8,14 2.8,6.5 4.5,3.5 6.2,6.5 6.2,14 9,14 9,6 6,0 3,0",
    "W": "0,0 0,14 2.8,14 2.8,5 5.5,9 8.2,5 8.2,14 11,14 11,0 8,0 5.5,4 3,0",
    "X": "0,0 2.9,7 0,14 3.2,14 4.5,10 5.8,14 9,14 6.1,7 9,0 5.8,0 4.5,4 3.2,0",
    "Y": "0,14 3,14 4.5,10 6,14 9,14 5.9,6.5 5.9,0 3.1,0 3.1,6.5",
    "Z": "0,0 0,3 5.6,11.2 0,11.2 0,14 9,14 9,11 3.4,2.8 9,2.8 9,0",
    "0": "0,0 0,11 3,14 9,14 9,3 6,0|2.8,2.8 5.4,2.8 6.2,3.6 6.2,11.2 3.6,11.2 2.8,10.4",
    "1": "0,9 0,11.5 2.5,14 6,14 6,0 3.2,0 3.2,10 2.2,9",
    "2": "0,0 0,6.4 2,8.4 6.2,8.4 6.2,11.2 0,11.2 0,14 7,14 9,12 9,7.6 7,5.6 2.8,5.6 2.8,2.8 9,2.8 9,0",
    "3": "0,0 0,2.8 6.2,2.8 6.2,5.6 2,5.6 2,8.4 6.2,8.4 6.2,11.2 0,11.2 0,14 7,14 9,12 9,8.6 7.8,7 9,5.4 9,2 7,0",
    "4": "0,4 0,6 5,14 9,14 9,0 6.2,0 6.2,4|2.9,6.6 6.2,6.6 6.2,11.9",
    "5": "0,0 0,2.8 6.2,2.8 6.2,5.6 0,5.6 0,14 9,14 9,11.2 2.8,11.2 2.8,8.4 7,8.4 9,6.4 9,2 7,0",
    "6": "0,3 0,11 3,14 9,14 9,11.2 3.8,11.2 2.8,10.2 2.8,8.4 7,8.4 9,6.4 9,2 7,0 3,0|2.8,2.8 6.2,2.8 6.2,5.6 2.8,5.6",
    "7": "0,11.2 0,14 9,14 9,11 4.8,0 1.8,0 6,11.2",
    "8": "2,0 0,2 0,5.4 1.2,7 0,8.6 0,12 2,14 7,14 9,12 9,8.6 7.8,7 9,5.4 9,2 7,0|2.8,2.8 6.2,2.8 6.2,5.6 2.8,5.6|2.8,8.4 6.2,8.4 6.2,11.2 2.8,11.2",
    "9": "9,11 9,3 6,0 0,0 0,2.8 5.2,2.8 6.2,3.8 6.2,5.6 2,5.6 0,7.6 0,12 2,14 6,14|2.8,8.4 6.2,8.4 6.2,11.2 2.8,11.2",
    ".": "0,0 0,2.8 2.8,2.8 2.8,0",
    ",": "0,-2 1,0 0,0 0,2.8 2.8,2.8 2.8,0.6 1.3,-2",
    ":": "0,2 0,4.8 2.8,4.8 2.8,2|0,8 0,10.8 2.8,10.8 2.8,8",
    ";": "0,-1 1,1 0,1 0,3.8 2.8,3.8 2.8,1.6 1.3,-1|0,8 0,10.8 2.8,10.8 2.8,8",
    "!": "0,5 0,14 2.8,14 2.8,5|0,0 0,2.8 2.8,2.8 2.8,0",
    "?": "0,11.2 0,14 7,14 9,12 9,8 5.9,5 5.9,4 3.1,4 3.1,6.2 6.2,9.2 6.2,11.2|3.1,0 3.1,2.8 5.9,2.8 5.9,0",
    "'": "0,10 0,14 2.6,14 2.6,11 1,10",
    '"': "0,10 0,14 2.4,14 2.4,11 1,10|3.8,10 3.8,14 6.2,14 6.2,11 4.8,10",
    "`": "0,14 2.4,14 4,11 2,11",
    "-": "0,5.6 0,8.4 6,8.4 6,5.6",
    "_": "0,-2 0,0 9,0 9,-2",
    "+": "0,5.6 0,8.4 2.6,8.4 2.6,11 5.4,11 5.4,8.4 8,8.4 8,5.6 5.4,5.6 5.4,3 2.6,3 2.6,5.6",
    "=": "0,3.6 0,6.2 7,6.2 7,3.6|0,8 0,10.6 7,10.6 7,8",
    "/": "0,0 4.8,14 8,14 3.2,0",
    "\\": "4.8,0 0,14 3.2,14 8,0",
    "|": "0,-2 0,15 2.4,15 2.4,-2",
    "%": "0,10 0,14 3,14 3,10|6,0 6,4 9,4 9,0|1.8,0 5.6,14 8.2,14 4.4,0",
    "(": "0,3 0,11 2.5,14 5,14 5,11.5 2.8,9.5 2.8,4.5 5,2.5 5,0 2.5,0",
    ")": "5,3 5,11 2.5,14 0,14 0,11.5 2.2,9.5 2.2,4.5 0,2.5 0,0 2.5,0",
    "[": "0,0 0,14 5,14 5,11.5 2.8,11.5 2.8,2.5 5,2.5 5,0",
    "]": "5,0 5,14 0,14 0,11.5 2.2,11.5 2.2,2.5 0,2.5 0,0",
    "{": "2,0 2,5 0,7 2,9 2,14 6,14 6,11.5 4.5,11.5 4.5,8 3.5,7 4.5,6 4.5,2.5 6,2.5 6,0",
    "}": "4,0 4,5 6,7 4,9 4,14 0,14 0,11.5 1.5,11.5 1.5,8 2.5,7 1.5,6 1.5,2.5 0,2.5 0,0",
    "<": "0,7 6,12.5 6,9.5 3.4,7 6,4.5 6,1.5",
    ">": "6,7 0,12.5 0,9.5 2.6,7 0,4.5 0,1.5",
    "#": "1.5,0 1.5,3.5 0,3.5 0,5.5 1.5,5.5 1.5,8.5 0,8.5 0,10.5 1.5,10.5 1.5,14 3.5,14 3.5,10.5 5.5,10.5 5.5,14 7.5,14 "
         "7.5,10.5 9,10.5 9,8.5 7.5,8.5 7.5,5.5 9,5.5 9,3.5 7.5,3.5 7.5,0 5.5,0 5.5,3.5 3.5,3.5 3.5,0|3.5,5.5 5.5,5.5 5.5,8.5 3.5,8.5",
    "$": "0,1 0,3.4 6.2,3.4 6.2,5.8 2,5.8 0,7.8 0,11 2,13 3.2,13 3.2,15 5.8,15 5.8,13 9,13 9,10.6 2.8,10.6 2.8,8.2 7,8.2 "
         "9,6.2 9,3 7,1 5.8,1 5.8,-1 3.2,-1 3.2,1",
    "&": "2,0 0,2 0,6 1.5,7.5 0,9 0,12 2,14 6,14 8,12 8,9 5.5,9 5.5,11.2 2.8,11.2 2.8,8.4 9,8.4 9,5.6 8,5.6 8,0|"
         "2.8,2.8 5.2,2.8 5.2,5.6 2.8,5.6",
    "@": "0,2 0,12 2,14 9,14 11,12 11,4 4,4 4,10 8.5,10 8.5,11.5 2.5,11.5 2.5,2.5 11,2.5 11,0 2,0|6,6 9,6 9,8 6,8",
    "*": "3,8 0,9.5 1,11.5 3,10.5 3,13 5,13 5,10.5 7,11.5 8,9.5 5,8 7,5 5,4 4,6.5 3,4 1,5",
    "^": "0,9 3,14 5,14 8,9 5.5,9 4,11.5 2.5,9",
    "~": "0,5 0,8 2,10 4,10 5,9 6,9 8,10 8,7 6,5 4.5,5 3.5,6 2,6",
    "×": "0,4.5 2.5,7 0,9.5 2,11.5 4.5,9 7,11.5 9,9.5 6.5,7 9,4.5 7,2.5 4.5,5 2,2.5",
    "·": "0,5.6 0,8.4 2.8,8.4 2.8,5.6",
    "…": "0,0 0,2.8 2.8,2.8 2.8,0|4,0 4,2.8 6.8,2.8 6.8,0|8,0 8,2.8 10.8,2.8 10.8,0",
    "–": "0,5.6 0,8.4 8,8.4 8,5.6",
    "—": "0,5.6 0,8.4 12,8.4 12,5.6",
}
SPACE_ADVANCE = 4.6


def parse(spec):
    return [[tuple(float(v) for v in p.split(",")) for p in c.split()] for c in spec.split("|")]


def area(c):
    return sum(c[i - 1][0] * c[i][1] - c[i][0] * c[i - 1][1] for i in range(len(c))) / 2.0


def inside(p, c):
    hit = False
    for i in range(len(c)):
        (x1, y1), (x2, y2) = c[i - 1], c[i]
        if (y1 > p[1]) != (y2 > p[1]) and p[0] < x1 + (p[1] - y1) / (y2 - y1) * (x2 - x1):
            hit = not hit
    return hit


def filled(p, contours):
    return sum(inside(p, c) for c in contours) % 2 == 1


def orient(contours):
    """TrueType winding: outer contours clockwise, holes counterclockwise."""
    out = []
    for c in contours:
        hole = sum(inside(c[0], o) for o in contours if o is not c) % 2 == 1
        out.append(c if (area(c) > 0) == hole else c[::-1])
    return out


def inset(c, t):
    """Moves every edge of an oriented contour t into the filled side (to the right of travel)."""
    lines = []
    for i in range(len(c)):
        (x1, y1), (x2, y2) = c[i], c[(i + 1) % len(c)]
        dx, dy = x2 - x1, y2 - y1
        n = (dx * dx + dy * dy) ** 0.5
        lines.append((x1 + dy / n * t, y1 - dx / n * t, dx, dy))
    out = []
    for i in range(len(c)):
        ax, ay, adx, ady = lines[i - 1]
        bx, by, bdx, bdy = lines[i]
        cross = adx * bdy - ady * bdx
        if abs(cross) < 1e-9:
            out.append((bx, by))
        else:
            k = ((bx - ax) * bdy - (by - ay) * bdx) / cross
            out.append((ax + adx * k, ay + ady * k))
    return out


def marks(contours):
    """Triangle low on the left stem and hatching in the top bar, only where the stroke has room."""
    width = max(x for c in contours for x, _ in c)
    shapes = [[(0.9, 1.5), (1.45, 2.6), (2.0, 1.5)]]
    for i in range(3):
        x = width - 4.3 + i * 0.95
        shapes.append([(x, 12.0), (x + 0.6, 13.2), (x + 1.05, 13.2), (x + 0.45, 12.0)])
    clear = OUTLINE + 0.1
    return [s for s in shapes
            if all(filled((x + dx, y + dy), contours) for x, y in s for dx in (-clear, clear) for dy in (-clear, clear))]


# Four brush weights, one per combo rank (D, C, B, A and S): the higher the rank the heavier, leaner, rougher and spikier.
# (slant, bold, rough, spike): lean per unit of height, grid units every edge moves outward, edge wobble, length of the spikes on outer corners.
BRUSH_LEVELS = [(0.15, 0.20, 0.30, 0.0), (0.22, 0.35, 0.50, 0.0), (0.30, 0.55, 0.70, 0.5), (0.38, 0.70, 1.00, 1.1)]


def _noise(a, b):
    return (math.sin(a * 12.9898 + b * 78.233) * 43758.5453) % 1.0


def brushed(c, seed, level, outer):
    """Rough painted edges: every edge is cut into short pieces whose points are pushed in or out a little, outer corners
    can grow spikes, then the whole shape leans."""
    slant, _, rough, spike = BRUSH_LEVELS[level]
    cx = sum(x for x, _ in c) / len(c)
    cy = sum(y for _, y in c) / len(c)
    out = []
    for i in range(len(c)):
        (x1, y1), (x2, y2) = c[i], c[(i + 1) % len(c)]
        dx, dy = x2 - x1, y2 - y1
        n = (dx * dx + dy * dy) ** 0.5
        pieces = max(1, int(n / 1.5))
        if outer and spike > 0 and _noise(seed, i * 7 + 3) > 0.45:  # a spike: this corner is pulled away from the middle of the letter
            vx, vy = x1 - cx, y1 - cy
            vn = (vx * vx + vy * vy) ** 0.5 or 1.0
            out.append((x1 + vx / vn * spike * (0.5 + _noise(seed, i)), y1 + vy / vn * spike * (0.5 + _noise(seed, i))))
        else:
            out.append((x1, y1))
        for k in range(1, pieces):
            t = k / pieces
            push = (_noise(seed + i, k) - 0.5) * rough
            out.append((x1 + dx * t - dy / n * push, y1 + dy * t + dx / n * push))
    return [(x + slant * y, y) for x, y in out]


def build_glyph(spec, mode):
    contours = orient(parse(spec))
    if mode.startswith("brush"):
        level = int(mode[5:])
        fat = [inset(c, -BRUSH_LEVELS[level][1]) for c in contours]  # fatter strokes, then rough and lean
        return [brushed(c, 3 * j + 1, level, area(c) < 0) for j, c in enumerate(fat)]
    title = mode == "title"
    if title:
        extra = marks(contours)
        contours = contours + [inset(c, OUTLINE)[::-1] for c in contours] + [m if area(m) < 0 else m[::-1] for m in extra]
    return contours


def glyf_entry(contours):
    pts = [[(int(round((x + BEARING) * UNIT)), int(round(y * UNIT))) for x, y in c] for c in contours]
    flat = [p for c in pts for p in c]
    xs, ys = [p[0] for p in flat], [p[1] for p in flat]
    ends, n = [], 0
    for c in pts:
        n += len(c)
        ends.append(n - 1)
    data = struct.pack(">hhhhh", len(pts), min(xs), min(ys), max(xs), max(ys))
    data += struct.pack(">%dH" % len(ends), *ends) + struct.pack(">H", 0) + b"\x01" * len(flat)
    for axis in (0, 1):
        last = 0
        for p in flat:
            data += struct.pack(">h", p[axis] - last)
            last = p[axis]
    return data + b"\0" * (-len(data) % 4), (min(xs), min(ys), max(xs), max(ys)), len(flat), len(pts)


def cmap_table(mapping):
    """Format 4, one segment per code point (the set is tiny)."""
    segs = [(cp, gid) for cp, gid in sorted(mapping.items())] + [(0xFFFF, 0)]
    n = len(segs)
    log = n.bit_length() - 1
    sub = struct.pack(">HHHHHHH", 4, 16 + 8 * n, 0, n * 2, 2 << log, log, n * 2 - (2 << log))
    sub += struct.pack(">%dH" % n, *[s[0] for s in segs]) + struct.pack(">H", 0)
    sub += struct.pack(">%dH" % n, *[s[0] for s in segs])
    sub += struct.pack(">%dH" % n, *[(g - cp) & 0xFFFF for cp, g in segs])
    sub += struct.pack(">%dH" % n, *([0] * n))
    return struct.pack(">HHHHI", 0, 1, 3, 1, 12) + sub


def name_table(family):
    records = [(1, family), (2, "Regular"), (3, family + " 1.0"), (4, family), (5, "Version 1.0"), (6, family.replace(" ", ""))]
    entries, blob = b"", b""
    for nid, text in records:
        raw = text.encode("utf-16-be")
        entries += struct.pack(">HHHHHH", 3, 1, 0x409, nid, len(raw), len(blob))
        blob += raw
    return struct.pack(">HHH", 0, len(records), 6 + 12 * len(records)) + entries + blob


def checksum(data):
    data += b"\0" * (-len(data) % 4)
    return sum(struct.unpack(">%dI" % (len(data) // 4), data)) & 0xFFFFFFFF


def build(family, mode):
    # glyph 0 = missing-character box, glyph 1 = space
    box = glyf_entry(orient(parse("0,0 0,14 8,14 8,0|1,1 7,1 7,13 1,13")))
    glyphs = [(box, int(9.6 * UNIT)), ((b"", (0, 0, 0, 0), 0, 0), int(SPACE_ADVANCE * UNIT))]
    mapping = {32: 1, 160: 1}
    for ch, spec in GLYPHS.items():
        width = max(x for c in parse(spec) for x, _ in c) + (1.0 + 2 * BRUSH_LEVELS[int(mode[5:])][1] + BRUSH_LEVELS[int(mode[5:])][3] if mode.startswith("brush") else 0)
        mapping[ord(ch)] = len(glyphs)
        if ch.isalpha():
            mapping[ord(ch.lower())] = len(glyphs)
        glyphs.append((glyf_entry(build_glyph(spec, mode)), int(round((width + 2 * BEARING) * UNIT))))

    missing = [c for c in string.printable[:95] if ord(c) not in mapping]
    assert not missing, "no glyph for %r" % missing

    glyf, loca, hmtx = b"", [0], b""
    for (data, bounds, _, _), advance in glyphs:
        glyf += data
        loca.append(len(glyf))
        hmtx += struct.pack(">Hh", advance, bounds[0])
    inked = [g[0] for g in glyphs if g[0][0]]
    xmin, ymin = min(g[1][0] for g in inked), min(g[1][1] for g in inked)
    xmax, ymax = max(g[1][2] for g in inked), max(g[1][3] for g in inked)
    advances = [a for _, a in glyphs]
    count = len(glyphs)

    tables = {
        b"OS/2": struct.pack(">HhHHHhhhhhhhhhhh10sIIII4sHHHhhhHHIIhhHHH",
                             4, sum(advances) // count, 400, 5, 0, 1300, 1400, 0, 280, 1300, 1400, 0, 960, 100, 600, 0,
                             b"\0" * 10, 1, 0, 0, 0, b"PRSR", 0x40, min(mapping), 0xFFFF if max(mapping) > 0xFFFF else max(mapping),
                             ASCENT, -DESCENT, 0, ASCENT, DESCENT, 1, 0, 14 * UNIT, 14 * UNIT, 0, 32, 1),
        b"cmap": cmap_table(mapping),
        b"glyf": glyf,
        b"head": struct.pack(">IIIIHHqqhhhhHHhhh", 0x00010000, 0x00010000, 0, 0x5F0F3CF5, 3, EM, 0, 0,
                             xmin, ymin, xmax, ymax, 0, 8, 2, 1, 0),
        b"hhea": struct.pack(">IhhhHhhhhhhhhhhhH", 0x00010000, ASCENT, -DESCENT, 0, max(advances), xmin, 0, xmax,
                             1, 0, 0, 0, 0, 0, 0, 0, count),
        b"hmtx": hmtx,
        b"loca": struct.pack(">%dI" % len(loca), *loca),
        b"maxp": struct.pack(">IHHHHHHHHHHHHHH", 0x00010000, count, max(g[0][2] for g in glyphs),
                             max(g[0][3] for g in glyphs), 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0),
        b"name": name_table(family),
        b"post": struct.pack(">IIhhIIIII", 0x00030000, 0, -200, 100, 0, 0, 0, 0, 0),
    }

    tags = sorted(tables)
    log = len(tags).bit_length() - 1
    header = struct.pack(">IHHHH", 0x00010000, len(tags), 16 << log, log, len(tags) * 16 - (16 << log))
    offset = 12 + 16 * len(tags)
    directory, body, head_at = b"", b"", 0
    for tag in tags:
        data = tables[tag]
        if tag == b"head":
            head_at = offset
        directory += struct.pack(">4sIII", tag, checksum(data), offset, len(data))
        data += b"\0" * (-len(data) % 4)
        body += data
        offset += len(data)
    font = bytearray(header + directory + body)
    font[head_at + 8:head_at + 12] = struct.pack(">I", (0xB1B0AFBA - checksum(bytes(font))) & 0xFFFFFFFF)

    path = os.path.join(OUT, family.replace(" ", "-") + ".ttf")
    with open(path, "wb") as f:
        f.write(font)
    print("wrote", os.path.normpath(path), count, "glyphs")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    build("PressureTech Solid", "solid")
    build("PressureTech Title", "title")
    for level in range(4):
        build("PressureTech Brush %d" % level, "brush%d" % level)
