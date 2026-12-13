"""Reproduce the schema 21 contrasts, then perturb only the offline physical column."""
import argparse
import csv
import io
import json
import hashlib
import math
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
from check_earth_ocean import audit

INPUT = dict(seed=42, sourceRegion=47, interval=1, mapInterval=1)
FEEDBACK = (0, 500, 1000)
BUILD = Path(os.environ["BUILD_ROOT"])
ENGINE = Path(os.environ["AIVERSE_ROOT"])


def table(records):
    out = io.StringIO()
    writer = csv.DictWriter(out, records[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(records)
    return out.getvalue().encode()


def blocks(values):
    starts = [i for i, v in enumerate(values) if v and (not i or not values[i-1])]
    ends = [i for i, v in enumerate(values) if v and (i == len(values)-1 or not values[i+1])]
    return "|".join(f"{i}-{j}" for i, j in zip(starts, ends))


def time_test(series):
    # Replay the prescribed temperature targets without allowing the test to change them.
    # dT/dt = (target - T)/4 per tick. The native quarter-step is one Euler update.
    results = []
    for f in FEEDBACK:
        case = [r for r in series if r['feedbackPermille']==f]
        for n in (1,2,4,8,16,32,64):
            approx = exact = case[0]['climateMilliK']
            emax = quant = 0
            first = None
            for r in case[1:]:
                target = 150 + r['emissionMilliK'] + r['greenhouseMilliK']
                exact = target + (exact-target)*math.exp(-0.25)
                for _ in range(n):
                    approx += (target-approx)/(4*n)
                emax = max(emax,abs(approx-exact))
                quant = max(quant,abs(approx-r['climateMilliK']))
                # Hold the recorded spatial anomaly and excess heat fixed.
                local = r['region47MilliK']+approx-r['climateMilliK']
                if first is None and r['tick']>=31 and local<273160:
                    first = r['tick']
                if r['tick']==55:
                    t55 = local
            if n==1:
                assert quant<4
            if n>1:
                assert emax<previous
            previous = emax
            results.append(dict(feedbackPermille=f,substeps=n,maxErrorVsExactMilliK=round(emax,4),
                maxDeltaVsSDKMilliK=round(quant,4),region47At55MilliK=round(t55,4),firstCold47=first))
    return results


def epochs(series):
    results = []
    for f in FEEDBACK:
        case = [r for r in series if r['feedbackPermille']==f]
        for ref,age in [('JackHills',4404),('Dresser',3480),('Sturtian',690),
                        ('Interglacial',652),('Marinoan',640),('Modern',0)]:
            x = min(case,key=lambda r:abs(4540000-r['ageMilliMa']-age*1000))
            results.append(dict(feedbackPermille=f,reference=ref,referenceMa=age,tick=x['tick'],
                sampleMa=round(4540-x['ageMilliMa']/1000,3),icePermille=x['icePermille'],
                liquidPermille=x['liquidPermille'],meanMilliK=x['meanMilliK'],
                absorbedPermille=x['absorbedPermille'],albedoUsed=x['albedoUsed']))
    return results


def modern(f, row):
    file = ROOT/'data/climate-skin.csv'
    assert hashlib.sha256(file.read_bytes()).hexdigest() == '063bac1308e97af4c6190ceeb312bb79188887b167daab4536cecb6cccd3a343'
    obs = list(csv.DictReader(file.read_text().splitlines()))
    source = {r['id']:r for r in csv.DictReader((ROOT/'data/climate-sources.csv').read_text().splitlines())}
    incident = float(source['EBAF']['value'])
    reflected = float(source['SW']['value'])
    result = dict(feedbackPermille=f,meanK=row['temperatureMilliK']/1000,
                  matchedIncomingWm2=incident,refAbsorbedWm2=round(incident-reflected,3),
                  absorptionBiasWm2=round(reflected-incident*row['planet']['albedoUsed']/1000,3))
    for k in ('R1','R2'):
        col = 'test_'+k+'_K'
        result['bias'+k+'K'] = round(result['meanK']-float(obs[0][col]),6)
        weights, errors = [], []
        for x in obs[1:]:
            i = int(x['band'])
            kind = x['surface']
            area = float(x['area_fraction'])
            mask = row['continents']['map'].splitlines()[i]
            if not area or ('#' if kind=='land' else '.') not in mask:
                continue
            weights.append(area)
            errors.append(row['regional'][kind+'MilliK'][i]/1000-float(x[col]))
        result['pairs'] = len(errors)
        result['areaCovered'] = round(sum(weights),7)
        result['mae'+k+'K'] = round(sum(w*abs(e) for w,e in zip(weights,errors))/sum(weights),6)
    return result


def experiment(mode):
    series, summary, grid, boundary = [], [], [], []
    references = []
    cfg = None
    for f in FEEDBACK:
        request = dict(INPUT, iceFeedbackPermille=f)
        data = json.loads(subprocess.check_output([BUILD/'native'/f'specimens{mode}',
                                                  json.dumps(request), '--earth-ocean']))
        audit(data)
        settings = data['settings'].copy()
        assert request.items() <= settings.items()
        del settings['iceFeedbackPermille']
        if cfg is None:
            cfg = settings
        assert settings == cfg
        hist = data['history']
        assert len(hist) == 513
        heat = 270 * cfg['interiorPermille']
        start = len(series)
        for t, r in enumerate(hist):
            p, w, m = r['planet'], r['regional'], r['marine']
            a, o, q = r['air'], r['ocean'], r['processes']
            masks = r['continents']['map'].splitlines()
            land = [line.count('#') for line in masks]
            sea = [64-n for n in land]
            assert t == r['tick'] and not p['temperatureClipped']
            assert a['evaporationTotal'] == a['precipitationTotal'] + a['vapourTotal']
            assert sum(a['deltaMilliK']) == sum(x*y for x,y in zip(sea,o['deltaMilliK'])) == 0
            assert m['airMmol']+m['aqueousMmol'] == r['co2Mmol']
            assert land[14] < 64 and w['meanMilliK'] == r['temperatureMilliK']
            if t:
                heat -= (heat+23)//24
                assert m['openingAirMmol'] == hist[t-1]['marine']['airMmol']+r['geology']['addedCO2Mmol']
            carbon = m['openingAirMmol'] if t else m['airMmol']
            offset = r['continents']['albedoOffsetPermille']
            opening = hist[t-1]['planet']['albedoPermille'] if t else 290
            assert p['albedoUsed'] == opening+offset
            assert p['albedoPermille'] == 290+260*p['icePermille']*f//1000000
            assert p['absorbedPermille'] == p['fluxPermille']*(1000-opening-offset)//1000
            assert w['meanMilliK'] == p['climateMilliK']+heat and not r['clock']['meanHeatMilliK']
            frozen = wet = ocean = 0
            for kind, counts in [('land',land),('ocean',sea)]:
                for i,n in enumerate(counts):
                    ice = w[kind+'IcePermille'][i]
                    liquid = w[kind+'LiquidPermille'][i]
                    assert ice+liquid <= 1000
                    frozen += n*ice//1000
                    wet += n*liquid//1000
                    if kind=='ocean':
                        ocean += n*liquid//1000
            assert frozen*1000//2048 == p['icePermille'] and wet*1000//2048 == w['liquidPermille']
            local = w['oceanMilliK'][14]
            if t:
                assert q['sourceTemperature']==local
            series.append(dict(feedbackPermille=f, tick=t, ageMilliMa=p['ageMilliMa'],
                iceCells=frozen, liquidCells=wet, oceanWetCells=ocean, unclassified=2048-frozen-wet,
                icePermille=p['icePermille'], glaciated=int(p['glaciated']), albedoUsed=p['albedoUsed'],
                albedoNextBase=p['albedoPermille'], offset=offset, fluxPermille=p['fluxPermille'],
                absorbedPermille=p['absorbedPermille'], emissionMilliK=p['emissionMilliK'],
                greenhouseMilliK=p['greenhouseMilliK'], climateMilliK=p['climateMilliK'],
                residualMilliK=heat, meanMilliK=w['meanMilliK'], liquidPermille=w['liquidPermille'],
                region47MilliK=local, region47Liquid=w['oceanLiquidPermille'][14],
                region47Active=q['localWater'], region47WorkJ=q['workJ'][46],
                region47Chemical=r['ecosystems']['chemical'][46], population=p['population'],
                openingAirMmol=carbon, closingAirMmol=m['airMmol'], pressurePa=p['pressurePa'],
                airDelta47=a['deltaMilliK'][14], oceanDelta47=o['deltaMilliK'][14]))
            fields = [p['fluxPermille'],p['pressurePa'],carbon,heat,offset,w['meanMilliK'],local,
                      p['icePermille'],w['liquidPermille'],p['albedoUsed'],p['absorbedPermille']]
            fields.extend(sum(1<<j for j,c in enumerate(line) if c=='#') for line in masks)
            boundary.append(' '.join(map(str, fields)))
            # Aggregate temperatures before the cold threshold, separately by surface.
            # Only evaluate ticks where all cells are cold enough to avoid boiling.
            if t >= 31:
                assert frozen+wet==2048
                for n in (4,8,16,32):
                    count = 0
                    width = 32//n
                    for i in range(0,32,width):
                        for kind, area in [('ocean',sea),('land',land)]:
                            mask = area[i:i+width]
                            temp = w[kind+'MilliK'][i:i+width]
                            if sum(v*c for v,c in zip(temp,mask)) < 273160*sum(mask):
                                count += sum(mask)
                    if n==32:
                        assert count==frozen
                    grid.append(dict(feedbackPermille=f,tick=t,bands=n,iceCells=count,errorCells=count-frozen))
        references.append(modern(f,hist[-1]))
        assert all(x["ecosystems"]["grossMoved"]==x["ecosystems"]["netIn"]==0 for x in hist)
        case = series[start:]
        assert case[55]['region47MilliK'] == {0:285679,500:280680,1000:270196}[f]
        assert case[54]['region47MilliK'] == {0:286402,500:281765,1000:273169}[f]
        assert all(x['population']==x['region47Chemical'] for x in case)
        if f==1000:
            dry=hist[55:469]
            assert all(not x['marine']['absorbedMmol'] and not x['marine']['outgassedMmol']
                       and not x['geology']['weatheredCO2Mmol'] for x in dry)
            inputs = sum(x['geology']['addedCO2Mmol'] for x in dry)
            returned = sum(x['geology']['returnedCO2Mmol'] for x in dry)
            assert inputs == 47757 and returned == 1342
            assert case[54]['closingAirMmol'] + inputs + returned == case[468]['closingAirMmol']
        assert case[-1]['population']==0 and case[-1]['region47Liquid']==1000
        summary.append(dict(feedbackPermille=f, firstIce=next(x['tick'] for x in case if x['iceCells']),
            glaciated=blocks([x['glaciated'] for x in case]), allIce=blocks([x['iceCells']==2048 for x in case]),
            anyLiquid=blocks([x['liquidCells'] for x in case]), anyOcean=blocks([x['oceanWetCells'] for x in case]),
            wet47=blocks([x['region47Liquid'] for x in case]), population=blocks([x['population'] for x in case]),
            peak=max(x['population'] for x in case), maxIceCells=max(x['iceCells'] for x in case),
            finalIce=case[-1]['icePermille'], finalLiquid=case[-1]['liquidPermille']))
    exe = BUILD/f'hold{mode}'
    subprocess.run(['c++','-std=c++20','-O2',f'-DAIVERSE_NUMERIC_FLOAT={mode}', '-Isrc',
                    '-isystem',str(ENGINE),'-isystem',str(ENGINE/'libraries/include'),
                    str(HERE/'hold.cpp'),'src/Solvents.cpp','-o',exe],cwd=ROOT,check=True)
    exit_test = BUILD/f'exit{mode}.csv'
    effect = BUILD/f'effect{mode}.csv'
    hold = subprocess.check_output([exe,exit_test,effect],input=('\n'.join(boundary)+'\n').encode())
    tails = {(int(x['boundaryTick']),int(x['feedbackPermille']),int(x['pulseK'])):
             (int(x['tailMinIce']),int(x['tailMaxIce'])) for x in csv.DictReader(io.StringIO(hold.decode()))
             if x['iteration']=='256'}
    assert len(tails)==120
    assert [tails[55,f,0] for f in FEEDBACK]==[(437,437),(665,665),(1000,1000)]
    assert tails[468,1000,0]==(967,967) and tails[468,1000,10]==(375,375)
    assert [x['firstWet'] for x in csv.DictReader(exit_test.read_text().splitlines())]==[
        '469','-1','-1','-1','491','-1','-1','-1']
    resolution = []
    for f in FEEDBACK:
        for n in (4,8,16,32):
            rows = [r for r in grid if r['feedbackPermille']==f and r['bands']==n]
            errors = [abs(r['errorCells']) for r in rows]
            resolution.append(dict(feedbackPermille=f,bands=n,firstTick=31,lastTick=512,
                allIce=blocks([False]*31+[r['iceCells']==2048 for r in rows]),
                worstCells=max(errors),worstTick=31+errors.index(max(errors)) if max(errors) else '',
                maePermille=round(1000*sum(errors)/len(errors)/2048,4)))
    return {'modern':table(references),'history':table(series),'events':table(summary),'resolution':table(resolution),'hold':hold,
            'effect':effect.read_bytes(), 'exit':exit_test.read_bytes(), 'time':table(time_test(series)), 'epochs':table(epochs(series))}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write',action='store_true')
    write = parser.parse_args().write
    if not __debug__:
        raise SystemExit('Run with assertions enabled')
    output = experiment(0)
    assert experiment(1)==output, 'numeric modes differ'
    for name, content in output.items():
        path = HERE/(name+'.csv')
        if write:
            path.write_bytes(content)
        assert content==path.read_bytes(), name
        print(name,len(content.splitlines())-1,'rows, both modes')
