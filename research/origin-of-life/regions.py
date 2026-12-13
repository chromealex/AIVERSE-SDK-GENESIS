"""Read-only, post-hoc C2 and C6 views of an example trajectory."""
import json
from pathlib import Path


def components(rows, threshold=0.35):
    """Connected arcs on the exchanging ring with an outside, including wrap."""
    n = len(rows)
    mask = [sum(row[1:]) >= threshold for row in rows]
    for i, inside in enumerate(mask):
        if inside and not mask[i-1]:
            arc = [i]
            while mask[(arc[-1]+1) % n]:
                arc.append((arc[-1]+1) % n)
            yield arc


def units(packet):
    if packet["case"] != "open" or packet["schema"] != "C5/1":
        raise ValueError("expected open ring")
    old = {}
    n = packet["n"]
    for frame in packet["history"]:
        rows = frame["state"]
        current = {}
        for arc in components(rows):
            key = f'{frame["time"]}/{arc[0]}'
            current[key] = set(arc)
            overlap = [uid for uid, cells in old.items() if cells & current[key]]
            inside = [sum(rows[i][j] for i in arc)/n for j in range(5)]
            outside = set(range(n)) - current[key]
            bg = sum(sum(rows[i][1:]) for i in sorted(outside))/len(outside)
            yield dict(observation=key, time=frame["time"], cells=arc, overlaps=overlap,
                       origin="overlap" if overlap else "first_observation",
                       free=inside[0], components=inside[1:], stored=sum(inside[1:]),
                       outside_density=bg, parent=None, transmission_bits=None,
                       transferable_mass=None, transferable_work=None)
        old = current


if __name__ == "__main__":
    path = Path(__file__).with_name("example.json")
    print(json.dumps(list(units(json.loads(path.read_text()))), separators=(",", ":")))
