"""
Cuts the title brush backdrop (the black/red splatter) out of the S mockup (Mock_S.png) as T_HudTitle.png, 582 x 250 (mock x 1090..1672, y 0..250):
the gold lettering is painted out (the game draws the word live) and the red wall becomes transparent.
  uv run --system-certs --with pillow --with numpy --with scipy python build_title.py
"""
import os
import numpy as np
from PIL import Image
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
full = np.array(Image.open(os.path.join(HERE, "Mock_S.png")).convert("RGB")).astype(np.float32)
a = full[0:250, 1090:1672]
R, G, B = a[..., 0], a[..., 1], a[..., 2]
txt = ((R > 190) & (G > 95) & (B < 130)) | ((R > 200) & (G > 170) & (B > 120))  # gold and white
txt = ndimage.binary_dilation(txt, iterations=3)
idx = ndimage.distance_transform_edt(txt, return_distances=False, return_indices=True)
clean = a[tuple(idx)]
# Under the lettering the brush is near-black (the gold sat on it): a soft dark fill, not a smear of the neighbours.
core = ndimage.gaussian_filter(ndimage.binary_closing(txt, iterations=6).astype(np.float32), 4)
clean = clean * (1 - core[..., None]) + np.array([26, 3, 3], np.float32) * core[..., None]
wall = np.median(full[120:200, 1000:1080].reshape(-1, 3), axis=0)
dist = np.linalg.norm(clean - wall, axis=2) / 255.0
t = np.clip((dist - 0.05) / 0.22, 0, 1)
alpha = t * t * (3 - 2 * t)
alpha = np.maximum(alpha, core * 0.92)
alpha[70:100, :175] = 0  # the wall's grid line
ys, xs = np.mgrid[0:alpha.shape[0], 0:alpha.shape[1]]
edge = np.minimum(xs, alpha.shape[0] - 1 - ys) / 24.0  # soft left and bottom; the top and right run off screen
alpha = alpha * np.clip(edge, 0, 1)
out = np.dstack([np.clip(clean, 0, 255), alpha * 255]).astype(np.uint8)
Image.fromarray(out, "RGBA").save(os.path.join(HERE, "..", "T_HudTitle.png"))
prev = clean * alpha[..., None] + 70 * (1 - alpha[..., None])
Image.fromarray(prev.astype(np.uint8)).resize((1164, 500)).save(os.path.join(HERE, "preview_title.png"))
print("wall", wall)
