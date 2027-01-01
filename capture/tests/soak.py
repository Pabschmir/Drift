"""Save the longest standard preset using a generated 720p pattern and a generated tone."""
from pathlib import Path
from smoke import start
from metrics import *
with tempfile.TemporaryDirectory(prefix='Drift120s-') as temp:
    path=Path(temp)
    p=start(path,1280,720,30,120,1,0,134,131,exe)
    lines=[]
    def log():
        for line in p.stdout:lines.append(line.strip())
    worker=threading.Thread(target=log);worker.start()
    samples=[]
    handle=ptr(int(p._handle))
    t0=time.perf_counter()
    while p.poll() is None:
        if time.perf_counter()-t0>164:p.kill();raise TimeoutError()
        m=Mem();m.cb=c.sizeof(m)
        if c.windll.psapi.GetProcessMemoryInfo(handle,ref(m),m.cb):samples.append([m.private,m.ws])
        try:p.wait(.5)
        except sp.TimeoutExpired:pass
    done=time.perf_counter()
    worker.join()
    assert p.returncode==0 and not list(path.rglob('*.tmp')),lines[-3:]
    [file]=path.rglob('*.mp4')
    d=decode(file)
    assert d['decoded']>=3500
    stats=[list(map(int,s.split()[1:])) for s in lines if s.startswith('STAT ')]
    d.update(core_pct=cpu(handle)/(10*(done-t0)),peak_private=max(x[0] for x in samples),peak_ws=max(x[1] for x in samples),
             peak_ram=max(s[1] for s in stats),peak_disk=max(s[2] for s in stats),
             summary=[s for s in lines if s.startswith(('DONE ','SAVE_MS ','ENCODER ','BACKPRESSURE '))])
    Path('soak.json').write_text(json.dumps(d,indent=2))
    print(d)
