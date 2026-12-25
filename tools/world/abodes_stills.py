#!/usr/bin/env python3
"""Pictures of settlements on their own ground without a browser: builds examples/world/abodes_stills.cpp and calls it.
   AIVERSE_ROOT=... python3 abodes_stills.py WORK [worlds.json PLANET OUT.jpg ERA MATERIAL PEOPLE X Y Z TO_X TO_Y TO_Z ...]
Without a planet only builds. Needs EGL and GLES (apt libegl-dev libgles-dev), Pillow; WORK/matter holds the opened pictures of the stuffs."""
import concurrent.futures as cf, os, pathlib, re, subprocess, sys

root = pathlib.Path(__file__).resolve().parents[2]; engine = pathlib.Path(os.environ['AIVERSE_ROOT']); work = pathlib.Path(sys.argv[1]).resolve(); (work / 'matter').mkdir(parents=True, exist_ok=True)
WHAT = [engine / f'engine/{s}.cpp' for s in ('gfx/gl/GfxGL', 'data/Json', 'data/JsonCompose', 'core/Fixed')]


def build():
    old = lambda o, *of: not o.exists() or any(o.stat().st_mtime < p.stat().st_mtime for p in of)
    mine = [p for d in ('examples/world', 'examples/planet', 'src') for p in (root / d).glob('*') if p.suffix in ('.h', '.inc')]; jobs = [(s, work / f'{s.stem}.o') for s in WHAT if old(work / f'{s.stem}.o', s)]
    for s, on in ((root / 'examples/world/abodes_stills.cpp', mine), (root / 'examples/planet/Open.cpp', [])):
        if old(work / f'{s.stem}.o', s, *on): jobs.append((s, work / f'{s.stem}.o'))
    make = lambda j: subprocess.run(['c++', '-std=c++20', '-O2', '-w', f'-I{engine}', f'-I{root}', f'-I{root}/src', '-c', str(j[0]), '-o', str(j[1])], check=True)
    with cf.ThreadPoolExecutor(os.cpu_count()) as pool: list(pool.map(make, jobs))
    if jobs or not (work / 'abodes').exists():        # what of the engine is never called here stays unresolved
        subprocess.run(['c++', *[str(work / f'{s.stem}.o') for s in WHAT], str(work / 'abodes_stills.o'), str(work / 'Open.o'), '-Wl,--unresolved-symbols=ignore-all', '-lEGL', '-lGLESv2', '-lpthread', '-o', str(work / 'abodes')], check=True)
    for name in re.findall(r'\{"(\w+)",', re.search(r'kSheets\{\{(.*?)\}\};', (root / 'examples/world/Matter.h').read_text(), re.S)[1]):
        for k in ('_form', '_look'):
            to = work / 'matter' / f'{name}{k}.raw'
            if not to.exists():
                from PIL import Image
                to.write_bytes(Image.open(root / f'examples/world/materials/{name}{k}.webp').convert('RGBA').tobytes())


if __name__ == '__main__':
    build()
    if len(sys.argv) > 2: sys.exit(subprocess.run([str(work / 'abodes'), *sys.argv[2:]], env={**os.environ, 'EGL_PLATFORM': 'surfaceless', 'MATTER': str(work / 'matter')}).returncode)
