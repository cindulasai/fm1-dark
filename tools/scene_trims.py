# SPDX-License-Identifier: GPL-3.0-only
"""Per-scene engine level: render every scene's drone alone at all 64 positions and set
DK_SCENE_TRIM_DB so the engines' median meets the median of the scene's own 32 voicings
(A-weighted, as engine_survey.py measures). Run after rebuilding render_dark; iterates on
the table already in the firmware. Usage: scene_trims.py RENDER_BIN [--check]"""
import concurrent.futures, os, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from engine_survey import SR, a_weight, load
os.environ.setdefault("DARK_JOURNEY", "0")   # (1.1) the Journey held: these pin the neutral sound (1.0's, bit for bit)

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "firmware/src/dsp/dark_engine_scenes.h"
SCENES, SECONDS, SKIP = 74, 26, 6


def a_db(x):
    mid = x[SKIP * SR:].mean(1)
    n = 1 << int(np.log2(len(mid)))
    win = np.hanning(n)
    spec = np.abs(np.fft.rfft(mid[:n] * win)) ** 2
    aw = a_weight(np.maximum(np.fft.rfftfreq(n, 1 / SR), 1.0))
    return 20 * np.log10(np.sqrt((spec * aw ** 2).sum() / (win ** 2).sum() / n) + 1e-12)


def measure(binary, folder, task):
    scene, variant = task
    wav = Path(folder) / f"{scene}_{variant}.wav"
    subprocess.run([binary, str(scene), str(SECONDS), str(wav), str(wav) + ".mid", str(variant)], check=True,
                   stdout=subprocess.DEVNULL, env=dict(os.environ, DARK_MUTE="62"))
    level = a_db(load(wav))
    wav.unlink()
    return scene, variant, level


def main():
    binary, check = sys.argv[1], "--check" in sys.argv
    text = HEADER.read_text()
    current = [float(v) for v in re.findall(r"(-?\d+\.\d+)f", text.split("{", 1)[1])]
    assert len(current) == SCENES, len(current)
    with tempfile.TemporaryDirectory() as folder, concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        rows = list(pool.map(lambda t: measure(binary, folder, t), [(s, v) for s in range(SCENES) for v in range(64)]))
    lv = np.zeros((SCENES, 64))
    for s, v, d in rows:
        lv[s, v] = d
    off = np.median(lv[:, 32:], 1) - np.median(lv[:, :32], 1)
    print(f"engine median vs voicings: worst {np.abs(off).max():.2f} dB (scene {np.abs(off).argmax()}), "
          f"mean |off| {np.abs(off).mean():.2f} dB")
    if check:
        sys.exit(0 if np.abs(off).max() <= 1.5 else 1)
    new = [round(c - o, 2) for c, o in zip(current, off)]
    rows = [", ".join(f"{v:.2f}f" for v in new[i:i + 10]) for i in range(0, SCENES, 10)]
    head, rest = text.split("{", 1)
    HEADER.write_text(head + "{\n    " + ",\n    ".join(rows) + "\n};" + rest.split("};", 1)[1])
    print("table range %.1f .. %.1f dB" % (min(new), max(new)))


if __name__ == "__main__":
    main()
