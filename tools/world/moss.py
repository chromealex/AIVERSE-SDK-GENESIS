#!/usr/bin/env python3
"""Moss of the engine's Terra for the page: examples/world/plants/moss.bin, read by examples/world/Moss.h.

    python3 tools/world/moss.py AIVERSE_ROOT examples/world/plants/moss.bin

The three forms (cushion, creeping mat, turf) come from tuft() of tools/renderbench/arbor_moss.py; only the leaflets are made shorter and wider (LEAF). There they grow
on the bark of the museum's oak; here on a level plate, and the scene lays them along its own ground. A leaflet is written as
its middle line and its width, the scene makes the triangles again. Needs numpy.

MOS1, u32 forms; for each: u32 leaflets, u32 corners of the mat, u32 its indices, f32 reach, f32 height, f32 colour[3];
leaflet, 28 bytes: 4 points of i16[3] (micrometres; y up), i8[3] half width (kWide / 127), u8 tone (128: the colour of the form);
corner of the mat, 12 bytes: i16[3], i8[3] normal, u8 tone, u16 0; then u16 indices, padded to 4 bytes.
"""
import struct
import sys
from pathlib import Path

import numpy as np

WIDE = .0008      # metres
SEEDS = {"cushion": 5, "creeping": 3, "turf": 9}
# On the oak the leaflets are seen from an arm's length; at a centimetre so long and narrow a leaflet reads as a blade of grass.
# (length, width) against the generator's: most mosses have leaves two or three times as long as wide that overlap along the shoot.
LEAF = {"cushion": (.60, 1.75), "creeping": (.62, 1.6), "turf": (.80, 1.15)}


def upright(p):
    """The generator's plate faces z; the scene's up is y."""
    return np.column_stack((p[:, 0], p[:, 2], -p[:, 1]))


def place(p):
    """The same for a place: the plate itself lies at 1."""
    return upright(p-np.array([0., 0., 1.]))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    sys.path.insert(0, str(Path(sys.argv[1])/"tools/renderbench"))
    from arbor_moss import FORMS, tuft

    plate = np.array([[-1., -1., 1.], [1., -1., 1.], [1., 1., 1.], [-1., 1., 1.]])      # it looks for bark at z above zero
    faces = np.array([[0, 1, 2], [0, 2, 3]])
    micro = lambda p: np.clip(np.round(p*1e6), -32767, 32767).astype("<i2")
    out = [struct.pack("<4sI", b"MOS1", len(FORMS))]
    for form in FORMS:
        tiers, _ = tuft(plate, faces, np.zeros(2), form, SEEDS[form])
        colour = np.asarray(FORMS[form][6])
        tone = lambda c: np.clip(np.round((c/colour).mean(1)*128), 0, 255).astype("u1")
        (p, _, _, c), _ = tiers[0]
        leaf = p.reshape(-1, 7, 3)
        line = np.stack(((leaf[:, 0]+leaf[:, 1])/2, (leaf[:, 2]+leaf[:, 3])/2, (leaf[:, 4]+leaf[:, 5])/2, leaf[:, 6]), 1)
        half = (leaf[:, 3]-leaf[:, 2])/2*LEAF[form][1]
        line = line[:, :1]+(line-line[:, :1])*LEAF[form][0]
        # The tone of the tip over 1.24, its share in the generator's own ladder of tones along a leaflet.
        shade = tone(c.reshape(-1, 7, 3)[:, 6]/1.24)
        order = np.random.default_rng(1).permutation(len(leaf))      # any first part of them is a thinner tuft
        rows = np.zeros(len(leaf), dtype=[("p", "<i2", 12), ("w", "i1", 3), ("t", "u1")])
        rows["p"] = micro(place(line.reshape(-1, 3))).reshape(-1, 12)
        rows["w"] = np.clip(np.round(upright(half)/WIDE*127), -127, 127)
        rows["t"] = shade
        p, n, f, c = tiers[2][0]
        mat = np.zeros(len(p), dtype=[("p", "<i2", 3), ("n", "i1", 3), ("t", "u1"), ("o", "<u2")])
        mat["p"] = micro(place(p))
        mat["n"] = np.round(upright(n)*127)
        mat["t"] = tone(c)
        index = np.asarray(f).ravel().astype("<u2")
        all_ = place(line.reshape(-1, 3))
        out.append(struct.pack("<3I5f", len(rows), len(mat), len(index), float(np.quantile(np.hypot(all_[:, 0], all_[:, 2]), .98)), float(all_[:, 1].max()), *colour))
        out += [rows[order].tobytes(), mat.tobytes(), index.tobytes(), b"\0\0"*(len(index) % 2)]
        print(f"{form}: {len(rows)} leaflets, mat {len(mat)}/{len(index)//3}, {all_[:, 1].max()*1000:.1f} mm high, reach {np.hypot(all_[:, 0], all_[:, 2]).max()*1000:.1f} mm")
    data = b"".join(out)
    Path(sys.argv[2]).write_bytes(data)
    print(len(data), "bytes")


if __name__ == "__main__":
    main()
