"""
Synthesizes simple placeholder movement sounds (no audio assets needed) and imports them into
/Game/Pressure/Audio with the names APressureCharacter loads:

  S_Jump, S_Land, S_SlideLoop (looping), S_Dash, S_WallRun, S_Mantle, S_GrappleFire, S_GrappleRelease

Replace any of them with real recordings later by importing a sound with the same name.

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import math
import os
import random
import struct
import wave

import unreal

RATE = 22050
DEST = "/Game/Pressure/Audio"
OUT_DIR = os.path.join(unreal.Paths.project_saved_dir(), "GeneratedAudio")
random.seed(7)  # same sounds every time


def noise(n):
    return [random.uniform(-1.0, 1.0) for _ in range(n)]


def lowpass(samples, alpha_at):
    """One-pole low-pass; alpha_at(i) gives the smoothing per sample (small = darker)."""
    out, y = [], 0.0
    for i, s in enumerate(samples):
        y += alpha_at(i) * (s - y)
        out.append(y)
    return out


def envelope(n, attack, release, curve=2.0):
    """Linear attack then a curved release, both in samples."""
    env = []
    for i in range(n):
        a = min(1.0, i / max(1, attack))
        r = min(1.0, (n - i) / max(1, release)) ** curve
        env.append(a * r)
    return env


def sine_sweep(n, f0, f1, decay):
    out, phase = [], 0.0
    for i in range(n):
        t = i / n
        f = f0 + (f1 - f0) * t
        phase += 2 * math.pi * f / RATE
        out.append(math.sin(phase) * math.exp(-decay * t))
    return out


def mix(*tracks):
    n = max(len(t) for t in tracks)
    return [sum(t[i] if i < len(t) else 0.0 for t in tracks) for i in range(n)]


def scale(samples, gain):
    return [s * gain for s in samples]


def normalize(samples, peak=0.8):
    m = max(1e-6, max(abs(s) for s in samples))
    return [s * peak / m for s in samples]


def seconds(s):
    return int(RATE * s)


def make_sounds():
    sounds = {}

    # Jump: a short airy whoosh that brightens.
    n = seconds(0.18)
    sounds["S_Jump"] = normalize([a * e for a, e in zip(lowpass(noise(n), lambda i: 0.05 + 0.25 * i / n), envelope(n, seconds(0.02), seconds(0.12)))], 0.6)

    # Land: a low thud plus a soft scuff.
    n = seconds(0.2)
    thud = sine_sweep(n, 110, 50, 9.0)
    scuff = [a * e for a, e in zip(lowpass(noise(n), lambda i: 0.08), envelope(n, 10, seconds(0.08)))]
    sounds["S_Land"] = normalize(mix(scale(thud, 1.0), scale(scuff, 0.5)), 0.8)

    # Slide: a steady, dark scrape that loops cleanly (ends crossfaded into the start).
    n = seconds(1.0)
    fade = seconds(0.1)
    base = lowpass(noise(n + fade), lambda i: 0.06)
    loop = base[:n]
    for i in range(fade):  # crossfade the tail into the head
        w = i / fade
        loop[i] = loop[i] * w + base[n + i] * (1 - w)
    sounds["S_SlideLoop"] = normalize(loop, 0.5)

    # Dash: a fast whoosh sweeping from bright to dark.
    n = seconds(0.28)
    sounds["S_Dash"] = normalize([a * e for a, e in zip(lowpass(noise(n), lambda i: 0.45 - 0.4 * i / n), envelope(n, seconds(0.01), seconds(0.2)))], 0.7)

    # Wall run start: a gritty scrape (noise pulsed at 30 Hz).
    n = seconds(0.3)
    grit = lowpass(noise(n), lambda i: 0.2)
    sounds["S_WallRun"] = normalize([g * (0.6 + 0.4 * math.sin(2 * math.pi * 30 * i / RATE)) * e
                                     for i, (g, e) in enumerate(zip(grit, envelope(n, seconds(0.02), seconds(0.2))))], 0.6)

    # Mantle: a hand slap on the ledge then a short push-up rustle.
    n = seconds(0.3)
    slap = [a * e for a, e in zip(lowpass(noise(n), lambda i: 0.5), envelope(n, 5, seconds(0.04), 3.0))]
    rustle = [a * e for a, e in zip(lowpass(noise(n), lambda i: 0.1), envelope(n, seconds(0.08), seconds(0.15)))]
    sounds["S_Mantle"] = normalize(mix(scale(slap, 1.0), scale(rustle, 0.5), scale(sine_sweep(n, 140, 90, 12.0), 0.4)), 0.7)

    # Grapple fire: a click, a zipping cable, and a metallic clank as it bites.
    n = seconds(0.35)
    click = [a * e for a, e in zip(noise(n), envelope(n, 2, seconds(0.01), 3.0))]
    zip_ = scale(sine_sweep(n, 1800, 500, 4.0), 0.4)
    clank = [0.0] * seconds(0.22) + scale(mix(sine_sweep(seconds(0.13), 900, 880, 10.0), sine_sweep(seconds(0.13), 1360, 1340, 12.0)), 0.6)
    sounds["S_GrappleFire"] = normalize(mix(click, zip_, clank), 0.7)

    # Grapple release: a short falling chirp.
    n = seconds(0.12)
    sounds["S_GrappleRelease"] = normalize(sine_sweep(n, 900, 300, 6.0), 0.5)
    return sounds


def write_wav(path, samples):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32767)) for s in samples))


def import_wav(path, name):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset_path = "{}/{}".format(DEST, name)
    sound = unreal.load_asset(asset_path)
    if not isinstance(sound, unreal.SoundWave):
        raise RuntimeError("Import of {} did not produce a SoundWave (got {})".format(path, sound))
    if name == "S_SlideLoop":
        sound.set_editor_property("looping", True)
        unreal.EditorAssetLibrary.save_asset(asset_path)
    unreal.log_warning("SFX imported {} ({:.2f} s)".format(asset_path, sound.get_editor_property("duration")))


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    for name, samples in make_sounds().items():
        path = os.path.join(OUT_DIR, name + ".wav")
        write_wav(path, samples)
        import_wav(path, name)


main()
