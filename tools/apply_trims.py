# SPDX-License-Identifier: GPL-3.0-only
"""Multiply engine trims by factors 'idx:factor, ...' (engine_survey.py --trims output)."""
import re, sys
from pathlib import Path
banks = ["iron", "west", "bodies", "industrial"]
factors = {int(k): float(v) for k, v in (p.split(":") for p in sys.argv[1].replace(" ", "").split(","))}
entry = re.compile(r"\{(dk_\w+), ([\d.]+)f, ([\d.]+)f, ([\d.]+)f, ([\d.]+)f\}")
for b, bank in enumerate(banks):
    p = Path(__file__).resolve().parents[1] / f"firmware/src/dsp/dark_engines_{bank}.h"
    s = p.read_text()
    head, table = s.split("_ENGINES \\", 1)
    i = 0
    def rep(m):
        global i
        k = 8 * b + i; i += 1
        t = float(m.group(2)) * factors.get(k, 1.0)
        return f"{{{m.group(1)}, {t:.3f}f, {m.group(3)}f, {m.group(4)}f, {m.group(5)}f}}"
    table = entry.sub(rep, table)
    assert i == 8, (bank, i)
    p.write_text(head + "_ENGINES \\" + table)
print("applied", len(factors))
