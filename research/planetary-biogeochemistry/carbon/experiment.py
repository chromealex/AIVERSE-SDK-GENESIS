from decimal import getcontext
import argparse
import csv
import io
from pathlib import Path
from carbon import C, YEAR, CASES, LANES, INITIAL, opening, replay, audit_matrix


def save(name, header, rows, write):
    content = io.StringIO()
    out = csv.writer(content, lineterminator="\n")
    out.writerow(header)
    for row in rows:
        out.writerow(["" if v is None else format(v, ".12g") if isinstance(v, float)
                      else str(v) for v in row])
    path = Path(name + ".csv")
    if write:
        path.write_text(content.getvalue())
    if path.read_text() != content.getvalue():
        raise ValueError(f"{name} mismatch")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    write = parser.parse_args().write
    getcontext().prec = 60
    audit_matrix()
    summary, stocks, flows, history, steps, proximities = [], [], [], [], [], []
    for name, cfg in CASES.items():
        b, q, errors, plateau = replay(name)
        total = q["burial"] + q["precipitation"]
        summary.append([name, b["CO2"], b["DIC"], b["carbonate"], b["organicSediment"],
                        b["TA"], b["O2"], q["burial"]/total if total else None,
                        plateau, *errors.values()])
        for k, v in opening(cfg).items():
            stocks.append([name, k, v, b[k]])
        for op, lane in LANES.items():
            flows.append([name, op, " ".join(f"{k}:{n:+d}" for k, n in lane.items()),
                          0, YEAR*1000000, 1000, q[op], q[op]/1.e6])
        if name in ("baseline", "doubleCO2", "halfDIC"):
            for horizon in [86400, *(YEAR*x for x in (1,10,100,1000,10000,100000,1000000))]:
                z, _, _, _ = replay(name, seconds=horizon)
                history.append([name, horizon, horizon / YEAR, *z.values()])
        if name in ("baseline", "doubleCO2", "coldIceDouble", "warmDouble",
                    "fastWeathering", "weakRenewal", "old", "organic", "biotic"):
            _, d, _, _ = replay(name, years=1)
            sink = 2*d["silicate"] + d["carbonateRock"]
            proximities.append([name, opening(cfg)["CO2"], cfg.get("tempC",15), sink,
                                d["degassing"] + d["methaneOxidation"] - sink])
    previous = None
    for dt, rev in ((1000,False),(500,False),(250,False),(250,True)):
        b, q, errors, _ = replay("baseline", stepsize=dt, reverse=rev)
        steps.append([dt, rev, b["CO2"], b["DIC"], b["carbonate"],
                      None if previous is None else max(abs(previous[k]-b[k]) for k in C),
                      max(errors.values())])
        previous = b

    save("cases", ["case","CO2","DIC","carbonate","organicSediment","TA","O2",
                   "grossOrganicFraction","firstPlateau_s","maxC","maxCa","maxSi",
                   "maxCharge","maxO2eq","maxStock"], summary, write)
    save("stocks", ["case","stock","initial","final"], stocks, write)
    save("fluxes", ["case","process","signedCoefficients","start_s","end_s","substeps",
                    "extentMol","meanExtentMolYr"], flows, write)
    save("horizons", ["case","time_s","modelYear",*INITIAL], history, write)
    save("feedback", ["case","openingAirMolC","T_C","weatheringMolCyr","netAirMolCyr"],
         proximities, write)
    save("resolution", ["dtYr","reverse","CO2","DIC","carbonate","maxDiffFromPriorMolC",
                        "peakAuditError"], steps, write)
    print("Carbon:",len(summary),"million-year runs,",len(history),"time points")


if __name__ == "__main__":
    main()
