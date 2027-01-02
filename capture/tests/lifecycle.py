"""Only PATTERN and handshake probes. Never opens a live capture device."""
import secrets,subprocess as sp,tempfile,os
from pathlib import Path
from smoke import exe
token=secrets.token_hex(16)
hello='DRIFT1 '+token+'\n'
def reject(data):
    p=sp.run([exe],input=data,capture_output=True,text=True,timeout=5)
    assert p.returncode and 'ENCODER' not in p.stdout and 'DONE' not in p.stdout,p
reject('DRIFT0 fake\n')
reject('DRIFT1 '+'0'*9000+'\n')
reject(hello+'PROBE '+token+'\n')
print('PASS bad protocol, oversized line and non-sibling host rejected')
with tempfile.TemporaryDirectory(prefix='DriftGuards-') as td:
    folder=Path(td)
    f=['START','PATTERN','0','1280','720','30','auto','10','5','0','0','0','0','0','0','0','100','100','1',td,'3','1']
    def msg(fields):return hello+'\t'.join(fields)+'\nOUTPUT \nMIC \n'
    for i,v in [(2,'1'),(3,'71'),(5,'121'),(6,'software'),(7,'999'),(8,'0'),(12,'1'),(13,'1'),(14,'1'),(19,'relative'),(19,td+r'\..\other'),(19,r'\\remote\clips'),(20,'0')]:
        x=f.copy();x[i]=v;reject(msg(x))
    # No endpoint, video source, OPTIONS or consent. The caller is not the sibling.
    preview=f.copy()
    preview[1],preview[20],preview[21]='AUDIO','0','0'
    reject(msg(preview)+'GROUP \n')
    assert not list(folder.iterdir())
    print('PASS non-sibling audio probe and 13 invalid synthetic requests rejected before session creation')
    old=folder/'keep.mp4';old.write_bytes(b'unchanged')
    with (folder/'quota-fixture').open('wb') as pad:pad.truncate(1010*1024*1024)
    reject(msg(f))
    assert old.read_bytes()==b'unchanged' and len(list(folder.iterdir()))==2
    print('PASS storage preflight refused quota breach and preserved prior media')
