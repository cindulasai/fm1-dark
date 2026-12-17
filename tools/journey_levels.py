# SPDX-License-Identifier: GPL-3.0-only
"""(1.1) The Journey's level arc per scene. Each scene's layers grow louder or softer by themselves as the Journey
moves them (more notes, brighter filters, nearer): +7 dB in one, -3 in another. Render every scene with the curve held
at -1, 0 and +1 (DARK_JOURNEY_FIX, no swell: DARK_JOURNEY_RAW), seconds 110-200 (past the Solar openings and the
Intros: hours of listening are spent there), at four voicings (power mean, as scene_levels.py) and
set DARK_JOURNEY_LEVEL so every scene follows one arc: EMERGE dB at the curve's -1, SUMMIT dB at +1, from where it
stands at 0 (the calibrated -16 LUFS).
Usage: journey_levels.py RENDER_BIN [--refine | --check]
  (default) open loop: the layers' own rise measured without the swell, the swell set to make it up.
  --refine  closed loop: the arc measured as heard (with the swell, through the master's limiter and soft clip, which
            give back part of any change in the loud scenes) and both entries corrected by what is still missing.
  --check   the arc as heard at -1 and +1, within TOLERANCE (the curve between is the same line).
The Solar scenes (33-56) are measured over seconds 200-500: their partials arrive and leave in waves, 30 s apart
loudness swings 10-17 dB, and 90 s windows measured the phase of a wave, not the level."""
import concurrent.futures, os, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from scene_levels import load, SR, _biquad_mag  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "firmware/src/dsp/dark_journey_levels.h"
SCENES, SECONDS, SKIP = 74, 200, 110   # (steady state: past every Solar opening (180 s) and Intro)
VARIANTS = ((0, 8, 16, 24), (35, 43, 51, 59))   # ALGORITHM 1-32's kind; the drone engines' (36, 44, 52, 60)
EMERGE, SUMMIT, TOLERANCE = -1.5, 2.0, 0.6
SOLAR, SOLAR_SKIP, SOLAR_SECONDS = range(32, 56), 200, 500
ONLY = [int(x) - 1 for x in os.environ["JL_SCENES"].split(",")] if os.environ.get("JL_SCENES") else range(SCENES)
#   (JL_SCENES=44,..: --refine and --check on these scenes only, numbered from 1; each scene's entries stand alone)
HELD = {(43, 1): 30}   # (scene 44, a drone engine: its Summit is held at the limiter. +5.4 -> +6.0 dB of swell
#   raised it 0.08 dB as heard: the rest was gain reduction (pumping). The swell held at +3.0 dB (about +0.9 dB heard);
#   --check asks it only for a clear rise, HELD_RISE dB)
HELD_RISE = 0.6
LIMIT = 60   # (0.1 dB: no swell beyond +-6 dB, whatever a scene measures)
SOLAR_STEP = 2.0   # (--refine: in the Solar scenes the limiter gives back about half of any change, measured as heard
                   #  (scene 41: 1.1 dB more cut, 0.4 dB quieter): a correction there is taken twice over)


def leq(x):
    """K-weighted mean power (dB), ungated. Not lufs(): its relative gate drops the quiet troughs of the Solar scenes'
    waves, so a cut there drops more troughs and reads louder (a cut of 6 dB measured +2): no closed loop converges on
    that. Leq moves with the gain, always, and counts the troughs one hears through a stage of minutes."""
    f = np.fft.rfftfreq(len(x), 1 / SR)
    k = _biquad_mag([1.53512485958697, -2.69169618940638, 1.19839281085285],
                    [1, -1.69065929318241, 0.73248077421585], f) * \
        _biquad_mag([1, -2, 1], [1, -1.99004745483398, 0.99007225036621], f)
    y = np.fft.irfft(np.fft.rfft(x, axis=0) * k[:, None], len(x), axis=0)
    return -0.691 + 10 * np.log10((y ** 2).sum(1).mean() + 1e-20)


def window(scene):
    return (SOLAR_SKIP, SOLAR_SECONDS) if scene in SOLAR else (SKIP, SECONDS)


def measure(binary, folder, task):
    scene, variant, curve, raw = task
    wav = Path(folder) / f"{scene}_{variant}_{curve}_{raw}.wav"
    env = dict(os.environ, DARK_JOURNEY_FIX=str(curve))
    env.pop("DARK_JOURNEY", None)                # (scene_levels holds the Journey; here it runs, the curve fixed)
    if raw:
        env["DARK_JOURNEY_RAW"] = "1"
    skip, seconds = window(scene)
    subprocess.run([binary, str(scene), str(seconds), str(wav), str(wav) + ".mid", str(variant)], check=True,
                   stdout=subprocess.DEVNULL, env=env)
    x = load(wav)[skip * SR:]
    wav.unlink()
    Path(str(wav) + ".mid").unlink()
    return scene, curve, leq(x)


def arc(binary, curves, raw):
    """{(scene, kind, curve): loudness, power mean over the kind's VARIANTS}"""
    power = {}
    with tempfile.TemporaryDirectory() as folder, concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        tasks = sorted(((s, v, c, raw) for s in ONLY for kind in VARIANTS for v in kind for c in curves),
                       key=lambda t: t[0] not in SOLAR)   # (the long renders first)
        for task, (scene, curve, loud) in zip(tasks, pool.map(lambda t: measure(binary, folder, t), tasks)):
            key = scene, int(task[1] >= 32), curve
            power[key] = power.get(key, 0.0) + 10 ** (loud / 10) / len(VARIANTS[key[1]])
    return {k: 10 * np.log10(v) for k, v in power.items()}


def write(table):
    rows = ",\n".join("    " + ", ".join(f"{{{{{a}, {b}}}, {{{c}, {d}}}}}" for (a, b), (c, d) in table[i:i + 4])
                      for i in range(0, SCENES, 4))
    HEADER.write_text(f"""/* SPDX-License-Identifier: GPL-3.0-only - generated by tools/journey_levels.py */
#ifndef FM1_DARK_JOURNEY_LEVELS_H
#define FM1_DARK_JOURNEY_LEVELS_H
/* (1.1) Each scene's master swell over the Journey, 0.1 dB, [kind][0] at Emergence (the curve -1), [kind][1] at the
 * Summit (+1), linear between; kind 0 with ALGORITHM 1-32, 1 with a drone engine (33-64). So every scene follows one
 * arc: {EMERGE:+.1f} dB in Emergence, {SUMMIT:+.1f} dB at the Summit, from its level at 0, as K-weighted energy (Leq, ungated; its layers' own rise
 * measured and made up, seconds {SKIP}-{SECONDS}, Solar {SOLAR_SKIP}-{SOLAR_SECONDS}: power mean over positions {VARIANTS[0]} and {VARIANTS[1]}, counted from 0) */
static const int8_t DARK_JOURNEY_LEVEL[EN_NPIECES][2][2] = {{
{rows}
}};
#endif
""")


def main():
    binary, check = sys.argv[1], "--check" in sys.argv
    if check or "--refine" in sys.argv:
        L = arc(binary, (-1, 0, 1), raw=False)
        worst, bad = 0.0, []
        for sc in ONLY:
            for k in (0, 1):
                for c, want in ((-1, EMERGE), (1, SUMMIT)):
                    got = L[sc, k, c] - L[sc, k, 0]
                    if c == 1 and (sc, k) in HELD:
                        if got < HELD_RISE:
                            bad.append(f"scene {sc + 1} engines at +1 (held): {got:+.2f} dB (want at least {HELD_RISE})")
                        else:
                            print(f"  held: scene {sc + 1} {'engines' if k else 'ALGORITHM 1-32'} Summit {got:+.2f} dB")
                        continue
                    worst = max(worst, abs(got - want))
                    if abs(got - want) > TOLERANCE:
                        bad.append(f"scene {sc + 1} {'engines' if k else 'ALGORITHM 1-32'} at {c:+}: {got:+.2f} dB "
                                   f"(want {want:+.1f})")
        print(f"journey arc as heard: worst {worst:.2f} dB off over {SCENES} scenes, both kinds, at -1 and +1; "
              f"{len(bad)} outside {TOLERANCE} dB")
        for x in bad:
            print("  FAIL", x)
        if check:
            return 1 if bad else 0
        table = [tuple(tuple(int(v) for v in re.findall(r"-?\d+", kind)) for kind in re.findall(r"\{(-?\d+, -?\d+)\}", row))
                 for row in re.findall(r"\{\{-?\d+, -?\d+\}, \{-?\d+, -?\d+\}\}", HEADER.read_text())]
        assert len(table) == SCENES, len(table)
        new = []
        for sc in range(SCENES):
            row = []
            if sc not in ONLY:
                new.append(table[sc])
                continue
            for k in (0, 1):
                ab = []
                for (c, want), e in zip(((-1, EMERGE), (1, SUMMIT)), table[sc][k]):
                    got = L[sc, k, c] - L[sc, k, 0]
                    if c == 1 and (sc, k) in HELD:
                        ab.append(HELD[sc, k])
                        continue
                    ab.append(max(-LIMIT, min(LIMIT, e + int(round(10 * (want - got) * (SOLAR_STEP if sc in SOLAR else 1.0))))))
                print(f"scene {sc + 1:2d} {'engines' if k else 'own    '}: as heard {L[sc, k, -1] - L[sc, k, 0]:+6.2f} / "
                      f"{L[sc, k, 1] - L[sc, k, 0]:+6.2f} dB -> swell {table[sc][k][0] / 10:+5.1f} / {table[sc][k][1] / 10:+5.1f}"
                      f" -> {ab[0] / 10:+5.1f} / {ab[1] / 10:+5.1f} dB")
                row.append(tuple(ab))
            new.append(tuple(row))
        write(new)
        return 0
    L = arc(binary, (-1, 0, 1), raw=True)
    table = []
    for s in range(SCENES):
        row = []
        for k in (0, 1):
            lo, hi = L[s, k, -1] - L[s, k, 0], L[s, k, 1] - L[s, k, 0]
            a, b = (max(-LIMIT, min(LIMIT, int(round(10 * (want - got))))) for want, got in ((EMERGE, lo), (SUMMIT, hi)))
            b = HELD.get((s, k), b)
            row.append((a, b))
            print(f"scene {s + 1:2d} {'engines' if k else 'own    '}: layers {lo:+6.2f} / {hi:+6.2f} dB -> swell "
                  f"{a / 10:+5.1f} / {b / 10:+5.1f} dB")
        table.append(tuple(row))
    write(table)
    return 0


if __name__ == "__main__":
    sys.exit(main())
