#!/usr/bin/env python3
"""Add recorded WebGPU programs to a WGSL pack with naga, on hosts without Tint.

Input: a pack that wgsl_pack.py or this script wrote, and a corpus directory of the
engine recorder (<fnv>.vert.glsl, <fnv>.frag.glsl, <vertex>-<fragment>.pair). Pairs
that the pack already holds are skipped. naga reads separate images and samplers
only, so combined samplers are split into the binding pairs of the engine contract.

    python3 wgsl_naga.py --pack old.wgslpack --corpus $CORPUS --out new.wgslpack \\
        --glsl-tool $BUILD/aiverse_glsl_webgpu_spv --naga naga
"""
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

SAMPLER = re.compile(r"layout\s*\([^)]*?binding\s*=\s*(\d+)\s*\)\s*uniform\s+(?:(?:lowp|mediump|highp)\s+)?"
                     r"sampler(2DArray|2D|Cube)(Shadow)?\s+(\w+)\s*;")
BINDING = re.compile(r"^@group\(\d+\) @binding\(\d+\) *\nvar(?:<[^>]*>)? (\w+):[^\n]*\n", re.M)


def split(match):
    slot, shape, shadow, name = match.group(1), match.group(2), match.group(3) or "", match.group(4)
    return (f"layout(set = 0, binding = {slot}) uniform texture{shape} {name}_image;\n"
            f"layout(set = 1, binding = {slot}) uniform sampler{shadow} {name}_sampler;\n"
            f"#define {name} sampler{shape}{shadow}({name}_image, {name}_sampler)\n")


def read(path):
    data = path.read_bytes()
    at = data.index(b"\n") + 1
    head, modules, records = data[:at], [], []
    if head != b"AIVERSE-WGSL 2\n":
        raise SystemExit("Unsupported WGSL pack")
    while at < len(data):
        end = data.index(b"\n", at)
        line = data[at:end]
        at = end + 1
        if line.startswith(b"M "):
            size = int(line[2:])
            modules.append(data[at:at + size])
            at += size
        else:
            records.append(line)
    return head, modules, records


def run(*command):
    result = subprocess.run([str(part) for part in command], capture_output=True, text=True)
    if result.returncode:
        raise SystemExit(f"{Path(command[0]).name}: {(result.stderr + result.stdout)[:1200]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", type=Path, required=True)
    parser.add_argument("--corpus", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--glsl-tool", required=True)
    parser.add_argument("--naga", default="naga")
    args = parser.parse_args()
    head, modules, records = read(args.pack)
    known = {tuple(r.decode().split()[1:3]) for r in records if r.startswith(b"P ")}
    index = {text: i for i, text in enumerate(modules)}
    added = 0
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        for marker in sorted(args.corpus.glob("*.pair")):
            keys = tuple(marker.stem.split("-"))
            if keys in known:
                continue
            for key, stage in zip(keys, ("vert", "frag")):
                source = (args.corpus / f"{key}.{stage}.glsl").read_text()
                (work / stage).write_text(SAMPLER.sub(split, source))
            run(args.glsl_tool, "pair", work / "vert", work / "frag", work / "vert.spv", work / "frag.spv")
            numbers = []
            for stage in ("vert", "frag"):
                target = work / f"{stage}.wgsl"
                # The GLSL tool has already turned clip space to the WebGPU convention.
                run(args.naga, "--keep-coordinate-space", work / f"{stage}.spv", target)
                text = target.read_text()
                # Unused declarations count against the binding limits.
                text = BINDING.sub(lambda m: m.group(0) if len(re.findall(rf"\b{m.group(1)}\b", text)) > 1 else "", text)
                body = ("diagnostic(off,derivative_uniformity);\n" + re.sub(r"\n\s+", "\n", text)).encode()
                if body not in index:
                    index[body] = len(modules)
                    modules.append(body)
                numbers.append(index[body])
            records.append(f"P {keys[0]} {keys[1]} {numbers[0]} {numbers[1]}".encode())
            added += 1
    args.out.write_bytes(head + b"".join(b"M %d\n" % len(m) + m for m in modules) +
                         b"".join(r + b"\n" for r in records))
    print(f"{args.out.name}: {added} programs added, {len(records)} in all, {args.out.stat().st_size} bytes")


if __name__ == "__main__":
    sys.exit(main())
