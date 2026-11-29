#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Regression for stored-length bounds enforced by M-VAVE's current validator."""
import importlib.util
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("fm1pkg_make", ROOT / "tools/fm1pkg_make.py")
P = importlib.util.module_from_spec(spec)
spec.loader.exec_module(P)
sys.path.insert(0, str(ROOT / "tools"))
from check_fwsc import inspect_package


def unpack(raw):
    return bytearray(b"".join(raw[i * 48:i * 48 + 47] for i in range(20)) + raw[960:])


class PackageTest(unittest.TestCase):
    def test_every_declared_stored_byte_exists_including_final_loader_padding(self):
        flash = bytes((i * 13) & 255 for i in range(16384))
        for length in range(1, 66):
            with self.subTest(loader_bytes=length):
                loader = bytes((i * 7) & 255 for i in range(length))
                logical = unpack(P.ufw(flash, loader, "FM-1_700"))
                self.assertEqual(inspect_package(P.ufw(flash, loader, "FM-1_700"))["product"], "FM-1_700")
                head = bytearray(logical[:64])
                P.enc(head, 0, 64)
                self.assertEqual(struct.unpack_from("<I", head, 4)[0], len(logical))
                self.assertEqual(P.crc16(head[2:]), struct.unpack_from("<H", head)[0])
                count = struct.unpack_from("<H", head, 8)[0]
                table = logical[64:64 + count * 80]
                self.assertEqual(P.crc16(table), struct.unpack_from("<H", head, 2)[0])
                end = 0
                for i, expected in enumerate((flash, loader)):
                    entry = bytearray(table[i * 80:(i + 1) * 80])
                    P.enc(entry, 0, 80)
                    offset, size, stored = struct.unpack_from("<III", entry, 8)
                    self.assertGreaterEqual(offset, end)
                    self.assertGreaterEqual(stored, size)
                    self.assertLessEqual(offset + stored, len(logical))
                    self.assertEqual(bytes(logical[offset:offset + size]), expected)
                    self.assertEqual(P.crc16(expected), struct.unpack_from("<H", entry, 4)[0])
                    self.assertEqual(bytes(logical[offset + size:offset + stored]), b"\xff" * (stored - size))
                    end = offset + stored

    def test_rejects_truncation_payload_damage_and_wrong_board(self):
        good = P.ufw(b"\xff" * 16384, b"loader" * 17, "FM-1_700")
        for invalid in (good[:-1], good[:50], P.ufw(b"\xff" * 16384, b"loader", "SMK-37_700")):
            with self.subTest(case=len(invalid)), self.assertRaises(ValueError):
                inspect_package(invalid)
        broken = bytearray(good)
        broken[2000] ^= 1
        with self.assertRaisesRegex(ValueError, "payload CRC"):
            inspect_package(broken)


if __name__ == "__main__":
    unittest.main()
