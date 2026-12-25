#!/usr/bin/env python3
"""The same air in an independent photochemical model, for docs/lifeless.md.

    python3 tools/validation/photochem_reference.py <case.json> [work folder]

    genesis_exoplanet --photochem-case co2-sun > co2-sun.json     (or co2-trappist-1, earth, mars)

Runs Photochem (Wogan et al. 2025, https://github.com/Nicholaswogan/photochem;
conda install -c conda-forge photochem=0.8.4) on a case written by
`genesis_exoplanet --photochem-case <case> [seconds]`: the same temperature, vapour, mixing,
starlight and ground fluxes, its own reactions, cross sections and solver.
Prints ground mixing ratios next to ours, with the simulated time it reached: thin
CO2 airs take it hours to settle, then compare with our air at the same moment
(`seconds`). LIMIT=<s> in the environment caps the run (default 240).
 Photochem is GPL-3.0: it is only run
here as an outside check, none of its code or data is part of the SDK.
"""
import json
import os
import sys
import time
import numpy as np
from photochem import EvoAtmosphere, zahnle_earth

KB = 1.380649e-16


def settings(c):
    lines = ["atmosphere-grid:", "  bottom: 0.0", "  top: atmospherefile", f"  number-of-layers: {c.get('layers', 80)}",
             "planet:", f"  planet-mass: {c['gravity'] * 6.371e8 ** 2 / 6.6743e-8:.5e}", "  planet-radius: 6.371e8",
             f"  surface-albedo: {c['albedo']}", "  solar-zenith-angle: 60.0",
             "  hydrogen-escape: {type: diffusion limited}", "  water:", "    fix-water-in-troposphere: false",
             f"    gas-rainout: {'true' if c['rain'] > 0 else 'false'}"]
    if c["rain"] > 0:
        lines += [f"    rainfall-rate: {c['rain']}", f"    tropopause-altitude: {max(c['trapKm'], 1) * 1e5:.4e}"]
    lines += ["    water-condensation: false", "boundary-conditions:"]
    lines += ["- {name: O1D, type: short lived}", "- {name: N2D, type: short lived}"]
    for name, g in c["ground"].items():
        if name in ("O1D", "H2O", "HO2NO2", "CH3O", "CH3O2", "CH3OOH", "N2O5", "HNO2", "HNO"):
            continue
        if g["held"] >= 0:
            low = f"{{type: press, press: {g['held'] * c['surfacePa'] * 10:.5e}}}"
        elif g["deposition"] > 0 and g["flux"] > 0:
            low = f"{{type: vdep + dist flux, vdep: {g['deposition']}, flux: {g['flux']}, height: 0.5}}"
        elif g["deposition"] > 0:
            low = f"{{type: vdep, vdep: {g['deposition']}}}"
        elif g["flux"] > 0:
            low = f"{{type: flux, flux: {g['flux']}}}"
        elif name == "O" and c.get("oxygenEscape", 0) > 0:
            low = "{type: vdep, vdep: 0.0}"
        else:
            continue
        top = f"{{type: flux, flux: {c['oxygenEscape']}}}" if name == "O" and c.get("oxygenEscape", 0) > 0 else "{type: veff, veff: 0.0}"
        lines.append(f"- {{name: \"{name}\", lower-boundary: {low}, upper-boundary: {top}}}")
    n2 = max(1 - sum(g["held"] for g in c["ground"].values() if g["held"] > 0), 0)
    lines.append(f"- {{name: N2, lower-boundary: {{type: press, press: {n2 * c['surfacePa'] * 10:.5e}}}, upper-boundary: {{type: veff, veff: 0.0}}}}")
    lines.append(f"- {{name: H2O, lower-boundary: {{type: press, press: {c['vapour'][0] * c['pressurePa'][0] * 10:.5e}}}, upper-boundary: {{type: veff, veff: 0.0}}}}")
    return "\n".join(lines) + "\n", n2


def main():
    c = json.load(open(sys.argv[1]))
    work = sys.argv[2] if len(sys.argv) > 2 else "."
    tag = os.path.join(work, os.path.splitext(os.path.basename(sys.argv[1]))[0])
    text, n2 = settings(c)
    open(tag + ".yaml", "w").write(text)
    e, ph = np.array(c["edgeNm"]), np.array(c["photons"])
    w = 0.5 * (e[1:] + e[:-1])
    f = ph / (e[1:] - e[:-1]) * 1.98644586e-16 / w * 1e4 * 1e3 * 1e0          # photons/cm2/s/nm -> mW/m2/nm
    with open(tag + ".flux", "w") as o:
        o.write("Wavelength (nm)  flux (mW/m^2/nm)\n")
        for a, b, v in zip(e[:-1], e[1:], f):                                  # flat inside each bin
            for x in np.linspace(a, b, 12)[:-1] + 1e-4:
                o.write(f"{x:.5f} {v:.6e}\n")
        o.write(f"{e[-1]:.5f} {f[-1]:.6e}\n")
    z, T, K, water = (np.array(c[k]) for k in ("heightKm", "temperatureK", "eddy", "vapour"))
    den = np.array(c["pressurePa"]) * 10 / (KB * T)
    grid = np.linspace(z[0] * 0.02, z[-1], c.get("layers", 80))
    ip = lambda y, log=False: np.exp(np.interp(grid, z, np.log(y))) if log else np.interp(grid, z, y)
    gases = {k: np.full(len(grid), 1e-12) for k in ("H2", "CO", "CH4", "O2")}
    for name, g in c["ground"].items():
        if g["held"] > 0:
            gases[name] = np.full(len(grid), g["held"])
    for name in ("H2", "CO", "CH4", "O2"):
        gases[name] = np.maximum(gases[name], c.get("start", 1e-6))             # not our answer: the check must find its own
    gases["H2O"], gases["N2"] = ip(water, True), np.full(len(grid), max(n2, 1e-12))
    with open(tag + ".txt", "w") as o:
        o.write(" ".join(["alt", "press", "den", "temp", "eddy"] + list(gases)) + "\n")
        d, t, k = ip(den, True), ip(T), ip(K, True)
        for i, a in enumerate(grid):
            o.write(" ".join("%.6e" % v for v in [a, d[i] * KB * t[i] / 1e6, d[i], t[i], k[i]] + [v[i] for v in gases.values()]) + "\n")
    m = EvoAtmosphere(zahnle_earth, tag + ".yaml", tag + ".flux", tag + ".txt")
    m.var.verbose = 0
    m.initialize_robust_stepper(m.wrk.usol)
    done = False
    t0 = time.time()
    while not done and time.time() - t0 < float(os.environ.get("LIMIT", 240)):
        for _ in range(100):
            give_up, done = m.robust_step()
            if give_up or done:
                break
        if give_up:
            break
    s = m.mole_fraction_dict()
    j = int(np.argmin(np.abs(np.interp(s["alt"] / 1e5, z, np.arange(len(z))) - 24)))
    print(f"{tag}: converged {done}, t {m.wrk.tn:.2g} s, top {m.var.top_atmos / 1e5:.0f} km, {time.time() - t0:.0f} s, {m.wrk.nsteps_total if hasattr(m.wrk, 'nsteps_total') else m.wrk.nsteps} steps")
    for name in ("O2", "O3", "CO", "H2", "CH4", "H2O2", "N2O", "NO", "H2O"):
        print(f"  {name:5s} ground {s[name][0]:.3e} (ours {c['surface'][name]:.3e})   layer 24 {s[name][j]:.3e} (ours {c['middle'][name]:.3e})")
    column = np.trapezoid(s["O3"] * s["pressure"] / (KB * s["temp"]), s["alt"])
    print(f"  O3 column {column / 2.687e16:.1f} DU (ours {c['column']['O3'] / 2.687e16:.1f})")


if __name__ == "__main__":
    main()
