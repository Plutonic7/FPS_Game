"""
Cuts the bright red brush streaks on the left edge and the bottom right corner out of the mockup (Mock_D.png) as T_HudEdgeL.png / T_HudEdgeR.png.
Only the bright red survives (alpha from how far R is above the wall's), so the wall, the gun model and the dark parts drop out.
  uv run --system-certs --with pillow --with numpy --with scipy python build_edges.py
"""
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
full = np.array(Image.open(os.path.join(HERE, "Mock_D.png")).convert("RGB")).astype(np.float32)

def cut(box, name):
    x0, y0, x1, y1 = box
    a = full[y0:y1, x0:x1]
    R, G = a[..., 0], a[..., 1]
    t = np.clip((R - 165.0) / 55.0, 0, 1) * np.clip((140.0 - G) / 100.0, 0, 1)
    alpha = t * t * (3 - 2 * t)
    out = np.dstack([a, alpha * 255]).astype(np.uint8)
    Image.fromarray(out, "RGBA").save(os.path.join(HERE, "..", name))
    print(name, out.shape[1], "x", out.shape[0], "opaque", float((alpha > 0.5).mean()))

cut((0, 70, 190, 650), "T_HudEdgeL.png")
cut((1150, 660, 1672, 941), "T_HudEdgeR.png")
