"""Prepare the whole-Moon base grid from the LOLA LDEM_16 global DEM.

LDEM_16 (LOLA GDR v3.1, 16 pixels per degree, about 1.9 km at the equator)
is the single source of the base mesh. The flight builds one STRATA mesh from
this grid and streams its clusters wherever the camera looks.

Output: docs/lunar/v5/globe.i16, 2880 rows (north to south) by 5760 columns
(longitude -180 to +180, cell centres), little-endian int16 half metres above
the 1737.4 km reference sphere, the same units as LDEM_16 and region.i16.
"""
# GPU-TWIN: exempt — optional offline data preparation.
import argparse
import hashlib
import urllib.request
from pathlib import Path
import numpy as np

URL = "https://imbrium.mit.edu/DATA/LOLA_GDR/CYLINDRICAL/IMG/LDEM_16.IMG"
SHA256 = "a511e40d7a3ea3275945b4da2a1df377133264fab0be94b7434b1cf8907254cb"
LINES, SAMPLES = 2880, 5760


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="LDEM_16.IMG already downloaded")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    raw = args.source.read_bytes() if args.source else urllib.request.urlopen(URL).read()
    if hashlib.sha256(raw).hexdigest() != SHA256:
        raise SystemExit("LDEM_16 checksum mismatch")
    z = np.frombuffer(raw, "<i2").reshape(LINES, SAMPLES)
    # Source columns start at longitude 0; the flight's charts start at -180.
    out = np.roll(z, -SAMPLES // 2, axis=1).astype("<i2")
    packed = out.tobytes()
    print("Globe grid", out.shape, hashlib.sha256(packed).hexdigest())
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "globe.i16").write_bytes(packed)


if __name__ == "__main__":
    main()
