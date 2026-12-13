"""
Paints the A-Z rank-word alphabet (T_HudPaint.png, white on transparent, tinted in game) in the hand-drawn look of the user's BURSTING:
the spiky Brush-3 outline, then torn edges, dry-brush streaks along the slant, downward drips and flecks. Also writes
Source/Pressure/UI/PressurePaintGlyphs.h (atlas pixel ranges). Fixed seed, so it is reproducible.
  uv run --system-certs --with pillow --with numpy --with scipy python build_paint_glyphs.py
"""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
FONT = os.path.join(PROJ, "Content", "Pressure", "Fonts", "PressureTech-Brush-2.ttf")
H, CAP, PAD = 256, 170, 14
rng = np.random.default_rng(11)

def noise(shape, sigma, amp):
    return ndimage.gaussian_filter(rng.standard_normal(shape), sigma) * amp

SK = {
 "A": [[(0.0,1),(0.55,0)], [(0.55,0),(1.55,1)], [(0.24,0.68),(1.28,0.64)]],  # wide: the glyphs are squeezed to 0.5 and slanted, which closes a narrow A
 "B": [[(0,0),(0,1)], [(0,0),(0.55,0.04),(0.66,0.25),(0.5,0.48),(0,0.5)], [(0,0.5),(0.6,0.55),(0.76,0.76),(0.6,0.97),(0,1)]],
 "C": [[(0.78,0.12),(0.45,0),(0.1,0.15),(0,0.5),(0.1,0.85),(0.45,1),(0.8,0.88)]],
 "D": [[(0,0),(0,1)], [(0,0),(0.55,0.05),(0.8,0.4),(0.75,0.7),(0.5,0.97),(0,1)]],
 "E": [[(0.78,0),(0,0),(0,1),(0.8,1)], [(0,0.5),(0.6,0.5)]],
 "F": [[(0.78,0),(0,0),(0,1)], [(0,0.5),(0.6,0.5)]],
 "G": [[(0.8,0.15),(0.45,0),(0.1,0.15),(0,0.5),(0.1,0.85),(0.45,1),(0.8,0.88),(0.8,0.55),(0.45,0.55)]],
 "H": [[(0,0),(0,1)], [(0.75,0),(0.75,1)], [(0,0.5),(0.75,0.5)]],
 "I": [[(0.1,0),(0.1,1)]],
 "J": [[(0.72,0),(0.72,0.8),(0.5,1),(0.15,0.95),(0,0.75)]],
 "K": [[(0,0),(0,1)], [(0.78,0),(0,0.58)], [(0.25,0.4),(0.82,1)]],
 "L": [[(0,0),(0,1),(0.78,1)]],
 "M": [[(0,1),(0,0),(0.45,0.62),(0.9,0),(0.9,1)]],
 "N": [[(0,1),(0,0),(0.75,1),(0.75,0)]],
 "O": [[(0.4,0),(0.05,0.2),(0,0.6),(0.2,0.95),(0.55,1),(0.8,0.7),(0.78,0.25),(0.4,0)]],
 "P": [[(0,1),(0,0),(0.55,0.03),(0.72,0.25),(0.5,0.52),(0,0.55)]],
 "Q": [[(0.4,0),(0.05,0.2),(0,0.6),(0.2,0.95),(0.55,1),(0.8,0.7),(0.78,0.25),(0.4,0)], [(0.5,0.7),(0.88,1.08)]],
 "R": [[(0,1),(0,0),(0.55,0.03),(0.72,0.25),(0.5,0.52),(0,0.55)], [(0.3,0.55),(0.8,1)]],
 "S": [[(0.78,0.1),(0.4,0),(0.05,0.15),(0.1,0.4),(0.7,0.6),(0.8,0.82),(0.4,1),(0,0.88)]],
 "T": [[(0,0),(0.82,0)], [(0.4,0),(0.4,1)]],
 "U": [[(0,0),(0.02,0.7),(0.25,0.98),(0.6,0.98),(0.78,0.7),(0.78,0)]],
 "V": [[(0,0),(0.4,1),(0.82,0)]],
 "W": [[(0,0),(0.2,1),(0.5,0.3),(0.8,1),(1,0)]],
 "X": [[(0,0),(0.8,1)], [(0.8,0),(0,1)]],
 "Y": [[(0,0),(0.4,0.5),(0.8,0)], [(0.4,0.5),(0.4,1)]],
 "Z": [[(0,0),(0.8,0),(0,1),(0.8,1)]],
 "0": [[(0.4,0),(0.08,0.2),(0.02,0.6),(0.18,0.95),(0.5,1),(0.72,0.7),(0.7,0.25),(0.4,0)]],
 "1": [[(0.12,0.22),(0.42,0),(0.36,1)]],
 "2": [[(0.05,0.2),(0.35,0),(0.7,0.1),(0.68,0.38),(0,1),(0.78,0.98)]],
 "3": [[(0.05,0.06),(0.6,0),(0.7,0.24),(0.3,0.47)], [(0.3,0.47),(0.72,0.64),(0.64,0.94),(0,0.96)]],
 "4": [[(0.58,1),(0.6,0),(0,0.68),(0.8,0.68)]],
 "5": [[(0.75,0),(0.12,0),(0.05,0.45),(0.55,0.42),(0.76,0.7),(0.5,1),(0,0.92)]],
 "6": [[(0.68,0.03),(0.3,0.12),(0.05,0.55),(0.15,0.95),(0.58,0.98),(0.72,0.7),(0.48,0.5),(0.08,0.6)]],
 "7": [[(0,0),(0.8,0),(0.28,1)]],
 "8": [[(0.4,0.48),(0.1,0.28),(0.36,0),(0.7,0.2),(0.4,0.48),(0.05,0.74),(0.34,1),(0.74,0.78),(0.4,0.48)]],
 "9": [[(0.7,0.42),(0.35,0.52),(0.06,0.3),(0.3,0),(0.7,0.1),(0.68,0.5),(0.48,1),(0.05,0.94)]],
 "/": [[(0.62,-0.05),(0.02,1.05)]],
 "(": [[(0.38,-0.02),(0.12,0.3),(0.1,0.7),(0.32,1.02)]],
 ")": [[(0.06,-0.02),(0.32,0.3),(0.3,0.7),(0.02,1.02)]],
 "+": [[(0.02,0.55),(0.62,0.55)], [(0.33,0.28),(0.31,0.82)]],
 "-": [[(0.02,0.55),(0.55,0.55)]],
 ":": [[(0.22,0.32),(0.24,0.44)], [(0.15,0.82),(0.17,0.94)]],
 ".": [[(0.12,0.84),(0.14,0.98)]],
 "~": [[(0.12,0.46),(0.16,0.6)]],
 "!": [[(0.32,0),(0.22,0.7)], [(0.14,0.84),(0.16,0.98)]],
 "'": [[(0.22,0),(0.16,0.26)]],
 ",": [[(0.16,0.84),(0.04,1.1)]],
}
CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/()+-:.~!',"  # ~ is the middle dot

def glyph(ch):
    W = 300
    top, ht = 44, CAP
    sc = ht
    m = np.zeros((H, W), np.float32)
    yy, xx = np.mgrid[:H, :W]
    for path in SK[ch]:
        pts = np.array(path, np.float32)
        seg = np.linalg.norm(np.diff(pts, axis=0), axis=1); L = seg.sum()
        n = int(L * sc / 1.5)
        t = np.linspace(0, 1, n)
        cum = np.concatenate([[0], np.cumsum(seg)]) / L
        px = np.interp(t, cum, pts[:, 0]); py = np.interp(t, cum, pts[:, 1])
        # flicks: each stroke end runs on as a long, sharp spike (the painted BURSTING's slashes), the longer at the end
        for k, (a, b) in enumerate(((0, 1), (-1, -2))):
            d = pts[a] - pts[b]; d /= np.linalg.norm(d) + 1e-6
            tail = np.linspace(0, rng.uniform(0.12, 0.2) if k == 0 else rng.uniform(0.22, 0.38), 30)
            px = np.concatenate([px, pts[a][0] + d[0] * tail]) if k else np.concatenate([pts[a][0] + d[0] * tail[::-1], px])
            py = np.concatenate([py, pts[a][1] + d[1] * tail]) if k else np.concatenate([pts[a][1] + d[1] * tail[::-1], py])
        N = len(px); u = np.linspace(0, 1, N)
        # calligraphic nib: thick on the down strokes, thin across; tapering to a point at both ends
        dx = np.gradient(px); dy = np.gradient(py); ang = np.arctan2(dy, dx)
        nib = 0.35 + 0.65 * np.abs(np.sin(ang - 0.5))
        taper = np.clip(np.sin(np.pi * u) * 2.6, 0, 1) ** 0.8
        wid = (0.092 if ch == 'A' else 0.12) * nib * taper * (1 + 0.2 * np.sin(u * 19 + rng.uniform(0, 6)))
        for x0, y0, w in zip(px, py, wid):
            if w * sc < 0.6: continue
            cx = 22 + (0.5 * x0 + 0.38 * (1 - y0)) * sc; cy = top + y0 * sc  # narrow letters, a strong lean
            m = np.maximum(m, (((xx - cx) / 1.0) ** 2 + ((yy - cy) / 1.0) ** 2 < (w * sc) ** 2).astype(np.float32))
    ns = 0.35 if ch == 'A' else 1.0  # the A keeps its inner lines clean (Quinn 2026-12-13)
    s = ndimage.gaussian_filter(m, 1.2) + noise(m.shape, 0.9, 0.3 * ns) + noise(m.shape, 3, 0.16 * ns)
    m = ((s > 0.5) & ndimage.binary_dilation(m > 0, iterations=3)).astype(np.float32)
    # dry-brush streaks near edges
    st = ndimage.rotate(ndimage.gaussian_filter(rng.standard_normal((H * 2, W * 2)), (0.7, 9.0)), -20, reshape=False)[H // 2:H // 2 + H, W // 2:W // 2 + W]
    edge = m - ndimage.binary_erosion(m > 0, iterations=4)
    m = m * (1 - ((st < -1.4 * st.std()) * np.clip(edge, 0, 1)) * (0.2 if ch == 'A' else 1.0))
    # drips
    ys, xs = np.nonzero((m > 0) & ~np.roll(m > 0, -1, axis=0))
    for _ in range(2):
        i = rng.integers(0, len(xs)); x, y = xs[i], ys[i]
        L = int(rng.integers(8, 30)); w = int(rng.integers(1, 3))
        m[y:y + L, max(0, x - w):x + w] = 1
    # flecks and a few sharp spikes
    near = ndimage.binary_dilation(m > 0, iterations=20)
    for _ in range(12):
        x, y = rng.integers(0, W), rng.integers(10, H - 8)
        r = rng.uniform(1.0, 3.0)
        if near[y, x] and m[y, x] == 0:
            m[(yy - y) ** 2 + (xx - x) ** 2 < r * r] = 1
    # hair spikes, as on the painted BURSTING: thin tapering slashes shooting up-right off the top and right edges
    ys, xs = np.nonzero((m > 0) & ~np.roll(m > 0, 1, axis=0))  # top edge pixels
    n_sp = 0 if len(xs) == 0 else int(rng.integers(3, 6))
    for _ in range(n_sp):
        i = rng.integers(0, len(xs)); x, y = float(xs[i]), float(ys[i])
        L = rng.uniform(14, 42); ang = np.radians(rng.uniform(55, 80))
        for k in range(int(L)):
            f = k / L; w = 2.6 * (1 - f)
            cx, cy = x + np.cos(ang) * k, y - np.sin(ang) * k
            if cy < 1: break
            m[(yy - cy) ** 2 + (xx - cx) ** 2 < w * w] = 1
    m = ndimage.gaussian_filter(m, 0.3)  # crisp edges (Quinn: sharper lines)
    return np.clip(m, 0, 1)

letters = list(CHARS)
cells, ranges, x = [], [], 0
for ch in letters:
    g = glyph(ch)
    cols = np.nonzero(g.max(axis=0) > 0.05)[0]
    a, b = max(0, cols.min() - 4), min(g.shape[1], cols.max() + 5)
    cells.append(g[:, a:b]); ranges.append((x, x + b - a)); x += b - a
atlas = np.concatenate(cells, axis=1)
out = np.dstack([np.full(atlas.shape + (3,), 255, np.uint8).transpose(0, 1, 2)[..., :3].reshape(atlas.shape + (3,))[..., 0:3] if False else np.full(atlas.shape + (3,), 255, np.uint8), (atlas * 255).astype(np.uint8)])
Image.fromarray(out, "RGBA").save(os.path.join(HERE, "..", "T_HudPaint.png"))
hdr = ["// Generated by ArtSource/UI/v2/build_paint_glyphs.py: do not edit.", "#pragma once", "namespace PressurePaintGlyphs", "{",
       "	constexpr int AtlasW = %d, AtlasH = %d, CapPx = %d;" % (atlas.shape[1], H, CAP), "	constexpr const char* Chars = \"%s\";" % CHARS, "	// per character of Chars: x0, x1 in atlas pixels", "	constexpr int Range[%d][2] = {" % len(CHARS)]
hdr += ["		{ %d, %d }," % r for r in ranges] + ["	};", "}"]
open(os.path.join(PROJ, "Source", "Pressure", "UI", "PressurePaintGlyphs.h"), "w", newline="\n").write("\n".join(hdr) + "\n")
def word(w):
    return np.concatenate([cells[CHARS.index(c)] for c in w], axis=1)
prev = np.concatenate([np.pad(word(w), ((0, 0), (0, 40))) for w in ("ATOXI", "DENTED", "BURSTING")], axis=1)
rgb = np.zeros(prev.shape + (3,), np.float32) + np.array([40, 0, 0]); rgb += prev[..., None] * (np.array([230, 20, 20]) - np.array([40, 0, 0]))
Image.fromarray(rgb.astype(np.uint8)).save(os.path.join(HERE, "preview_paint.png"))
print(atlas.shape)
