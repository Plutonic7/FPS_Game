"""
Cuts the bright red brush streaks on the left edge and the bottom right corner out of the D, A and S mockups as six pieces,
T_HudEdge0..5.png, so the HUD can add them as the combo rank rises (none at D, six at S): left D, right D, left A, right A, left S, right S.
Each file covers a whole side (left: 190 x 580 at mock (0, 70); right: 522 x 281 at mock (1150, 660)); only the bright red survives.
  uv run --system-certs --with pillow --with numpy --with scipy python build_edges.py
"""
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))

def cut(mock, box, name):
    full = np.array(Image.open(os.path.join(HERE, mock)).convert("RGB")).astype(np.float32)
    x0, y0, x1, y1 = box
    a = full[y0:y1, x0:x1]
    R, G = a[..., 0], a[..., 1]
    t = np.clip((R - 165.0) / 55.0, 0, 1) * np.clip((140.0 - G) / 100.0, 0, 1)
    alpha = t * t * (3 - 2 * t)
    Image.fromarray(np.dstack([a, alpha * 255]).astype(np.uint8), "RGBA").save(os.path.join(HERE, "..", name))
    print(name, int((alpha > 0.5).sum()))

LEFT, RIGHT = (0, 70, 190, 650), (1150, 660, 1672, 941)
for i, mock in enumerate(("Mock_D.png", "Mock_A.png", "Mock_S.png")):
    cut(mock, LEFT, "T_HudEdge%d.png" % (2 * i))
    cut(mock, RIGHT, "T_HudEdge%d.png" % (2 * i + 1))
