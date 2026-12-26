#!/usr/bin/env python3
"""Chooses the plants of the invented planets of a list beforehand (docs/verdure.md).

    tools/verdure/sow.py SOW [SYSTEMS.json] [ID ...]      SOW: the program of tools/verdure/sow.cpp

Without names: every planet of the list whose own plants are drawn. Writes examples/world/ready/ID.plants.txt.
"""
import json, pathlib, subprocess, sys, tempfile

root = pathlib.Path(__file__).resolve().parents[2]


def planets(x):
    if isinstance(x, dict):
        n = x.get('numbers')
        if 'id' in x and isinstance(n, dict) and n.get('make') and (n.get('plants') or {}).get('canopy'):
            yield x
        for v in x.values():
            yield from planets(v)
    elif isinstance(x, list):
        for v in x:
            yield from planets(v)


def main():
    words = sys.argv[2:]
    path = words.pop(0) if words and words[0].endswith('.json') else root / 'examples/site/alien/systems.json'
    with tempfile.TemporaryDirectory() as at:
        jobs = []
        for p in planets(json.loads(pathlib.Path(path).read_text())):
            n, plants = p['numbers'], p['numbers']['plants']
            # As world.js does: animals bring plants of the planet's own; its woods with glades are not planted yet.
            grows = plants.get('generated') or plants.get('generated') is None and p.get('animals') and n.get('stage') == 'animals'
            if (p['id'] not in words) if words else (not grows or plants.get('glade')):
                continue
            file = pathlib.Path(at) / (p['id'] + '.json')
            file.write_text(json.dumps({**n, 'plants': {**plants, 'generated': True}}))
            jobs.append(f"{p['id']}={file}")
        return subprocess.run([sys.argv[1], str(root / 'examples/world/ready'), *jobs]).returncode if jobs else 'no such planet'


sys.exit(main())
