"""Static export checks: actual package, source, local paths and emulator provenance."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from fm1pkg_make import ufw


class DarkSiteTest(unittest.TestCase):
    def test_export_contains_the_selected_package_and_corresponding_source(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "site with spaces"
            fw = Path(tmp) / "test.fwsc"
            fw.write_bytes(ufw(b"\xff" * 16384, b"test loader", "FM-1_108000800"))
            source = Path(tmp) / "source.tar.gz"
            source.write_bytes(b"test corresponding-source input")
            subprocess.run([sys.executable, str(ROOT / "tools/build_dark_site.py"),
                            "--firmware", str(fw), "--source", str(source),
                            "--version", "0.7", "--output", str(out)], check=True)
            catalog = json.loads((out / "emu/firmwares.json").read_text())
            self.assertEqual(catalog["default"], "fm1-dark")
            self.assertEqual(len(catalog["firmwares"]), 1)
            self.assertEqual((out / "firmware/fm1-dark.fwsc").read_bytes(), fw.read_bytes())
            self.assertEqual((out / "firmware/fm1-dark-source.tar.gz").read_bytes(), source.read_bytes())
            self.assertEqual((out / "emu/fm1_web.wasm").read_bytes(),
                             (ROOT / "vendor/fm1-emu-web/fm1_web.wasm").read_bytes())
            html = (out / "index.html").read_text()
            self.assertIn("mhz=160", html)
            self.assertIn("one of 56 scenes", html)
            self.assertIn("1,792 parent-and-variation combinations", html)
            self.assertIn("FX", html)
            self.assertNotIn("@VERSION@", html)
            self.assertNotIn("/Users/bot", html)
            manifest = json.loads((out / "release.json").read_text())
            self.assertEqual(manifest["firmware_sha256"], hashlib.sha256(fw.read_bytes()).hexdigest())
            self.assertTrue((out / "emu/LICENSE").is_file())
            self.assertTrue((out / ".nojekyll").is_file())
            marker = out / "keep.txt"
            marker.write_text("existing work")
            repeated = subprocess.run([sys.executable, str(ROOT / "tools/build_dark_site.py"),
                                       "--firmware", str(fw), "--source", str(source),
                                       "--version", "0.7", "--output", str(out)],
                                      capture_output=True, text=True)
            self.assertNotEqual(repeated.returncode, 0)
            self.assertIn("existing files are preserved", repeated.stderr)
            self.assertEqual(marker.read_text(), "existing work")


if __name__ == "__main__":
    unittest.main()
