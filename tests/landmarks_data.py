"""The famous buildings of examples/planet/Landmarks.h have their models, and the models are sound (docs/landmarks.md)."""
import pathlib
import re
import struct
import sys
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
MODELS = ROOT / 'examples/world/landmarks'
table = (ROOT / 'examples/planet/Landmarks.h').read_text(encoding='utf-8')
stuffs = re.findall(r"'(\w+)'", re.search(r"STUFFS = \((.*?)\)", (ROOT / 'tools/landmarks/kit.py').read_text(encoding='utf-8'), re.S).group(1))
rows = re.findall(r'Landmark\{"(\w+)",([-\d.]+),([-\d.]+),([-\d.]+),([-\d.]+),([-\d.]+)f(?:,true)?\}', table)
errors = []
check = lambda ok, text: ok or errors.append(text)
check(len(rows) == len(re.findall(r'^\s*Landmark\{"', table, re.M)) >= 12, 'a row of the table is written otherwise')
check(len({r[:3] for r in rows}) == len(rows), 'a place comes twice')      # twins may share a model

for name, lat, lon, turn, clear, flood in rows:
    check(abs(float(lat)) < 85 and abs(float(lon)) <= 180 and 0 <= float(flood) <= 2, f'{name}: place')
    before = None
    for detail in range(5):
        path = MODELS / f'{name}-{detail}.bin'
        if not path.exists():
            errors.append(f'{path.name} is missing'); continue
        raw = zlib.decompress(path.read_bytes()); points, corners = struct.unpack_from('<II', raw, 4); box = struct.unpack_from('<7f', raw, 12)
        check(raw[:4] == b'GLMK' and len(raw) == 40 + points * 20 + corners * 4, f'{path.name}: size')
        check(corners % 3 == 0 and corners > 0, f'{path.name}: corners')
        index = memoryview(raw)[40 + points * 20:].cast('I') if sys.byteorder == 'little' else struct.unpack_from(f'<{corners}I', raw, 40 + points * 20)
        check(max(index) < points, f'{path.name}: a corner points outside')
        check(max(raw[46 + 8 * i] for i in range(points)) < len(stuffs), f'{path.name}: an unknown stuff')
        check(1 < box[6] < 900 and all(0 < h < 450 for h in box[3:6]), f'{path.name}: its box {box}')
        check(before is None or corners <= before[0], f'{path.name}: more triangles than the closer one')
        check(before is None or abs(box[6] - before[1]) < (.16 if detail == 4 else .06) * box[6], f'{path.name}: another height than the closer one')
        before = corners, box[6]
    check(before is not None and before[0] <= 3 * 16000, f'{name}: the far shape is too heavy')
known = {r[0] for r in rows}
check(not [p.name for p in MODELS.glob('*.bin') if p.name.rsplit('-', 1)[0] not in known], 'a model without a place')
check(all((MODELS / f'{s}.webp').exists() for s in stuffs), 'a stuff is missing')
print('\n'.join(errors) or f'{len(rows)} buildings, {sum(p.stat().st_size for p in MODELS.iterdir()) / 1e6:.0f} MB')
sys.exit(bool(errors))
