#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Actual-package 160 MHz regression; requires Joakim's local native emulator."""
import argparse,concurrent.futures,hashlib,json,os,re,struct,subprocess
from pathlib import Path
import numpy as np
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--firmware',default='build/aisling-0.6.fwsc');p.add_argument('--mode',choices=['anchors','engines','integration'],default='anchors');p.add_argument('--jobs',type=int,default=2);a=p.parse_args()
root=Path(__file__).resolve().parent.parent
emu=Path('/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live')
firmware=(root/a.firmware).resolve()
firmware_hash=hashlib.sha256(firmware.read_bytes()).hexdigest()
m=re.search(r'<en_dbg : ([0-9a-f]+)',(root/'build/amb.dis').read_text());assert m
address=int(m[1],16)-0x1c00000
fields='magic halves max_us nested in_audio late timer_irqs ui_frames last_us cpu_q8 boots stage crash_seen'.split()
out=root/'evidence/dark/expanded'/a.mode;out.mkdir(parents=True,exist_ok=True)
def run(task):
    scene,variant,ms=task;d=out/f'{scene:02d}-{variant:02d}';d.mkdir(parents=True,exist_ok=True)
    keys=f'3000:e6:+{scene},4000:PLAY,4100:PLAY^,8000:e1:+{variant},12000:C4@100,12500:C4^,20000:e0:+20,25000:e3:+100,30000:e5:+100,35000:e2:+100,40000:e4:+100'
    if ms>45000:keys+=',60000:REC,60100:REC^,90000:REC,90100:REC^,110000:PLAY,110100:PLAY^'
    if a.mode=='integration':keys+=',45000:OCTUP,45100:OCTUP^,47000:C4@100,47500:C4^,50000:OCTDN,50100:OCTDN^,52000:HOME,52100:HOME^,54000:HOME,54100:HOME^,56000:e6:+16,58000:e1:+31,100000:GLO,100100:GLO^,102000:e6:+7'
    cmd=[str(emu),'--fwsc',str(firmware),'--mhz','160','--midi','none','--bench',str(ms)]
    env=os.environ.copy();env.pop('FM1_BENCH_NOKEYS',None)
    env.update(FM1_BENCH_KEYS=keys,FM1_DUMPRAM=str(d/'ram.bin'),FM1_BENCH_WAV=str(d/'audio.raw'),FM1_BENCH_PANEL=str(d/'panel.ppm'),FM1_BENCH_JSON=str(d/'bench.json'))
    if a.mode=='integration':env['FM1_LCD_TIMED']='1'
    (d/'command.txt').write_text('FM1_BENCH_KEYS='+keys+'\n'+' '.join(cmd)+'\n')
    with (d/'run.log').open('w') as log:subprocess.run(cmd,env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
    ram=(d/'ram.bin').read_bytes();debug=dict(zip(fields,struct.unpack_from('<13I',ram,address)))
    assert debug['magic']==0x44424731,debug
    samples=np.fromfile(d/'audio.raw',dtype='<i2').astype(np.float64)/32768
    result=dict(scene=scene,variant=variant,seconds=ms/1000,firmware_sha256=firmware_hash,debug=debug,rms=float(np.sqrt(np.mean(samples*samples))),peak=float(np.max(np.abs(samples))))
    assert result['rms']>1e-5,result
    assert debug['boots']==1 and debug['crash_seen']==0 and debug['late']==0,result
    Image.open(d/'panel.ppm').save(d/'panel.png')
    print(json.dumps(result),flush=True);return result
if a.mode=='anchors':tasks=[(s,0,45000) for s in range(32)]
elif a.mode=='engines':tasks=[(s,v,120000) for s in [0,13,26] for v in [1,2,3,4,5]]
else:tasks=[(0,1,120000)]
with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:results=list(pool.map(run,tasks))
(out/'summary.json').write_text(json.dumps(results,indent=2)+'\n')
print(f'{len(results)} actual firmware runs passed; max render '+str(max(x['debug']['max_us'] for x in results))+' us',flush=True)
