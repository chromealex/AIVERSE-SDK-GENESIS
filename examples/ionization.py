"""Verify the NIST ASD snapshot and render the initial neutral atom thresholds."""
import argparse
from decimal import Decimal, ROUND_HALF_UP
import hashlib
import html
from pathlib import Path
import re


URL="https://physics.nist.gov/cgi-bin/ASD/ie.pl?at_num_out=on&el_name_out=on&shells_out=on&spectra=H-Og+i&units=1"
HEADER=Path(__file__).resolve().parents[1]/"src/Ionization.h"


def parse(page):
    def plain(cell):
        return "".join(html.unescape(re.sub(r"<[^>]*>","",cell)).split())
    rows={}
    for row in re.findall(r'<tr class="bsl">(.*?)</tr>',page,re.S):
        cells=[plain(x) for x in re.findall(r"<td[^>]*>(.*?)</td>",row,re.S)]
        number,name,shell,raw=cells
        if not number.isdigit() or int(number) in rows:
            raise ValueError(f"Unexpected atomic number {number}")
        rows[int(number)]=raw
    return rows


def render(page):
    rows=parse(page)
    if sorted(rows)!=list(range(1,109)):
        raise ValueError("Check NIST ASD 5.12 neutral coverage before updating")
    # Hash the canonical data only. The web page includes variable markup.
    snapshot="".join(f"{z} {rows[z]}\n" for z in sorted(rows))
    sha=hashlib.sha256(snapshot.encode("ascii")).hexdigest()
    lines=["// Generated with examples/ionization.py from "+URL,
           "// SHA256 of normalized rows "+sha]
    for z in range(1,119):
        energy=-1
        quality="unknown"
        if z in rows:
            raw=rows[z]
            quality="known"
            if raw.startswith("[") and raw.endswith("]"):
                quality="interpolated"
                raw=raw[1:-1]
            elif raw.startswith("(") and raw.endswith(")"):
                quality="theoretical"
                raw=raw[1:-1]
            if not re.fullmatch(r"[0-9]+(?:\.[0-9]+)?",raw):
                raise ValueError(f"Unrecognized threshold at atomic number {z}")
            energy=int((Decimal(raw)*1000).to_integral_value(rounding=ROUND_HALF_UP))
            if energy<=0:
                raise ValueError("Nonpositive ionization energy")
        lines.append('    {'+str(energy)+',"'+quality+'"}, // Z='+str(z))
    return "\n".join(lines)+"\n"


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("snapshot",type=Path,help=URL)
    parser.add_argument("--write",action="store_true",help="Replace only the data block in Ionization.h")
    args=parser.parse_args()
    block=render(args.snapshot.read_text(encoding="utf-8"))
    before,contents=HEADER.read_text(encoding="utf-8").split("// BEGIN NIST ASD\n")
    previous,after=contents.split("// END NIST ASD\n")
    if args.write:
        HEADER.write_text(before+"// BEGIN NIST ASD\n"+block+"// END NIST ASD\n"+after,encoding="utf-8")
    elif block!=previous:
        raise ValueError("Mismatched first ionization table")
    print("NIST ASD thresholds verified for 108 elements, 10 unknown")
