# SPDX-License-Identifier: GPL-3.0-only
"""Verify the 32 legacy parent scores still emit their original notes after the audio redesign."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import os
os.environ.setdefault("DARK_JOURNEY", "0")   # (1.1) the Journey held: these pin the neutral sound (1.0's, bit for bit)

binary = Path(sys.argv[1]).resolve()
fixture = Path(__file__).resolve().parents[2] / "evidence/dark/solar/legacy-32-host.json"
with tempfile.TemporaryDirectory() as temp:
    wav, midi = (Path(temp) / name for name in ("parent.wav", "notes.csv"))
    expected = json.loads(fixture.read_text())
    assert [row["scene"] for row in expected] == list(range(32))
    for row in expected:
        subprocess.run([binary, str(row["scene"]), "12", wav, midi], check=True, stdout=subprocess.DEVNULL)
        assert hashlib.sha256(midi.read_bytes()).hexdigest() == row["midi"], row["scene"]
print("All 32 legacy twelve-second MIDI renders match their 0.7 hashes.")
