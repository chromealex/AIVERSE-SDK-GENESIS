"""Cross-resolution tests on the main SDK. Run from this directory via check.sh."""
import argparse
import csv
from fractions import Fraction
import math
import os
from pathlib import Path
import subprocess
import sys
import verify as v
from verify import require, near, save

PV = Path("../planetary-validation")
sys.path.insert(0,str(PV/"inner"))
from boundaries import inverse

K = (0.1,1,10,100)
N = (1,2,4,16)
TESTS = [(k,n) for k in K for n in N]
MIX = {"dry":(10000,90000,0), "wet":(400,999600,1600)}


def table(path):
    with path.open(encoding="utf-8") as f:
        return list(csv.DictReader(f,strict=True))


def scaling():
    rows, inputs = [], []
    for case,mix in MIX.items():
        anchor = v.gas(10**6,*mix)
        for k,n in TESTS:
            a = round(10**6*k)//n
            totals = [round(x*k) for x in mix]
            whole = v.gas(a*n,*totals)
            split = [list(map(int,ask("split",x,n))) for x in totals]
            require(list(map(sum,split))==totals,"allocation")
            cells = [v.gas(a,*p) for p in zip(*split,strict=True)]
            require(all(x*1000%n==0 for x in totals),"µmol grid")
            exact = [list(map(float,ask("uniform",a,*(x*1000//n for x in totals)))) for _ in range(n)]
            for mass,p,ppm,pc,eq,t in exact:
                near(mass*n,anchor["gas_kg"]*k,"integrated gas mass")
                near(p,anchor["P_Pa"],"intensive pressure")
                near(ppm,anchor["dry_ppm"],"dry mixing ratio")
                near(pc,anchor["pCO2_Pa"],"partial pressure")
                require(eq==mix[0] and t==whole["T_after_mK"]==anchor["T_before_mK"],"corrected temperature")
            # Arithmetic means over equal areas. Quantized cells can differ in composition.
            old = sum(r["T_before_mK"] for r in cells)/n
            after = sum(r[-1] for r in exact)/n
            rows.append(dict(case=case,factor=k,parts=n,A_cell_m2=a/1e9,C_cell_mmol=totals[0]/n,
                  integer_inputs=all(x%n==0 for x in totals),P_Pa=p,ppm=ppm,pCO2_Pa=pc,
                  gas_kg=mass*n,before_whole_K=whole["T_before_mK"]/1000,before_mean_K=old/1000,
                  before_split_mK=old-whole["T_before_mK"],before_vs_anchor_mK=old-anchor["T_before_mK"],
                  quantized_then_corrected_mK=sum(r["T_after_mK"] for r in cells)/n-after,
                  after_mean_K=after/1000,after_split_mK=after-whole["T_after_mK"],
                  after_vs_anchor_mK=after-anchor["T_before_mK"]))
            if case=="dry":
                inputs.extend([f"{a/1e9:.16g} {totals[0]/n} {totals[1]/n}\n"]*n)
    return rows, "".join(inputs)


def c1(inputs):
    # Reuse the integrator's 24-hour control, including its initial conditions.
    replies = [subprocess.check_output([Path(os.environ["BUILD_ROOT"])/f"c1scale{mode}"],
                input=inputs,text=True).splitlines() for mode in (0,1)]
    require(replies[0]==replies[1],"C1 numeric modes")
    chunks, index = {}, 0
    for k,n in TESTS:
        chunks[k,n]=[list(map(float,row.split())) for row in replies[0][index:index+n]]
        index+=n
    require(index==len(replies[0]),"C1 rows")
    ref = chunks[1,1][0]
    for (k,n), data in chunks.items():
        for row in data:
            for j in (0,1,3,4,5):
                require(abs(row[j]-ref[j])<=1e-9,"C1 intensity")
        mass=math.fsum(r[2] for r in data)
        near(mass,k*ref[2],"C1 mass")
        near(mass,2.960095*k,"dry load")
        sw,lw=(math.fsum(r[j]*.001*k/n for r in data) for j in (4,5))
        near(sw,.001*k*ref[4],"SW power")
        near(lw,.001*k*ref[5],"LW power")
        yield dict(factor=k,parts=n,mass_kg=mass,pressure_drop_Pa=row[0],xCO2_ppm=row[1],
                   T24_K=row[3],SWup_Wm2=row[4],LWup_Wm2=row[5],SWup_W=sw,LWup_W=lw,
                   delta_K=row[3]-ref[3],delta_SW_Wm2=row[4]-ref[4],delta_LW_Wm2=row[5]-ref[5])


def heat():
    # 10 times the dry reference area, so the smallest water transfer is 1 mg.
    pools=list(v.water([(round(10*k),n) for k,n in TESTS]))
    for case,mix in MIX.items():
        unit = v.gas(10**7,*(10*x for x in mix))
        for pool in pools:
            k,n=pool["factor"]/10,pool["parts"]
            args=[round(k*10*x) for x in mix]
            require(all(x%n==0 for x in args),"heat quantities")
            cell=v.gas(round(1e7*k)//n,*(x//n for x in args))
            cg=cell["gas_kg"]*1000*n
            cw=pool["heat_capacity_JK"]
            q=pool["input_J"]
            dg,dw=-q/cg,q/cw
            near(cg,k*unit["gas_kg"]*1000,"air heat capacity")
            near(cw,k*40000,"water heat capacity")
            near(q,576*k*pool["open_fraction"],"heat flux")
            near(dg,-576*pool["open_fraction"]/(unit["gas_kg"]*1000),"gas ΔT")
            near(dw,.0144*pool["open_fraction"],"water ΔT")
            require(abs(cg*dg+cw*dw)<=1e-10*max(1,q),"thermal balance")
            yield dict(case=case,factor=k,parts=n,area_m2=pool["total_area_m2"],
                       open_m2=pool["exposed_m2"],volume_m3=pool["volume_m3"],
                       solution_kg=(pool["H2O_mg"]+pool["salt_mg"])*1e-6,
                       capacity_gas_JK=cg,capacity_water_JK=cw,power_W=pool["power_W"],
                       heat_J=q,gas_delta_K=dg,water_delta_K=dw,paired_residual_J=cg*dg+cw*dw,
                       evaporation_mg=pool["evaporated_mg"],latent_J=pool["latent_uJ"]/1e6,
                       with_evaporation_delta_K=pool["delta_K"],water_residual_J=pool["residual_J"])


def wind():
    for k,n in TESTS:
        for fraction in (0,.5,1):
            area=.01*k*.5*fraction
            transfers=[]
            for df in (-100,0,100):
                speed,k0,flux=map(float,ask("wind",df))
                # m/h * mol/m³/atm * atm * h/day * mmol/mol
                near(flux,speed*.01*k0*1000*df*1e-6*24*1000,"gas units")
                total=math.fsum(flux*(area/n)*6/24 for _ in range(n))
                near(total,flux*area/4,"exchange partitions")
                transfers.append(total)
                yield dict(factor=k,parts=n,open_fraction=fraction,open_m2=area,df_uatm=df,
                           speed_cm_h=speed,K0_mol_L_atm=k0,flux_mmol_m2_day=flux,transfer_6h_mmol=total)
            near(transfers[0],-transfers[-1],"wind sign")
            require(transfers[1]==0,"no gradient")


def exchange():
    for k,n in TESTS:
        amounts=[round(x*k) for x in (16000,10000,1600,90000)]
        r=dict(factor=k,parts=n,volume_cell_L=amounts[0]/n,inert_cell_mmol=amounts[3]/n)
        if any(x%n for x in amounts):
            yield dict(**r,status="fractional_and_below_volume")
            continue
        result=ask("exchange",*(x//n for x in amounts))
        if amounts[0]//n<1000 or amounts[3]//n>1000000:
            require(result==["outside"],"missing gas exchange guard")
            yield dict(**r,status="low_volume" if amounts[0]//n<1000 else "inert_limit")
            continue
        p,flux=map(int,result)
        require(p==2960,"partial pressure drift")
        yield dict(**r,status="valid",pCO2_Pa=p,total_flux_mmol=n*flux,
                   flux_per_base_mmol=n*flux/k)


def ice():
    require(abs(float(ask("phase_guards")[0])/1e6-138.268)<.001,"IAPWS check value")
    last=273.16
    for p in (612,636,1000,29601,101325,146700,1000000,5000000,9200000,10000000):
        before,after,next_wet,old,new=map(int,ask("freeze",p))
        expected=inverse(p)
        require(after==math.ceil(expected*1000) and after/1000<=last,"Ih boundary")
        require(-1e-9<=after/1000-expected<.001+1e-9,"phase tolerance")
        if p==10000000:
            require((old,new)==(0,1),"lost counterexample")
        last=after/1000
        yield dict(absolute_Pa=p,IAPWS_K=expected,before_K=before/1000,after_K=after/1000,
                   before_error_K=before/1000-expected,after_error_K=after/1000-expected,
                   next_mK_liquid=next_wet,eligible_272_8_before=old,eligible_272_8_after=new)


def sea():
    for row in table(PV/"inner/seawater.csv"):
        sdk=float(ask("sea",row["SP"],row["sea_dbar"])[0])
        yield dict(**row,SDK_K=sdk,difference_K=sdk-float(row["freezing_K"]))

BODIES = {"Venus":"dense CO2 / T and P", "Mars":"low pressure",
          "Titan":"cryogenic hydrocarbons / T",
          "Jupiter":"H2-He / layer", "Saturn":"H2-He / layer",
          "Uranus":"H2-He / layer and T", "Neptune":"H2-He / layer and T"}


def planetary():
    meshes, limits, loads = [], [], []
    cat=table(PV/"catalog.csv")
    require(len(cat)==len({r["name"] for r in cat})==33,"sample")
    for r in cat:
        name=r["name"]
        last=last_shift=math.inf
        for n in (4,8,16,32,64):
            s,weights,mean,flat,shifted=map(float,ask("mesh",r["lum_solar"],r["axis_au"],r["e"] or 0,n))
            near(weights,1,"sphere area")
            target=s/4
            relative=(mean-target)/target
            strict="first" if n==4 else ("pass" if abs(relative)<last else "fail")
            last=abs(relative)
            shifted_rel=shifted/target-1
            near(mean,target,"centered integral")
            near(shifted,target*math.cos(math.pi/(2*n)),"shifted integral")
            require(abs(shifted_rel)<last_shift,"shifted convergence")
            last_shift=abs(shifted_rel)
            meshes.append(dict(name=name,latitudes=n,longitudes=2*n,weight_sum=weights,
                               exact_Wm2=target,area_weighted_Wm2=mean,unweighted_Wm2=flat,
                               relative_pct=100*relative,strict_decrease=strict,
                               shifted_Wm2=shifted,shifted_pct=100*shifted_rel,unweighted_pct=100*(flat/target-1)))
        require(last<.001 and last_shift<.001,"finest grid")
        max_error=0.
        for k,n in TESTS:
            pieces=[]
            for j in range(n):
                lo,hi=Fraction(2*j,n)-1,Fraction(2*j+2,n)-1
                mu=(max(hi,0)**2-max(lo,0)**2)/(2*(hi-lo))
                pieces.append(s*float(mu)*k/n)
            power=math.fsum(pieces)
            near(power,k*target,"integrated terminator")
            max_error=max(max_error,abs(power-k*target)/(k*target))
        why=BODIES.get(name,"outside requested atmospheric set")
        if r["group"]=="exo":
            require(not (r["pressure_Pa"] or r["T_K"] or r["bond"]),"alien defaults")
            why="missing level P T composition and heat capacity"
        info=dict(name=name,group=r["group"],beam_at_axis_Wm2=s,mean_at_axis_Wm2=target,
                  max_strip_relative_error=max_error,thermal_status=why)
        if r["e"]:
            info["orbit_mean_Wm2"]=target/math.sqrt(1-float(r["e"])**2)
        if name in BODIES:
            p=float(r["extra_P_Pa"] if name=="Titan" else r["pressure_Pa"])
            g=float(r["gravity_ms2"])
            info.update(level=r["level"],P_Pa=p,g_ms2=g,column_kg_m2=p/g,
                        below_lid_kg_m2=(p-100)/g)
            for k,n in TESTS:
                # A unit patch of 1 m² before rescaling, not the entire planet.
                masses=[(p/g)*(k/n) for _ in range(n)]
                slab=[((p-100)/g)*(k/n) for _ in range(n)]
                m=math.fsum(masses)
                error=m*g/k-p
                lid_error=100+math.fsum(slab)*g/k-p
                near(error+p,p,"column pressure")
                near(lid_error+p,p,"lid")
                loads.append(dict(name=name,factor=k,parts=n,cell_area_m2=k/n,
                                  total_kg=m,P_Pa=p,residual_Pa=error,lid_residual_Pa=lid_error))
        limits.append(info)
    return meshes,limits,loads


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    ask=v.ask=v.Pair()
    try:
        cases,inputs=scaling()
        out=dict(multiscale=cases, c1_day=list(c1(inputs)), reservoirs=list(heat()),
                 wind=list(wind()),finite=list(exchange()), melting=list(ice()),saline=list(sea()))
        out["mesh"],out["transfer"],out["loads"]=planetary()
    finally:
        ask.close()
    sizes=[32,16,96,144,16,10,16,165,33,112]
    for (name,rows),size in zip(out.items(),sizes,strict=True):
        require(len(rows)==size,name+" coverage")
        save(name,rows,args.write)
    print("additional native requests per mode",ask.count)
