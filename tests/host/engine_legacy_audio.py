# SPDX-License-Identifier: GPL-3.0-only
"""ALGORITHM positions 1-32 must render bit-identically to the recorded baseline (audio, not only MIDI):
0.14 through 0.15.0, re-recorded at 0.15.1 for the per-scene master level and clarity stage, and at 0.16.0 for the open
Distance filter and the -16 LUFS target, and at 0.17.0 for the per-ALGORITHM level (dark_variant_levels.h).
usage: engine_legacy_audio.py RENDER_BINARY [--record]"""
import hashlib, json, subprocess, sys, tempfile
from pathlib import Path
import os
os.environ.setdefault("DARK_JOURNEY", "0")   # (1.1) the Journey held: these pin the neutral sound (1.0's, bit for bit)
SCENES = [0, 5, 13, 20, 31, 32, 40, 50, 56, 63, 70, 73]
VARIANTS = [0, 1, 7, 8, 15, 16, 23, 24, 31]
fixture = Path(__file__).resolve().parents[2] / "evidence/dark/engines-0.15/legacy-audio-0.14.json"
binary = Path(sys.argv[1]).resolve()
got = {}
with tempfile.TemporaryDirectory() as t:
    wav, midi = Path(t) / "a.wav", Path(t) / "a.csv"
    for s in SCENES:
        for v in VARIANTS:
            subprocess.run([binary, str(s), "8", wav, midi, str(v)], check=True, stdout=subprocess.DEVNULL)
            got[f"{s}:{v}"] = hashlib.sha256(wav.read_bytes()).hexdigest()
if "--record" in sys.argv:
    fixture.write_text(json.dumps(got, indent=1) + "\n"); print("recorded", len(got)); sys.exit(0)
want = json.loads(fixture.read_text())
bad = [k for k in want if want[k] != got.get(k)]
assert not bad, f"legacy audio changed: {bad[:10]}"
print(f"All {len(want)} legacy ALGORITHM renders are bit-identical to the 0.17.0 baseline.")
