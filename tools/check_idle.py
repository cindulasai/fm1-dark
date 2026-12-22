#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""(1.1.1) The firmware sleeps between interrupts: the browser and desktop emulators skip the time it sleeps, so
what they cost is the work it does, not the clock. Runs the package playing on the native emulator (160 MHz) and
fails if less than --min percent of the time was skipped as idle (1.1.0, which never slept: 2%; 1.1.1: 30-54%).

    python3 tools/check_idle.py --firmware build/fm1-dark-X.fwsc [--scenes 0,24,58] [--min 25]"""
import argparse, os, re, subprocess, sys, tempfile
from pathlib import Path

emu = os.environ.get('FM1_EMULATOR', '/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live')
p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
p.add_argument('--firmware', required=True)
p.add_argument('--scenes', default='0,24,58')   # (the heaviest scene of 1.1.1, a heavy one, the lightest)
p.add_argument('--min', type=float, default=25.0)
a = p.parse_args()
failed = 0
for scene in a.scenes.split(','):
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, FM1_BENCH_KEYS=f'3000:e6:+{scene},6000:PLAY,6100:PLAY^')
        out = subprocess.run([emu, '--fwsc', str(Path(a.firmware).resolve()), '--mhz', '160', '--midi', 'none',
                              '--bench', '30000'], cwd=d, env=env, capture_output=True, text=True, check=True).stdout
    m = re.search(r'(\d+)% of cycles skipped as idle', out)
    idle = float(m[1]) if m else 0.0
    ok = idle >= a.min
    failed += not ok
    print(f"{'ok  ' if ok else 'FAIL'}  scene {int(scene) + 1}: {idle:.0f}% of the time asleep (at least {a.min:.0f}%)")
sys.exit(1 if failed else 0)
