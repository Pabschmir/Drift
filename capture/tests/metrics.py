"""Windows, stdlib only. No desktop, microphone or WASAPI inputs."""
import csv, ctypes as c, json, math, os, queue, statistics as st, subprocess as sp
import sys, tempfile, threading, time
from pathlib import Path

from smoke import exe
ff, probe = ([Path(x).resolve(strict=True) for x in sys.argv[2:4]] + [None, None])[:2]
k, pdh=c.windll.kernel32,c.windll.pdh
ptr, u32, u64, ref=c.c_void_p,c.c_uint32,c.c_uint64,c.byref
k.OpenProcess.restype=ptr
class Mem(c.Structure):
    _fields_=[('cb',u32),('fault',u32)]+[(name,c.c_size_t) for name in 'peak ws a b d e page peakpage private'.split()]
class Val(c.Structure):
    _fields_=[('name',c.c_wchar_p),('status',u32),('value',c.c_double)]

class GPU:
    def __init__(self):
        self.q=ptr()
        assert not pdh.PdhOpenQueryW(None,0,ref(self.q))
        self.counters={}
        for name,spec in [('engine',r'\GPU Engine(*)\Utilization Percentage'),('vram',r'\GPU Process Memory(*)\Dedicated Usage'),('shared',r'\GPU Process Memory(*)\Shared Usage')]:
            h=ptr()
            if not pdh.PdhAddEnglishCounterW(self.q,spec,0,ref(h)):self.counters[name]=h
        pdh.PdhCollectQueryData(self.q)
    def read(self,pids):
        pdh.PdhCollectQueryData(self.q)
        prefix=tuple('pid_%s_'%i for i in pids)
        result={}
        for name,h in self.counters.items():
            size,n=u32(),u32()
            pdh.PdhGetFormattedCounterArrayW(h,0x8200,ref(size),ref(n),None)
            if not size.value:continue
            buf=c.create_string_buffer(size.value)
            if pdh.PdhGetFormattedCounterArrayW(h,0x8200,ref(size),ref(n),buf):continue
            arr=(Val*n.value).from_buffer(buf)
            values=[v for v in arr if v.status<=1 and v.name.startswith(prefix)]
            if values:
                result[name]=(max if name=='engine' else sum)(v.value for v in values)
                if name=='engine':result['encode']=max((v.value for v in values if 'encode' in v.name.lower() or 'codec' in v.name.lower()),default=0)
        return result
    def close(self):pdh.PdhCloseQuery(self.q)
def cpu(h):
    a,b,d,e=[u64() for i in range(4)]
    assert k.GetProcessTimes(h,ref(a),ref(b),ref(d),ref(e))
    return (d.value+e.value)/10000

def decode(path):
    def run(args):
        return json.loads(sp.check_output([probe,'-v','error',*args,'-of','json',path]))
    tracks=run(['-show_streams'])['streams']
    v=tracks[0]
    assert v['codec_name']=='h264' and tracks[1]['codec_name']=='aac'
    frames=run(['-select_streams','v:0','-show_frames','-show_entries','frame=best_effort_timestamp_time,key_frame'])['frames']
    assert frames[0]['key_frame']
    pts=[float(f['best_effort_timestamp_time']) for f in frames]
    intervals=[(b-a)*1000 for a,b in zip(pts,pts[1:])]
    sp.run([ff,'-nostdin','-v','error','-xerror','-i',path,'-f','null','-'],check=True)
    return dict(mp4_bytes=path.stat().st_size,decoded=len(pts),width=v['width'],height=v['height'],min_pts_ms=min(intervals),max_pts_ms=max(intervals),audio_offset_ms=1000*(float(tracks[1]['start_time'])-float(v['start_time'])))
