# SPDX-License-Identifier: GPL-3.0-only
"""The Firmware Hub card (docs/dark/card.png) is the welcome screen's final frame, within the hub's rules.
usage: dark_card_test.py AMB_HOST"""
import struct, subprocess, sys, tempfile, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def pixels(path):
    data = Path(path).read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n", f"{path}: not a PNG"
    pos, chunks, head = 8, b"", None
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            chunks += body
        pos += 12 + n
    return head, zlib.decompress(chunks)


card = ROOT / "docs/dark/card.png"
size = card.stat().st_size
head, card_px = pixels(card)
assert head[:2] == (240, 240), f"card is {head[:2]}, the hub wants 240 x 240"
assert size <= 300 * 1024, f"card is {size} B, the hub takes 300 KB at most"
with tempfile.TemporaryDirectory() as t:
    subprocess.run([sys.argv[1], str(ROOT / "tests/scenarios/dark_splash.amb"), t], check=True,
                   stdout=subprocess.DEVNULL)
    _, shot_px = pixels(Path(t) / "splash.png")
assert card_px == shot_px, "docs/dark/card.png is not the welcome screen: shoot it with tests/scenarios/dark_splash.amb"
print(f"Hub card is the welcome screen: 240 x 240, {size} B")
