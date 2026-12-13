"""Fetch the named NASA Exoplanet Archive PSCompPars subset. Python 3.10+."""
import csv
import hashlib
import io
import json
import re
import subprocess
import sys
from pathlib import Path
from urllib.parse import urljoin

NAMES = [f"TRAPPIST-1 {p}" for p in "bcdefgh"] + [
    "Proxima Cen b", "LHS 1140 b", "K2-18 b", "Kepler-186 f", "Kepler-452 b",
    "TOI-700 d", "TOI-700 e", "55 Cnc e", "WASP-12 b", "HD 209458 b",
    "HD 189733 b", "WASP-33 b",
]

COLUMNS = {
    # Query field -> (published alias, unit, default evidence class)
    "sy_kmag": ("ks_mag", "mag", "observed host photometry"),
    "pl_trandep": ("transit_depth_pct", "%", "light-curve fit"),
    "pl_rvamp": ("rv_amplitude_ms", "m/s", "RV fit"),
    "pl_orbper": ("period_days", "d", "orbit fit"),
    "pl_orbsmax": ("axis_au", "au", "orbit inference"),
    "pl_orbeccen": ("eccentricity", "1", "orbit fit or assumption"),
    "pl_rade": ("radius_earth", "R_Earth", "transit + stellar inference"),
    "pl_bmasse": ("mass_earth", "M_Earth", "dynamical inference"),
    "pl_insol": ("insolation_earth", "S_Earth", "derived"),
    "st_teff": ("teff_k", "K", "stellar inference"),
    "st_mass": ("host_mass_solar", "M_Sun", "stellar inference"),
    "st_lum": ("log_lum_solar", "dex(L/L_Sun)", "stellar inference"),
}
TAP = "https://exoplanetarchive.ipac.caltech.edu/TAP/sync"
QUERY = "select " + ",".join(
    ["pl_name", "discoverymethod", "tran_flag", "rv_flag", "ttv_flag", "pl_bmassprov"]
    + [k + suffix for k in COLUMNS for suffix in ("", "err1", "err2", "lim", "_reflink")
       if not (k == "sy_kmag" and suffix == "lim")]
) + " from pscomppars where pl_name in (" + ",".join(f"'{p}'" for p in NAMES) + ") order by pl_name"


def fetch():
    raw = subprocess.check_output(["curl", "-fsSG", "--max-time", "100", "--retry", "2",
                                   TAP, "--data-urlencode", "query=" + QUERY,
                                   "--data-urlencode", "format=csv"])
    rows = list(csv.DictReader(io.StringIO(raw.decode())))
    if sorted(row["pl_name"] for row in rows) != sorted(NAMES):
        raise ValueError("unexpected planet list")
    return raw, rows


def transform(rows):
    catalog, provenance = [], []
    for r in rows:
        name = r["pl_name"]
        record = dict(name=name, discovery=r["discoverymethod"],
                      observed_signal="+".join(s for s in ("tran", "rv", "ttv")
                                               if r[s + "_flag"] == "1"))
        missing = ["surface_or_layer_pressure", "surface_or_layer_temperature",
                   "global_Bond_albedo", "spin_state", "internal_flux", "XUV_history"]
        for key, (field, unit, kind) in COLUMNS.items():
            value = r[key]
            limit = r.get(key + "lim", "")
            ref = re.search(r"href=([^ >]+)", r[key + "_reflink"])
            url = urljoin(TAP, ref[1]) if ref else ""
            if key == "pl_bmasse":
                field, kind = {
                    "Mass": ("mass_earth", "dynamical inference"),
                    "Msini": ("msini_earth", "RV minimum mass"),
                    "M-R relationship": ("mr_mass_earth", "empirical M-R model"),
                }[r["pl_bmassprov"]]
                if field != "mass_earth":
                    missing.append("mass_earth")
            if key == "pl_rade" and "CALCULATED" in r[key + "_reflink"]:
                field, kind = "mr_radius_earth", "empirical M-R model"
                missing.append("radius_earth")
            if key == "pl_orbeccen" and value and not float(value):
                kind = "zero without uncertainty"
            if key == "pl_orbeccen" and name == "WASP-12 b":
                kind = "disputed RV eccentricity"
            if limit in ("1", "-1"):
                kind = "limit"
            if value and not url:
                raise ValueError(f"No source for {name} {field}")
            provenance.append(dict(name=name, field=field, source_field=key, unit=unit,
                                   value=value, err_plus=r[key+"err1"], err_minus=r[key+"err2"],
                                   limit=limit, evidence=kind if value else "not supplied", url=url))
            if kind in ("disputed RV eccentricity", "limit", "zero without uncertainty"):
                value = ""
                missing.append(field)
            record[field] = value
        record["unknown_or_unconstrained_here"] = "|".join(missing)
        catalog.append(record)
    return catalog, provenance


def encode(rows):
    out = io.StringIO(newline="")
    writer = csv.DictWriter(out, list(dict.fromkeys(k for r in rows for k in r)), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    return out.getvalue().encode()


if __name__ == "__main__":
    if sys.argv[1:] not in ([], ["--create"]):
        sys.exit("Run without arguments for remote verification")
    raw, rows = fetch()
    meta = dict(date="2026-12-13", doi="10.26133/NEA13", raw_sha256=hashlib.sha256(raw).hexdigest(),
                url=TAP, query=QUERY, format="csv", use="https://exoplanetarchive.ipac.caltech.edu/docs/acknowledge.html")
    outputs = {"tap.json": (json.dumps(meta, indent=2)+"\n").encode()}
    catalog, fields = transform(rows)
    outputs.update({"catalog.csv": encode(catalog), "parameters.csv": encode(fields)})
    for name, payload in outputs.items():
        path = Path(name)
        if "--create" in sys.argv:
            with path.open("xb") as f:
                f.write(payload)
        if path.read_bytes() != payload:
            sys.exit(f"Changed archive or projection in {name}. Review as a new version.")
    print("NASA TAP snapshot and projections verified")
