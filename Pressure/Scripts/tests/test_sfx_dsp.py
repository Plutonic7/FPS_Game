"""Offline checks for generate_movement_sounds.py's DSP (no Unreal needed).
Run: python -I Pressure/Scripts/tests/test_sfx_dsp.py   (exit 0 = pass)
"""
import os
import sys
import types

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "generate_movement_sounds.py")


def load():
    # Stub just enough of the `unreal` module for the script's top level, and skip its main() call.
    fake = types.ModuleType("unreal")
    fake.Paths = types.SimpleNamespace(project_saved_dir=lambda: ".")
    sys.modules["unreal"] = fake
    src = open(SCRIPT, encoding="utf-8").read()
    src = src[: src.rindex("\nmain()")]
    ns = {"__name__": "sfx"}
    exec(compile(src, SCRIPT, "exec"), ns)
    return ns


def rms(xs):
    return (sum(x * x for x in xs) / max(1, len(xs))) ** 0.5


def test_click_is_short_transient(ns):
    n = ns["seconds"](0.2)
    c = ns["click"](n, 0.6, 0.004)
    head = c[: ns["seconds"](0.004)]
    tail = c[ns["seconds"](0.03):]
    assert rms(head) > 0.05, "click has no attack (rms {:.4f})".format(rms(head))
    assert rms(tail) < 0.01 * rms(head), "click still sounding after 30 ms (tail rms {:.4f} vs head {:.4f})".format(rms(tail), rms(head))
    assert len(c) == n, "click must be padded to n samples"


def main():
    ns = load()
    failures = 0
    for name, fn in [("test_click_is_short_transient", test_click_is_short_transient)]:
        try:
            fn(ns)
            print("PASS", name)
        except AssertionError as e:
            failures += 1
            print("FAIL", name, "-", e)
    sys.exit(1 if failures else 0)


main()
