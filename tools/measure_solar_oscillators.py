# SPDX-License-Identifier: GPL-3.0-only
import argparse
import json
import subprocess
from pathlib import Path

import numpy as np

FS = 44100
N = 65536
parser = argparse.ArgumentParser(description="Measure BLEP oscillators from a host study executable")
parser.add_argument("executable", type=Path)
EXE = parser.parse_args().executable.resolve()
TINY = 1e-300


def run(*args):
    return subprocess.check_output([str(EXE), *map(str, args)])


def db(power, reference):
    return float(10 * np.log10(max(power, TINY) / max(reference, TINY)))


def ideal(kind, harmonics, width):
    phase = np.exp(2j * np.pi * harmonics * (0.5 / N))
    if kind == 2:
        return np.where(harmonics == 1, -0.5j, 0) * phase
    coeff = 1j / (np.pi * harmonics)
    if kind == 1:
        coeff *= 1 - np.exp(2j * np.pi * harmonics * np.float32(width))
    return coeff * phase


def spectrum(values, harmonic_bins, ideal_coeff):
    coeff = np.fft.rfft(values) / N
    weights = np.full(len(coeff), 2.0)
    weights[0] = weights[-1] = 1
    power = weights * abs(coeff) ** 2
    mask = np.ones(len(power), dtype=bool)
    mask[0] = False
    mask[harmonic_bins] = False
    harmonic_power = np.sum(power[harmonic_bins])
    result = dict(dc=float(coeff[0].real), peak=float(np.max(abs(values))),
                  rms=float(np.sqrt(np.sum(power[1:]))),
                  alias_db=db(np.sum(power[mask]), harmonic_power),
                  alias_lt3k_db=db(np.sum(power[mask & (np.arange(len(mask)) * FS < 3000 * N)]), harmonic_power))
    if ideal_coeff is not None:
        ref_power = 2 * np.sum(abs(ideal_coeff) ** 2)
        result['harmonic_error_db'] = db(2 * np.sum(abs(coeff[harmonic_bins] - ideal_coeff) ** 2), ref_power)
        result['fundamental_db'] = db(abs(coeff[harmonic_bins[0]]) ** 2, abs(ideal_coeff[0]) ** 2)
        top = harmonic_bins >= N // 4
        if np.sum(abs(ideal_coeff[top]) ** 2) > 1e-12:
            result['top_octave_db'] = db(np.sum(abs(coeff[harmonic_bins[top]]) ** 2),
                                         np.sum(abs(ideal_coeff[top]) ** 2))
    return result


def static_case(bin_number, kind, width, cutoff):
    data = np.frombuffer(run('periodic', kind, bin_number, width, cutoff), dtype='<f4').reshape(N, 4)
    harmonic = np.arange(1, (N // 2 - 1) // bin_number + 1)
    bins = harmonic * bin_number
    if kind == 2:
        harmonic, bins = harmonic[:1], bins[:1]
    reference = ideal(kind, harmonic, width)
    return dict(hz=bin_number * FS / N, kind=['saw', 'pulse', 'sine'][kind], width=width,
                cutoff=cutoff, ideal_rms=float(np.sqrt(2 * np.sum(abs(reference) ** 2))),
                blep=spectrum(data[:, 0], bins, reference), naive=spectrum(data[:, 1], bins, reference),
                blep_lp=spectrum(data[:, 2], bins, None), naive_lp=spectrum(data[:, 3], bins, None))


def glide_case(kind, f0, f1, w0, w1):
    data = np.frombuffer(run('glide', kind, f0, f1, w0, w1), dtype='<f4').reshape(FS, 5).astype(float)
    assert np.all(np.isfinite(data))
    phase, dt, _, continuous, reset = data.T
    ref = np.concatenate((phase[:1], phase[0] + np.cumsum(dt[:-1])))
    delta = (phase - ref + 0.5) % 1 - 0.5
    start = 8820
    return dict(kind=['saw', 'pulse'][kind], hz=[f0, f1], widths=[w0, w1],
                max_error_turns=float(np.max(np.abs(delta))), phase_at_start=float(phase[start]),
                continuous_first_step=float(abs(continuous[start] - continuous[start - 1])),
                reset_first_step=float(abs(reset[start] - reset[start - 1])),
                peak=float(np.max(abs(continuous))))


def beat_case(fundamental, beat):
    actual = list(map(float, run('beat', fundamental, beat).split()))
    return dict(hz=fundamental, desired_beat=beat, actual_hz=actual[0], actual_beat=actual[1] - actual[0])


def sweep(lo, hi):
    cases = []
    for midi in range(lo, hi + 1, 2):
        hz = 440 * 2 ** ((midi - 69) / 12)
        bin_number = 2 * round((hz * N / FS - 1) / 2) + 1
        cases.extend(static_case(bin_number, kind, width, 1800) for kind, width in
                     [(0, 0), *[(1, w) for w in [0.18, 0.30, 0.42, 0.50]]])
    worst = {}
    for signal, metric in [('blep', 'alias_db'), ('blep', 'alias_lt3k_db'), ('blep_lp', 'alias_db')]:
        case = max(cases, key=lambda x: x[signal][metric])
        worst[f'{signal}_{metric}'] = {k: case[k] for k in ['hz', 'kind', 'width']}
        worst[f'{signal}_{metric}']['db'] = case[signal][metric]
    return dict(midi_range=[lo, hi], count=len(cases), worst=worst,
                minimum_reduction_db=min(c['naive']['alias_db'] - c['blep']['alias_db'] for c in cases),
                max_abs_dc=max(abs(c['blep']['dc']) for c in cases))


result = dict(
    static=[static_case(k, kind, width, 1800) for k in [69, 97, 219, 549, 1309, 1963]
            for kind, width in [(0, 0), *[(1, w) for w in [0.05, 0.10, 0.18, 0.30, 0.42, 0.50, 0.75, 0.90]], (2, 0)]],
    cutoff_check=[static_case(k, kind, width, cutoff) for k in [549, 1963]
                  for kind, width in [(0, 0), (1, 0.18)] for cutoff in [700, 4500]],
    sweep=[sweep(30, 66), sweep(68, 88)],
    glide=[glide_case(0, 46.2493, 370, 0, 0), glide_case(1, 147, 370, 0.18, 0.42)],
    beat=[beat_case(*args) for args in [(46.2493, 0.07), (147, 0.16), (370, 0.64)]],
)
assert all(abs(c['blep']['dc']) < 1e-6 for c in result['static'])
assert all(c['blep']['alias_db'] < -110 for c in result['static'] if c['kind'] == 'sine')
assert all(c['minimum_reduction_db'] > 12 for c in result['sweep'])
print(json.dumps(result, indent=2, allow_nan=False))
