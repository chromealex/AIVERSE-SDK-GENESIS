"""Stage only the required control modules from the frozen source manifest."""
from pathlib import Path
import hashlib
import subprocess
import sys

def blob(pin,path):
    return subprocess.check_output(['git','show',pin+':'+path],stderr=subprocess.DEVNULL)

def stage(root):
    control='35cca8e9a265993a49dbd00c06dfd8561cc1a9f1'
    freeze=blob(control,'research/ms10q-r4-c23/FREEZE.md').decode().splitlines()
    dest=root/'morphospace/r4'
    dest.mkdir(parents=True)
    for name in ('tree','refine','extract','contacts','field','__init__'):
        path='morphospace/r4/'+name+'.py'
        line,=[s for s in freeze if s.startswith('- '+path+' ')]
        _,_,rev,expected=line.split()
        if rev=='C23':
            rev='de882ba9f2a9c6991e022481ab760a46121b5694'
        data=blob(rev,path)
        if hashlib.sha256(data).hexdigest()!=expected:
            raise ValueError('control digest mismatch')
        (dest/(name+'.py')).write_bytes(data)
    for name,rev in [('contacts','34d7d4ffd438eae62f904fa209878eb396064c9b'),
                     ('refine','afcb89c9c0d4eb67274864f8ed5f16acf065d85e')]:
        (dest/(name+'41.py')).write_bytes(blob(rev,'morphospace/r4/'+name+'.py'))
    (dest/'search_cost.py').write_bytes(Path('morphospace/r4/search_cost.py').read_bytes())

if __name__=='__main__':
    stage(Path(sys.argv[1]))
