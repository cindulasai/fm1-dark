# SPDX-License-Identifier: GPL-3.0-only
"""Does a scene keep evolving, or does it loop? Renders each scene for MINUTES and reads the notes it plays.

    python3 tools/repetition.py [--minutes 30] [--scenes 0,5,...] [--check] [--json OUT]

Per scene, over the melodic layers (Sequence, Lead, Sequence 2; the Drone holds notes by design):
  loop_s      the longest stretch whose notes AND timing come back exactly later (all three layers together,
              10 ms grid). A generator stuck in a cycle shows minutes here; an evolving one, seconds.
  fresh       share of 8-note phrases (pitch and rhythm, per layer) in the last third that never sounded in the
              first third: how far the material has travelled.
  pcs_drift   how far the pitch-class balance of the last third has moved from the first third (0 same, 1 disjoint).
--check fails if any scene loops for longer than LOOP_MAX seconds or is not fresh enough.
"""
import argparse, collections, json, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REND = os.environ.get("RENDER_DARK", os.path.join(ROOT, "build/host/render_dark"))
LOOP_MAX, FRESH_MIN = 60.0, 0.5
MELODIC = (1, 2, 3)


def render(scene, minutes, tmp):
    csv = os.path.join(tmp, f"{scene}.csv")
    subprocess.run([REND, str(scene), str(minutes * 60), "/dev/null", csv], check=True, capture_output=True)
    ev = []
    for line in open(csv).read().splitlines()[1:]:
        t, ch, note, vel, _ = line.split(",")
        ev.append((float(t), int(ch), int(note)))
    return ev


def longest_exact_repeat(ev):
    """Longest run of events (channel, note, gap to the previous event on a 10 ms grid) that recurs later, in seconds."""
    tok = []
    last = None
    for t, ch, n in ev:
        tok.append((ch, n, 0 if last is None else round((t - last) * 100)))
        last = t
    best, lo, hi = 0.0, 1, len(tok) // 2
    def found(k):                                     # any k-run seen twice (non-overlapping)? return its span
        seen = {}
        for i in range(len(tok) - k + 1):
            key = hash(tuple(tok[i:i + k]))
            j = seen.get(key)
            if j is None:
                seen[key] = i
            elif i - j >= k:
                return ev[j + k - 1][0] - ev[j][0]
        return None
    while lo <= hi:                                   # repeats are monotone in k: binary search the longest
        mid = (lo + hi) // 2
        span = found(mid)
        if span is not None:
            best, lo = max(best, span), mid + 1
        else:
            hi = mid - 1
    return best


def phrases(ev, ch):
    seq = [(t, n) for t, c, n in ev if c == ch]
    out = []
    for i in range(len(seq) - 8):
        w = seq[i:i + 8]
        out.append((w[0][0], tuple((n - w[0][1], round((w[k][0] - w[0][0]) * 20)) for k, (t, n) in enumerate(w))))
    return out


def analyse(scene, minutes, tmp):
    ev = [e for e in render(scene, minutes, tmp) if e[1] in MELODIC]
    total = minutes * 60
    if len(ev) < 50:
        return dict(scene=scene, notes=len(ev), loop_s=0.0, fresh=None, pcs_drift=None)
    loop = longest_exact_repeat(ev)
    first, last = set(), []
    for ch in MELODIC:
        for t, p in phrases(ev, ch):
            if t < total / 3:
                first.add((ch, p))
            elif t >= 2 * total / 3:
                last.append((ch, p))
    fresh = sum(1 for x in last if x not in first) / len(last) if last else None
    def pcs(lo, hi):
        c = collections.Counter(n % 12 for t, ch, n in ev if lo <= t < hi)
        s = sum(c.values()) or 1
        return [c[i] / s for i in range(12)]
    a, b = pcs(0, total / 3), pcs(2 * total / 3, total)
    drift = 0.5 * sum(abs(x - y) for x, y in zip(a, b))
    return dict(scene=scene, notes=len(ev), loop_s=round(loop, 1), fresh=None if fresh is None else round(fresh, 3),
                pcs_drift=round(drift, 3))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=int, default=30)
    ap.add_argument("--scenes")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--json")
    a = ap.parse_args()
    n = int(subprocess.run(["sh", "-c", f"grep -o 'EN_NPIECES [0-9]*' {ROOT}/firmware/src/dsp/amb.h | head -1"],
                           capture_output=True, text=True).stdout.split()[-1])
    scenes = [int(s) for s in a.scenes.split(",")] if a.scenes else list(range(n))
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(os.cpu_count()) as pool:
        res = list(pool.map(lambda s: analyse(s, a.minutes, tmp), scenes))
    bad = 0
    for r in res:
        flag = ""
        if r["notes"] >= 50 and (r["loop_s"] > LOOP_MAX or (r["fresh"] is not None and r["fresh"] < FRESH_MIN)):
            flag, bad = "  <-- loops", bad + 1
        print(f"{r['scene']:3d} notes {r['notes']:6d}  loop {r['loop_s']:7.1f} s  fresh {r['fresh']}  drift {r['pcs_drift']}{flag}")
    if a.json:
        json.dump(res, open(a.json, "w"), indent=1)
    print(f"repetition: {bad} of {len(res)} scenes loop ({a.minutes} min, loop > {LOOP_MAX:.0f} s or fresh < {FRESH_MIN})")
    return 1 if a.check and bad else 0


if __name__ == "__main__":
    sys.exit(main())
