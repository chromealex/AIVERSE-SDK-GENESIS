"""One-way replay of local demography under recorded schema 21 forcing."""
import argparse
import csv
import json
import io
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
BIO = HERE.parent / "biosphere"
ROOT = HERE.parents[1]
sys.path.insert(0, str(BIO))
from audit import balance, sites, PAIRS
from refugia.replay import frame
sys.path.insert(0, str(ROOT / 'tests'))
from check_earth_ocean import audit as check_ocean

CASES = {"base": "baseline", "iceOff": "iceOff", "exchangeOff": "exchangeOff"}
SCALES = (1, 10, 100, 1000)
K = 46  # site 47


def table(rows):
    out = io.StringIO()
    w = csv.DictWriter(out, list(rows[0]), lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    return out.getvalue().encode()


def routes(history):
    # Existing generous upper bound, not an actual migration policy.
    start = history[-1]['prebiotic']['firstPopulation']
    payload = ''
    for r in history[start:]:
        payload += ' '.join(map(str, frame(r))) + '\n'
    exe = Path(os.environ['BUILD_ROOT'])/'resolution-refugia'
    result = subprocess.check_output([exe], text=True, input=payload)
    route = [(-1, -1)]*start + [tuple(map(int,s.split())) for s in result.splitlines()]
    assert len(route) == len(history)
    return route


def forcing(scenario, history):
    route = routes(history)
    result = []
    for t, r in enumerate(history):
        q, e = r["processes"], r["ecosystems"]
        source = r["marine"]["sources"][0]
        assert r["planet"]["population"] == sum(e["chemical"]) == e["chemical"][K]
        assert not e['moved'] and not r['foodWeb']['eatenBasalMilli']
        capacity = score = growth = mortality = water = 0
        area = support = chemical = distant = productive = 0
        if t:
            prev = history[t-1]
            scores, growth = sites(r, prev["ecosystems"]["chemical"],
                                   prev["prebiotic"]["firstPopulation"] < 0)
            area, water, score, capacity, added = scores[K]
            assert area and water == q['localWater'] and added == e['founded']
            # Independent terms for the alternate density replay (one guild, no oxygen).
            nutrients = r["nutrients"]
            stress = (1000-r["planet"]["stressPermille"])*nutrients["sulfur"]["availablePermille"]//1000
            limit = min(water, min(1000,r["co2Mmol"]//10)*1000//800,
                        nutrients["nitrogen"]["availablePermille"],
                        r["spatialChemistry"]["phosphorusPermille"][K]*1000//850)
            support = limit*stress//1000
            budget = r["membranes"]["workJ"]
            if budget:
                energy = min(1000,r["membranes"]["usefulJ"]*3//10)
                chemical = energy*(q["workJ"][K]-source["workSpentJ"])//budget
            distant = sum(a*s for i,(a,_,s,_,_) in enumerate(scores) if i!=K)
            productive = sum(a for i,(a,_,s,_,_) in enumerate(scores) if i!=K and s)
            line = prev["lines"][1]
            tolerance = line["tolerance"] if line["bornAt"] >= 0 else 100
            mortality = 90 + tolerance*40//1000
            if line["count"]:
                mortality += (1000-mortality)*r['clock']['dryMortalityPermille']//1000
            assert not r["clock"]["dryMortalityPermille"]
            assert q['openingH2'][K] == q['remainingH2'][K]+2*q['fixedC'][K]+4*q['methaneC'][K]
            assert q['openingC'][K] == q['remainingC'][K]+q['fixedC'][K]+q['methaneC'][K]
            assert q['workJ'][K] >= source['workSpentJ']
        wet, supplied, *masks = frame(r) if t else (0,0,*([0]*32))
        neighbours = sum(bool(masks[i]&masks[14]) and (wet>>i)&1 for i in [13,15]) if water else 0
        geo = r['geology']
        result.append(dict(scenario=scenario, tick=t, observed=e['chemical'][K],
            introduced=e["founded"], quota=source["quota"], capacity=capacity,
            growth=growth, mortality=mortality, score=score,
            temp_mK=r["regional"]["oceanMilliK"][14], water=water,
            work_J=q["workJ"][K], copy_J=source['workSpentJ'], turnover=q['capacity'][K],
            opening_H2=q['openingH2'][K], remaining_H2=q['remainingH2'][K],
            opening_C=q['openingC'][K], remaining_C=q['remainingC'][K],
            fixed_C=q['fixedC'][K], methane_C=q['methaneC'][K],
            vent_H2=r['hydrothermal']['reserveMmol'], living_C=r['biomass']['livingMmol'][1],
            founder_C=source['founderCarbonMmol'], transferred_C=source['transferredMmol'],
            bound_C=r['prebiotic']['boundMmol'], organic_C=r['cMmol'],
            detritus_C=r['biomass']['detritusMmol'], buried_C=geo['burialFluxMmol'],
            oxidized_C=r['oxidizedMmol'], returned_C=geo['returnedCMmol'],
            fixation_C=r['fixedMmol']+r['hydrothermal']['fixedMmol'],
            wet_ocean=wet.bit_count(), supplied_ocean=supplied.bit_count(),
            wet_paths=route[t][0], supplied_paths=route[t][1], neighbours=neighbours,
            area=area, support=support, chemical=chemical,
            other_weighted=distant, other_area=productive, acute=r["clock"]["dryMortalityPermille"]))
    return result


def replay(inputs, scale, adaptive=False):
    tolerance = 100
    count = carry = 0
    trace = []
    for x in inputs:
        founders = x['introduced'] * scale
        assert not founders or (not count and not carry)
        quota = x['quota'] * scale
        capacity = x['capacity'] * scale
        n = count + founders
        growth, mortality = x['growth'], x['mortality']
        if adaptive and x['tick']:
            # Recompute density on opening N/scale, keeping the recorded chemistry fixed.
            weight = 8000*x['area']*scale
            score = (x['support']*weight//(weight+count*2048))*x['chemical']//1000
            capacity = ((3*score*x['area']+1024)//2048)*scale
            total = x['other_weighted']+score*x['area']
            productive = x['other_area']+(x['area'] if score else 0)
            growth = 70+(total//max(1,productive))*3//10
            mortality = 90+tolerance*40//1000
            if scale==1:
                assert (growth,mortality,score)==(x['growth'],x['mortality'],x['score'])
            if n and total//2048:
                protected = tolerance*960
                all_weights = protected+(1000-tolerance)*1000
                tolerance = (protected*1000+all_weights//2)//all_weights
        assert founders <= min(quota, capacity)
        assert not (n>capacity and x['neighbours'])
        g, closing, residual = balance(n, capacity, growth, mortality, carry)
        loss = n*mortality
        assert 1000*n + carry + g - loss == 1000*closing + residual
        if scale == 1:
            assert closing == x['observed']
        trace.append(dict(scenario=x['scenario'], tick=x['tick'], scale=scale,
            opening=count, founders=founders, capacity=capacity, growth=growth,
            mortality=mortality, carry_in=carry, logistic=g, loss=loss,
            closing=closing, carry_out=residual, quota=quota, units=closing/scale,
            water=x['water'], work_J=x['work_J'], living_C=x['living_C']))
        count, carry = closing, residual
    return trace


def carbon_replay(inputs, trace, scale):
    """Fixed physical organic C. Account in 1/scale mmol, no extra external flux."""
    living = tc = ac = 0
    detritus = inputs[0]['detritus_C']*scale
    bound = inputs[0]['bound_C']*scale
    rows = []
    for x, pop in zip(inputs, trace, strict=True):
        founder = 4*min(pop['founders'], pop['closing'])
        assert founder <= x['transferred_C']*scale
        old_living = living
        old_detritus = detritus
        withdrawals = scale*(x['buried_C']+x['oxidized_C'])
        assert withdrawals <= old_detritus
        new_bound = x['bound_C']*scale
        incoming = scale*(x['fixation_C']+x['returned_C'])+bound-new_bound
        supply = old_detritus-withdrawals+incoming-founder
        assert supply >= 0
        bound = new_bound
        target = 4*pop['closing']
        living += founder
        raw = living+tc
        retired = max(raw//20, living-target)
        living -= retired
        tc = raw%20 if living else 0
        room = target-living
        gain, ac = divmod(700*min(supply,room)+ac,1000)
        if gain >= room:
            gain, ac = room, 0
        living += gain
        detritus = supply-gain+retired
        assert 0 <= living <= target and detritus >= 0
        assert living+detritus+bound == scale*x['organic_C']
        if scale==1:
            assert living==x['living_C'] and detritus==x['detritus_C'] and founder==x['founder_C']
        rows.append(dict(scenario=x['scenario'],tick=x['tick'],scale=scale,
            live_in=old_living,detritus_in=old_detritus,withdrawals=withdrawals,
            net_supply=incoming,founder=founder,quota=target,turnover=retired,
            uptake=gain,live_out=living,detritus_out=detritus,bound=bound,
            total_mmol=x['organic_C'],turnover_carry=tc,assimilation_carry=ac))
    return rows


def summary(inputs, trace, carbon):
    def first(predicate):
        return next((r['tick'] for r in inputs if predicate(r)), -1)
    start = first(lambda r:r['introduced'])
    dry = first(lambda r:r['tick']>start and not r['water'])
    back = first(lambda r:r['tick']>dry and r['water'])
    zero = first(lambda r:r['tick']>=start and not trace[r['tick']]['closing'])
    stop = first(lambda r:r['tick']>=start and not r['supplied_paths'])
    last = zero if zero>=0 else 512
    x = inputs[last]
    return dict(scenario=x['scenario'],scale=trace[0]['scale'],start=start,dry=dry,
        return_water=back,stop_supplied_route=stop,first_zero=zero,
        n_at_return=trace[back]['closing'],n512=trace[-1]['closing'],units512=trace[-1]['units'],
        live512_mmol=carbon[-1]['live_out']/trace[0]['scale'],
        first_empty_H2=first(lambda r:r['tick']>=start and not r['remaining_H2']),
        dry_positive=sum(int(not x['water'] and p['closing']>0) for x,p in zip(inputs,trace)),
        last_test=last,water=x['water'],work_J=x['work_J'],remaining_H2=x['remaining_H2'],
        remaining_C=x['remaining_C'],supplied_paths=x['supplied_paths'],
        k=trace[last]['capacity'],carry=trace[last]['carry_out'])


def experiment(bridge):
    inputs, ledger, carbon, summaries, sensitivity = [], [], [], [], []
    for name, old in CASES.items():
        request = dict(seed=42, sourceRegion=47, interval=1, mapInterval=1, **PAIRS[old])
        data = json.loads(subprocess.check_output([bridge,json.dumps(request),'--earth-ocean']))
        check_ocean(data)
        cfg, history = data['settings'], data['history']
        assert cfg['assimilationPermille']==700 and cfg['migrationPermille']==600
        assert all(cfg[k]==v for k,v in request.items())
        assert [x['tick'] for x in history]==list(range(513))
        assert not any(sum(r['biomass']['livingMmol'])-r['biomass']['livingMmol'][1] for r in history)
        rows = forcing(name, history)
        inputs.extend(rows)
        for scale in SCALES:
            trace = replay(rows,scale)
            alt = replay(rows,scale,adaptive=True)
            if scale == 1:
                assert alt == trace
            sensitivity.append(summary(rows,alt,carbon_replay(rows,alt,scale)))
            labels = carbon_replay(rows, trace, scale)
            ledger.extend(trace)
            carbon.extend(labels)
            summaries.append(summary(rows,trace,labels))
    return {'environment':table(inputs),'ledger':table(ledger),'carbon':table(carbon),
            'summary':table(summaries), 'adaptive':table(sensitivity)}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('native', type=Path)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit('Enable assertions')
    exe = Path(os.environ['BUILD_ROOT'])/'resolution-refugia'
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',
                    BIO/'refugia/driver.cpp','-o',exe],check=True)
    a, b = [experiment(args.native.resolve()/f'specimens{m}') for m in (0, 1)]
    for key, content in a.items():
        assert content == b[key], key
        path = HERE/(key+'.csv')
        if args.write:
            path.write_bytes(content)
        assert content == path.read_bytes(), key
        print(key, len(content.splitlines())-1, 'rows, two modes')
