"""PATTERN + generated sound only. Pass helper.exe and DecodePattern.exe."""
import ctypes as c
import json
import queue
import re
import subprocess
import tempfile
import threading
import time
from pathlib import Path
from metrics import GPU, Mem, cpu, ff as decoder, ptr, ref
from smoke import start


def run(folder, disk, record):
    gpu = GPU()
    child = start(folder, depth=5, disk=int(disk), duration=25, save=0)
    handle = ptr(int(child._handle))
    messages = queue.Queue()
    events = []

    def read():
        for line in child.stdout:
            messages.put(line.strip())

    def send(s):
        child.stdin.write(s + '\n')
        child.stdin.flush()

    def wait(prefix):
        while True:
            line = messages.get(timeout=12)
            events.append(line)
            assert not line.startswith(("ERROR", "MIC 1", "OUTPUT 1", "NOT_READY")), events
            if line.startswith(prefix):
                return line

    def sample():
        gpu.read([child.pid])
        t = time.perf_counter()
        a = cpu(handle)
        time.sleep(1.1)
        delta = (cpu(handle) - a) / (time.perf_counter() - t) / 10
        counters = gpu.read([child.pid])
        m = Mem()
        m.cb = c.sizeof(m)
        assert c.windll.psapi.GetProcessMemoryInfo(handle, ref(m), m.cb)
        values = dict(cpu_one_core_pct=round(delta, 2), private_MiB=round(m.private / 1048576, 2),
                      working_MiB=round(m.ws / 1048576, 2))
        for k, v in counters.items():
            values[k] = round(v / (1048576 if k in ("vram", "shared") else 1), 2)
        return values

    thread = threading.Thread(target=read)
    thread.start()
    result = dict(disk=disk, manual_recording=record)
    try:
        wait('READY')
        if record:
            send('RECORD')
            wait('RECORDING')
        wait('STAT ')
        result['active'] = sample()
        if not record:
            send('SAVE')
            wait('WRITTEN')
        t = time.perf_counter()
        send('SOURCE_END')
        assert wait('ENDED ') == ('ENDED 0' if record else 'ENDED 6')
        result['teardown_ms'] = round((time.perf_counter() - t) * 1000)
        if not record:
            time.sleep(.5)
            result['save_window'] = sample()
            send('SAVE')
            wait('WRITTEN')
            if disk:
                send('STOP')
        result['done'] = wait('DONE ')
        assert child.wait(timeout=5) == 0
        result['exit_seconds'] = round(time.perf_counter() - t, 2)
        if not record and not disk:
            assert 5.9 < result['exit_seconds'] < 11
        assert len([s for s in events if s.startswith("CLIP\t")]) == (1 if record else 2)
        result['save_ms'] = [int(s.split()[1]) for s in events if s.startswith("SAVE_MS ")]
        result['post_exit_gpu'] = gpu.read([child.pid])
    finally:
        if child.poll() is None:
            child.kill()
            child.wait()
        thread.join()
        child.stdin.close()
        child.stdout.close()
        gpu.close()

    clips = list(folder.rglob('*.mp4'))
    assert len(clips) == (1 if record else 2)
    assert not [p for p in folder.rglob('*') if p.is_file() and p.suffix != '.mp4']
    decoded = []
    for path in clips:
        output = subprocess.check_output([decoder, path], text=True, timeout=15)
        stats = {k: float(v) for k, v in re.findall(r'(\w+)=([\d.]+)', output)}
        assert stats['video_frames'] > 0 and stats['audio_packets'] > 0
        decoded.append(stats)
    result['decoded'] = decoded
    return result


rows = []
for disk, record in [(False, False), (True, False), (False, True)]:
    with tempfile.TemporaryDirectory(prefix='DriftExit-') as tmp:
        rows.append(run(Path(tmp), disk, record))
        print(rows[-1], flush=True)
Path('game-exit.json').write_text(json.dumps(rows, indent=2))
