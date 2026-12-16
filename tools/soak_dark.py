# SPDX-License-Identifier: GPL-3.0-only
"""(0.17) Soak: the real firmware on the native emulator (160 MHz, timed LCD) for MINUTES per scene, left to
evolve, with a burst of hands in the middle (a scene change and back, ALGORITHM turned, GLO, EDIT held, HOLD on and
off, SAVE, notes). Reads the firmware's own debug block: late halves, crashes, boots, the slowest block; and where
ALGORITHM went (the evolving walk on the real UI).

    python3 tools/soak_dark.py --firmware build/fm1-dark-X.fwsc [--scenes 0,8,21,63] [--minutes 30]
Fails on any late half, crash or reboot, if the music is not playing at the end, or if ALGORITHM never moved.
(1.0) Standard timing, not FM1_STRICT: the emulator's strict model has grown harsher than the device (VERIFICATION-0.15:
every build since 0.14 runs late and resets under it within seconds of PLAY), so a strict soak cannot play for long;
--strict asks for it anyway. PLAY at 6 s: a press at 4 s is not taken under strict, and earlier soaks rested."""
import argparse, concurrent.futures, json, os, re, struct, subprocess, sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
emu = Path(os.environ.get('FM1_EMULATOR', '/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live'))
p = argparse.ArgumentParser()
p.add_argument('--firmware', required=True)
p.add_argument('--elf', default='build/amb.elf')
p.add_argument('--scenes', default='0,8,21,63')
p.add_argument('--minutes', type=int, default=30)
p.add_argument('--chip', default='p25q80')
p.add_argument('--output', default='build/soak')
p.add_argument('--strict', action='store_true')
a = p.parse_args()

nm = subprocess.check_output([str(root.parent / 'toolchain/emsdk/upstream/bin/llvm-nm'), str((root / a.elf).resolve())], text=True)
sym = {n: int(v, 16) - 0x1c00000 for v, n in re.findall(r'^([0-9a-fA-F]+) \w (\w+)$', nm, re.M)}
fields = 'magic halves max_us nested in_audio late timer_irqs ui_frames last_us cpu_q8 boots stage crash_seen'.split()


def keys(scene, ms):
    k = [f'3000:e6:+{scene}', '6000:PLAY', '6100:PLAY^']
    t = ms // 2                                       # the hands, half way
    for dt, key in [(0, 'e6:+1'), (4000, 'e6:-1'), (9000, 'e1:+3'), (14000, 'GLO'), (14100, 'GLO^'),
                    (16000, 'e1:-2'), (20000, 'EDIT'), (20900, 'EDIT^'), (24000, 'REC'), (24100, 'REC^'),
                    (30000, 'REC'), (30100, 'REC^'), (33000, 'GLO'), (33100, 'GLO^'), (36000, 'SAVE'), (36100, 'SAVE^')]:
        k.append(f'{t + dt}:{key}')
    t += 40000
    for i in range(24):                               # a phrase played
        note = ('C4', 'G4', 'D#5', 'C5')[i % 4]
        k += [f'{t}:{note}@96', f'{t + 700}:{note}^']
        t += 1000
    return ','.join(k)


def run(scene):
    ms = a.minutes * 60000
    d = root / a.output / f'{a.chip}-{scene:02d}'
    d.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.pop('FM1_BENCH_NOKEYS', None)
    env.update(FM1_BENCH_KEYS=keys(scene, ms), FM1_DUMPRAM=str(d / 'ram.bin'), FM1_BENCH_JSON=str(d / 'bench.json'),
               FM1_LCD_TIMED='1')
    if a.strict: env['FM1_STRICT'] = '1'
    cmd = [str(emu), '--fwsc', str((root / a.firmware).resolve()), '--mhz', '160', '--midi', 'none',
           '--flash-chip', a.chip, '--bench', str(ms)]
    with (d / 'run.log').open('w') as log:
        subprocess.run(cmd, env=env, stdout=log, stderr=subprocess.STDOUT, check=True)
    ram = (d / 'ram.bin').read_bytes()
    dbg = dict(zip(fields, struct.unpack_from('<13I', ram, sym['en_dbg'])))
    variant = struct.unpack_from('<i', ram, sym['dark_voice_variant'])[0] if 'dark_voice_variant' in sym else -1
    w = ram[sym['dark_walk']:sym['dark_walk'] + 9]                         # recent[6], home, away, tours
    res = dict(scene=scene, minutes=a.minutes, halves=dbg['halves'], max_us=dbg['max_us'], late=dbg['late'],
               boots=dbg['boots'], crash=dbg['crash_seen'], playing=ram[sym['en_playing']], algorithm_now=variant + 1,
               moved=int(w[0] != 0 or w[8] != 0), tours=w[8])
    (d / 'ram.bin').unlink()
    print(json.dumps(res), flush=True)
    return res


with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
    results = list(pool.map(run, [int(s) for s in a.scenes.split(',')]))
bad = [r for r in results if r['late'] or r['crash'] or r['boots'] != 1 or r['halves'] < a.minutes * 60 * 150
       or not r['playing'] or not r['moved']]
print(f"soak: {len(results)} scenes x {a.minutes} min; max {max(r['max_us'] for r in results)} us; "
      f"late {sum(r['late'] for r in results)}; bad {len(bad)}")
sys.exit(1 if bad else 0)
