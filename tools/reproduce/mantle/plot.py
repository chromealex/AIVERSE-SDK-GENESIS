"""Plot a vertical cut through the archived 3D experiment, using only CSV samples."""
import csv
from pathlib import Path
import math
import sys


def figure(rows):
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1040" height="620" viewBox="0 0 1040 620">',
             '<title>Europa | Local ocean and ice circulation in a creeping-flow experiment</title>',
             '<rect width="1040" height="620" fill="#081826"/>',
             '<g font-family="sans-serif" fill="#f3f6f7">',
             '<text x="42" y="46" font-size="26">Europa   /   Local circulation</text>',
             '<text x="42" y="76" font-size="16" fill="#b9cddd">Vertical section at y = 1/32   ·   Flow is normalised separately in each layer</text>']
    for i,layer in enumerate(["ocean","ice"]):
        cells = [r for r in rows if r["layer"]==layer and r["y"]=="0"]
        x0=42+500*i
        maxw=max(abs(float(r["w"])) for r in cells)
        peak=max(math.hypot(float(r["u"]),float(r["w"])) for r in cells)
        parts.append(f'<text x="{x0}" y="119" font-size="20">{layer.capitalize()}   /   peak |w| = {maxw:.3g}</text>')
        for r in cells:
            x=x0+27*int(r["x"])
            y=135+25*(15-int(r["z"]))
            u,w=float(r["u"]),float(r["w"])
            a=abs(w)/maxw
            end=(204,102,45) if w>0 else (39,148,185)
            color="#%02x%02x%02x"%tuple(round(lo+(hi-lo)*a**.6) for lo,hi in zip((22,47,63),end))
            parts.append(f'<rect x="{x}" y="{y}" width="27" height="25" fill="{color}"/>')
            size=math.hypot(u,w)
            if size>peak*.025:
                angle=math.degrees(math.atan2(-w,u))
                l=3+6*math.sqrt(size/peak)
                parts.append(f'<path d="M {-l:.2f} 0 H {l:.2f} l -3 -2 m 3 2 l -3 2" transform="translate({x+13.5} {y+12.5}) rotate({angle:.2f})" stroke="white" fill="none" stroke-width="1.25"/>')
    parts.extend(['<text x="42" y="570" font-size="16" fill="#efb996">Orange   /   rising</text>',
                  '<text x="240" y="570" font-size="16" fill="#79cdec">Blue   /   sinking</text>',
                  '<text x="542" y="570" font-size="16">Arrows   /   projected velocity</text>',
                  '<text x="42" y="600" font-size="14" fill="#b9cddd">Dimensionless fields on two 16³ grids. Ice receives the normalised ocean roof flux. No rotation or global currents.</text>',
                  '</g></svg>'])
    return "\n".join(parts)+"\n"


if __name__=="__main__":
    root=Path(sys.argv[1])
    with (root/"volume.csv").open(encoding="utf-8") as f:
        (root/"flow.svg").write_bytes(figure(list(csv.DictReader(f))).encode("utf-8"))
