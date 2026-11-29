#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only FM-1 package checks based on M-VAVE's published update validator."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

from fm1pkg_make import crc16, enc


def inspect_package(raw):
    def require(ok, message):
        if not ok:
            raise ValueError(message)

    require(1024 <= len(raw) <= 2097152, "invalid package size")
    identity = []
    ended = False
    for i in range(20):
        marker = raw[i * 48 + 47]
        if marker == 125:
            ended = True
        else:
            char = (marker - i - 1) & 255
            require(not ended and 32 <= char <= 126, "invalid identity marker")
            identity.append(chr(char))
    product = "".join(identity)
    require(product.startswith("FM-1_") and product[5:].isdigit(), "not an FM-1 numeric identity")
    logical = bytearray(b"".join(raw[i * 48:i * 48 + 47] for i in range(20)) + raw[960:])
    head = bytearray(logical[:64])
    enc(head, 0, 64)
    count = struct.unpack_from("<H", head, 8)[0]
    require(crc16(head[2:]) == struct.unpack_from("<H", head)[0], "header CRC mismatch")
    require(struct.unpack_from("<I", head, 4)[0] == len(logical), "logical size mismatch")
    require(head[16:32].split(b"\0")[0] == b"AC791N" and 0 < count <= 12, "wrong chip or entry count")
    table = logical[64:64 + count * 80]
    require(len(table) == count * 80 and crc16(table) == struct.unpack_from("<H", head, 2)[0], "directory CRC mismatch")
    entries = []
    for i in range(count):
        e = bytearray(table[i * 80:(i + 1) * 80])
        enc(e, 0, 80)
        kind, = struct.unpack_from("<H", e)
        offset, size, stored = struct.unpack_from("<III", e, 8)
        encrypted, = struct.unpack_from("<I", e, 24)
        require(64 + count * 80 <= offset <= len(logical) and size <= len(logical) - offset, "entry payload outside package")
        require(size <= stored <= len(logical) - offset, "declared storage span outside package")
        require(encrypted == 0 or encrypted == stored, "invalid encrypted storage span")
        require(not any(stored and p["stored"] and offset < p["offset"] + p["stored"] and p["offset"] < offset + stored for p in entries), "overlapping entries")
        data = logical[offset:offset + size]
        require(encrypted or crc16(data) == struct.unpack_from("<H", e, 4)[0], "payload CRC mismatch")
        require(not encrypted or kind not in (0, 100), "encrypted main image or loader")
        entries.append({"type": kind, "offset": offset, "bytes": size, "stored": stored})
    flash = [e for e in entries if e["type"] == 0]
    loader = [e for e in entries if e["type"] == 100]
    require(len(flash) == 1 and 16384 <= flash[0]["bytes"] <= 1044480 and flash[0]["bytes"] % 4096 == 0, "invalid flash image")
    require(len(loader) == 1 and 0 < loader[0]["bytes"] < 32768, "invalid update loader")
    return {"product": product, "bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest(), "entries": entries}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    args = parser.parse_args()
    try:
        report = inspect_package(args.package.read_bytes())
    except (OSError, ValueError) as error:
        parser.exit(1, f"package rejected: {error}\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
