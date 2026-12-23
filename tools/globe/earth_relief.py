#!/usr/bin/env python3
"""The packed heights of the site: relief.bin of the application (tools/desktop/relief.py) cut at a zoom, for the branch `relief`.

    earth_relief.py relief.bin OUT [--zoom 9]

OUT/index.bin (zlib): "GRL1", the last zoom (u8), how many files (u8), where each begins (u32 each); for every zoom one bit a tile, in the order of the
Hilbert curve: is it kept; for all kept tiles in that order their sizes (u16, all of them, then) and their sources (u8). OUT/0.bin, 1.bin..: the tiles one
after another, 99 MB each at most, for GitHub takes no more. Neighbours lie together, so one request brings several (examples/world/Relief.cpp)."""
import argparse, os, struct, zlib
import numpy as np

def curve(z, x, y):
    x, y = x.astype(np.int64), y.astype(np.int64); d = np.zeros(len(x), np.int64); s = 1 << z >> 1
    while s:
        a, c = (x & s) > 0, (y & s) > 0; d += s * s * ((3 * a.astype(np.int64)) ^ c.astype(np.int64)); x &= s - 1; y &= s - 1
        g = ~c & a; x[g] = s - 1 - x[g]; y[g] = s - 1 - y[g]; f = ~c; x[f], y[f] = y[f].copy(), x[f].copy(); s >>= 1
    return d

def main():
    p = argparse.ArgumentParser(); p.add_argument('source'); p.add_argument('out'); p.add_argument('--zoom', type=int, default=9); a = p.parse_args(); os.makedirs(a.out, exist_ok=True)
    b = np.memmap(a.source, np.uint8, 'r'); n = struct.unpack('<I', bytes(b[-8:-4]))[0]; assert bytes(b[-4:]) == b'RLF2'; e = len(b) - 8 - 17 * n
    keys, places, sizes, marks = (np.frombuffer(b[e + i * n:e + j * n], t) for i, j, t in ((0, 4, '<u4'), (4, 12, '<u8'), (12, 16, '<u4'), (16, 17, 'u1')))
    bits, order = [], []
    for z in range(a.zoom + 1):
        i = np.flatnonzero(keys >> 28 == z); k = keys[i].astype(np.int64); d = curve(z, k >> 14 & 16383, k & 16383); has = np.zeros(max(4 ** z, 8), np.uint8); has[d] = 1; bits.append(np.packbits(has, bitorder='little').tobytes()); order.append(i[np.argsort(d)])
    order = np.concatenate(order); assert sizes[order].max() < 65536; starts, at, f = [], 0, None
    for i in order.tolist():
        s = int(sizes[i])
        if f is None or at + s - starts[-1] > 99e6: f = open(f'{a.out}/{len(starts)}.bin', 'wb'); starts.append(at)
        f.write(b[int(places[i]):int(places[i]) + s].tobytes()); at += s
    raw = b'GRL1' + bytes([a.zoom, len(starts)]) + np.array(starts, '<u4').tobytes() + b''.join(bits) + sizes[order].astype('<u2').tobytes() + marks[order].tobytes(); packed = zlib.compress(raw, 9); open(f'{a.out}/index.bin', 'wb').write(packed)
    print(len(order), 'tiles', at, 'bytes in', len(starts), 'files, index', len(packed)); z = keys[order] >> 28; print('up to each zoom', [int(sizes[order][z <= q].sum()) for q in range(a.zoom + 1)])

main()
