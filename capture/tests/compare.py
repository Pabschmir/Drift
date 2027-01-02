"""PATTERN only. Arguments: new helper, Windows SDK decoder, baseline helper."""
import ctypes as c
import json
from pathlib import Path
import re
import statistics as st
import subprocess as sp
import sys
import tempfile
import threading
import time
from metrics import GPU, Mem, cpu, ff, probe, ptr, ref
from smoke import exe, start
decoder, prior = ff, probe
rows=[]
repeat = '--repeat' in sys.argv[4:]
output = Path('repeat.json' if repeat else 'compare.json')
def run(root, label, helper,w,h,fps,bitrate,seconds):
    gpu=GPU()
    t=time.perf_counter()
    p=start(root,w,h,fps,5,0,1,seconds,seconds-2,helper,bitrate)
    handle=ptr(int(p._handle))
    lines=[]
    reader=threading.Thread(target=lambda:lines.extend(s.strip() for s in p.stdout))
    reader.start()
    samples=[]
    while p.poll() is None:
        if time.perf_counter()-t>seconds+25:
            p.kill()
            raise TimeoutError()
        m=Mem();m.cb=c.sizeof(m)
        if c.windll.psapi.GetProcessMemoryInfo(handle,ref(m),m.cb):
            samples.append(dict(private=m.private,ws=m.ws,**gpu.read({p.pid})))
        try:p.wait(.25)
        except sp.TimeoutExpired:pass
    elapsed=time.perf_counter()-t
    reader.join()
    p.stdin.close()
    p.stdout.close()
    result=dict(trial=label,width=w,height=h,fps=fps,mbps=bitrate,duration=seconds,
                exit=p.returncode,core_pct=cpu(handle)/(10*elapsed))
    time.sleep(.35)
    result['vram_after']=gpu.read({p.pid}).get('vram','absent')
    gpu.close()
    for key in 'private ws engine encode vram shared'.split():
        vals=[s[key] for s in samples if key in s]
        if vals:result[key]=round(st.mean(vals),2)
    for line in lines:
        if line.startswith('DONE '):result.update(zip('frames encoded skipped refused p95_100ns bytes writes'.split(),map(int,line.split()[1:])))
        if line.startswith('BACKPRESSURE '):result.update(zip(('demand_late','pool_full','recovered'),map(int,line.split()[1:])))
        if line.startswith(('ERROR ','ENCODER ','SAVE_MS ')):result.update([line.split(' ',1)])
    if p.returncode==0:
        for f in root.rglob('*.mp4'):
            report=sp.check_output([decoder,f],text=True)
            stats={k:float(v) for k,v in re.findall(r'(\w+)=(-?[\d.]+)',report)}
            result[f.name.split()[0]]=stats
            if f.name.startswith('Recording'):
                assert stats['video_frames']==result['encoded']
                result['decoded_fps']=stats['video_frames']*1000/stats['video_ms']
        assert 'Recording' in result and 'Replay' in result
    print(label,result.get('encoded'),result.get('ERROR'),flush=True)
    rows.append(result)
    output.write_text(json.dumps(rows,indent=2))
with tempfile.TemporaryDirectory(prefix='Drift-Generated-') as tmp:
    cases=[('prior',prior,1920,1080,30,10,12),('current',exe,1920,1080,30,10,12),
                 ('ultrawide',exe,3440,1440,48,18,10),('custom',exe,1920,1080,59,14,10),
                 ('90',exe,1920,1080,90,24,10),('120',exe,1920,1080,120,32,10),
                 ('prior60',prior,2560,1440,60,10,60),('new60',exe,2560,1440,60,10,60)]
    if repeat:
        cases=[cases[-1],cases[-2]]
    for args in cases:
        run(Path(tmp)/args[0],*args)
