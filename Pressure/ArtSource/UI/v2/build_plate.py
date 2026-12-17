"""
Cuts the vitals plate out of the user's mockup (Mock_D.png, 1672x941) as T_HudPlate.png (RGBA, drawn with normal blending):
the text is painted out (the game draws it live in PressureTech) and the red wall behind it becomes transparent.
  uv run --system-certs --with pillow --with numpy --with scipy python build_plate.py
The HUD code measures in "plate" coordinates = crop x minus 30, crop y (the texture covers plate x -30..710, y 0..279).
"""
import os
import numpy as np
from PIL import Image
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
X0, Y0, X1, Y1 = 0, 662, 740, 941  # reaches the screen's left and bottom edges, as in the mockup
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
# Soft top, and a long ragged fade on the right (the old 18 px fade left a hard cut after the health bar and slot 7).
rng = np.random.default_rng(7)
noise = ndimage.gaussian_filter(rng.standard_normal(alpha.shape), 5) * 16.0
right = np.clip((alpha.shape[1] - 1 - xs - 2 + noise) / 30.0, 0, 1)
top = np.clip(ys / 18.0, 0, 1)
alpha = alpha * right * right * (3 - 2 * right) * top
# Split the bright red splatter from the panel: the panel (T_HudPlate) is always drawn, the splatter (T_HudPlateRed) only as the rank climbs.
# The health blocks, the three ability bars/icons and the slot highlight stay on the panel.
keep = box(295, 95, 610, 143) | box(55, 158, 235, 207) | box(255, 153, 435, 202) | box(440, 148, 605, 202)
red = np.clip((R - 140.0) / 60.0, 0, 1) * np.clip((120.0 - G) / 80.0, 0, 1) * (~keep)
red = ndimage.gaussian_filter(red.astype(np.float32), 0.6)
# The mockup's wall seam (a dark vertical line near x 645..668) runs through the splatter tails: bridge it from its two sides.
sa, sb = 642, 672
for xcol in range(sa + 1, sb):
    f = (xcol - sa) / (sb - sa)
    clean[:, xcol] = clean[:, sa] * (1 - f) + clean[:, sb] * f
    alpha[:, xcol] = alpha[:, sa] * (1 - f) + alpha[:, sb] * f
alpha[232:, 480:] = 0  # the wall's shadow edge below the plate
red = np.clip((R - 140.0) / 60.0, 0, 1) * np.clip((120.0 - G) / 80.0, 0, 1) * (~keep)
red = ndimage.gaussian_filter(red.astype(np.float32), 0.6)
rgb = np.clip(clean, 0, 255)
Image.fromarray(np.dstack([rgb, alpha * (1 - red) * 255]).astype(np.uint8), "RGBA").save(os.path.join(HERE, "..", "T_HudPlate.png"))
Image.fromarray(np.dstack([rgb, alpha * red * 255]).astype(np.uint8), "RGBA").save(os.path.join(HERE, "..", "T_HudPlateRed.png"))
bg = np.zeros_like(clean) + np.array([60, 60, 60], np.float32)
prev = rgb * (alpha * (1 - red))[..., None] + bg * (1 - (alpha * (1 - red))[..., None])
Image.fromarray(prev.astype(np.uint8)).resize((1260, 558)).save(os.path.join(HERE, "preview_plate.png"))
print("wall", wall)
