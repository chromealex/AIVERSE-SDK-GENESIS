"""Reduce Beckerman's archive, CC BY 4.0, doi:10.5281/zenodo.11400588.

Read only the four observed guild tables, without running any archive code.
"""
import csv
import hashlib
import io
import json
from pathlib import Path
import sys
import zipfile


def reduce_zip(source):
    protocol = json.loads(Path(__file__).with_name("guild-protocol.json").read_text())
    if hashlib.sha256(source.read_bytes()).hexdigest() != protocol["sha256"]:
        raise ValueError("unexpected archive")
    output = io.StringIO()
    table = csv.writer(output,lineterminator="\n")
    table.writerow(("assemblage","guild","group","occurrences"))
    with zipfile.ZipFile(source) as handle:
        for i in range(1,5):
            item, = (s for s in handle.namelist() if s.endswith(f"/Data/G{i}_Guilds.csv"))
            seen = set()
            for row in csv.DictReader(io.StringIO(handle.read(item).decode("latin-1"))):
                n = row["abundance_detail"].strip()
                if row["feeding_simple"] == "primary" or n == "NA":
                    continue
                count = int(n)
                if count <= 0:
                    continue
                key = row["Guild"].strip()
                if not key or key in seen:
                    raise ValueError("ambiguous guild")
                seen.add(key)
                group = "predator" if row["feeding_simple"] == "predator" else "basal"
                table.writerow((i,key,group,count))
    return output.getvalue()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Pass the v0.99 zip archive")
    sys.stdout.write(reduce_zip(Path(sys.argv[1])))
