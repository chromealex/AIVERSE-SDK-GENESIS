"""Sample a finite landing grid from the verified regional V1 elevation raster."""
import argparse
import hashlib
from pathlib import Path
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    raw = (args.data / "copernicus.f32").read_bytes()
    if hashlib.sha256(raw).hexdigest() != "b3ca6aac6a84fc0d8439337b5a9d1d8840c929b99836e84ebf9a2a7362555024":
        raise SystemExit("V1 SLDEM cache mismatch")
    z = np.frombuffer(raw, "<f4").reshape(7168, 8192)
    x = np.arange(-256, 257) / 256
    t = x * (.015 + .985 * np.abs(x)**1.4)
    u, v = np.meshgrid((7.92 + 3*t) * 512 - .5, (6.38 + 3*t) * 512 - .5)
    i = u.astype(int)
    j = v.astype(int)
    a, b = u-i, v-j
    h = ((1-a)*z[j,i] + a*z[j,i+1])*(1-b) + ((1-a)*z[j+1,i] + a*z[j+1,i+1])*b
    # Match the source quantization of half metres before interpolation.
    packed = np.rint(h * 2).astype("<i2").tobytes()
    print("Landing grid in half metres", hashlib.sha256(packed).hexdigest())
    (args.out / "landing.i16").write_bytes(packed)


if __name__ == "__main__":
    main()
