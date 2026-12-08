#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Export a static testing page with the real .fwsc and pinned fm1-emu build."""
import argparse
import hashlib
import html
import json
from pathlib import Path
import re
import shutil
from check_fwsc import inspect_package

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--firmware", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if not re.fullmatch(r"[0-9]+(?:\.[0-9]+)+(?:-[a-zA-Z0-9.-]+)?", args.version):
        parser.error("version must be a dotted release number")
    for path in (args.firmware, args.source):
        if not path.is_file() or not path.stat().st_size:
            parser.error(f"missing or empty input: {path}")
    try:
        inspect_package(args.firmware.read_bytes())
    except ValueError as error:
        parser.error(f"firmware package rejected: {error}")
    if args.output.exists():
        parser.error("output must be a new directory; existing files are preserved")
    vendor = ROOT / "vendor/fm1-emu-web"
    for line in (vendor / "BUILD.txt").read_text().splitlines():
        if " sha256 " in line:
            name, expected = line.split(" sha256 ")
            if hashlib.sha256((vendor / name).read_bytes()).hexdigest() != expected:
                parser.error(f"pinned emulator file differs: {name}")
    output = args.output
    output.mkdir(parents=True)
    shutil.copytree(vendor, output / "emu")
    (output / "firmware").mkdir()
    shutil.copy2(args.firmware, output / "firmware/fm1-dark.fwsc")
    shutil.copy2(args.source, output / "firmware/fm1-dark-source.tar.gz")
    checksum = hashlib.sha256(args.firmware.read_bytes()).hexdigest()
    catalog = {"default": "fm1-dark", "firmwares": [{
        "id": "fm1-dark", "name": "FM1 Dark", "version": args.version,
        "author": "cindulasai and contributors", "license": "GPL-3.0-only",
        "about": "Generative music for dark ambient. Press PLAY to start one of 74 evolving scenes, then tap a key to invite an in-scale reply.",
        "repo": "https://github.com/cindulasai/fm1-dark",
        "package": f"../firmware/fm1-dark.fwsc?v={args.version}"}]}
    (output / "emu/firmwares.json").write_text(json.dumps(catalog, indent=2) + "\n")
    # BUILD.txt describes the unmodified upstream catalog; this deployment overrides it deliberately.
    (output / "emu/CATALOG.txt").write_text("firmwares.json is the FM1 Dark deployment catalog. Upstream BUILD.txt records the original catalog.\n")
    template = (ROOT / "web/dark/index.html").read_text()
    (output / "index.html").write_text(template.replace("@VERSION@", html.escape(args.version)))
    (output / "release.json").write_text(json.dumps({
        "version": args.version, "firmware_sha256": checksum,
        "firmware_bytes": args.firmware.stat().st_size,
        "source_sha256": hashlib.sha256(args.source.read_bytes()).hexdigest(),
        "emulator_commit": "588db9e988ea818951dcf8fda8fdd11d5fcc77eb"}, indent=2) + "\n")
    (output / ".nojekyll").touch()
    shutil.copy2(ROOT / "LICENSE", output / "LICENSE")
    print(f"Static site: {output}; FM1 Dark {args.version}; SHA-256 {checksum}")


if __name__ == "__main__":
    main()
