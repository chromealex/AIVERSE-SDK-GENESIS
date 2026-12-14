"""Compare both frozen runs in memory. Emit aggregate diagnostics only."""
import json
import os
from pathlib import Path
import subprocess
import sys

if sys.version_info[:3] != (3,10,22) or not __debug__:
    raise RuntimeError("C23 replay requires Python 3.10.22 without optimization")
runs = []
for seed in ("1","2"):
    data = subprocess.check_output([sys.executable,"-B",str(Path(__file__).with_name("runner.py")),
                                    "archive"],env=dict(os.environ,PYTHONHASHSEED=seed))
    runs.append(json.loads(data))
if runs[0]!=runs[1]:
    raise RuntimeError("witness or trial replay differs")
runs[0].pop("digest")
print("R4.1 archive replay matched",runs[0])
