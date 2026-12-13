"""One-hour synthetic C3 chemistry maps. The original C3 branch owns every face flux."""
import csv
import io
from math import fsum, isfinite
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent
sys.path[:0] = [str(ROOT.parent/"owners"), str(ROOT.parent)]
import circulation as c3
from transport import Native, require, state, residual, YEAR
from biopump.pump import export

DT = 3600
SPECIES = ("P", "Si")
ROCK = {"P": 1., "Si": 100.}
YEARLY = {"P": .0001, "Si": .02}
TOL = 1.e-10


def forecast(sdk, base, bed, forced):
    boxes = {i: b.copy() for i, b in base.items()}
    rock, inflow, held = {}, {}, {}
    for i, b in boxes.items():
        kg = state(sdk, b)["liquidSolutionKg"]
        b["liquidBasis"] = kg
        if not forced:
            continue
        if i//64 < 16:
            layer = dict(b, kg=kg, dz=bed[i])
            layer.update({e+s:0. for e in SPECIES for s in (".particle", ".deposit")})
            export([layer], DT, 1., (500.,1500.), False, False)
            held[i] = {e:layer[e+".particle"] for e in SPECIES}
            for e in SPECIES:
                b[e] = layer[e]
        else:
            rock[i], inflow[i] = {}, {}
            for e in SPECIES:
                transferred = min(ROCK[e], YEARLY[e]*DT/YEAR)*c3.AREA
                rock[i][e] = ROCK[e]*c3.AREA - transferred
                inflow[i][e] = transferred
                require(rock[i][e] >= 0, "negative rock")
                b[e] += transferred
    after, _, gross = c3.step(sdk, boxes, bed, 1., .05, DT)
    require(after == c3.step(sdk, boxes, bed, 1., .05, DT, reverse=True)[0], "edge permutation")
    max_rel = max(residual(boxes, after).values())
    require(max_rel <= TOL, "C3 closure")
    pre = {i:state(sdk,b) for i,b in boxes.items()}
    post = {i:state(sdk,b) for i,b in after.items()}
    require(all(x["liquidSolutionKg"] > 0 for x in [*pre.values(), *post.values()]), "missing liquid")
    rows, fields = [], {}
    for e in SPECIES:
        before = {i:1e6*b[e]/pre[i]["liquidSolutionKg"] for i,b in boxes.items()}
        final = {i:1e6*b[e]/post[i]["liquidSolutionKg"] for i,b in after.items()}
        advected = {i:1e6*b[e]/b["liquidBasis"] for i,b in after.items()}
        lo, hi = min(before.values()), max(before.values())
        require(all(isfinite(v) and lo-TOL*lo <= v <= hi+TOL*hi for v in advected.values()),
                "unbounded tracer mixing")
        require(all(isfinite(x) and x >= 0 for x in final.values()), "invalid concentration")
        def total(data):
            return fsum(b[e] for b in data.values())
        supply = fsum(r[e] for r in inflow.values())
        exported = fsum(h[e] for h in held.values())
        closure = fsum([total(after), -total(base), -supply, exported])/total(base)
        require(abs(closure) <= TOL, "coupled closure")
        rows.append(dict(case="conditional" if forced else "uniform", element=e, seconds=DT,
                         wet=len(after), ice=sum(s["ice_kg"] > 0 for s in post.values()),
                         gross_kg=gross, opening_mol=total(base), river_mol=supply,
                         exported_mol=exported, final_mol=total(after), residual_rel=closure,
                         max_c3_relative=max_rel, before_min=lo, before_max=hi,
                         after_min=min(final.values()), after_max=max(final.values()),
                         max_advective_change=max(abs(v-before[i]) for i,v in advected.items()),
                         max_phase_change=max(abs(v-advected[i]) for i,v in final.items())))
        fields[e] = (before, final)
    return rows, fields


def experiment(mode):
    sdk = Native(mode)
    mask = [(sdk.lib.row(y)>>x)&1 for y in range(32) for x in range(64)]
    base, bed = c3.initial(sdk, mask, 100.)
    rows, control = forecast(sdk, base, bed, False)
    active, fields = forecast(sdk, base, bed, True)
    diffs = {e:[{i:v-control[e][j][i] for i,v in field.items()}
                 for j, field in enumerate(fields[e])] for e in SPECIES}
    return rows+active, diffs


def plot(fields):
    out = ['<svg xmlns="http://www.w3.org/2000/svg" width="1140" height="780" viewBox="0 0 1140 780">',
           '<rect width="1140" height="780" fill="#f2f6f7"/>',
           '<g fill="#163448" font-family="sans-serif" font-size="16">',
           '<text x="24" y="32" font-size="22">C3 synthetic ocean · conditional minus uniform (nmol/kg liquid)</text>',
           '<text x="24" y="60">North exports particles. South receives dissolved rock loads. Grey indicates land.</text>']
    for row,e in enumerate(SPECIES):
        lo = min(min(d.values()) for d in fields[e])*1000
        hi = max(max(d.values()) for d in fields[e])*1000
        for col,data in enumerate(fields[e]):
            x,y = 24+col*565, 105+row*332
            title = "Before C3" if col == 0 else "After C3 · 1 h"
            out.append(f'<text x="{x}" y="{y-11}">{e} · {title}</text>')
            out.append(f'<rect x="{x}" y="{y}" width="512" height="256" fill="#c6ced1"/>')
            fills = {}
            for i,val in sorted(data.items()):
                z = val*1e3
                ramp = (27,86,154) if z < 0 else (182,68,13)
                t = z/lo if z < 0 else z/hi
                color = "#"+"".join(f"{round(250+(v-250)*t):02x}" for v in ramp)
                fills.setdefault(color, []).append(f"M{x+8*(i%64)} {y+8*(i//64)}h8v8h-8Z")
            for color, shapes in sorted(fills.items()):
                out.append(f'<path fill="{color}" d="{"".join(shapes)}"/>')
            out.append(f'<text x="{x}" y="{y+281}" fill="#1b569a">Blue {lo:.5g}</text>')
            out.append(f'<text x="{x+194}" y="{y+281}">White 0</text>')
            out.append(f'<text x="{x+342}" y="{y+281}" fill="#b6440d">Orange +{hi:.5g}</text>')
    out.append('</g></svg>')
    return "\n".join(out)+"\n"


def main():
    rows, fields = experiment(0)
    require((rows, fields) == experiment(1), "SDK mode mismatch")
    out = io.StringIO()
    table = csv.writer(out, lineterminator="\n")
    table.writerow(rows[0].keys())
    for r in rows:
        table.writerow([format(v,".13g") if isinstance(v,float) else v for v in r.values()])
    for name, data in (("balance.csv", out.getvalue()), ("map.svg", plot(fields))):
        path = ROOT/name
        if "--write" in sys.argv:
            path.write_text(data)
        require(data == path.read_text(), "horizontal comparison "+name)
    print("C3 map: both modes, unchanged and conditional, 1 h")


if __name__ == "__main__":
    main()
