"""Q1 tile maps. No assets, mutable caches, floating point or process RNG."""
from binascii import crc32
from hashlib import shake_256
from math import isqrt
from struct import pack
from zlib import adler32

from . import traits


SIZE = 64
_MASK = SIZE - 1


def _chunk(tag, data):
    return pack(">I", len(data)) + tag + data + pack(">I", crc32(tag + data))


def _png(pixels):
    """RGB8, filter 0, one final stored block. No compressor heuristics."""
    stride = 3 * SIZE
    scan = b"".join(b"\0" + pixels[i:i+stride] for i in range(0, len(pixels), stride))
    n = len(scan)
    stream = (b"\x78\x01\x01" + pack("<HH", n, n ^ 65535) + scan
              + pack(">I", adler32(scan)))
    header = pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + _chunk(b"IHDR", header)
            + _chunk(b"IDAT", stream) + _chunk(b"IEND", b""))


def _srgb(v):
    # Linear modulation v/255, v >= 128. Compare exact half-code thresholds
    # on the nonlinear branch of 1.055 * L**(5/12) - .055.
    lo, hi = 0, 255
    target = v**5 * (211 * 255)**12
    while lo < hi:
        q = (lo + hi) // 2
        if target >= 255**5 * (200*q + 100 + 11*255)**12:
            lo = q + 1
        else:
            hi = q
    return lo


_SRGB = tuple(_srgb(v) for v in range(128, 256))


def _wave(x, period):
    """Integer triangular wave, [0, 32], with period dividing the tile."""
    return abs(2*(x % period) - period) * 32 // period


def _pattern(cover, x, y, grain):
    """Relative height. X follows U, Y follows V. Use periodic lattice cells."""
    if cover == "bark":
        ridge = x + _wave(y, 32)//9 + _wave(y+x*2, 64)//12
        return _wave(ridge, 8) + _wave(x*2+y//4, 16)//3 + grain
    if cover == "leaf":
        d = abs(x-32)
        vein = max(0, 3-d)*9 + max(0, _wave(y+d//2, 8)-22)
        return vein + (32-d)//3 + grain//3
    if cover == "scales":
        # Stagger the overlapping arcs by half a cell in successive rows.
        def rim(shift):
            u = (x + shift) % 16 - 8
            return (y + shift - u*u//9) % 16
        return max(rim(0), rim(8))*3 + grain//2
    if cover == "fur":
        return _wave(x+y//4+_wave(y, 32)//12, 4)//2 + _wave(3*x+y, 16)//3 + grain
    if cover == "feathers":
        d = abs(x % 32 - 16)
        return max(0, 2-d)*13 + _wave(y+d, 8)//2 + grain//2
    if cover == "cloth":
        warp, weft = _wave(x, 8), _wave(y, 8)
        return ((warp*2+weft) if (x//4+y//4)%2 else (weft*2+warp))//3 + grain//3
    if cover == "ribs":
        return _wave(x, 16) + grain//4
    if cover == "chitin":
        u = abs((x + 8*(y//16)) % 16 - 8)
        v = abs(y % 16 - 8)
        return max(0, 24-max(3*u, u+3*v)) + grain//3
    if cover == "shell":
        return _wave(y+_wave(x, 32)//4, 16)//2 + _wave(y, 4)//6 + grain//4
    if cover == "skin":
        return grain + _wave(2*x+y, 16)//6 + _wave(x-2*y, 16)//6
    if cover == "mucous":
        return _wave(x+_wave(y, 64)//2, 32)//3 + _wave(x+y, 64)//4 + grain//6
    if cover == "smooth":
        return _wave(x+y, 32)//8 + grain//5
    raise ValueError("unimplemented cover")


def _normal(dx, dy):
    # Central differences span two texels. Positive height projects outward.
    z = 64
    length = isqrt((dx*dx + dy*dy + z*z) << 32)
    return tuple(((length + (v << 16))*255 + length)//(2*length) for v in (dx,dy,z))


def build(cover, seed):
    """Emit sRGB modulation, linear PBR and linear tangent normals, in order."""
    cover = traits.validate_cover(cover)
    seed = traits.validate_seed(seed)
    stream = shake_256(b"ms10q/1\0"+cover.encode("ascii")+pack(">I", seed)).digest(SIZE*SIZE+2)
    x0, y0 = stream[:2]
    h = [[_pattern(cover, (x+x0)&_MASK, (y+y0)&_MASK, stream[2+y*SIZE+x] >> 4)
          for x in range(SIZE)] for y in range(SIZE)]
    color, mr, normal = bytearray(), bytearray(), bytearray()
    for y, row in enumerate(h):
        for x, height in enumerate(row):
            # Leave tint to the vertex. Fixed neutral modulation in linear light.
            linear = 136 + height*2
            c = _SRGB[linear-128]
            color.extend((c,c,c))
            mr.extend((255, 254-height, 0))
            normal.extend(_normal(row[x-1]-row[(x+1)&_MASK],
                                  h[y-1][x]-h[(y+1)&_MASK][x]))
    return {"baseColor": _png(color), "metallicRoughness": _png(mr), "normal": _png(normal)}
