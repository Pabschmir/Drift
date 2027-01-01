"""Sustained synthetic trial. Decode the full recording and the replay."""
from metrics import *
from smoke import start

mode = sys.argv[4] if len(sys.argv) > 4 else '1440p60'
width, height, fps = {'1440p60':(2560,1440,60), '1080p30':(1920,1080,30)}[mode]
with tempfile.TemporaryDirectory(prefix='Drift60-') as temp:
    path = Path(temp)
    p = start(path, width, height, fps, 5, 0, 1, 60, 58)
    lines = []
    reader = threading.Thread(target=lambda: lines.extend(x.strip() for x in p.stdout))
    reader.start()
    try:
        p.wait(timeout=93)
    except sp.TimeoutExpired:
        p.kill()
        raise
    reader.join()
    assert p.returncode == 0 and not list(path.rglob('*.tmp')), lines[-4:]
    done = next(s for s in lines if s.startswith('DONE ')).split()
    data = {file.name.split()[0]:decode(file) for file in path.rglob('*.mp4')}
    assert data['Recording']['decoded'] == int(done[2])
    assert data['Replay']['decoded'] > 0
    data['summary'] = [s for s in lines if s.startswith(('DONE ','SAVE_MS ','ENCODER ','BACKPRESSURE '))]
    Path('stress-'+mode+'.json').write_text(json.dumps(data,indent=2))
    print(data)
