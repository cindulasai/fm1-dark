# SPDX-License-Identifier: GPL-3.0-only
"""0.15 engine stress at 160 MHz on the native emulator: every drone engine, eight
layers up, Tone/Motion/Beat/Room raised, both pulse lanes on, notes played (the 0.14
VERIFICATION stress). Reads the firmware's debug block and active_engine from RAM."""
import argparse, concurrent.futures, json, os, re, struct, subprocess
from pathlib import Path

root = Path(__file__).resolve().parent.parent
emu = Path(os.environ.get('FM1_EMULATOR', '/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live'))
p = argparse.ArgumentParser()
p.add_argument('--firmware', default='build/amb.fwsc')
p.add_argument('--scenes', default='63')
p.add_argument('--variants', default='32-63')
p.add_argument('--strict', action='store_true')
p.add_argument('--chip', default='p25q80')
p.add_argument('--ms', type=int, default=60000)
p.add_argument('--jobs', type=int, default=4)
p.add_argument('--elf', default='build/amb.elf')
p.add_argument('--label', default='')
p.add_argument('--output', default='evidence/dark/engines-0.15/cpu')
a = p.parse_args()

def span(s):
    out = []
    for part in s.split(','):
        lo, _, hi = part.partition('-')
        out += list(range(int(lo), int(hi or lo) + 1))
    return out

nm = subprocess.check_output(['nm', str((root / a.elf).resolve())], text=True)
sym = {n: int(v, 16) - 0x1c00000 for v, n in re.findall(r'^([0-9a-fA-F]+) \w (\w+)$', nm, re.M)}
BASE = json.loads(os.environ.get('FM1_BASE', '{}'))  # a scene's own starting ALGORITHM
BASE = {int(k): v for k, v in BASE.items()}
fields = 'magic halves max_us nested in_audio late timer_irqs ui_frames last_us cpu_q8 boots stage crash_seen'.split()

def keys(scene, variant):
    # (1.0) PLAY at 6 s, not 4: under FM1_STRICT a press at 4 s is not taken, and the run measured a device at rest
    k = [f'3000:e6:+{scene}', '6000:PLAY', '6100:PLAY^', f'7000:e1:+{(variant - BASE.get(scene, 0)) % 64}',
         '8000:EDIT', '8100:EDIT^', '8500:e4:+100', '8700:e5:+100',            # the mixer: both pulse lanes up
         '9000:EDIT', '9100:EDIT^', '9500:EDIT', '9600:EDIT^', '10000:EDIT', '10100:EDIT^']   # to Drone layers
    t = 10500
    for i in range(8):                                                       # each layer: level, tone, motion
        k += [f'{t}:e3:+100', f'{t + 100}:e4:+60', f'{t + 200}:e5:+60', f'{t + 300}:e2:+1']
        t += 400
    k += [f'{t}:EDIT', f'{t + 100}:EDIT^', f'{t + 300}:e2:-8']               # space and beat
    t += 500
    for i in range(8):
        k += [f'{t}:e3:+60', f'{t + 100}:e4:+60', f'{t + 200}:e2:+1']
        t += 300
    k += [f'{t}:HOME', f'{t + 100}:HOME^']
    t += 1000
    while t < a.ms - 3000:                                                   # a phrase, over and over
        for note in ('C4', 'G4', 'C5', 'D#5'):
            k += [f'{t}:{note}@100', f'{t + 900}:{note}^']
            t += 1200
    return ','.join(k)

def run(task):
    scene, variant = task
    d = root / a.output / f"{a.label}{'strict' if a.strict else 'standard'}-{a.chip}" / f'{scene:02d}-{variant:02d}'
    d.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.pop('FM1_BENCH_NOKEYS', None)
    env.update(FM1_BENCH_KEYS=keys(scene, variant), FM1_DUMPRAM=str(d / 'ram.bin'), FM1_BENCH_JSON=str(d / 'bench.json'),
               FM1_BENCH_WAV=str(d / 'audio.raw'), FM1_LCD_TIMED='1')
    if a.strict: env['FM1_STRICT'] = '1'
    cmd = [str(emu), '--fwsc', str((root / a.firmware).resolve()), '--mhz', '160', '--midi', 'none',
           '--flash-chip', a.chip, '--bench', str(a.ms)]
    (d / 'command.txt').write_text('FM1_BENCH_KEYS=' + env['FM1_BENCH_KEYS'] + '\n' + ' '.join(cmd) + '\n')
    with (d / 'run.log').open('w') as log:
        subprocess.run(cmd, env=env, stdout=log, stderr=subprocess.STDOUT, check=True)
    ram = (d / 'ram.bin').read_bytes()
    dbg = dict(zip(fields, struct.unpack_from('<13I', ram, sym['en_dbg'])))
    engine = struct.unpack_from('<i', ram, sym['active_engine'])[0] if 'active_engine' in sym else -1
    playing = ram[sym['en_playing']]                                         # (1.0) the music was playing at the end
    import numpy as np
    x = np.fromfile(d / 'audio.raw', dtype='<i2').astype(float) / 32768
    res = dict(scene=scene, variant=variant, engine=engine, strict=a.strict, chip=a.chip, max_us=dbg['max_us'],
               late=dbg['late'], boots=dbg['boots'], playing=playing, crash=dbg['crash_seen'], rms=float(np.sqrt((x * x).mean())))
    (d / 'audio.raw').unlink()
    (d / 'ram.bin').unlink()
    print(json.dumps(res), flush=True)
    return res

tasks = [(s, v) for s in span(a.scenes) for v in span(a.variants)]
with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
    results = list(pool.map(run, tasks))
out = root / a.output / f"{a.label}{'strict' if a.strict else 'standard'}-{a.chip}-summary.json"
out.write_text(json.dumps(results, indent=1) + '\n')
bad = [r for r in results if (r['variant'] >= 32 and r['engine'] != r['variant'] - 32) or r['boots'] != 1 or r['crash'] or r['rms'] < 1e-4 or not r['playing']]
print(f"{len(results)} runs; max {max(r['max_us'] for r in results)} us; late {sum(r['late'] for r in results)}; wrong/failed {len(bad)}")
