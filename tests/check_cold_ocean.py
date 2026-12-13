"""Schema 24 controls. No parameter fitting or access to reserved datasets."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
from check_air_sea import audit_air_sea
from check_coupled_ocean import invoke, check

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/cold-ocean.csv"
# Woosley, BCO-DMO 822386 version 1 (CC BY 4.0), both subzero observations.
# Batch, SP, TA, DIC, Celsius, pH total, standard error. Composition from table 1.
CRM = [(179, 33.841, 2219.26, 1941.92, -1.7, 8.4482, .0017),
       (189, 33.494, 2205.26, 2009.48, -1.6, 8.2884, .0018)]


def verify_source(path):
    raw = path.read_bytes()
    check(hashlib.sha256(raw).hexdigest() == "cde3136b4682cdbe40c539463686f9641cd7ba7e4bcb7870ead223b42ff71492",
          "BCO-DMO source changed")
    rows = [(int(r["Batch"]), float(r["Temperature"]), float(r["pH"]), float(r["Standard_Error"]))
            for r in csv.DictReader(io.StringIO(raw.decode())) if float(r["Temperature"]) < 0]
    check(rows == [(r[0], *r[4:]) for r in CRM], "CRM extraction")


def controls(bridge):
    errors = []
    for batch, sp, ta, dic, temp, observed, se in CRM:
        args = dict(salinity=sp, taUmolKg=ta, dicUmolKg=dic, temperatureC=temp)
        check(not invoke(bridge, "marine-alkalinity", **args)["valid"], "legacy domain")
        ph = invoke(bridge, "cold-alkalinity", **args)
        check(ph["valid"] and ph["schema"] == 24 and ph["ancillaryExtrapolation"], batch)
        errors.append(ph["phTotal"]-observed)
        print(batch, "pH total", ph["phTotal"], "error", errors[-1], "SE", se)
    print("MAE", sum(map(abs, errors))/len(errors))
    def ph(t):
        return invoke(bridge, "cold-alkalinity", salinity=35, taUmolKg=2300, dicUmolKg=2100,
                      temperatureC=t)["phTotal"]
    jump = ph(0)-ph(-.001)
    print("pH total change -0.001 to 0 C", jump)
    result = invoke(bridge, "open-water-co2", temperatureC=-1, rmsWind10MS=7, airMinusWaterUatm=100)
    check(result["valid"] and abs(result["fluxMmolM2Day"]-10.7314684)<1e-5, "open water flux")
    return errors, jump, result


def audit(rows, cfg):
    audit_air_sea(rows, cfg)
    for r in rows[1:]:
        p, sea, diag = r["processes"], r["marine"], r["coldOcean"]
        check(p["usableJ"] == sum(p["workJ"]) == r["anaerobicJ"]-p["unavailableJ"], r["tick"])
        counts = dict(resolvedCells=0, exchangeCells=0, extrapolatedK0Cells=0, workJ=0, netFluxMmol=0)
        for i, line in enumerate(r["continents"]["map"].splitlines()):
            n, k = line.count("."), i+32
            t = r["regional"]["oceanMilliK"][i]
            if t >= 273150 or not n or not r["regional"]["oceanLiquidPermille"][i]:
                continue
            check(t >= r["coupling"]["seaFreezingMilliK"], "wet below liquidus")
            if p["valid"][k]:
                counts["resolvedCells"] += n
            if sea["valid"][k]:
                counts["exchangeCells"] += n
                if t < 272150:
                    counts["extrapolatedK0Cells"] += n
            counts["workJ"] += p["workJ"][k]
            counts["netFluxMmol"] += sea["flux"][k]
        check(all(diag[name] == val for name, val in counts.items()), "cold ledger", r["tick"])
        check(not diag["extrapolatedK0Cells"] or cfg["coldExchange"] == 2, "extrapolation")
        check(not diag["workJ"] or cfg["coldWork"], "work disabled")


def matrix(bridge):
    output = []
    digest = hashlib.sha256()
    for ice in (0, 1000):
        cfg = dict(seed=42, sourceRegion=47, iceFeedbackPermille=ice, interval=1, mapInterval=1)
        for chem, work, gas in [(0,0,0), (1,0,0), (1,1,0), (1,0,1), (1,1,1), (1,1,2)]:
            data = invoke(bridge, "earth-cold-ocean", **cfg, coldChemistry=chem, coldWork=work, coldExchange=gas)
            check(data["schema"] == 24 and data["elementBalance"] and
                  data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0, "balances")
            rows = data["history"]
            check(len(rows) == 513, "history length")
            audit(rows, data["settings"])
            digest.update(json.dumps(data, separators=(",", ":")).encode())
            def site(t):
                return rows[t]["coupling"]["sources"][0]
            first = next(t for t in range(513) if site(t)["population"])
            loss = next(t for t in range(first,513) if not site(t)["population"])
            dry = next((t for t in range(first,513) if not site(t)["localWater"]), None)
            def total(key):
                return sum(r["coldOcean"][key] for r in rows)
            output.append(dict(ice=ice, chemistry=chem, work=work, exchange=gas,
                               first=first, firstDry=dry, firstZero=loss, carry=site(loss)["carryMilli"],
                               waterAtZero=site(loss)["localWater"], workAtZero_J=rows[loss]["processes"]["sourceWorkJ"],
                               temp106_mK=rows[106]["processes"]["sourceTemperature"],
                               work106_J=rows[106]["processes"]["sourceWorkJ"], count106=site(106)["population"],
                               final_mK=rows[-1]["temperatureMilliK"], resolvedCellTicks=total("resolvedCells"),
                               interfaceCellTicks=total("exchangeCells"), beyondTableCellTicks=total("extrapolatedK0Cells"),
                               coldWork_J=total("workJ"), coldNetFlux_mmol=total("netFluxMmol")))
            if not chem:
                for r in rows:
                    del r["coldOcean"]
                for key in ("coldChemistry", "coldWork", "coldExchange"):
                    del data["settings"][key]
                data.update(schema=23, experiment="earthCoupled")
                check(data == invoke(bridge, "earth-coupled", **cfg), "schema 23 replay")
                baseline = [(r["temperatureMilliK"], r["marine"]["airMmol"], site(t)["population"])
                            for t,r in enumerate(rows)]
            elif not work and not gas:
                check(baseline == [(r["temperatureMilliK"], r["marine"]["airMmol"], site(t)["population"])
                                   for t,r in enumerate(rows)], "speciation changed disabled work")
            del rows, data
    check(output[0]["firstZero"] == 106 and output[4]["work106_J"] > 0 and
          output[5]["beyondTableCellTicks"] > 0, "sensitivity controls")
    return output, digest.hexdigest(), controls(bridge)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--source", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    if args.source:
        verify_source(args.source)
    result = matrix(args.build.resolve()/"specimens0")
    check(result == matrix(args.build.resolve()/"specimens1"), "numeric modes")
    buf = io.StringIO()
    writer = csv.DictWriter(buf, result[0][0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(result[0])
    if args.write:
        OUT.write_bytes(buf.getvalue().encode())
    else:
        check(OUT.read_bytes() == buf.getvalue().encode(), "stored results")
    print("12 histories plus 2 controls per mode. Full response SHA256", result[1])
