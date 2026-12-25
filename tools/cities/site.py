"""Puts what the other scripts made into the folder `cities` beside the viewer and writes its index. site.py CELLS OUT"""
import glob, os, re, shutil, struct, sys

src, out = sys.argv[1:3]
numbers = lambda files: sorted({tuple(map(int, re.fullmatch(r'(\d+)-(\d+)\.\w+', os.path.basename(f)).groups())) for f in files})
cells = [f for f in glob.glob(src + '/*/*.bin') if os.path.basename(os.path.dirname(f)) != 'net']
os.makedirs(out + '/cells', exist_ok=True)
for f in cells:
    shutil.copy(f, out + '/cells')
for d in ('net', 'over', 'world'):
    shutil.copytree(f'{src}/{d}', f'{out}/{d}', dirs_exist_ok=True)
a, b, c = numbers(cells), numbers(glob.glob(src + '/net/*.bin')), numbers(glob.glob(src + '/world/built/*.png'))
with open(out + '/index.bin', 'wb') as f:
    f.write(b'CTI1' + struct.pack('<3I', len(a), len(b), len(c)) + b''.join(struct.pack('<2H', *q) for q in a) + bytes(v for q in b + c for v in q))
size = sum(os.path.getsize(os.path.join(d, f)) for d, _, l in os.walk(out) for f in l)
print(len(a), 'cells', len(b), 'nets', len(c), 'squares', round(size / 1e6), 'MB')
