#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Actual-package 160 MHz regression; requires Joakim's local native emulator."""
import argparse,concurrent.futures,hashlib,json,os,re,struct,subprocess
from pathlib import Path
import numpy as np
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--firmware',default='dist/fm1-dark.fwsc');p.add_argument('--mode',choices=['anchors','engines','integration','performance','solar','solar-lifecycle'],default='anchors');p.add_argument('--jobs',type=int,default=2);p.add_argument('--output',default='evidence/dark/performance');p.add_argument('--scene',type=int);p.add_argument('--variation',type=int);p.add_argument('--duration',type=int);a=p.parse_args()
root=Path(__file__).resolve().parent.parent
emu=Path(os.environ.get('FM1_EMULATOR','/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live'))
firmware=(root/a.firmware).resolve()
firmware_hash=hashlib.sha256(firmware.read_bytes()).hexdigest()
m=re.search(r'<en_dbg : ([0-9a-f]+)',(root/'build/amb.dis').read_text());assert m
address=int(m[1],16)-0x1c00000
fields='magic halves max_us nested in_audio late timer_irqs ui_frames last_us cpu_q8 boots stage crash_seen'.split()
out=root/a.output/a.mode;out.mkdir(parents=True,exist_ok=True)
opening = '3000:mC020,4000:PLAY,4100:PLAY^'
hold = opening + ',20000:REC,20100:REC^,24000:C4@100,24800:C4^'
lifecycle = {
    'hold': (32000, hold),
    'resume': (44000, hold + ',32000:REC,32100:REC^'),
    'midi-start': (28000, opening + ',23000:C4@100,26000:mFAF8,26012:mFAF8'),
    'panel-play': (22500, opening + ',20000:PLAY,20090:PLAY^,20250:PLAY,20340:PLAY^')
}
if a.mode == 'solar-lifecycle':
    nm = subprocess.check_output(['nm', str(root/'build/amb.elf')], text=True)
    symbols = {name: int(addr,16) - 0x1c00000
               for addr, name in re.findall(r'^([0-9a-fA-F]+) \w (\w+)$', nm, re.M)}

def run(task):
    scene,variant,ms=task[:3]
    case=task[3] if len(task)>3 else None
    d=out/(case or f'{scene:02d}-{variant:02d}');d.mkdir(parents=True,exist_ok=True)
    keys=f'3000:e6:+{scene},4000:PLAY,4100:PLAY^,8000:e1:+{variant},12000:C4@100,12500:C4^,20000:e0:+20,25000:e3:+100,30000:e5:+100,35000:e2:+100,40000:e4:+100'
    if ms>45000:keys+=',60000:REC,60100:REC^,90000:REC,90100:REC^,110000:PLAY,110100:PLAY^'
    if a.mode=='performance':
        target=variant%4;shape=(variant+scene)%5
        keys=f'3000:e6:+{scene},4000:PLAY,4100:PLAY^,6000:e1:+{variant%5+1},8000:ENV,8100:ENV^,8500:e2:+25,8600:e3:+20,8700:e4:-30,8800:e5:+50,10000:LFO,10100:LFO^,10500:e2:+100,10600:e3:+100,10700:e4:+{shape},10800:e5:+{target},12000:ARP,12100:ARP^,12500:e2:+1,12600:e3:+1,12700:e4:+1,12800:e5:+30,14000:C4@100,30000:C4^,34000:SEQ,34100:SEQ^,34500:e2:+10,35000:e3:+3,35500:e4:+30,36000:EDIT,36100:EDIT^,36500:e4:+25,37000:HOME,37100:HOME^,38000:e2:+100,38500:e3:+100,39000:e4:+100,39500:e5:+100,42000:C4@100,50000:C4^,55000:GLO,55100:GLO^,56000:e1:+1,58000:LFO,58100:LFO^,59000:e3:-100,62000:e3:+100,65000:e5:+1,70000:EDIT,71000:EDIT^,80000:PLAY,80100:PLAY^'
    if a.mode=='integration':keys+=',45000:OCTUP,45100:OCTUP^,47000:C4@100,47500:C4^,50000:OCTDN,50100:OCTDN^,52000:HOME,52100:HOME^,54000:HOME,54100:HOME^,56000:e6:+16,58000:e1:+31,100000:GLO,100100:GLO^,102000:e6:+7'
    if a.mode=='solar':
        opening='3000:mC020,4000:PLAY,4100:PLAY^'
        if variant==0:
            keys=opening
        elif variant==27:
            keys=(opening+',6000:ARP,6100:ARP^,6500:e2:+4,6700:e3:+1,6800:e4:+1,7000:LFO,7100:LFO^,'
                  '7600:e2:+92,7700:e3:+100,7800:e4:+3,7900:e5:+3,9000:HOME,9100:HOME^,9500:e2:+100,'
                  '9600:e3:+100,9700:e4:+100,9800:e5:+100,11000:e1:+27,13000:C4@100,24000:C4^,41000:FX,'
                  '41100:FX^,42000:e2:+100,43000:e3:+100,44000:e4:+100,45000:e5:+100,46000:HOME,46100:HOME^,50000:C4@100')
        else:
            keys=('3000:PLAY,3100:PLAY^,5000:C4@100,6000:mC020,6500:mC004,7000:mC020,7500:mC000C020C005C020,'
                  '8000:C4^,11000:EDIT,12100:EDIT^,13500:mC000,14500:mC020,16000:e1:+31,18000:C4@100,20000:C4^')
    if case: keys=lifecycle[case][1]
    cmd=[str(emu),'--fwsc',str(firmware),'--mhz','160','--midi','none','--bench',str(ms)]
    env=os.environ.copy();env.pop('FM1_BENCH_NOKEYS',None)
    env.update(FM1_BENCH_KEYS=keys,FM1_DUMPRAM=str(d/'ram.bin'),FM1_BENCH_WAV=str(d/'audio.raw'),FM1_BENCH_PANEL=str(d/'panel.ppm'),FM1_BENCH_JSON=str(d/'bench.json'))
    if a.mode in ('integration','performance','solar','solar-lifecycle'):env['FM1_LCD_TIMED']='1'
    (d/'command.txt').write_text('FM1_BENCH_KEYS='+keys+'\n'+' '.join(cmd)+'\n')
    with (d/'run.log').open('w') as log:subprocess.run(cmd,env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
    ram=(d/'ram.bin').read_bytes();debug=dict(zip(fields,struct.unpack_from('<13I',ram,address)))
    assert debug['magic']==0x44424731,debug
    samples=np.fromfile(d/'audio.raw',dtype='<i2').astype(np.float64)/32768
    result=dict(scene=scene,variant=variant,seconds=ms/1000,firmware_sha256=firmware_hash,debug=debug,rms=float(np.sqrt(np.mean(samples*samples))),peak=float(np.max(np.abs(samples))))
    if a.mode in ('solar','solar-lifecycle'):
        match=re.search(r'<en_solar_level : ([0-9a-f]+)',(root/'build/amb.dis').read_text())
        bank_addr=int(match[1],16)-0x1c00000
        result['bank_levels']=list(ram[bank_addr:bank_addr+6])
        assert any(result['bank_levels']),result
    if case:
        def read(name, fmt):
            return struct.unpack_from('<'+fmt, ram, symbols[name])[0]
        score = read('solar_seconds','I') + read('solar_frames','I') / 44100
        frozen = read('en_frozen','B')
        result.update(case=case, score_seconds=score, frozen=frozen,
                      playing=read('en_playing','B'), lead_key=read('ld_key','h'), keys=keys)
        if a.duration is None:
            assert result['playing'] and frozen == (case == 'hold'), result
            if case == 'hold': assert 15.5 < score < 16.5 and result['bank_levels'][2] == 0, result
            elif case == 'resume': assert 27.5 < score < 28.5 and result['bank_levels'][2] > 80, result
            else: assert 1.5 < score < 2.6 and result['bank_levels'][2] == 0, result
            if case == 'midi-start': assert result['lead_key'] >= 0, result
    assert result['rms']>1e-5,result
    assert debug['boots']==1 and debug['crash_seen']==0 and debug['late']==0,result
    # The platform renders one half ahead; late-halves is the deadline oracle.
    result['nominal_budget_us']=5804;result['within_nominal']=debug['max_us']<=5804
    assert debug['max_us']<11608,result
    Image.open(d/'panel.ppm').save(d/'panel.png')
    print(json.dumps(result),flush=True);return result
if a.mode=='anchors':tasks=[(s,0,45000) for s in range(32)]
elif a.mode=='performance':tasks=[(s,v,90000) for s in [0,13,26] for v in range(4)]
elif a.mode=='solar':tasks=[(32,0,32000),(32,27,68000),(32,31,26000)]
elif a.mode=='solar-lifecycle':tasks=[(32,0,ms,name) for name,(ms,_) in lifecycle.items()]
elif a.mode=='engines':tasks=[(s,v,120000) for s in [0,13,26] for v in [1,2,3,4,5]]
else:tasks=[(0,1,120000)]
if a.scene is not None:tasks=[t for t in tasks if t[0]==a.scene]
if a.variation is not None:tasks=[t for t in tasks if t[1]==a.variation]
if a.duration is not None:tasks=[(*t[:2],a.duration,*t[3:]) for t in tasks]
assert tasks,"No matching benchmark case"
with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:results=list(pool.map(run,tasks))
(out/'summary.json').write_text(json.dumps(results,indent=2)+'\n')
print(f'{len(results)} actual firmware runs passed; max render '+str(max(x['debug']['max_us'] for x in results))+' us',flush=True)
