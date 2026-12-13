"""
Cuts the painted BURSTING lettering out of the user's mockup (Mock_B.png) as T_HudWordB.png (RGBA): the violet B and the red URSTING with their
drips and splatter, 3x upscaled. The dark brush behind it is T_HudTitle's job.
  uv run --system-certs --with pillow --with numpy --with scipy python build_word_b.py
"""
import os
import numpy as np
from PIL import Image
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
X0, Y0, X1, Y1 = 935, 10, 1200, 140
im = Image.open(os.path.join(HERE, "Mock_B.png")).convert("RGB").crop((X0, Y0, X1, Y1))
im = im.resize((im.width * 3, im.height * 3), Image.LANCZOS)
a = np.array(im).astype(np.float32)
R, G, B = a[..., 0], a[..., 1], a[..., 2]
violet = np.clip((B - 150) / 50, 0, 1) * np.clip((B - G - 50) / 40, 0, 1)
red = np.clip((R - 170) / 50, 0, 1) * np.clip((110 - G) / 50, 0, 1) * np.clip((130 - B) / 50, 0, 1)
# the U sits dark red on near-black paint: key it by a lower red threshold inside its box only
dark = np.clip((R - 75) / 35, 0, 1) * np.clip((60 - G) / 30, 0, 1) * np.clip((70 - B) / 30, 0, 1)
box = np.zeros(R.shape, np.float32); box[45 * 3:88 * 3, 83 * 3:140 * 3] = 1
red = np.maximum(red, dark * box)
alpha = ndimage.gaussian_filter(np.maximum(violet, red), 1.2)
alpha = np.clip((alpha - 0.15) / 0.6, 0, 1)
# drop specks that are not part of the lettering (tiny loose bits)
lab, n = ndimage.label(alpha > 0.3)
size = ndimage.sum(alpha > 0.3, lab, range(1, n + 1))
alpha *= np.isin(lab, [i + 1 for i, s in enumerate(size) if s > 60])
ys, xs = np.nonzero(alpha > 0.05)
x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
out = np.dstack([a, alpha * 255]).astype(np.uint8)[y0:y1, x0:x1]
Image.fromarray(out, "RGBA").save(os.path.join(HERE, "..", "T_HudWordB.png"))
prev = a[y0:y1, x0:x1] * alpha[y0:y1, x0:x1, None] + 40 * (1 - alpha[y0:y1, x0:x1, None])
Image.fromarray(prev.astype(np.uint8)).save(os.path.join(HERE, "preview_word_b.png"))
print(out.shape)
