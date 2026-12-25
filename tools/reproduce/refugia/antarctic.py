"""Witts et al. (2016), doi:10.1038/ncomms11738, Supplementary Data 1.

Read published composite heights without evaluating formulas or macros.
Retain row numbers for direct review against the source workbook.
"""
import csv
import hashlib
import io
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
import zipfile


def extract(path):
    protocol = json.loads(Path(__file__).with_name("fossil-protocol.json").read_text())
    if hashlib.sha256(path.read_bytes()).hexdigest() != protocol["sha256"]:
        raise ValueError("unexpected source workbook")
    stream = io.StringIO()
    table = csv.writer(stream, lineterminator="\n")
    table.writerow(("row","group","taxon","first_m","last_m","occurrences","straddles"))
    with zipfile.ZipFile(path) as book:
        strings = ["".join(el.itertext()) for el in ET.fromstring(book.read("xl/sharedStrings.xml"))]
        rows = ET.fromstring(book.read("xl/worksheets/sheet6.xml")).findall(".//{*}row")
        for idx,row in enumerate(rows[:67],1):
            values = {}
            for c in row.findall("{*}c"):
                key = c.get("r").rstrip("0123456789")
                raw = c.findtext("{*}v")
                values[key] = strings[int(raw)] if c.get("t")=="s" else raw
            if idx==1:
                if [values[k] for k in "NOR"] != ["FA COMP","LA COMP","Total number of occurrences"]:
                    raise ValueError("changed headers")
                continue
            if int(row.get("r"))!=idx:
                raise ValueError("row numbering")
            first,last = float(values["N"]),float(values["O"].rstrip("*"))
            if not first<=last:
                raise ValueError("inverted range")
            count = int(values["R"]) if idx<=52 else ""
            table.writerow((idx,"benthos" if idx<=52 else "cephalopods",values["A"],first,last,count,int(values["O"].endswith("*"))))
    return stream.getvalue()


def count(records,group,lower=1000,minimum=0):
    eligible = [r for r in records if r["group"]==group and float(r["first_m"])<=1007.5
                and float(r["last_m"])>=lower and int(r["occurrences"] or 0)>=minimum]
    lost = sum(float(r["last_m"])<=1007.5 for r in eligible)
    return lost,len(eligible)


if __name__=="__main__":
    if len(sys.argv)!=2:
        raise SystemExit("Pass the Supplementary Data 1 workbook")
    sys.stdout.write(extract(Path(sys.argv[1])))
