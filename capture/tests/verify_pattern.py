"""PATTERN only. Use a local Windows Media Foundation DecodePattern.exe built with the Windows SDK."""
from pathlib import Path
import json
import re
import subprocess
import sys
import tempfile
import threading
from smoke import start

decoder = Path(sys.argv[2]).resolve(strict=True)
width, height, fps = {"1080p30": (1920, 1080, 30), "1440p60": (2560, 1440, 60)}[sys.argv[3]]
seconds = int(sys.argv[4]) if len(sys.argv) > 4 else 60
assert 10 <= seconds <= 60
with tempfile.TemporaryDirectory(prefix="DriftPattern-") as temp:
    folder = Path(temp)
    child = start(folder, width, height, fps, 5, 0, 1, seconds, seconds-2)
    events = []
    reader = threading.Thread(target=lambda: events.extend(x.strip() for x in child.stdout))
    reader.start()
    try:
        child.wait(timeout=seconds + 30)
    except subprocess.TimeoutExpired:
        child.kill()
        child.wait()
        raise
    finally:
        reader.join()
        child.stdin.close()
        child.stdout.close()
    assert child.returncode == 0 and not list(folder.rglob("*.tmp")), events[-5:]
    summary = [s for s in events if s.startswith(("DONE ", "SAVE_MS ", "ENCODER ", "BACKPRESSURE "))]
    encoded = int(next(s for s in events if s.startswith("DONE ")).split()[2])
    files = {}
    for clip in folder.rglob("*.mp4"):
        decoded = subprocess.check_output([decoder, clip], text=True)
        files[clip.name.split()[0]] = {k: float(v) for k, v in re.findall(r"(\w+)=([\d.]+)", decoded)}
    assert files["Recording"]["video_frames"] == encoded
    assert files["Replay"]["video_frames"] > 0
    assert all(f["audio_packets"] > 0 for f in files.values())
    result = {"pattern": sys.argv[3], "seconds": seconds, "summary": summary, "decoded": files,
              "peak_span_ms": max(int(s.split()[1]) for s in events if s.startswith("SPAN "))}
    Path("pattern-" + sys.argv[3] + ".json").write_text(json.dumps(result, indent=2))
    print(result)
