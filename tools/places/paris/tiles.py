"""Vector tiles of Overture Maps (saved by name as theme-x-y: base of zoom 13, buildings and transportation of zoom 14) read into metres from the Eiffel Tower:
a along the axis of the Champ de Mars to the Ecole militaire, b to its left. The same axes as in examples/planet/places/Relief.h."""
import math
import os
import struct

LAT, LON, TURN = 48.8582603, 2.2945005, math.radians(134.2)
METRE = 6378137 * math.pi / 180


def axis(e, n):
    return e * math.sin(TURN) + n * math.cos(TURN), -e * math.cos(TURN) + n * math.sin(TURN)


def east(a, b):
    """Back to metres east and north."""
    return a * math.sin(TURN) - b * math.cos(TURN), a * math.cos(TURN) + b * math.sin(TURN)


def number(b, p):
    v = s = 0
    while True:
        c = b[p]; p += 1; v |= (c & 127) << s; s += 7
        if c < 128:
            return v, p


def fields(b):
    p = 0
    while p < len(b):
        k, p = number(b, p); t = k & 7
        if t == 0:
            v, p = number(b, p)
        else:
            n, p = (8, p) if t == 1 else (4, p) if t == 5 else number(b, p); v = b[p:p + n]; p += n
        yield k >> 3, v


def packed(b):
    p, o = 0, []
    while p < len(b):
        v, p = number(b, p); o.append(v)
    return o


def value(b):
    for k, v in fields(b):
        return v.decode() if k == 1 else struct.unpack('<f', v)[0] if k == 2 else struct.unpack('<d', v)[0] if k == 3 else (v >> 1) ^ -(v & 1) if k == 6 else v


def place(z, x, y, extent):
    n = 2 ** z; m = 360 * METRE * math.cos(math.radians(LAT)) / n; u, v = (LON / 360 + .5) * n, (1 - math.asinh(math.tan(math.radians(LAT))) / math.pi) / 2 * n
    return lambda i, j: axis((x + i / extent - u) * m, (v - y - j / extent) * m)


def read(folder):
    """(theme, layer, properties, 1 points 2 lines 3 areas, rings) of everything in the folder; what two tiles share comes twice."""
    for f in sorted(os.listdir(folder)):
        theme, x, y = f.split('-')
        for k, layer in fields(open(os.path.join(folder, f), 'rb').read()):
            if k != 3:
                continue
            name, keys, values, features, extent = '', [], [], [], 4096
            for a, v in fields(layer):
                if a == 1: name = v.decode()
                elif a == 2: features.append(v)
                elif a == 3: keys.append(v.decode())
                elif a == 4: values.append(value(v))
                elif a == 5: extent = v
            at = place(13 if theme == 'base' else 14, int(x), int(y), extent)
            for q in features:
                d = dict(fields(q)); t, g = packed(d.get(2, b'')), packed(d.get(4, b'')); i = u = w = 0; rings = []
                while i < len(g):
                    c, n = g[i] & 7, g[i] >> 3; i += 1
                    for _ in range(n if c != 7 else 0):
                        u += (g[i] >> 1) ^ -(g[i] & 1); w += (g[i + 1] >> 1) ^ -(g[i + 1] & 1); i += 2
                        if c == 1:
                            rings.append([])
                        rings[-1].append(at(u, w))
                yield theme, name, {keys[t[j]]: values[t[j + 1]] for j in range(0, len(t), 2)}, d.get(3), rings
