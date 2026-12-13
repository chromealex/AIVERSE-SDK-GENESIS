"""Audit native SDK columns without changing SDK or solving radiative transfer."""
import argparse
import csv
from decimal import Decimal as D, ROUND_HALF_UP
import hashlib
import io
import math
import os
from pathlib import Path
import subprocess


def require(ok, label):
    if not ok:
        raise ValueError(label)


def near(value, expected, label):
    require(math.isclose(float(value), float(expected), abs_tol=1e-11, rel_tol=1e-11), label)


def integer(x):
    return int(D(x).to_integral_value(rounding=ROUND_HALF_UP))


class Pair:
    def __init__(self):
        self.procs = [subprocess.Popen([Path(os.environ["BUILD_ROOT"])/f"scaling{mode}"],
                      stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) for mode in (0, 1)]
        self.count = 0

    def __call__(self, *fields):
        lines = []
        for p in self.procs:
            p.stdin.write(" ".join(map(str, fields))+"\n")
            p.stdin.flush()
            lines.append(p.stdout.readline().strip())
        require(lines[0] and lines[0] == lines[1], f"mode disagreement or missing output {fields}")
        self.count += 1
        return lines[0].split()

    def close(self):
        for p in self.procs:
            p.stdin.close()
            require(p.wait() == 0, "native process failed")


def response(c):
    return 33000+20000*(c-100000)/(c+100000)


def operator(c, p):
    return response(c)*2*p/(p+101400)


def gas(a, c, d, w):
    # a is in units of 10^-9 m². Independent decimal checks before CSV formatting.
    fields = ask("column", a, c, d, w)
    m, p, dry, pc, pd, pw, ppm = map(float, fields[:7])
    pi, absorbed, te, g, t, eq, g2, t2 = map(int, fields[7:])
    area = D(a)/10**9
    md = (D("44.0095")*c+28*d)/10**6
    mv = D("18.0153")*w/10**6
    pressure = (md+mv)*10/area
    for value, expected in ((m, md+mv), (p, pressure), (pc+pd+pw, p), (pc+pd, dry),
                            (pc, pressure*c/(c+d+w)), (pd, pressure*d/(c+d+w)),
                            (pw, pressure*w/(c+d+w)), (ppm, D(10**6)*c/(c+d))):
        near(value, expected, "mass or gas fraction")
    require(pi == integer(pressure) and abs(pi-pressure) <= D(".5"), "integer pressure")
    exact_eq = D(c)*10**6/a
    require(eq == integer(exact_eq) and abs(eq-exact_eq) <= D(".5"), "footprint rounding")
    require((absorbed, te) == (710, 255000), "upstream forcing")
    for stock, greenhouse, temp in [(c, g, t), (eq, g2, t2)]:
        ref = 33000+int(D(20000)*(stock-100000)/(stock+100000))
        require(abs(ref-response(D(stock))) < 1, "reference rounding")
        target = D(ref)*2*pi/(pi+101400)
        require(int(target) == greenhouse and abs(target-greenhouse) < 1, "operator rounding")
        require(temp == 240150+greenhouse, "legacy temperature")
    # C1 Settings.dryPa is the weight of the dry column PLUS its lid, not dry.
    dry_lid, surface = 100+10*md/area, 100+10*(md+mv)/area
    near(float(dry_lid)+10*float(mv/area), surface, "C1 layer pressure")
    near(float(surface)-100, p, "lid conversion")
    if w:
        require(abs(float(dry_lid)-100-dry) > 1e-6, "wet Dalton and dry weight confused")
    return dict(area_m2=area, C_mmol=c, D_mmol=d, vapor_mmol=w, gas_kg=m, dry_kg=md,
                vapor_kg=mv, P_Pa=p, P_integer_Pa=pi, dry_partial_Pa=dry, pCO2_Pa=pc,
                pD_Pa=pd, pW_Pa=pw, dry_ppm=ppm, c1_dryPa=dry_lid, c1_surfacePa=surface,
                B_permille=absorbed, Te_mK=te, ref_real_mK=response(D(c)),
                G_before_mK=g, T_before_mK=t, equiv_mmol=eq, G_after_mK=g2, T_after_mK=t2)


def real_terms(r, corrected):
    stock = D(r["C_mmol"])
    if corrected:
        stock *= D(".001")/r["area_m2"]
    pi = r["P_integer_Pa"]
    real = operator(stock, r["c1_surfacePa"]-100)
    pa = operator(stock, pi)
    rounded = operator(D(integer(stock)), pi)
    g = r["G_after_mK" if corrected else "G_before_mK"]
    return (real, pa-real, rounded-pa, g-rounded)


def deviations(r, base, corrected):
    terms = [v-b for v, b in zip(real_terms(r, corrected), real_terms(base, corrected))]
    key = "T_after_mK" if corrected else "T_before_mK"
    delta = r[key]-base[key]
    near(sum(terms), delta, "error decomposition")
    return dict(path="normalized" if corrected else "legacy", continuous_mK=terms[0],
                Pa_round_mK=terms[1], stock_round_mK=terms[2], integer_math_mK=terms[3],
                total_mK=delta)


def baseline():
    path = Path("baseline.csv")
    require(hashlib.sha256(path.read_bytes()).hexdigest() ==
            "0f2f5ba1c58071ece687224909387acdfc67f6f5e1913742c32ad2251f75e2cf", "frozen input")
    with path.open() as f:
        rows = list(csv.DictReader(f))
    out = []
    for row in rows:
        k = int(row["factor"])
        r = gas(10**6*k, 10000*k, 90000*k, 0)
        values = (k, r["area_m2"], r["C_mmol"], r["D_mmol"], r["P_Pa"], r["dry_ppm"],
                  r["Te_mK"]/1000, r["G_before_mK"]/1000, r["T_before_mK"]/1000,
                  (r["T_before_mK"]-247668)/1000, 0)
        for actual, expected in zip(values, row.values(), strict=True):
            near(actual, expected, "baseline mismatch")
        out.append(dict(zip(row.keys(), values), corrected_K=r["T_after_mK"]/1000))
    require(out[1]["residual_K"] == 7.395 and out[0]["corrected_K"] == out[1]["corrected_K"]
            == 247.668, "known defect or anchor changed")
    return out


GEOMETRY = [(k, 1) for k in (.25, 1, 2, 4, 10, 16, 100)] + [
    (k, n) for k in (1, 10) for n in (2, 4, 16)]


def columns():
    by_part, merged, errors = [], [], []
    for name, mix in [("dry", (10000, 90000, 0)), ("wet", (400, 999600, 1600))]:
        root = gas(10**6, *mix)
        for k, n in GEOMETRY:
            args = [int(x*k) for x in (10**6, *mix)]
            require(all(x % n == 0 for x in args), "not divisible")
            cells = [gas(*(v//n for v in args)) for _ in range(n)]
            one = cells[0]
            meta = dict(case=name, factor=k, parts=n)
            for cell in cells:
                require(cell == one, "unexpected unequal cells")
                for f in ("P_Pa", "pCO2_Pa", "dry_ppm", "c1_dryPa", "c1_surfacePa"):
                    near(cell[f], root[f], f)
                for f in ("gas_kg", "dry_kg", "vapor_kg"):
                    near(float(cell[f])*n, float(root[f])*k, f)
                require(cell["T_after_mK"] == root["T_before_mK"], "scaling after")
            by_part.append(dict(**meta, **one))
            for corrected in (False, True):
                errors.append(dict(**meta, **deviations(one, root, corrected)))
            total = gas(int(sum(r["area_m2"] for r in cells)*10**9),
                        *(sum(r[key] for r in cells) for key in ("C_mmol","D_mmol","vapor_mmol")))
            require(total == gas(*args), "merged stocks")
            record = dict(**meta, total_area_m2=total["area_m2"], total_kg=total["gas_kg"])
            # Uniform composition and specific heat. Weight by mass, hence heat capacity.
            for path in ("before", "after"):
                key = "T_"+path+"_mK"
                weighted = math.fsum(r["gas_kg"]*r[key] for r in cells)/math.fsum(r["gas_kg"] for r in cells)
                near(weighted, one[key], "weighted T")
                record.update({path+"_mean_mK": round(weighted), path+"_recomputed_mK":total[key],
                               path+"_split_delta_mK":round(weighted)-total[key],
                               path+"_scale_delta_mK":round(weighted)-root[key]})
            require(record["after_split_delta_mK"] == record["after_scale_delta_mK"] == 0, "split")
            merged.append(record)
    return by_part, merged, errors


def heterogeneous():
    stocks = (10003, 90007, 321)
    base = gas(10**6, *stocks)
    names = ("C_mmol", "D_mmol", "vapor_mmol")
    for n in (2,4,16):
        for method in ("sdk_carry", "discard"):
            parts = [list(map(int, ask("split", x, n))) if method == "sdk_carry" else [x//n]*n
                     for x in stocks]
            rows = [gas(10**6//n, *v) for v in zip(*parts, strict=True)]
            amounts = [sum(r[key] for r in rows) for key in names]
            losses = [a-b for a,b in zip(stocks, amounts)]
            require(all(0 <= v < n for v in losses), "discard bound")
            total = gas(10**6, *amounts)
            if method == "sdk_carry":
                require(total == base and not any(losses), "carry conservation")
            def worst(key):
                return max(abs(r[key]-base[key]) for r in rows)
            yield dict(method=method, parts=n, lost_CO2_mmol=losses[0], lost_D_mmol=losses[1],
                       lost_W_mmol=losses[2], max_dP_Pa=worst("P_Pa"), max_dppm=worst("dry_ppm"),
                       max_dT_after_mK=worst("T_after_mK"),
                       mean_dT_after_mK=sum(r["T_after_mK"] for r in rows)/n-base["T_after_mK"],
                       merged_dP_Pa=total["P_Pa"]-base["P_Pa"],
                       merged_dppm=total["dry_ppm"]-base["dry_ppm"],
                       merged_dT_after_mK=total["T_after_mK"]-base["T_after_mK"])


def water(geometry=GEOMETRY):
    for k,n in geometry:
        area = .001*k
        for frac in (1000,500,0):
            rows = [ask("water", int(k*10**6)//n, frac) for _ in range(n)]
            def summed(i):
                return math.fsum(float(r[i]) for r in rows)
            def exact(i):
                return sum(int(r[i]) for r in rows)
            lake, exposed, volume, capacity, heat = map(summed, (0,1,2,6,7))
            fresh, salt, evap, latent = map(exact, (3,4,8,9))
            require(fresh == 968000*k and salt == 32000*k and evap == 32*k*frac/1000
                    and latent == 2500915*evap, "water ledger")
            q_area = 32*.5*frac/1000
            delta = math.fsum(float(r[6])*float(r[10]) for r in rows)/capacity
            merged = ask("water", int(k*10**6), frac)
            for x,y in [(lake,area/2), (exposed,lake*frac/1000), (volume,.001*k),
                        (capacity,4000*k), (heat,q_area*area*3600), (delta, float(merged[10])),
                        (delta,(heat-latent*1e-6)/capacity)]:
                near(x,y,"water/heat scaling")
            for r in rows:
                near(r[5], 35/35.16504*32, "salinity")
                near(r[10],delta,"local temperature")
            residual = heat-latent*1e-6-capacity*delta
            require(abs(residual) <= 1e-10*max(1,abs(heat)), "enthalpy")
            wrong = float(rows[0][11])
            near(wrong-delta, (32-q_area)*3600*area/capacity, "wrong area control")
            yield dict(factor=k, parts=n, open_fraction=frac/1000, total_area_m2=area,
                       lake_m2=lake, exposed_m2=exposed, volume_m3=volume, H2O_mg=fresh,
                       salt_mg=salt, SP=float(rows[0][5]), heat_capacity_JK=capacity,
                       capacity_J_m2K=capacity/area, flux_W_m2_total=q_area, power_W=heat/3600,
                       input_J=heat, evaporated_mg=evap, latent_uJ=latent, residual_J=residual,
                       wrong_area_delta_K=wrong, delta_K=delta, merged_K=290+delta)


def two_reservoirs(columns, water):
    # Both inputs have already been verified from native calls in each mode.
    for col in columns:
        k, n = col["factor"], col["parts"]
        mc = float(col["gas_kg"])*1000
        reference = next(r for r in columns if r["case"] == col["case"]
                         and r["factor"] == 1 and r["parts"] == 1)
        base_capacity = reference["gas_kg"]*1000
        for pool in water:
            if pool["factor"] != k or pool["parts"] != n:
                continue
            wc = pool["heat_capacity_JK"]/n
            power = 32*pool["exposed_m2"]/n
            exchange = power*3600
            dg, dw = -exchange/mc, exchange/wc
            gas_capacity = math.fsum(mc for _ in range(n))
            water_capacity = math.fsum(wc for _ in range(n))
            air_t = math.fsum(mc*(300+dg) for _ in range(n))/gas_capacity
            water_t = math.fsum(wc*(290+dw) for _ in range(n))/water_capacity
            residual = gas_capacity*dg+water_capacity*dw
            power0 = .016*pool["open_fraction"]
            ref_energy = power0*3600
            for actual, expected in ((power*n, k*power0), (exchange*n, k*ref_energy),
                                     (gas_capacity,k*base_capacity), (water_capacity,k*4000),
                                     (air_t,300-ref_energy/base_capacity), (water_t,290+ref_energy/4000)):
                near(actual, expected, "merged heat")
            require(abs(residual)<=1e-10*max(1,abs(exchange*n)), "internal flux counted twice")
            yield dict(case=col["case"], factor=k, parts=n, open_fraction=pool["open_fraction"],
                       air_capacity_JK=gas_capacity, water_capacity_JK=water_capacity,
                       power_to_water_W=power*n, gas_delta_J=gas_capacity*dg,
                       water_delta_J=water_capacity*dw, residual_J=residual,
                       merged_air_K=air_t, merged_water_K=water_t)


def marine():
    cases = [(k,n,16000,fixed,1000) for k in (1,10) for n in (1,2,4,16) for fixed in (0,1)]
    cases += [(1,1,16000,0,i) for i in (0,1)] + [(1,16,8000,0,1000)]
    roots = {}
    for k,n,v,fixed,wet in cases:
        active,p,target,flux = map(int,ask("marine",k,n,v,fixed,wet))
        bg = 10**6 if fixed else 90000*k
        record = dict(factor=k, parts=n, background="fixed" if fixed else "scaled",
                      inert_mmol=bg, wet=wet, volume_L=v*k, section_L=v*k//n, active=active)
        if v*k//n < 1000:
            require(active == 0 and p == -1, "range refusal")
            yield dict(**record, status="outside_volume")
            continue
        require(p == integer(D(29601)*10000*k/(10000*k+bg)), "exchange pressure")
        record["pCO2_Pa"] = p
        if not wet:
            require(active == flux == 0, "dry")
            yield dict(**record, status="closed", flux_mmol=0)
            continue
        require(active == n and flux == target-1600*k, "physical interface count")
        if n == 1 and wet == 1000:
            roots[k,fixed] = target
        err = target-roots[k,fixed]
        require(abs(err) <= n-1, "partition rounding")
        if not fixed:
            require(abs(roots[k,0]-k*roots[1,0]) <= k-1, "exchange scaling")
        yield dict(**record, status="fixed_background_control" if fixed else "active",
                   target_mmol=target, flux_mmol=flux, split_error_mmol=err,
                   scale_error_mmol=roots[k,fixed]-k*roots[1,fixed])


def controls():
    require(ask("guards")==["10"], "invalid input handling")
    for args,expected in [((2000000,10000,90000,0), (14800.475,100000,5000)),
                          ((1000000,10000,0,0), (4400.95,1000000,10000)),
                          ((1000000,0,90000,0), (25200,0,0))]:
        r=gas(*args)
        for key,x in zip(("P_Pa","dry_ppm","equiv_mmol"),expected):
            near(r[key], x, "gas control")
        yield r


def save(name, rows, write):
    dest = Path(name+".csv")
    keys = list(dict.fromkeys(key for r in rows for key in r))
    buf=io.StringIO()
    out=csv.DictWriter(buf,fieldnames=keys,lineterminator="\n")
    out.writeheader()
    for r in rows:
        out.writerow({k: (format(float(v) or 0.0,".12g") if isinstance(v,(float,D)) else v) for k,v in r.items()})
    if write:
        dest.write_text(buf.getvalue())
    else:
        # Exact labels and integer results. Allow last-bit differences in FP fields.
        with dest.open() as f:
            saved = csv.DictReader(f, strict=True)
            require(saved.fieldnames == keys, "changed schema "+name)
            for record,printed,current in zip(saved,csv.DictReader(buf.getvalue().splitlines()),rows,strict=True):
                for key in keys:
                    if record[key] == printed[key]:
                        continue
                    require(isinstance(current.get(key),(float,D)), "changed "+name+" "+key)
                    near(record[key],current[key],name+" "+key)
    print(name,len(rows))


if __name__ == "__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    ask=Pair()
    try:
        results={"replay":baseline()}
        results["columns"],results["split"],results["errors"]=columns()
        results.update(water=list(water()), marine=list(marine()), rounding=list(heterogeneous()),
                       controls=list(controls()))
        results["heat"]=list(two_reservoirs(results["columns"],results["water"]))
        require(len(results["heat"]) == 78, "heat coverage")
    finally:
        ask.close()
    for name,rows in results.items():
        save(name,rows,args.write)
    print("native requests per mode",ask.count)
