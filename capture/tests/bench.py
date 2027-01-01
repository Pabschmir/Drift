"""Only generated images and a generated tone. Takes paths to helper, ffmpeg, ffprobe, control."""
from smoke import start
import shutil
from pathlib import Path
from metrics import *
control=Path(sys.argv[4]).resolve(strict=True) if len(sys.argv)>4 else None
class IO(c.Structure):
    _fields_=[(a,u64) for a in 'r w o read write other'.split()]
def case(root,label,helper,w=1920,h=1080,fps=30,disk=0,record=0,save=8,action=''):
    dest=root/label
    gpu=GPU()
    t0=time.perf_counter()
    p=start(dest,w,h,fps,5,disk,record,10,save,helper)
    handle=ptr(int(p._handle))
    result=dict(case=label,w=w,h=h,fps=fps,helper_bytes=helper.stat().st_size)
    lines=[];samples=[];action_time=None
    def collect():
        for s in p.stdout: lines.append((time.perf_counter()-t0,s.strip()))
    reader=threading.Thread(target=collect)
    reader.start()
    while p.poll() is None:
        elapsed=time.perf_counter()-t0
        if elapsed>28:p.kill();raise TimeoutError()
        if action and elapsed>3 and not action_time:
            action_time=time.perf_counter()
            if action=='eof':p.stdin.close()
            elif action=='kill':p.kill()
            else:p.stdin.write('STOP\n');p.stdin.flush()
        m=Mem();m.cb=c.sizeof(m)
        if c.windll.psapi.GetProcessMemoryInfo(handle,ref(m),m.cb):
            samples.append(dict(private=m.private,ws=m.ws,**gpu.read({p.pid})))
        try:p.wait(.20)
        except sp.TimeoutExpired:pass
    end=time.perf_counter()
    reader.join()
    io=IO()
    assert k.GetProcessIoCounters(handle,ref(io))
    result.update(exit=p.returncode,wall_s=end-t0,core_pct=cpu(handle)/(10*(end-t0)),io_read=io.read,io_write=io.write)
    if action_time:result['exit_ms']=1000*(end-action_time)
    time.sleep(.35)
    result['vram_after']=gpu.read({p.pid}).get('vram','absent')
    gpu.close()
    for key in 'private ws engine encode vram shared'.split():
        v=[row[key] for row in samples if key in row]
        if v:result.update({key+'_avg':st.mean(v),key+'_peak':max(v)})
    stats=[]
    for t,line in lines:
        if line=='READY':result['ready_ms']=t*1000
        if line.startswith('ENCODER '):result['encoder']=line[8:]
        if line.startswith('SAVE_MS '):result['save_ms']=int(line.split()[1])
        if line.startswith('STAT '):stats.append(list(map(int,line.split()[1:])))
        if line.startswith('BACKPRESSURE '):result.update(zip(('no_demand','pool_empty','rescued'),map(int,line.split()[1:])))
        if line.startswith('DONE '):
            result.update(zip('frames encoded skipped refused p95_100ns video_bytes ring_writes'.split(),map(int,line.split()[1:])))
    for idx,key in enumerate(['ram_payload','disk_payload','ring_frames'],1):
        result[key]=max((s[idx] for s in stats),default=0)
    print(label,p.returncode,result.get('encoded'),result.get('save_ms'),flush=True)
    if p.returncode and action!='kill':print(lines[-5:]);return result
    assert not list(dest.rglob('*.tmp'))
    files=sorted(dest.rglob('*.mp4'))
    assert len(files)==int(record)+int(save!=0),(files,lines[-8:])
    for file in files:
        d=decode(file)
        assert (d['width'],d['height'])==(w,h)
        if file.name.startswith('Recording'):assert result['encoded']==d['decoded'],d
        result.update({('rec_' if file.name.startswith('Recording') else '')+k:v for k,v in d.items()})
        if label=='both':
            Path('examples').mkdir(exist_ok=True)
            shutil.copyfile(file,'examples/'+file.name.split()[0]+'.mp4')
    return result
def main():
  with tempfile.TemporaryDirectory(prefix='DriftSynthetic-') as folder:
    rows=[]
    for args in [('control',control),('replay',exe),('record',exe,1920,1080,30,0,1,0),('both',exe,1920,1080,30,1,1),('60fps',exe,1920,1080,60),('1440p',exe,2560,1440),('1440p60',exe,2560,1440,60),('wide',exe,3440,1440),*[(a,exe,1280,720,30,1,0,0,a) for a in ('stop','eof','kill')],('restart',exe,1280,720)]:
        if args[1] is None:continue
        rows.append(case(Path(folder),*args))
        with open('results.csv','w',newline='') as f:
            writer=csv.DictWriter(f,dict.fromkeys(k for row in rows for k in row))
            writer.writeheader();writer.writerows(rows)


if __name__=="__main__":main()
