"""Three additional 1440p60 trials with the same generator and decoder."""
from pathlib import Path
from bench import *
with tempfile.TemporaryDirectory(prefix='DriftRepeat-') as temp:
    rows=[case(Path(temp),'stress'+str(i),exe,2560,1440,60) for i in range(3)]
    with open('repeat.csv','w',newline='') as f:
        writer=csv.DictWriter(f,dict.fromkeys(k for row in rows for k in row))
        writer.writeheader();writer.writerows(rows)
