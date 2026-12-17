# SPDX-License-Identifier: GPL-3.0-only
"""FM1 Dark 0.15 engine survey: render all 64 ALGORITHM positions on four scenes,
measure them, and check the release gates (distinct, loudness, bass, alive).

usage: engine_survey.py RENDER_BIN NAMES_BIN [--trims] [--quick]
  --trims  print suggested per-engine trim factors to reach the loudness gate
Writes evidence/dark/engines-0.15/survey.json and engines-scene40.png."""
import json
import os
import subprocess
import sys
import tempfile
import wave
import zlib
import struct
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
os.environ.setdefault("DARK_JOURNEY", "0")   # (1.1) the Journey held: these pin the neutral sound (1.0's, bit for bit)

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "evidence/dark/engines-0.15"
SR = 44100
SCENES = [5, 40, 63, 70]
SECONDS, SKIP = 30, 6
BARK = [20, 100, 200, 300, 400, 510, 630, 770, 920, 1080, 1270, 1480, 1720, 2000, 2320,
        2700, 3150, 3700, 4400, 5300, 6400, 7700, 9500, 12000, 15500]
MOD = [.05, .1, .2, .5, 1, 2, 5, 10, 20]


def load(path):
    with wave.open(str(path)) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, 2)
    return x.astype(np.float64) / 32768.0


def render(binary, scene, variant, seconds, folder):
    wav, midi = Path(folder) / f"{scene}_{variant}.wav", Path(folder) / f"{scene}_{variant}.csv"
    # The drone alone (pings, lead, kick, hats and noise muted): every other layer is the
    # same for all 64 positions and would only blur the comparison.
    env = dict(os.environ, DARK_MUTE="62")
    subprocess.run([binary, str(scene), str(seconds), wav, midi, str(variant)], check=True,
                   stdout=subprocess.DEVNULL, env=env)
    return load(wav)


def a_weight(f):
    f2 = f * f
    ra = (12194.0 ** 2 * f2 * f2) / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194.0 ** 2))
    return ra / 0.7943  # 0 dB at 1 kHz


def _mel_bank(nfft, bands=26, lo=40.0, hi=11000.0):
    mel = lambda f: 2595 * np.log10(1 + f / 700)
    imel = lambda m: 700 * (10 ** (m / 2595) - 1)
    pts = imel(np.linspace(mel(lo), mel(hi), bands + 2))
    f = np.fft.rfftfreq(nfft, 1 / SR)
    bank = np.zeros((bands, len(f)))
    for b in range(bands):
        a, c, e = pts[b], pts[b + 1], pts[b + 2]
        bank[b] = np.clip(np.minimum((f - a) / (c - a), (e - f) / (e - c)), 0, None)
    return bank


MEL = _mel_bank(2048)
DCT = np.cos(np.pi / 26 * (np.arange(26) + .5)[None, :] * np.arange(1, 14)[:, None])


def timbre(mid):
    """Frame-level timbre statistics (46 ms frames, hop 23 ms): MFCC 1-13 mean and spread,
    spectral flux, per-frame flatness and centroid spread - the standard instrument-ID set."""
    n, hop = 2048, 1024
    frames = np.lib.stride_tricks.sliding_window_view(mid, n)[::hop] * np.hanning(n)
    spec = np.abs(np.fft.rfft(frames, axis=1)) ** 2 + 1e-14
    logmel = np.log(spec @ MEL.T + 1e-12)
    mfcc = logmel @ DCT.T
    mag = np.sqrt(spec)
    norm = mag / (mag.sum(1, keepdims=True) + 1e-12)
    flux = np.sqrt((np.diff(norm, axis=0) ** 2).sum(1))
    flat = np.exp(np.log(spec[:, 10:500]).mean(1)) / spec[:, 10:500].mean(1)
    f = np.fft.rfftfreq(n, 1 / SR)
    cen = np.log2((spec * f).sum(1) / spec.sum(1) + 1)
    return np.concatenate([mfcc.mean(0) / 4, mfcc.std(0) / 2, [np.log(flux.mean() + 1e-6), np.log(flux.std() + 1e-6),
                           4 * flat.mean(), 8 * flat.std(), 3 * cen.std()]])


def features(x):
    x = x[SKIP * SR:]
    mid, side = x.mean(1), (x[:, 0] - x[:, 1]) / 2
    n = 1 << int(np.log2(len(mid)))
    win = np.hanning(n)
    spec = np.abs(np.fft.rfft(mid[:n] * win)) ** 2
    sspec = np.abs(np.fft.rfft(side[:n] * win)) ** 2
    f = np.fft.rfftfreq(n, 1 / SR)
    total = spec.sum() + 1e-30
    bands = np.array([spec[(f >= a) & (f < b)].sum() for a, b in zip(BARK[:-1], BARK[1:])]) / total
    centroid = (spec * f).sum() / total
    nz = spec[(f > 30) & (f < 12000)] + 1e-30
    flatness = np.exp(np.log(nz).mean()) / nz.mean()
    # Modulation spectrum of the loudness envelope (10 ms frames).
    hop = SR // 100
    frames = mid[: len(mid) // hop * hop].reshape(-1, hop)
    env = np.log(np.sqrt((frames ** 2).mean(1)) + 1e-6)
    env -= np.polyval(np.polyfit(np.arange(len(env)), env, 1), np.arange(len(env)))
    me = np.abs(np.fft.rfft(env * np.hanning(len(env)))) ** 2
    mf = np.fft.rfftfreq(len(env), 1 / 100)
    mods = np.array([me[(mf >= a) & (mf < b)].sum() for a, b in zip(MOD[:-1], MOD[1:])]) / (me[mf > .03].sum() + 1e-30)
    aw = a_weight(np.maximum(f, 1.0))
    a_rms = np.sqrt((spec * aw ** 2).sum() / (win ** 2).sum() / n)
    low = f < 120
    bass_side = 10 * np.log10((sspec[low].sum() + 1e-30) / (spec[low].sum() + 1e-30))
    sub30 = 10 * np.log10((spec[f < 30].sum() + 1e-30) / total)
    width = 10 * np.log10((sspec.sum() + 1e-30) / total)
    vec = np.concatenate([timbre(mid), 10 * np.log10(mods + 1e-9) / 6, [width / 6]])
    return {"vec": vec, "a_db": 20 * np.log10(a_rms + 1e-12), "centroid": centroid,
            "flatness": flatness, "bass_side_db": bass_side, "sub30_db": sub30, "width_db": width}


def alive(x):
    """No exact repetition at lags > 1 s; cents-scale drift of the strongest low partial."""
    mid = x[SKIP * SR:].mean(1)
    mid = mid - mid.mean()
    n = 1 << int(np.ceil(np.log2(2 * len(mid))))
    spec = np.fft.rfft(mid, n)
    ac = np.fft.irfft(spec * np.conj(spec), n)[: len(mid)]
    ac /= ac[0] + 1e-30
    # Normalise by overlap so long lags are judged fairly.
    overlap = (len(mid) - np.arange(len(mid))) / len(mid)
    acn = ac / np.maximum(overlap, .25)
    lagged = acn[SR: int(len(mid) * .75)]
    peak = float(lagged.max())
    # Track the strongest partial under 600 Hz in 2 s windows (parabolic interpolation).
    w = 2 * SR
    hz = []
    for k in range(0, len(mid) - w, w):
        seg = mid[k: k + w] * np.hanning(w)
        s = np.abs(np.fft.rfft(seg, 8 * w))
        fr = np.fft.rfftfreq(8 * w, 1 / SR)
        band = (fr > 30) & (fr < 600)
        i = int(np.argmax(s * band))
        a, b, c = np.log(s[i - 1: i + 2] + 1e-30)
        p = .5 * (a - c) / (a - 2 * b + c) if (a - 2 * b + c) else 0.0
        hz.append((i + p) * SR / (8 * w))
    hz = np.array(hz)
    # Drift within each partial the tracker landed on (0.15.1): an undertone engine's loudest
    # low partial hops between members of its series; each is measured against its own median.
    cents = []
    for f in hz:
        same = hz[np.abs(1200 * np.log2(hz / f)) < 50]
        if len(same) > 3:
            cents.append(1200 * np.log2(f / np.median(same)))
    drift = float(np.std(cents)) if len(cents) > 3 else 0.0
    return {"repeat_peak": peak, "drift_cents": drift}


def png(path, rows):
    """Greyscale PNG from a 2-D uint8 array."""
    h, w = rows.shape
    raw = b"".join(b"\x00" + rows[i].tobytes() for i in range(h))
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 0, 0, 0, 0)) +
                     chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def spectrogram(x, w=160, h=96):
    mid = x.mean(1)
    hop = len(mid) // w
    fr = np.fft.rfftfreq(4096, 1 / SR)
    edges = np.geomspace(25, 12000, h + 1)
    img = np.zeros((h, w))
    for k in range(w):
        seg = mid[k * hop: k * hop + 4096]
        if len(seg) < 4096:
            break
        s = np.abs(np.fft.rfft(seg * np.hanning(4096))) ** 2
        img[:, k] = [s[(fr >= a) & (fr < b)].sum() + 1e-12 for a, b in zip(edges[:-1], edges[1:])]
    db = 10 * np.log10(img)
    db = np.clip((db - (db.max() - 70)) / 70, 0, 1)
    return (255 * db[::-1]).astype(np.uint8)


def main():
    binary, names_bin = sys.argv[1], sys.argv[2]
    quick = "--quick" in sys.argv
    scenes = SCENES[:2] if quick else SCENES
    names = {s: subprocess.run([names_bin, str(s)], capture_output=True, text=True, check=True).stdout.split("\n")[:64]
             for s in scenes}
    feats = {}
    with tempfile.TemporaryDirectory() as t, ThreadPoolExecutor(8) as pool:
        jobs = {(s, v): pool.submit(render, binary, s, v, SECONDS, t) for s in scenes for v in range(64)}
        alive_jobs = {v: pool.submit(render, binary, 40, v, 60, t + "/") for v in range(32, 64)} if not quick else {}
        sheet = []
        halves = {}
        for (s, v), job in jobs.items():
            x = job.result()
            feats[(s, v)] = features(x)
            mid = SKIP * SR + (len(x) - SKIP * SR) // 2
            halves[(s, v, 0)] = features(np.vstack([x[:SKIP * SR], x[SKIP * SR:mid]]))["vec"]
            halves[(s, v, 1)] = features(np.vstack([x[:SKIP * SR], x[mid:]]))["vec"]
            if s == 40 and v >= 32:
                sheet.append((v, spectrogram(x)))
        lives = {v: alive(job.result()) for v, job in alive_jobs.items()}
    # Standardise every feature over all renders, then distance = mean over scenes.
    allv = np.array([f["vec"] for f in feats.values()])
    mu, sd = allv.mean(0), allv.std(0) + 1e-9
    z = {k: (f["vec"] - mu) / sd for k, f in feats.items()}

    def dist(a, b):
        return float(np.mean([np.linalg.norm(z[(s, a)] - z[(s, b)]) for s in scenes]))

    # Identifiability: the second half of each engine's render is nearer its own first half
    # than any other position's first half, on every scene (z-scored with the same stats).
    hz = {k: (v - mu) / sd for k, v in halves.items()}
    confused = []
    for s in scenes:
        for v in range(32, 64):
            d_self = np.linalg.norm(hz[(s, v, 1)] - hz[(s, v, 0)])
            rival = min(((np.linalg.norm(hz[(s, v, 1)] - hz[(s, u, 0)]), u) for u in range(64) if u != v))
            if rival[0] <= d_self:
                confused.append([s, v, rival[1], round(float(d_self), 2), round(float(rival[0]), 2)])
    selfd = {v: float(np.mean([np.linalg.norm(hz[(s, v, 1)] - hz[(s, v, 0)]) for s in scenes])) for v in range(64)}
    # Discriminability d' = distance / mean within-render change of the two (whole renders).
    def dprime(a, b):
        return dist(a, b) / (.5 * (selfd[a] + selfd[b]) + 1e-9)
    dp = sorted(((dprime(a, b), a, b) for a in range(32, 64) for b in range(64) if b < a or b >= 32 and b != a and b > a))
    ember = [(names[s].index("Ember"), names[s].index("Ember Low")) for s in scenes]
    ref = float(np.mean([np.linalg.norm(z[(s, a)] - z[(s, b)]) for s, (a, b) in zip(scenes, ember)]))
    eng = list(range(32, 64))
    pair = min(((dist(a, b), a, b) for a in eng for b in eng if a < b))
    nearest = {v: min(((dist(v, u), u) for u in range(64) if u != v)) for v in eng}
    orig_nn = sorted(min(dist(v, u) for u in range(32) if u != v) for v in range(32))
    cross = min(((dist(a, b), a, b) for a in eng for b in range(32)))
    # Loudness: each engine vs the median of positions 1-32 on the same scene.
    offs = {v: float(np.mean([feats[(s, v)]["a_db"] - np.median([feats[(s, u)]["a_db"] for u in range(32)])
                              for s in scenes])) for v in eng}
    # ...and per scene, the engines' median vs the voicings' median (the scene table's job).
    scene_off = {s: float(np.median([feats[(s, v)]["a_db"] for v in eng]) - np.median([feats[(s, u)]["a_db"] for u in range(32)]))
                 for s in scenes}
    bass = {v: max(feats[(s, v)]["bass_side_db"] for s in scenes) for v in eng}
    sub = {v: max(feats[(s, v)]["sub30_db"] for s in scenes) for v in eng}
    orig_bass = max(feats[(s, v)]["bass_side_db"] for s in scenes for v in range(32))
    gates = {
        # Plan gate (1.5 x Ember-vs-Ember-Low) is recorded but not enforced: measured, that
        # reference exceeds the originals' own nearest-neighbour median (see ledger ruling).
        "distinct": {"ref_ember_vs_low": ref, "min_engine_pair": pair, "min_engine_vs_original": cross,
                     "confused": confused,
                     "self_distance": selfd,
                     "nearest": {v: [round(d, 2), u] for v, (d, u) in nearest.items()},
                     "originals_nearest_sorted": [round(d, 2) for d in orig_nn],
                     "dprime_lowest": [[round(d, 2), a, b] for d, a, b in dp[:12]],
                     "pass": dp[0][0] >= 1.0},
        "loudness": {"offsets_db": offs, "scene_median_offsets_db": scene_off,
                     # (1.0) each engine within 4 dB on these four scenes: an engine's level moves with the scene's
                     # register by a few dB, and its own level is now set across twelve scenes by DARK_VARIANT_LEVEL_DB
                     # (variant_levels.py --check: within 0.5 dB rms, 2 dB worst); each scene's median stays 1.5 dB
                     "pass": all(abs(o) <= 4.0 for o in offs.values()) and all(abs(o) <= 1.5 for o in scene_off.values())},
        # Stereo bass is gated on the engine bus itself (dark_engines_test: side/mid < -30 dB
        # under 120 Hz); whole renders include the scene's reverb and companions (originals
        # measure ~0 dB), so here the gate is: no engine adds subsonic energy the scene lacks.
        "bass": {"side_mid_below_120_db": bass, "originals_worst_db": orig_bass, "sub30_db": sub,
                 "pass": all(sub[v] < max(-20.0, max(feats[(s, u)]["sub30_db"] for s in scenes for u in range(32)))
                             for v in eng)},
    }
    if lives:
        gates["alive"] = {"per_engine": lives,
                          "pass": all(l["repeat_peak"] < .995 and l["drift_cents"] > .3 for l in lives.values())}
    name0 = names[scenes[0]]
    report = {"scenes": scenes, "seconds": SECONDS, "names": {v: name0[v] for v in range(64)},
              "gates": gates,
              "features": {f"{s}:{v}": {k: (float(x) if k != "vec" else None) for k, x in f.items() if k != "vec"}
                           for (s, v), f in feats.items()}}
    OUT.mkdir(parents=True, exist_ok=True)
    if not quick:
        (OUT / "survey.json").write_text(json.dumps(report, indent=1, sort_keys=True) + "\n")
        sheet.sort()
        tiles = [img for _, img in sheet]
        grid = np.vstack([np.hstack(tiles[r * 8:(r + 1) * 8]) for r in range(4)])
        png(OUT / "engines-scene40.png", grid)
    for g, v in gates.items():
        print(f"{g:9s} {'PASS' if v['pass'] else 'FAIL'}")
    print("distinct d' lowest: " + ", ".join(f"{name0[a]}/{name0[b] if b >= 32 else '#' + str(b + 1)} {d:.2f}" for d, a, b in dp[:8]))
    print(f"distinct: confused {len(confused)} {confused[:6]}; engines' nearest min {min(d for d, _ in nearest.values()):.2f} "
          f"vs originals' median {np.median(orig_nn):.2f}")
    print(f"          ref {ref:.2f}; closest engines {name0[pair[1]]} / {name0[pair[2]]} {pair[0]:.2f}; "
          f"closest to an original {name0[cross[1]]} / {name0[cross[2]]} {cross[0]:.2f}")
    worst = sorted(offs.items(), key=lambda kv: -abs(kv[1]))[:6]
    print("loudness worst: " + ", ".join(f"{name0[v]} {o:+.1f}" for v, o in worst))
    print("loudness per scene (engine median vs voicings): " + ", ".join(f"{s} {o:+.2f}" for s, o in gates["loudness"]["scene_median_offsets_db"].items()))
    print(f"bass worst side/mid {max(bass.values()):.1f} dB (originals {orig_bass:.1f}); sub30 worst {max(sub.values()):.1f} dB")
    if lives:
        lw = min(lives.items(), key=lambda kv: kv[1]["drift_cents"])
        rp = max(lives.items(), key=lambda kv: kv[1]["repeat_peak"])
        print(f"alive: least drift {name0[lw[0]]} {lw[1]['drift_cents']:.2f} c; most repetitive {name0[rp[0]]} {rp[1]['repeat_peak']:.3f}")
    if "--trims" in sys.argv:
        print("trims: " + ", ".join(f"{v - 32}:{10 ** (-o / 20):.3f}" for v, o in offs.items()))
    sys.exit(0 if all(v["pass"] for v in gates.values()) else 1)


if __name__ == "__main__":
    main()
