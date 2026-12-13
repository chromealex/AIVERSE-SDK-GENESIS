"""Matched carbon and energy histories. Preserve the published schema 24 replay."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
from check_cold_ocean import audit
from check_coupled_ocean import check, invoke, speciation

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/ocean-balance.csv"


def matrix(bridge):
    result = []
    digest = hashlib.sha256()
    with (ROOT / "research/cohort-reconciliation/summary.csv").open() as f:
        c2 = {int(r["ice"]): int(r["first_zero"]) for r in csv.DictReader(f) if r["seed"] == "42"}
    with (ROOT / "research/cohort-reconciliation/sdk.csv").open() as f:
        ledger = {(int(r["ice"]),int(r["tick"])):r for r in csv.DictReader(f) if r["seed"]=="42"}
    check(len(ledger)==1024,"C2 history size")
    for ice in (0,1000):
        for gas in (0,1,2):
            settings = dict(interval=1, mapInterval=1, seed=42, sourceRegion=47,
                            coldExchange=gas, iceFeedbackPermille=ice)
            for continuous in (0,1):
                data = invoke(bridge, "earth-ocean-balance", **settings, continuousCarbonate=continuous)
                rows = data["history"]
                check(len(rows)==513 and data["schema"]==25 and data["elementBalance"] and
                      data["energyResidualJ"]==data["sinkResidualMilliJ"]==0, "budgets")
                check(data["settings"]["continuousCarbonate"]==continuous, "switch")
                audit(rows, data["settings"])
                if continuous:
                    # Reconstruct a sample before and after nonzero air transfer
                    # inside the overlap, independently of the volume conversion.
                    hit = next(((row, k) for row in rows[1:] for k in range(32,64)
                                if 273150 < row["regional"]["oceanMilliK"][k-32] < 298150
                                and row["marine"]["flux"][k] and row["processes"]["valid"][k]), None)
                    check(hit, "missing active interface")
                    speciation(bridge,hit[0],data["settings"],hit[1],"ocean-alkalinity",25)
                digest.update(json.dumps(data, separators=(",",":")).encode())
                sites = [r["coupling"]["sources"][0] for r in rows]
                first = next(t for t,x in enumerate(sites) if x["population"])
                loss = next((t for t in range(first+1,513) if not sites[t]["population"]),None)
                if gas == 1 and not continuous:
                    check(loss == c2[ice], "cohort baseline")
                    for t,r in enumerate(rows[1:],1):
                        ref = ledger[ice,t]
                        observed = dict(closing=sites[t]["population"], carry_out=sites[t]["carryMilli"],
                                        live=r["biomass"]["livingMmol"][1], local_J=r["processes"]["sourceWorkJ"],
                                        useful_J=r["membranes"]["usefulJ"], water=sites[t]["localWater"],
                                        organic=r["cMmol"], X=r["processes"]["remainingC"][46],
                                        H2=r["processes"]["remainingH2"][46])
                        check(all(v==int(ref[k]) for k,v in observed.items()), "C2 ledger", ice, t)
                def total(name):
                    return sum(r["marine"][name] for r in rows)
                absorbed, emitted = total("absorbedMmol"), total("outgassedMmol")
                result.append(dict(ice=ice, exchange=gas, continuous=continuous, first=first,
                    firstZero=loss, carryMilli=sites[loss]["carryMilli"] if loss else None,
                    sourceWork106_J=rows[106]["processes"]["sourceWorkJ"],
                    absorbed_mmol=absorbed, outgassed_mmol=emitted, net_mmol=absorbed-emitted,
                    endAir_mmol=rows[-1]["marine"]["airMmol"], endTemperature_mK=rows[-1]["temperatureMilliK"]))
                if not continuous:
                    data.update(schema=24,experiment="earthColdOcean")
                    del data["settings"]["continuousCarbonate"]
                    check(data == invoke(bridge,"earth-cold-ocean",**settings), "legacy replay", ice, gas)
                del data, rows
    return result, digest.hexdigest()


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    p.add_argument("--write", action="store_true")
    args = p.parse_args()
    saved, signature = matrix(args.build.resolve()/"specimens0")
    check((saved, signature)==matrix(args.build.resolve()/"specimens1"), "numeric modes")
    buf = io.StringIO()
    writer = csv.DictWriter(buf, saved[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(saved)
    if args.write:
        OUT.write_bytes(buf.getvalue().encode())
    check(OUT.read_bytes()==buf.getvalue().encode(), "stored results")
    print("12 histories plus six complete legacy replays per mode", signature)
