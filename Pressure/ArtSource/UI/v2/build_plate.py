"""
Cuts the vitals plate out of the user's mockup (Mock_D.png, 1672x941) as T_HudPlate.png (RGBA, drawn with normal blending):
the text is painted out (the game draws it live in PressureTech) and the red wall behind it becomes transparent.
  uv run --system-certs --with pillow --with numpy --with scipy python build_plate.py
The HUD code measures in "plate" coordinates = crop x minus 30, crop y (the texture covers plate x -30..600, y 0..279).
"""
import os
import numpy as np
from PIL import Image
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
X0, Y0, X1, Y1 = 0, 662, 630, 941  # reaches the screen's left and bottom edges, as in the mockup
a = np.array(Image.open(os.path.join(HERE, "Mock_D.png")).convert("RGB")).astype(np.float32)[Y0:Y1, X0:X1]
R, G, B = a[..., 0], a[..., 1], a[..., 2]

def box(x0, y0, x1, y1):  # plate coordinates (the crop starts 30 px left of them)
    m = np.zeros(R.shape, bool); m[y0:y1, x0 + 30:x1 + 30] = True; return m

# White / gold lettering everywhere except the icons (which are white / gold too).
txt = ((R > 170) & (G > 150) & (B > 140)) | ((R > 200) & (G > 150) & (B < 110))
icons = box(60, 163, 125, 213) | box(260, 160, 312, 208) | box(448, 156, 502, 200)
txt &= ~icons
# Coloured counters (purple / red "1/1", gold "2/2") and the labels' leftovers.
txt |= (box(190, 168, 236, 192) | box(394, 162, 432, 182) | box(566, 158, 604, 180)) & (R > 120) & ~icons
orange = box(200, 0, 330, 95) & (R > 180) & (G > 55) & (B < 90)  # the mockup's baked-in selection frame: the game draws its own
txt |= orange
txt = ndimage.binary_dilation(txt, iterations=2)
idx = ndimage.distance_transform_edt(txt, return_distances=False, return_indices=True)
clean = a[tuple(idx)]

# Wall colour: the median of a strip well outside the plate; alpha from the distance to it.
wall = np.median(a[212:236, 410:550].reshape(-1, 3), axis=0)
dist = np.linalg.norm(clean - wall, axis=2) / 255.0
t = np.clip((dist - 0.05) / 0.22, 0, 1)
alpha = t * t * (3 - 2 * t)
ys, xs = np.mgrid[0:alpha.shape[0], 0:alpha.shape[1]]
edge = np.minimum(alpha.shape[1] - 1 - xs, ys) / 18.0  # soft top and right; the left and bottom run off screen
alpha = alpha * np.clip(edge, 0, 1)  # soft borders: the cut must not show as a box
out = np.dstack([np.clip(clean, 0, 255), alpha * 255]).astype(np.uint8)
Image.fromarray(out, "RGBA").save(os.path.join(HERE, "..", "T_HudPlate.png"))
bg = np.zeros_like(clean) + np.array([60, 60, 60], np.float32)
prev = clean * alpha[..., None] + bg * (1 - alpha[..., None])
Image.fromarray(prev.astype(np.uint8)).resize((1200, 476)).save(os.path.join(HERE, "preview_plate.png"))
print("wall", wall)
