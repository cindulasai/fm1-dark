#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Release builds must refuse an unexpected SDK before compiling or packaging."""
import hashlib
import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("dark_build", ROOT / "tools/build.py")
B = importlib.util.module_from_spec(spec)
spec.loader.exec_module(B)


class BuildConfigTest(unittest.TestCase):
    def test_matching_sdk_is_accepted(self):
        data = b"pinned SDK input"
        with patch.dict(B.SDK_SHA256, {"uboot.boot": hashlib.sha256(data).hexdigest()}, clear=True), \
                patch.object(B.fm1pkg_make, "sdk_file", return_value=data):
            B.validate_sdk()

    def test_changed_sdk_is_refused(self):
        expected = hashlib.sha256(b"pinned SDK input").hexdigest()
        with patch.dict(B.SDK_SHA256, {"uboot.boot": expected}, clear=True), \
                patch.object(B.fm1pkg_make, "sdk_file", return_value=b"unexpected bootloader"):
            with self.assertRaisesRegex(SystemExit, "refusing to build"):
                B.validate_sdk()


if __name__ == "__main__":
    unittest.main()
