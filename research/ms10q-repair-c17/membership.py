"""Check the real E1 generator forwards the owner map without pruning."""
import sys
from unittest.mock import patch
import morphospace as m
from morphospace import event_snapshot as wire, mesh
from morphospace.q1 import require

def test(mode):
    v={"version":"morphospace/1","plant":0,"head":0,"neck":0,"tail":0,"sensorSize":0}
    row=next(wire.samples(v,v,[0],42,mode))
    with patch.object(mesh,"build",wraps=mesh.build) as call:
        out=wire.generate(v,v,0,42,mode)
        require(call.call_count==1 and call.call_args.kwargs["slots"]==row["slots"],"missing binding")
    require(out==m.generate_q1(v,42,mode),"changed endpoint")
    for slots in ({},{**row["slots"],"extra":"orphan"},dict.fromkeys(row["slots"],"")):
        try:
            m.q1.export_active(row["vector"],42,row["plan"],slots=slots)
        except ValueError as exc:
            require(str(exc)=="invalid active slots","incorrect refusal")
        else:
            raise ValueError("stale map accepted")

if __name__=="__main__":
    test(int(sys.argv[1]))
