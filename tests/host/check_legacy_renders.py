# SPDX-License-Identifier: GPL-3.0-only
"""Compare the current host render entry point with the 32 frozen 0.7 parent performances."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

binary = Path(sys.argv[1]).resolve()
fixture = Path(__file__).resolve().parents[2] / "evidence/dark/solar/legacy-32-host.json"
with tempfile.TemporaryDirectory() as temp:
    wav, midi = (Path(temp) / name for name in ("parent.wav", "notes.csv"))
    expected = json.loads(fixture.read_text())
    assert [row["scene"] for row in expected] == list(range(32))
    for row in expected:
        subprocess.run([binary, str(row["scene"]), "12", wav, midi], check=True, stdout=subprocess.DEVNULL)
        for key, path in (("wav", wav), ("midi", midi)):
            assert hashlib.sha256(path.read_bytes()).hexdigest() == row[key], (row["scene"], key)
print("All 32 legacy twelve-second WAV and MIDI renders match their 0.7 hashes.")
