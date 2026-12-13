"""Cross-body diagnostics. Run from this directory. No biosphere or reserve inputs."""
import argparse
import csv
import hashlib
import io
import json
import math
import os
from pathlib import Path
import statistics
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "examples"))
from planets import profile

SIGMA = 5.670374419e-8
SOLAR = 3.828e26 / (4 * math.pi * 149597870700**2)
ASI = "85cb03e024e4c26342545abad4b19ed960400e29137bfd5bb8f8701bcdd70d79"
MODES = (0, 1)


def check(condition, message):
    if not condition:
        raise ValueError(message)


def table(file):
    with open(file, encoding="utf-8") as f:
        rows = list(csv.DictReader(f, strict=True))
    check(rows and all(None not in r and None not in r.values() for r in rows), file)
    return rows


def num(x):
    return float(x) if x not in ("", "NA", None) else None


def call(mode, requests):
    bridge = Path(os.environ["BUILD_ROOT"]) / f"planet{mode}"
    data = "".join(" ".join(map(str, r))+"\n" for r in requests)
    result = subprocess.check_output([bridge], input=data, text=True).splitlines()
    check(len(requests) == len(result), "missing C++ outputs")
    return [r.split() for r in result]


def both(requests):
    a, b = [call(mode, requests) for mode in MODES]
    check(a == b, "unexpected numeric mode dependency")
    return a


def catalogue():
    seeds = {r["id"].title(): r for r in json.loads((ROOT/"data/solar.json").read_text())}
    seeds["Pluto"] = dict(orbitAU=39.48168677, eccentricity=.24880766, tiltDeg=119.51)
    refs = {r["name"]: r for r in table("albedo.csv")+table("outer/heat.csv")}
    moons = {r["name"]: r for r in table("moons.csv")}
    for row in table("objects.csv"):
        n, parent = row["name"], row["parent"]
        orbit = seeds[n if parent == "Sun" else parent]
        record = dict(row, group="solar", lum_solar=1, axis_au=orbit["orbitAU"],
                      e=orbit["eccentricity"], tilt_deg=orbit["tiltDeg"] if parent == "Sun" else None,
                      orbit_source="P" if n == "Pluto" else "ORBIT",
                      radius_source="RAD" if parent == "Sun" else "MOON")
        if n in seeds and n != "Pluto":
            record.update(rotation_h=orbit["rotationHours"], retrograde=orbit["retrograde"],
                          period_d=orbit["orbitalDays"], gravity_ms2=orbit["gravityMS2"],
                          mass_earth=orbit["massEarth"], spin_mass_source="SDK",
                          pressure_upper_Pa=orbit["pressurePa"] if orbit.get("pressureUpperBound") else None)
        if n in moons:
            record.update(moons[n])
            gravity = 1000*float(record["GM_km3s2"])/float(record["radius_km"])**2
            record["gravity_ms2"] = gravity
            if record["depth_lo_km"]:
                for edge in ("lo", "hi"):
                    record[f"dP_{edge}_MPa_per_gcm3"] = gravity*float(record[f"depth_{edge}_km"])
        record.update(refs.get(n, {}))
        yield record
    for row in table("exo/catalog.csv"):
        yield dict(name=row["name"], group="exo", lum_solar=10**float(row["log_lum_solar"]),
                   axis_au=float(row["axis_au"]), e=num(row["eccentricity"]),
                   orbit_source="exo/parameters.csv", period_d=num(row["period_days"]),
                   radius_earth=num(row["radius_earth"]),
                   mass_earth=num(row["mass_earth"]), msini_earth=num(row["msini_earth"]),
                   teff_star_K=num(row["teff_k"]), level="unconstrained in this test")


def average_flux(lum, a, e):
    # Uniform quadrature in E, dt proportional to (1-e cos E).
    q = SOLAR*lum/(4*a*a)
    return q*math.fsum(1/(1-e*math.cos(2*math.pi*(j+.5)/4096)) for j in range(4096))/4096


def nullable(r, key):
    return -1 if num(r.get(key)) is None else float(r[key])


def energies(records):
    requests = [("orbit", r["lum_solar"], r["axis_au"], nullable(r, "e"),
                 nullable(r, "bond"), nullable(r, "tilt_deg")) for r in records]
    fixed, floating = [call(mode, requests) for mode in MODES]
    for r, u, v in zip(records, fixed, floating, strict=True):
        name, e = r["name"], r["e"]
        check(u[:7]+u[8:] == v[:7]+v[8:], name+" mode mismatch")
        out = dict(name=name, beam_axis_Wm2=float(u[0]), group=r["group"])
        if e is None:
            check(len(u) == 1, "unknown e")
            yield dict(out, status="insufficient", reason="no adopted eccentricity")
            continue
        beam, q, ref, asr, teq, noon, night, f0 = map(num, u[:8])
        f1 = num(v[7])
        annual, err, low, high = map(num, u[9:])
        independent = average_flux(r["lum_solar"], r["axis_au"], e)
        bound = max(1e-9, 1e-11*independent)
        check(abs(q-independent) <= bound, name+" quadrature")
        check(night == 0 and abs(noon-beam/(1-e)**2) < bound, name+" patch")
        if annual is not None:
            check(abs(annual-independent) < bound and err < bound, name+" seasons")
        out.update(Q_Wm2=q, quadrature_error_Wm2=q-independent, peri_patch_Wm2=noon,
                   anti_patch_Wm2=night, reflected_Wm2=ref, ASR_Wm2=asr, Teq_K=teq,
                   season_mean_Wm2=annual, season_max_error_Wm2=err,
                   north_min_Wm2=low, north_max_Wm2=high,
                   stellar_axis_allowed=u[8], wide_axis_encoded=f0 is not None)
        for i, value in enumerate((f0, f1)):
            if value is not None:
                out[f"wide{i}_Q_error_Wm2"] = value*SOLAR/4-q
        if asr is None:
            yield dict(out, status="insufficient", reason="no adopted Bond albedo or C1")
            continue
        check(max(abs(q-ref-asr), abs(SIGMA*teq**4-asr)) < bound, name+" budget")
        alpha_err = num(r.get("bond_err"))
        out.update(shortwave_residual_Wm2=q-ref-asr, ASR_u_from_bond_only_Wm2=q*alpha_err)
        olr, internal = num(r.get("olr_Wm2")), num(r.get("internal_Wm2"))
        out.update(OLR_ref_Wm2=olr, internal_ref_Wm2=internal, tidal_ref_Wm2=num(r.get("tidal_Wm2")))
        if olr is None:
            yield dict(out, status="insufficient", reason="no matched global OLR")
            continue
        out.update(Te_OLR_K=(olr/SIGMA)**.25, solar_only_gap_Wm2=asr-olr)
        if internal is not None:
            # Fint is TOTAL non-solar heat in the published inversion. Never add tides again.
            out.update(net_with_internal_Wm2=asr+internal-olr,
                       published_net_Wm2=float(r["asr_Wm2"])+internal-olr,
                       repeated_internal_Wm2=asr+2*internal-olr,
                       Te_with_internal_K=((asr+internal)/SIGMA)**.25)
            yield dict(out, status="inapplicable", reason="solar-only budget omits intrinsic heat")
        else:
            yield dict(out, status="insufficient", reason="unknown interior or dependent albedo")


def facts(records, energy):
    seeds = {r["id"].title(): r for r in json.loads((ROOT/"data/solar.json").read_text())}
    flux = {r["name"]: r for r in energy}
    for ref in table("facts.csv"):
        n = ref["name"]
        q = flux[n]
        r = next(k for k in records if k["name"] == n)
        delta = q["beam_axis_Wm2"]-float(ref["beam_Wm2"])
        out = dict(name=n, beam_gap_Wm2=delta, beam_gap_pct=100*delta/float(ref["beam_Wm2"]),
                   delta_ASR_fact_minus_adopted_Wm2=q["Q_Wm2"]*(float(r["bond"])-float(ref["Bond"])),
                   status="insufficient")
        if n in seeds:
            t = seeds[n]["temperatureC"]+273.15
            out.update(SDK_anchor_K=t, anchor_minus_fact_K=t-float(ref["reference_K"]))
        yield out


def phases():
    requests, samples = [], []
    for r in table("inner/phases.csv"):
        if r["name"] not in ("H2O", "NH3", "CH4"):
            continue
        index = ("H2O", "NH3", "CH4").index(r["name"])
        triple = float(r["triple_K"])
        start, stop = math.floor(triple)+1, (580, 395, 190)[index]
        for j in range(101):
            t = start*1000 + (stop-start)*10*j
            requests.append(("phase", index, t))
            samples.append((r, t, "grid"))
        for j in (-1, 0, 1):
            t = round(triple*1000)+j
            requests.append(("phase", index, t))
            samples.append((r, t, "boundary"))
    cp = table("saturation_reference.csv")
    lookup = {(r["name"], int(r["mK"])): float(r["Pa"]) for r in cp}
    check(len(lookup) == len(cp) == 303, "EOS coverage")
    for (r, t, kind), (answer,) in zip(samples, both(requests), strict=True):
        p = num(answer)
        result = dict(name=r["name"], mK=t, kind=kind, SDK_min_Pa=p)
        if kind == "grid":
            pressure = lookup[r["name"], t]
            result["EOS_Pa"] = pressure
            if p is not None:
                result["relative_error"] = p/pressure-1
                for key, factor in (("low", .99), ("high", 1.01)):
                    test = round(factor*pressure)
                    result[key+"_flip"] = (test >= p) != (test >= pressure)
        else:
            result["offset_from_triple_mK"] = t-1000*float(r["triple_K"])
            result["triple_Pa"] = float(r["triple_Pa"])
        yield result


def phase_summary(rows):
    for name in ("H2O", "NH3", "CH4"):
        grid = [r for r in rows if r["name"] == name and r["kind"] == "grid"]
        valid = [r for r in grid if "relative_error" in r]
        errors = [abs(r["relative_error"]) for r in valid]
        yield dict(name=name, n=len(grid), covered=len(valid), mean_abs_pct=100*statistics.mean(errors),
                   max_abs_pct=100*max(errors), worst_mK=valid[errors.index(max(errors))]["mK"],
                   low_flips=sum(r["low_flip"] for r in valid), high_flips=sum(r["high_flip"] for r in valid))


def controls():
    # Synthetic scale controls, NOT substitutions for unknown planetary column inventories.
    for title, g, fraction, molar in [("Venus_binary", 8.87, .965, 28.0134),
                                       ("Mars_binary", 3.71, .951, 28.0134),
                                       ("dry_trace", 10., .0004, 28.), ("steam_trace", 10., .0004, 28.)]:
        requests = []
        for factor in (1, 10):
            co2, other = fraction*1e8, (1-fraction)*1e8
            water = 1e6 if title == "steam_trace" else 0
            requests.append(("column", factor, g, co2*factor, other*factor, molar, water*factor))
        a, b = both(requests)
        p, pc, pw, pd, ppm = map(float, a[:5])
        check(max(abs(float(x)-float(y)) for x, y in zip(a[:5], b[:5])) < 1e-8, title)
        check(a[5:] == b[5:] == ["profile_unspecified", "0"], "unjustified forcing")
        check(abs(pc - p*(co2/(co2+other+water))) < 1e-7 and abs(ppm-fraction*1e6) < 1e-7, title)
        check(abs(p-pc-pw-pd) < 1e-7, title)
        yield dict(test=title, unit="Pa", result=pc, total=p, residual=p-pc-pw-pd,
                   status="synthetic_no_RF", dry_ppm=ppm)
    trials = [(4, 0), (35, 0), (35, 500), (35, 501), (40, 100), (0, 0)]
    freezes = both([("freeze", s, p) for s, p in trials])
    for (s, p), (value,) in zip(trials, freezes):
        check((value != "NA") == ((s, p) in trials[:3]), "freezing domain")
        yield dict(test=f"SP{s}_{p}dbar", unit="K", result=num(value),
                   status="computed" if num(value) else "inapplicable")
    thresholds = both([("phase", i, 93700) for i in range(3)])
    for name, (value,) in zip(("H2O","NH3","CH4"), thresholds):
        yield dict(test="Huygens_"+name, unit="liquid_eligible", result=int(value != "NA" and float(value) <= 147000),
                   status="pure_component_only")
    (freeze, melt, net), = both([("latent",)])
    check(int(freeze)+int(melt) == int(net) == 0, "latent heat cycle")
    yield dict(test="freeze_1kg", unit="J", result=int(freeze)/1e6, residual=0, status="synthetic_cycle")
    ages = [.19, .2, .7, 1, 4.54, 4.55]
    for age, values in zip(ages, both([("sun", t) for t in ages])):
        lum, xuv, lya, wind = map(num, values)
        check((lum is not None) == (.2 <= age <= 4.54), "age gate")
        check((wind is not None) == (.7 < age <= 4.54), "wind gate")
        yield dict(test=f"sun_{age}Gyr", unit="Lsun", result=lum, xuv_Wm2_au=xuv,
                   LyA_Wm2_au=lya, wind_ratio=wind, status="computed" if lum else "inapplicable")


def rescale():
    runs = both([("scale", 1), ("scale", 10)])
    for k, values in zip((1, 10), runs, strict=True):
        pressure, ppm, te, gh, t = map(float, values)
        yield dict(factor=k, area_m2=.001*k, CO2_mmol=10000*k, other_mmol=90000*k,
                   pressure_Pa=pressure, CO2_ppm=ppm, emission_K=te/1000, greenhouse_K=gh/1000,
                   T_K=t/1000, residual_K=(t-float(runs[0][-1]))/1000, expected_delta_K=0)


def observations():
    for ref, test in zip(table("outer/temperatures.csv"), table("outer/residuals.csv"), strict=True):
        check(ref["sample"] == test["sample"], "profile join")
        status = "compatible" if test["inside_published"] == "1" else "discrepant"
        if ref["sample"].startswith("Galileo"):
            status = "insufficient"  # common mission, control only
        yield dict(name="Jupiter", **ref, **{k: v for k, v in test.items() if k != "sample"}, status=status)


def galileo():
    raw = (Path(os.environ["BUILD_ROOT"])/"descent.tab").read_bytes()
    check(hashlib.sha256(raw).hexdigest() == ASI, "PDS file changed")
    errors, layers = [], []
    for line in raw.splitlines():
        p, t = map(float, line.split()[2:4])
        if 1.1 <= p <= 9.8 or 10.2 <= p <= 21.9:
            errors.append(profile("jupiter", round(p*1e5))["temperatureC"]+273.15-t)
            layers.append(dict(index=len(errors), p_bar=p, SDK_minus_ASI_K=errors[-1]))
    check(len(errors) == 252, "Galileo coverage")
    return layers, [dict(name="Jupiter", source="ASI", kind="shared fit", n=len(errors),
                 bias_K=statistics.mean(errors), MAE_K=statistics.mean(map(abs, errors)),
                 max_abs_K=max(map(abs, errors)), status="insufficient")]


def normalized(v):
    if v == "":
        return None
    if isinstance(v, float):
        check(math.isfinite(v), "nonfinite")
        return float(format(v, ".11g")) if abs(v) > 1e-13 else 0.
    return v


def save(name, rows, write):
    fields = list(dict.fromkeys(k for r in rows for k in r))
    rows = [{k: normalized(r.get(k)) for k in fields} for r in rows]
    buf = io.StringIO(newline="")
    writer = csv.DictWriter(buf, fieldnames=fields, lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    file = Path(name+".csv")
    if write:
        file.write_text(buf.getvalue(), encoding="utf-8")
    else:
        expected = table(file)
        for previous, row in zip(expected, rows, strict=True):
            check(previous.keys() == row.keys(), name+" schema")
            for key, v in row.items():
                old = previous[key]
                if isinstance(v, float):
                    check(math.isclose(float(old), v, abs_tol=1e-9, rel_tol=1e-9), f"{name}: {key}")
                else:
                    check(old == ("" if v is None else str(v)), f"{name}: {key}")
    return rows


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--pds", action="store_true", help="repeat profile scoring with original PDS input")
    args = parser.parse_args()
    bodies = list(catalogue())
    check(len(bodies) == len(set(r["name"] for r in bodies)) == 33, "catalogue")
    phase_rows = list(phases())
    data = {"catalog": bodies, "energy": list(energies(bodies)), "phase_grid": phase_rows,
            "phase_summary": list(phase_summary(phase_rows)), "controls": list(controls())}
    data["scale"] = list(rescale())
    data["observations"] = list(observations())
    data["nominal_check"] = list(facts(bodies, data["energy"]))
    if args.write or args.pds:
        data["galileo_layers"], data["galileo"] = galileo()
    for name in data:
        save(name, data[name], args.write)
        print(name, len(data[name]))
    # JSON mirrors the portable, reviewed tables, not intermediate float bits.
    names = ["catalog", "energy", "phase_summary", "controls", "galileo", "nominal_check", "scale",
             "observations", "matrix", "exo/catalog", "exo/diagnostics", "inner/phases", "outer/budget"]
    if not Path("matrix.csv").exists():
        raise ValueError("matrix missing")
    else:
        payload = {}
        for name in names:
            rows = table(name+".csv")
            for r in rows:
                for k, v in r.items():
                    if v == "":
                        r[k] = None
                    elif v in ("True", "False"):
                        r[k] = v == "True"
                    else:
                        try:
                            r[k] = float(v)
                        except ValueError:
                            pass
            payload[name] = rows
        output = Path("validation.json")
        if args.write:
            output.write_text(json.dumps(payload, ensure_ascii=False, indent=2, allow_nan=False)+"\n")
        else:
            check(json.loads(output.read_text()) == payload, "JSON differs")


if __name__ == "__main__":
    main()
