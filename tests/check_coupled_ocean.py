"""Paired freezing and alkalinity interventions in the same Earth history."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import subprocess

from check_air_sea import audit_air_sea
from check_carbonate_map import _volumes
from check_marine_carbonate import _constants
from check_radiation_population import check, terms

OUT = Path(__file__).resolve().parents[1] / "docs/coupled-ocean.csv"


def invoke(bridge, flag, **settings):
    return json.loads(subprocess.check_output([bridge, json.dumps(settings), "--"+flag]))


def speciation(bridge, row, cfg, k, method="marine-alkalinity", schema=22):
    p, sea = row["processes"], row["marine"]
    area = [line.count(c) for c in "#." for line in row["continents"]["map"].splitlines()]
    volume = _volumes(area, cfg["solutionVolumeL"], row["tick"])[k]
    temp = row["regional"]["oceanMilliK"][k-32]
    sal = cfg["salinityMilli"]
    rho = _constants(temp, sal)[0]
    for before in (True, False):
        carbon = p["openingC"][k] - (sea["flux"][k] if before else 0)
        ref = invoke(bridge, method, taUmolKg=cfg["alkalinityMicroEqL"]/rho,
                     dicUmolKg=1000*carbon/(volume*rho), temperatureC=(temp-273150)/1000,
                     salinity=sal/1000)
        check(ref["valid"] and ref["schema"] == schema, "standalone speciation")
        free = sea["freeBefore"][k] if before else p["freeC"][k]
        check(abs(ref["co2UmolKg"]*volume*rho/1000-free) < .501, "DIC conversion")
        if not before:
            check(abs(1000*ref["phSws"]-p["phMilli"][k]) < .501, "pH scale")


def audit(bridge, data, detailed):
    rows, cfg = data["history"], data["settings"]
    check(data["schema"] == 23 and data["experiment"] == "earthCoupled" and len(rows) == 513,
          "schema or history")
    check(data["elementBalance"] and data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0,
          "conservation")
    if detailed:
        audit_air_sea(rows, cfg)
    sampled = False
    for t, r in enumerate(rows):
        p, sea, diag = r["processes"], r["marine"], r["coupling"]
        check(t == r["tick"] and diag["chemistrySampled"] == int(t > 0), "sampling")
        check(diag["seaFreezingMilliK"] == (271229 if cfg["salineFreezing"] else 273160), t)
        check(sea["airMmol"]+sea["aqueousMmol"] == r["co2Mmol"], t, "carbon labels")
        if not t:
            continue
        check(p["usableJ"]+p["unavailableJ"] == r["anaerobicJ"], t, "work")
        check(diag["subzeroLiquidCells"] <= diag["unresolvedLiquidCells"], t, "domain")
        if not detailed:
            continue
        reg = r["regional"]
        cold = unresolved = 0
        for i, line in enumerate(r["continents"]["map"].splitlines()):
            n = line.count(".")
            k = i+32
            wet = reg["oceanLiquidPermille"][i]
            temp = reg["oceanMilliK"][i]
            if n and wet:
                check(temp >= diag["seaFreezingMilliK"] and not reg["oceanIcePermille"][i], t, i)
                if temp < 273150:
                    cold += n
                    check(not (p["valid"][k] or sea["valid"][k] or p["workJ"][k] or sea["flux"][k]),
                          t, k, "subzero extrapolation")
                if not p["valid"][k]:
                    unresolved += n
                if cfg["extendedAlkalinity"] and not sampled and p["valid"][k] and sea["flux"][k]:
                    speciation(bridge, r, cfg, k)
                    sampled = True
        check((cold, unresolved) == (diag["subzeroLiquidCells"], diag["unresolvedLiquidCells"]), t)
        for site in diag["sources"]:
            k = site["region"]-1
            check(site["population"] == r["ecosystems"]["chemical"][k] and
                  site["solutionValid"] == p["valid"][k], t, "source")
    if detailed and cfg["extendedAlkalinity"] and cfg["exchangePermille"]:
        check(sampled, "missing nonzero flux check")


def summarize(rows, cfg):
    def site(r):
        return next((s for s in r["coupling"]["sources"] if s["region"] == region), {})
    region = rows[-1]["processes"]["source"]
    first = next((r["tick"] for r in rows if site(r).get("population")), None)
    loss = dry = unknown = None
    if first is not None:
        after = rows[first:]
        loss = next((r for r in after if not site(r).get("population")), None)
        dry = next((r["tick"] for r in after if not site(r).get("localWater")), None)
        unknown = next((r["tick"] for r in after if site(r).get("localWater")
                        and not site(r)["solutionValid"]), None)
    x = site(loss) if loss else {}
    emission, greenhouse, _, _ = terms(rows)
    return dict(seed=cfg["seed"], requested=cfg["sourceRegion"], region=region,
                ice=cfg["iceFeedbackPermille"], exchange=cfg["exchangePermille"],
                freezing=cfg["salineFreezing"], alkalinity=cfg["extendedAlkalinity"],
                final_mK=rows[-1]["temperatureMilliK"], emission_mK=round(emission, 2),
                greenhouse_mK=round(greenhouse, 2), air_mmol=rows[-1]["marine"]["airMmol"],
                cold_cell_ticks=sum(r["coupling"]["subzeroLiquidCells"] for r in rows[1:]),
                first=first, first_dry=dry, first_wet_unresolved=unknown,
                first_zero=loss and loss["tick"], water_at_zero=x.get("localWater"),
                valid_at_zero=x.get("solutionValid"), carry_at_zero=x.get("carryMilli"),
                source_mK_at_zero=loss and loss["processes"]["sourceTemperature"],
                work_J_at_zero=loss and loss["processes"]["sourceWorkJ"])


def matrix(bridge):
    result = []
    digest = hashlib.sha256()
    for seed, source, ice, exchange in [(42, 47, 1000, 250), (42, 47, 0, 250), (42, 47, 1000, 0),
                                         (42, 0, 1000, 250), (17, 47, 1000, 250), (83, 47, 1000, 250)]:
        detail = seed == 42 and source == 47 and ice == 1000 and exchange == 250
        cfg = dict(seed=seed, sourceRegion=source, iceFeedbackPermille=ice, exchangePermille=exchange,
                   interval=1, mapInterval=int(detail))
        for freeze, alk in [(0, 0), (0, 1), (1, 0), (1, 1)]:
            data = invoke(bridge, "earth-coupled", **cfg, salineFreezing=freeze, extendedAlkalinity=alk)
            audit(bridge, data, detail)
            digest.update(json.dumps(data, separators=(",", ":")).encode())
            result.append(summarize(data["history"], data["settings"]))
            if not (freeze or alk):
                for row in data["history"]:
                    del row["coupling"]
                del data["settings"]["salineFreezing"], data["settings"]["extendedAlkalinity"]
                data.update(schema=21, experiment="earthOcean")
                check(data == invoke(bridge, "earth-ocean", **cfg), cfg, "legacy replay")
            del data
    check((result[7]["first_wet_unresolved"], result[7]["first_zero"],
           result[7]["water_at_zero"], result[7]["work_J_at_zero"]) == (101, 106, 981, 0),
          "liquid with unresolved chemistry")
    check(result[0]["carry_at_zero"] == 983 and result[8]["carry_at_zero"] == 985, "owner carry")
    check(result[3]["cold_cell_ticks"] and result[0]["final_mK"] != result[1]["final_mK"], "inactive controls")
    return result, digest.hexdigest()


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    p.add_argument("--write", action="store_true")
    args = p.parse_args()
    saved, signature = matrix(args.build.resolve()/"specimens0")
    check((saved, signature) == matrix(args.build.resolve()/"specimens1"), "numeric modes")
    buf = io.StringIO()
    writer = csv.DictWriter(buf, saved[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(saved)
    if args.write:
        OUT.write_bytes(buf.getvalue().encode())
    else:
        check(OUT.read_bytes() == buf.getvalue().encode(), "stored results")
    print(len(saved), "paired scenarios per mode + 6 legacy replays, SHA256", signature)
