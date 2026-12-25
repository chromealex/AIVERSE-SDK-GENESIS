"""Sample the whole Copernicus region on one uniform grid from the verified SLDEM crop.

The flight builds a single STRATA mesh from this grid; STRATA streams its
clusters wherever the camera looks, so no point of the region is special.
"""
# GPU-TWIN: exempt — optional offline data preparation.
import argparse
import hashlib
from pathlib import Path
import numpy as np

SIZE = 2049  # vertices per side across +-3 degrees, about 89 m spacing


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    raw = (args.data / "copernicus.f32").read_bytes()
    if hashlib.sha256(raw).hexdigest() != "b3ca6aac6a84fc0d8439337b5a9d1d8840c929b99836e84ebf9a2a7362555024":
        raise SystemExit("V1 SLDEM cache mismatch")
    z = np.frombuffer(raw, "<f4").reshape(7168, 8192)
    t = np.linspace(-1, 1, SIZE)
    out = np.empty((SIZE, SIZE), "<i2")
    for row in range(SIZE):
        u = (7.92 + 3*t) * 512 - .5
        v = np.full(SIZE, (6.38 + 3*t[row]) * 512 - .5)
        i = u.astype(int)
        j = v.astype(int)
        a, b = u-i, v-j
        h = ((1-a)*z[j, i] + a*z[j, i+1])*(1-b) + ((1-a)*z[j+1, i] + a*z[j+1, i+1])*b
        out[row] = np.rint(h * 2)
    packed = out.tobytes()
    print("Region grid", SIZE, "in half metres", hashlib.sha256(packed).hexdigest())
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "region.i16").write_bytes(packed)


if __name__ == "__main__":
    main()
