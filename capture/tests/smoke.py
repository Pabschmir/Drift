import os,subprocess as sp,sys,secrets,tempfile
from pathlib import Path
exe=Path(sys.argv[1]).resolve(strict=True)
def start(dest,w=1920,h=1080,fps=30,depth=3,disk=0,record=0,duration=6,save=5,helper=exe,mbps=10):
    p=sp.Popen([helper],stdin=sp.PIPE,stdout=sp.PIPE,text=True,encoding='utf8')
    nonce=secrets.token_hex(16)
    p.stdin.write('DRIFT1 '+nonce+'\n');p.stdin.flush()
    assert p.stdout.readline().strip()=='HELLO '+nonce
    p.stdin.write('\t'.join(map(str,['START','PATTERN',0,w,h,fps,'auto',mbps,depth,disk,record,0,0,0,0,0,100,100,4,dest,duration,save]))+'\nOUTPUT \nMIC \n')
    p.stdin.flush()
    return p
