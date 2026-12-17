# SPDX-License-Identifier: GPL-3.0-only
"""(1.1) Listen to the Journey in numbers: render scenes live (the Journey running, as on the device) for MINUTES and
print, minute by minute, the level (Leq: K-weighted power, ungated, as journey_levels.py), the brightness (spectral centroid, Hz)
and the notes played (the MIDI log), so the movements can be seen: dark and sparse in Emergence, terraced up to the
Summit, down again, and the next movement a different shape.

    python3 tools/journey_listen.py RENDER_BIN [--minutes 120] [--scenes 0,40] [--check]

--check: in every scene the loudness range across the render is 2..8 dB (an arc, not a jump and not flat), and
loudness and brightness rise and fall together
(correlation >= 0.2: the arc is one gesture). Renders run in threes (a 100-minute WAV is ~1 GB, deleted at once)."""
import argparse, os, subprocess, sys, tempfile, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from scene_levels import SR  # noqa: E402
from journey_levels import leq  # noqa: E402


def centroid(x):
    m = x.mean(1)
    spec = np.abs(np.fft.rfft(m * np.hanning(len(m)))) ** 2
    f = np.fft.rfftfreq(len(m), 1 / SR)
    return float((spec * f).sum() / (spec.sum() + 1e-20))


def listen(binary, scene, minutes, folder):
    wav, mid = Path(folder) / f"{scene}.wav", Path(folder) / f"{scene}.csv"
    env = dict(os.environ)
    env.pop("DARK_JOURNEY", None)
    subprocess.run([binary, str(scene), str(minutes * 60), str(wav), str(mid)], check=True, stdout=subprocess.DEVNULL,
                   env=env)
    notes = np.zeros(minutes)
    for line in mid.read_text().splitlines()[1:]:
        t = float(line.split(",")[0])
        if t < minutes * 60:
            notes[int(t // 60)] += 1
    rows = []
    with wave.open(str(wav)) as w:              # (a minute at a time: a whole render would not fit in memory)
        for m in range(minutes):
            seg = np.frombuffer(w.readframes(60 * SR), dtype="<i2").astype(float).reshape(-1, 2) / 32768
            rows.append((leq(seg), centroid(seg[::4]), int(notes[m])))
    wav.unlink(), mid.unlink()
    return scene, rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("binary")
    ap.add_argument("--minutes", type=int, default=100)
    ap.add_argument("--scenes", default="0,5,20,40,56,63")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    scenes = [int(s) for s in a.scenes.split(",")]
    bad = []
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(3) as pool:
        for scene, rows in pool.map(lambda s: listen(a.binary, s, a.minutes, folder), scenes):
            L = np.array([r[0] for r in rows])
            C = np.array([r[1] for r in rows])
            print(f"scene {scene + 1}: loudness {L.min():.1f}..{L.max():.1f} dB (range {L.max() - L.min():.1f}), "
                  f"centroid {C.min():.0f}..{C.max():.0f} Hz")
            for m, (l, c, n) in enumerate(rows):
                bar = "#" * max(0, int((l - L.min()) * 4))
                print(f"  {m:4d} min  {l:6.1f} dB  {c:6.0f} Hz  {n:4d} notes  {bar}")
            rng = L.max() - L.min()
            if a.check:
                if not 2.0 <= rng <= 8.0:
                    bad.append(f"scene {scene + 1}: loudness range {rng:.1f} dB (want 2..8)")
                corr = np.corrcoef(L, C)[0, 1]
                if corr < 0.2:
                    bad.append(f"scene {scene + 1}: loudness and brightness do not rise together (r={corr:.2f})")
    for b in bad:
        print("FAIL", b)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
