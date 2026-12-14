"""Exercise C13 on identical bytes, then test both orders of singleton contacts."""
from pathlib import Path
from unittest.mock import patch
import morphospace_sections_s1 as old
import morphospace_sections_s11 as new
import morphospace_boundary as boundary
import os, sys

sys.path.insert(0,str(Path(os.environ["RUN"])/"research/ms10q-sections-c13"))
import run, tangent
run.ROOT = tangent.ROOT = Path.cwd()
with patch.object(old, "validate", wraps=old.validate) as call:
    assert tangent.check(.984375,True)
    assert call.call_count==1
    args=call.call_args.args
boundary.validate(*args)
assert old.schedule(args[1])==new.schedule(args[1])
try:
    new.validate(*args)
except ValueError as exc:
    assert str(exc).startswith("isolated plane contact")
else:
    raise AssertionError("isolated tangent accepted")

p=(0.,0.,0.)
frame=((1.,0.,0.),(0.,1.,0.),(0.,0.,1.))
a,b,c,d=(2.,1.,0.),(-4.,2.,-1.),(0.,-4.,-1.),(0.,0.,1.)
# Two segments meet at a. The third incident triangle touches only a.
tris=[(a,b,d),(a,c,d),(b,c,d),(a,b,c)]
for order in (tris,tris[::-1]):
    expected=old._contour(order,p,frame)
    assert new._contour(order,p,frame)==expected
    for peak in ((.1,.1,0.),(5.,6.,0.)):
        for more in ([*order,(peak,b,c)],[(peak,c,b),*order]):
            assert old._contour(more,p,frame)==expected
            try:
                new._contour(more,p,frame)
            except ValueError as exc:
                assert str(exc)=="isolated plane contact"
            else:
                raise AssertionError("extra contact")
    assert new._contour(order+[((5.,6.,-1e-14),b,c)],p,frame)==expected
print("S1.1 C13 rejection and shared vertex controls passed")

from c15 import cases
for name,*args in cases():
    assert old.schedule(args[1])==new.schedule(args[1])
    try:
        report=new.validate(*args)
    except ValueError:
        assert name not in ("multiple","single")
    else:
        assert name in ("multiple","single") and report["version"]=="S1.1"
        assert old.validate(*args)==dict(report,version="S1")
print("C15 controls passed")
