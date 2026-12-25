"""The famous buildings of examples/planet/Landmarks.h have their models, and the models are sound (docs/landmarks.md)."""
import pathlib
import re
import struct
import sys
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
MODELS = ROOT / 'examples/world/landmarks'
table = (ROOT / 'examples/planet/Landmarks.h').read_text(encoding='utf-8')
# Squares of ruins stand in files of their own (tools/places/land/pack.py).
table = re.sub(r'#include "(\w+Squares\.inc)"', lambda m: (ROOT / 'examples/planet' / m[1]).read_text(encoding='utf-8'), table)
rows = re.findall(r'Landmark\{"(\w+)",([-\d.]+),([-\d.]+),([-\d.]+),([-\d.]+),([-\d.]+)f(?:,[-\d.]+)?\}', table)
STUFFS = re.findall(r"'(\w+)'", re.search(r"STUFFS = \((.*?)\)", (ROOT / 'tools/landmarks/kit.py').read_text(encoding='utf-8'), re.S).group(1))
errors = []
check = lambda ok, text: ok or errors.append(text)
check(len(rows) == len(re.findall(r'^\s*Landmark\{"', table, re.M)) >= 12, 'a row of the table is written otherwise')
check(len({r[:3] for r in rows}) == len(rows), 'a place comes twice')      # twins may share a model

for name, lat, lon, turn, clear, flood in rows:
    check(abs(float(lat)) < 85 and abs(float(lon)) <= 180 and -1 <= float(flood) <= 2, f'{name}: place')
    before = None; ruin = float(flood) < 0      # its heights are counted from the middle of the square
    for detail in range(5):
        path = MODELS / f'{name}-{detail}.bin'
        if not path.exists():
            errors.append(f'{path.name} is missing'); continue
        raw = zlib.decompress(path.read_bytes()); points, corners = struct.unpack_from('<II', raw, 4); box = struct.unpack_from('<7f', raw, 12)
        check(raw[:4] == b'GLMK' and len(raw) == 40 + points * 20 + corners * 4, f'{path.name}: size')
        check(corners % 3 == 0 and corners > 0, f'{path.name}: corners')
        index = memoryview(raw)[40 + points * 20:].cast('I') if sys.byteorder == 'little' else struct.unpack_from(f'<{corners}I', raw, 40 + points * 20)
        check(max(index) < points, f'{path.name}: a corner points outside')
        check(max(raw[46 + 8 * i] for i in range(points)) < len(STUFFS), f'{path.name}: an unknown stuff')
        check((-40 < box[6] < 60 if ruin else .3 < box[6] < 900) and all(0 < h < 1400 for h in box[3:6]), f'{path.name}: its box {box}')
        check(before is None or corners <= before[0], f'{path.name}: more triangles than the closer one')
        check(before is None or abs(box[6] - before[1]) < (4. if ruin else max(1., (.16 if detail == 4 else .06) * box[6])), f'{path.name}: another height than the closer one')
        before = corners, box[6]
    check(before is not None and before[0] <= 3 * 16000, f'{name}: the far shape is too heavy')
known = {r[0] for r in rows}
check(not [p.name for p in MODELS.glob('*.bin') if p.name.rsplit('-', 1)[0] not in known], 'a model without a place')
check(all((MODELS / f'{s}.webp').exists() for s in STUFFS), 'a stuff is missing')
# The same for the cards of phones, tools/world/etc.py: all levels of its pictures, sixteen bytes for four by four texels.
def etc(path, side, pictures):
    b = zlib.decompress(path.read_bytes()); size = sum(max((side >> l) + 3 >> 2, 1) ** 2 * 16 for l in range(side.bit_length()))
    return b[:4] == b'ETC2' and struct.unpack('<HH', b[4:8]) == (side, pictures) and len(b) == 8 + pictures * size
check(all(etc(MODELS / f'{s}.etc', 512, 2) for s in STUFFS), 'a packed stuff is missing or has another size')
check(all(etc(p.with_name(p.name.replace('_look.webp', '.etc')), 512, 2) for p in (MODELS.parent / 'materials').glob('*_look.webp')), 'a packed material of the ground is missing or has another size')
check(all(etc(p.with_suffix('.etc'), 256, 2) for p in (MODELS.parent / 'town').glob('*.webp')), 'a packed front is missing or has another size')
check(all(etc(p.with_suffix('.etc'), 512, 2) for p in (MODELS.parent / 'town/street').glob('*.webp')), 'a packed picture of the street is missing or has another size')
shader = (ROOT / 'examples/world/Stuffs.h').read_text(encoding='utf-8'); page = (ROOT / 'examples/world/ground-worker.js').read_text(encoding='utf-8')
check(f'kStuffs={len(STUFFS)}' in shader and f"STUFFS = '{' '.join(STUFFS)}'" in page, 'the stuffs of the shader or of the page are others')
print('\n'.join(errors) or f'{len(rows)} buildings, {sum(p.stat().st_size for p in MODELS.iterdir()) / 1e6:.0f} MB')
sys.exit(bool(errors))
