"""
Cuts the vitals plate out of the user's B mockup (Mock_B.png, 1227x684): framed slot boxes, health frame, ability boxes.
Scaled by 1672/1227 so plate units match the older Mock_D cut (the HUD code's K is unchanged). Plate coords: x = texture x - 30, y = texture y.
Text and the baked orange selection frame are painted out (the game draws them live); the red wall becomes transparent.
Writes T_HudPlate.png and an empty T_HudPlateRed.png (the B plate is drawn whole at every rank).
  uv run --system-certs --with pillow --with numpy --with scipy python build_plate_b.py
"""
import os
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
SC = 1672 / 1227
Z = 2  # texture texels per plate unit: drawn at about half size at 1080p, so it stays sharp up to 4K
src = Image.open(os.path.join(HERE, "Mock_B.png")).convert("RGB").crop((0, 460, 540, 684))
src = src.resize((round(540 * SC * Z), round(224 * SC * Z)), Image.LANCZOS).filter(ImageFilter.UnsharpMask(radius=2.5, percent=140, threshold=2))
a = np.array(src).astype(np.float32)
R, G, B = a[..., 0], a[..., 1], a[..., 2]
Hh, Ww = R.shape

def box(x0, y0, x1, y1):  # plate coordinates
    m = np.zeros(R.shape, bool); m[max(0, y0 * Z):y1 * Z, max(0, (x0 + 30) * Z):(x1 + 30) * Z] = True; return m

icons = box(55, 185, 115, 245) | box(255, 183, 302, 238) | box(444, 180, 496, 238)
bars = box(112, 226, 226, 242) | box(300, 217, 418, 232) | box(492, 211, 604, 227)
white = (R > 165) & (G > 150) & (B > 140)
gold = (R > 200) & (G > 140) & (B < 120)
purple = (B > 140) & (R > 110) & (G < 110)
pink = (R > 200) & (G > 80) & (G < 190) & (B > 70)
orange = (R > 190) & (G > 50) & (G < 200) & (B < 90) & box(200, 30, 335, 125)  # left-over selection glow
soft_white = (R > 130) & (G > 120) & (B > 110) & box(35, 115, 245, 200)  # the brush tails of the big 350
red_num = (R > 150) & box(560, 186, 606, 213)  # Shoto's red 1/1
txt = (white | gold | purple | pink | orange | soft_white | red_num) & ~icons & ~bars
txt &= box(-30, 40, 720, 250)
txt = ndimage.binary_dilation(txt, iterations=3 * Z)

# The baked orange selection frame round slot 3: lay slot 2's box over it (one slot pitch = 79 plate px to the right).
sx0, sx1, sy0, sy1 = 146, 236, 38, 120
sx0, sx1, sy0, sy1 = (v * Z for v in (sx0 + 30, sx1 + 30, sy0, sy1))
a[sy0:sy1, sx0 + 79 * Z:sx1 + 79 * Z] = a[sy0:sy1, sx0:sx1]
txt[sy0:sy1, sx0 + 79 * Z:sx1 + 79 * Z] = txt[sy0:sy1, sx0:sx1]
R, G, B = a[..., 0], a[..., 1], a[..., 2]

# Fill the text with the local background (normalised blur of the pixels around it), not a smear of its edges.
keep = (~txt).astype(np.float32)
num = np.dstack([ndimage.gaussian_filter(a[..., c] * keep, 4 * Z) for c in range(3)])
den = ndimage.gaussian_filter(keep, 4 * Z)[..., None] + 1e-4
clean = np.where(txt[..., None], num / den, a)

# The mockup's wall seam (a dark vertical line at crop x ~647..667): bridge it from both sides.
sa, sb = 641 * Z, 673 * Z
for xc in range(sa + 1, sb):
    f = (xc - sa) / (sb - sa)
    clean[:, xc] = clean[:, sa] * (1 - f) + clean[:, sb] * f
# Wall: the plain red outside the plate (top-right corner of the crop).
wall = np.median(a[5 * Z:30 * Z, 640 * Z:720 * Z].reshape(-1, 3), axis=0)
dist = np.linalg.norm(clean - wall, axis=2) / 255.0
t = np.clip((dist - 0.07) / 0.22, 0, 1)
alpha = t * t * (3 - 2 * t)
ys, xs = np.mgrid[0:Hh, 0:Ww]
rng = np.random.default_rng(7)
noise = ndimage.gaussian_filter(rng.standard_normal(alpha.shape), 5 * Z) * 16.0 * Z
right = np.clip((Ww - 1 - xs - 2 * Z + noise) / (30.0 * Z), 0, 1)
top = np.clip(ys / (14.0 * Z), 0, 1)
alpha = alpha * right * right * (3 - 2 * right) * top
rgb = np.clip(clean, 0, 255)
Image.fromarray(np.dstack([rgb, alpha * 255]).astype(np.uint8), "RGBA").save(os.path.join(HERE, "..", "T_HudPlate.png"))
Image.fromarray(np.zeros((Hh, Ww, 4), np.uint8), "RGBA").save(os.path.join(HERE, "..", "T_HudPlateRed.png"))
bg = np.zeros_like(clean) + np.array([60, 60, 60], np.float32)
prev = rgb * alpha[..., None] + bg * (1 - alpha[..., None])
Image.fromarray(prev.astype(np.uint8)).save(os.path.join(HERE, "preview_plate.png"))
print("size", Ww, Hh, "wall", wall)
