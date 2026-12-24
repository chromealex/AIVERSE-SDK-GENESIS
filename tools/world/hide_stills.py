#!/usr/bin/env python3
"""Pictures of hides close up without a browser: builds examples/world/hide_stills.cpp and calls it.
   AIVERSE_ROOT=... python3 hide_stills.py WORK [NAME|systems.json#PLANET#NUMBER METRES AROUND UP ALONG SLANT WIDTH HEIGHT]
Without a body only builds. NAME: a file of examples/world/animals or bygone. The picture is WORK/<name>-<cm>.jpg. Needs EGL and GLES (apt libegl-dev libgles-dev), Pillow."""
import concurrent.futures as cf, gzip, os, pathlib, struct, subprocess, sys

root = pathlib.Path(__file__).resolve().parents[2]; engine = pathlib.Path(os.environ['AIVERSE_ROOT']); work = pathlib.Path(sys.argv[1]).resolve(); work.mkdir(parents=True, exist_ok=True)
WHAT = [engine / f'engine/{s}.cpp' for s in ('render/Model', 'render/ModelGltf', 'render/ModelClips', 'render/Animation', 'render/AnimationRig', 'render/TextureCodec', 'gfx/gl/GfxGL', 'data/Json', 'data/JsonCompose', 'pack/PackCrypto')]


def build():
    old = lambda o, *of: not o.exists() or any(o.stat().st_mtime < p.stat().st_mtime for p in of)
    mine = [*(root / 'examples/world').glob('*.h'), *(root / 'examples/planet').glob('*.h'), *(root / 'src').glob('*.h')]; jobs = [(s, work / f'{s.stem}.o') for s in WHAT if old(work / f'{s.stem}.o', s)]
    for s, on in ((root / 'examples/world/hide_stills.cpp', mine), (root / 'examples/planet/Open.cpp', [])):
        if old(work / f'{s.stem}.o', s, *on): jobs.append((s, work / f'{s.stem}.o'))
    make = lambda j: subprocess.run(['c++', '-std=c++20', '-O1', '-w', f'-I{engine}', f'-I{root}', f'-I{root}/src', '-c', str(j[0]), '-o', str(j[1])], check=True)
    with cf.ThreadPoolExecutor(os.cpu_count()) as pool: list(pool.map(make, jobs))
    if jobs or not (work / 'hide').exists():        # what of the engine is never called here stays unresolved
        subprocess.run(['c++', *[str(work / f'{s.stem}.o') for s in WHAT], str(work / 'hide_stills.o'), str(work / 'Open.o'), '-Wl,--unresolved-symbols=ignore-all', '-lEGL', '-lGLESv2', '-lpthread', '-o', str(work / 'hide')], check=True)


def body(name):
    if '#' in name: return name
    from PIL import Image
    folder = next(f for f in (root / 'examples/world/animals', root / 'examples/world/bygone') if (f / f'{name}.glb.gz').exists())
    if not (work / f'{name}.glb').exists():
        for i, tail in enumerate(('', '.n', '.m')):
            p = Image.open(folder / f'{name}{tail}.webp').convert('RGBA'); (work / f'{name}.{i}').write_bytes(struct.pack('<II', *p.size) + p.tobytes())
        (work / f'{name}.glb').write_bytes(gzip.open(folder / f'{name}.glb.gz').read())
    return str(work / name)


if __name__ == '__main__':
    build()
    if len(sys.argv) > 2:
        name, rest = sys.argv[2], sys.argv[3:]; out = work / f"{name.split('/')[-1].replace('#', '-')}-{round(float(rest[0]) * 1000) if rest else 3000}mm.jpg"
        subprocess.run([str(work / 'hide'), body(name), str(out), *rest], check=True, env={**os.environ, 'EGL_PLATFORM': 'surfaceless'})
