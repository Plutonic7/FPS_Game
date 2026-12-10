"""
Ship interior textures: tiling base colour + normal pairs, plus door and screen graphics.

  blender -b --factory-startup --python Pressure/ArtSource/Ship/build_ship_textures.py

Writes T_<name>_D.png / T_<name>_N.png here. Scripts/build_ship_hub.py imports them.
"""
import os

import bpy
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
S = 1024
rng = np.random.default_rng(7)


def save(name, rgb):
    h, w, _ = rgb.shape
    img = bpy.data.images.new(name, w, h, alpha=True)
    rgba = np.ones((h, w, 4), np.float32)
    rgba[..., :3] = np.clip(rgb, 0, 1)
    img.pixels.foreach_set(rgba[::-1].ravel())
    img.filepath_raw = os.path.join(HERE, name + ".png")
    img.file_format = "PNG"
    img.save()


def noise(cells):
    """Tiling value noise, 0..1."""
    g = rng.random((cells, cells))
    t = np.arange(S) * cells / S
    i = t.astype(int)
    f = t - i
    f = f * f * (3 - 2 * f)
    a = g[i % cells][:, i % cells]
    b = g[i % cells][:, (i + 1) % cells]
    c = g[(i + 1) % cells][:, i % cells]
    d = g[(i + 1) % cells][:, (i + 1) % cells]
    return (a * (1 - f) + b * f) * (1 - f[:, None]) + (c * (1 - f) + d * f) * f[:, None]


def grime():
    return 0.5 * noise(6) + 0.3 * noise(24) + 0.2 * noise(128)


def rect(a, x0, y0, x1, y1, v):
    a[max(0, y0):max(0, y1), max(0, x0):max(0, x1)] = v


def bevel(a, x0, y0, x1, y1, v, edge=4):
    """A raised or sunken plate with sloped edges, so the normal map catches light."""
    for k in range(edge):
        rect(a, x0 + k, y0 + k, x1 - k, y1 - k, v * (k + 1) / edge)


def split(x0, y0, x1, y1, depth, out):
    w, h = x1 - x0, y1 - y0
    if depth == 0 or (max(w, h) < 300 and rng.random() < 0.6):
        out.append((x0, y0, x1, y1))
        return
    if w > h:
        m = x0 + int(w * rng.uniform(0.35, 0.65))
        split(x0, y0, m, y1, depth - 1, out)
        split(m, y0, x1, y1, depth - 1, out)
    else:
        m = y0 + int(h * rng.uniform(0.35, 0.65))
        split(x0, y0, x1, m, depth - 1, out)
        split(x0, m, x1, y1, depth - 1, out)


def finish(name, height, tone, strength):
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    n = np.stack([-dx, -dy, np.ones_like(height)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    save("T_" + name + "_N", n * 0.5 + 0.5)
    save("T_" + name + "_D", tone)


def panels(name, base, depth, vents, strength=3.0):
    height = np.zeros((S, S), np.float32)
    shade = np.ones((S, S), np.float32)
    cells = []
    split(0, 0, S, S, depth, cells)
    for x0, y0, x1, y1 in cells:
        bevel(height, x0 + 3, y0 + 3, x1 - 3, y1 - 3, 1.0)
        shade[y0 + 3:y1 - 3, x0 + 3:x1 - 3] = rng.uniform(0.8, 1.15)
        w, h = x1 - x0, y1 - y0
        if min(w, h) < 90:
            continue
        for bx, by in ((x0 + 16, y0 + 16), (x1 - 22, y0 + 16), (x0 + 16, y1 - 22), (x1 - 22, y1 - 22)):
            bevel(height, bx, by, bx + 7, by + 7, 1.8, 2)
        roll = rng.random()
        if roll < vents:  # vent slats
            for y in range(y0 + 36, y1 - 36, 16):
                rect(height, x0 + 34, y, x1 - 34, y + 7, 0.1)
                rect(shade, x0 + 34, y, x1 - 34, y + 7, 0.35)
        elif roll < vents + 0.3:  # recessed hatch with a handle
            bevel(height, x0 + 34, y0 + 34, x1 - 34, y1 - 34, 0.55, 6)
            bevel(height, x0 + w // 2 - 28, y0 + h // 2 - 5, x0 + w // 2 + 28, y0 + h // 2 + 5, 1.6, 3)
        elif roll < vents + 0.45:  # stencil label
            for k in range(5):
                rect(shade, x0 + 30 + k * 15, y1 - 52, x0 + 40 + k * 15, y1 - 32, 1.9)
    seams = height < 0.2
    shade[seams] *= 0.45
    g = grime()
    scratches = (noise(256) > 0.82) & (noise(16) > 0.6)
    tone = np.array(base, np.float32) * (shade * (0.72 + 0.56 * g))[..., None]
    tone[scratches] *= 1.08
    finish(name, height, tone, strength)


def floor():
    height = np.zeros((S, S), np.float32)
    shade = np.ones((S, S), np.float32)
    step = S // 2
    for gy in range(2):
        for gx in range(2):
            x, y = gx * step, gy * step
            bevel(height, x + 5, y + 5, x + step - 5, y + step - 5, 1.0, 6)
            shade[y + 5:y + step - 5, x + 5:x + step - 5] = rng.uniform(0.85, 1.1)
            if (gx + gy) % 2:  # grated plate
                for yy in range(y + 60, y + step - 60, 26):
                    rect(height, x + 60, yy, x + step - 60, yy + 11, 0.15)
                    rect(shade, x + 60, yy, x + step - 60, yy + 11, 0.4)
            else:
                bevel(height, x + 48, y + 48, x + step - 48, y + step - 48, 1.35, 5)
    shade[height < 0.2] *= 0.4
    g = grime()
    tone = np.array((0.23, 0.24, 0.26), np.float32) * (shade * (0.7 + 0.6 * g))[..., None]
    finish("Floor", height, tone, 3.0)


def fabric():
    y, x = np.mgrid[0:S, 0:S]
    weave = ((x // 4 + y // 4) % 2).astype(np.float32)
    folds = noise(5) * 6 + noise(11) * 2
    tone = np.array((0.16, 0.18, 0.23), np.float32) * (0.85 + 0.15 * weave + 0.2 * noise(8))[..., None]
    finish("Fabric", folds + weave * 0.15, tone, 4.0)


def door():
    height = np.zeros((S, S), np.float32)
    shade = np.ones((S, S), np.float32)
    bevel(height, 40, 20, S - 40, S - 20, 1.0, 10)
    bevel(height, 110, 90, S - 110, 560, 1.5, 12)
    bevel(height, 110, 610, S - 110, 880, 0.5, 12)
    for yy in range(910, 990, 20):
        rect(height, 190, yy, S - 190, yy + 9, 0.1)
        rect(shade, 190, yy, S - 190, yy + 9, 0.3)
    bevel(height, 360, 590, 664, 606, 2.0, 4)
    # White emblem: nested chevrons inside a hexagon.
    y, x = np.mgrid[0:S, 0:S]
    u, v = np.abs(x - S / 2.0), y - 320.0
    hexagon = np.maximum(u, u * 0.5 + np.abs(v) * 0.866)
    mark = ((hexagon < 130) & (hexagon > 112)) | ((hexagon < 100) & (((v + u * 0.7) % 44) < 22))
    tone = np.array((0.3, 0.33, 0.37), np.float32) * (shade * (0.8 + 0.4 * grime()))[..., None]
    tone[mark] = (0.85, 0.9, 0.95)
    finish("Door", height, tone, 3.0)


def screen():
    img = np.zeros((S, S, 3), np.float32)
    img[:] = (0.01, 0.04, 0.08)
    img[::32, :] = img[:, ::32] = (0.02, 0.1, 0.16)
    for x0, y0, x1, y1, color in ((60, 60, 600, 330, (0.2, 0.85, 1.0)), (640, 60, 964, 330, (0.75, 0.35, 1.0)),
                                  (60, 380, 964, 640, (0.2, 1.0, 0.65)), (60, 690, 500, 964, (0.2, 0.85, 1.0)),
                                  (540, 690, 964, 964, (1.0, 0.45, 0.3))):
        for a, b, c, d in ((x0, y0, x1, y0 + 6), (x0, y1 - 6, x1, y1), (x0, y0, x0 + 6, y1), (x1 - 6, y0, x1, y1)):
            img[b:d, a:c] = color
        if rng.random() < 0.6:  # bar graph
            for bx in range(x0 + 30, x1 - 40, 34):
                img[y1 - 30 - int(rng.uniform(30, y1 - y0 - 70)):y1 - 30, bx:bx + 20] = color
        else:  # text rows
            for ty in range(y0 + 36, y1 - 30, 28):
                img[ty:ty + 10, x0 + 30:x0 + 30 + int(rng.uniform(0.3, 0.9) * (x1 - x0 - 60))] = color
    save("T_Screen_D", img)


bpy.ops.wm.read_factory_settings(use_empty=True)
panels("Wall", (0.37, 0.38, 0.40), 5, 0.14)
panels("Trim", (0.17, 0.175, 0.19), 4, 0.1)
panels("Ceiling", (0.20, 0.205, 0.22), 6, 0.4, 4.0)
floor()
fabric()
door()
screen()
print("SHIP TEXTURES BUILT")
