# SPDX-License-Identifier: GPL-3.0-only
"""Render repeatable macro endpoints and record descriptive audio/MIDI evidence.
Run with .venv/bin/python tools/check_dark_controls.py [--skip-render].
Build build/host/render_dark_controls from current real amb.c before running.
"""
import argparse
import csv
import json
import hashlib
import subprocess
import wave
from pathlib import Path
import numpy as np
import os
os.environ.setdefault("DARK_JOURNEY", "0")   # (1.1) the Journey held: these pin the neutral sound (1.0's, bit for bit)

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "dist/listening-v0.6/controls"
REPORT = ROOT / "evidence/dark/expanded/control-analysis.json"
CONTROLS = {"activity":133,"grit":134,"distance":135,"drift":136}

def load(path):
    with wave.open(str(path)) as wav:
        assert wav.getnchannels()==2 and wav.getsampwidth()==2
        rate=wav.getframerate()
        x=np.frombuffer(wav.readframes(wav.getnframes()),dtype="<i2").astype(np.float64).reshape(-1,2)/32768
    return rate,x

def metrics(x,rate):
    # Exclude initial parameter ramps; retain the same exact interval for each A/B.
    x=x[rate*5:]
    mono=x.mean(axis=1)
    size,hop=4096,2048
    windows=np.lib.stride_tricks.sliding_window_view(mono,size)[::hop]
    spectrum=np.abs(np.fft.rfft(windows*np.hanning(size),axis=1))
    frequencies=np.fft.rfftfreq(size,1/rate)
    totals=spectrum.sum(axis=1)
    normalized=spectrum/(totals[:,None]+1e-20)
    flux=np.sqrt(np.sum(np.diff(normalized,axis=0)**2,axis=1))
    side=(x[:,0]-x[:,1])*.5
    return {
        "rms_dbfs":float(20*np.log10(max(np.sqrt(np.mean(x*x)),1e-12))),
        "peak":float(np.max(np.abs(x))),
        "dc":float(np.mean(x)),
        "stereo_correlation":float(np.corrcoef(x.T)[0,1]),
        "side_to_mid_energy":float(np.mean(side*side)/(np.mean(mono*mono)+1e-20)),
        "spectral_centroid_hz":float(np.mean((spectrum*frequencies).sum(axis=1)/(totals+1e-20))),
        "normalized_spectral_flux_mean":float(flux.mean()),
        "normalized_spectral_flux_p90":float(np.percentile(flux,90)),
    }

def events(path):
    with path.open() as f: rows=list(csv.DictReader(f))
    channels={str(channel):sum(int(row["channel"])==channel for row in rows) for channel in range(16)}
    return {"note_on_count":len(rows),"zero_based_channel_counts":channels,
            "sequencer_note_on_count_channels_1_3":sum(int(row["channel"]) in (1,3) for row in rows)}

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--skip-render",action="store_true")
    args=parser.parse_args()
    OUTPUT.mkdir(parents=True,exist_ok=True);REPORT.parent.mkdir(parents=True,exist_ok=True)
    report={"scene":0,"variant":0,"seconds":45,"sample_rate":44100,
            "analysis_seconds":[5,45],"renderer":"tools/render_dark.c + firmware/src/dsp/amb.c",
            "renderer_sha256":hashlib.sha256((ROOT/"build/host/render_dark_controls").read_bytes()).hexdigest(),
            "source_sha256":{str(path):hashlib.sha256((ROOT/path).read_bytes()).hexdigest() for path in (
                "tools/render_dark.c","firmware/src/dsp/amb.c","firmware/src/dsp/dark_texture.h","firmware/src/dsp/dark_drive.h")},
            "limitations":["These measurements establish signal/sequence changes, not perceived musical improvement.",
            "Distance renders contain continuous excitation, so stereo/centroid differences do not establish reverb decay time.",
            "Normalized spectral flux includes musical-event changes and is descriptive, not an isolated modulation-speed measurement.",
            "Grit's isolated quiet-sine harmonic and level verification is tests/host/dark_drive_test.c."],"controls":{}}
    for name,control in CONTROLS.items():
        rendered={};audio={}
        for value in (0,100):
            stem=OUTPUT/f"{name}-{value:03d}"
            wav=stem.with_suffix(".wav");midi=stem.with_suffix(".csv")
            if not args.skip_render:
                subprocess.run([str(ROOT/"build/host/render_dark_controls"),"0","45",str(wav),str(midi),"0",str(control),str(value)],check=True)
            rate,x=load(wav);assert rate==44100 and len(x)==rate*45
            audio[value]=x
            rendered[str(value)]={"wav":str(wav.relative_to(ROOT)),"midi":str(midi.relative_to(ROOT)),
                                  "audio":metrics(x,rate),"events":events(midi)}
        a,b=audio[0][rate*5:],audio[100][rate*5:]
        difference=np.sqrt(np.mean((a-b)**2))
        rendered["comparison"]={"rms_dbfs_delta":rendered["100"]["audio"]["rms_dbfs"]-rendered["0"]["audio"]["rms_dbfs"],
                                "rms_difference":float(difference),
                                "difference_to_endpoint_0_rms":float(difference/(np.sqrt(np.mean(a*a))+1e-20)),
                                "waveform_correlation":float(np.corrcoef(a.ravel(),b.ravel())[0,1])}
        assert difference>1e-6,(name,"endpoint waveforms unexpectedly indistinguishable")
        if name=="activity":
            low=rendered["0"]["events"]["sequencer_note_on_count_channels_1_3"]
            high=rendered["100"]["events"]["sequencer_note_on_count_channels_1_3"]
            assert high>low,(low,high)
        report["controls"][name]=rendered
        print(name,json.dumps(rendered["comparison"]),flush=True)
    REPORT.write_text(json.dumps(report,indent=2)+"\n")
    print(REPORT)

if __name__=="__main__": main()
