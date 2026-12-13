#!/usr/bin/env python3
"""Global all-sky comparison and matched fixed-state controls. No model edits."""
import argparse
import csv
import hashlib
import io
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
RADIATION = 'f814caebf14268109b55cc81e02303e89f62d1f1cd703bfe4ccfe923ae8685de'
HISTORY = 'ca7fca7b855b3a86842ba4d1da1daac7de90cc6a88b5e6ebb700b9306429ae98'
SIGMA = 5.670374419e-8
FEEDBACK = (0, 500, 1000)


def need(test, message):
    if not test:
        raise ValueError(message)


def table(file):
    with file.open(encoding='utf-8') as f:
        return list(csv.DictReader(f))


def output(name, rows, write):
    buf = io.StringIO()
    w = csv.DictWriter(buf, rows[0], lineterminator='\n')
    w.writeheader()
    for row in rows:
        w.writerow({k: f'{v:.6f}' if isinstance(v, float) else v for k,v in row.items()})
    data = buf.getvalue().encode()
    file = HERE/name
    if write:
        file.write_bytes(data)
    need(file.read_bytes() == data, name + ' mismatch')
    print(name, len(rows), 'rows')


def budget(incident, reflected, olr, net):
    need(0 <= reflected <= incident and olr > 0, 'TOA sign or magnitude')
    residual = incident - reflected - olr - net
    need(abs(residual) <= .1550001, 'closure beyond rounding interval')
    return residual


def observations():
    rows = table(HERE/'ceres.csv')
    raw, all40, clear40, all41 = rows
    base = {r['id']: r for r in table(ROOT/'data/climate-sources.csv')}
    fields = ['SWdown', 'SWup', 'LWup', 'netDown']
    incoming, ref, olr, net = values = [float(all41[k]) for k in fields]
    for k, label, v in zip(fields, ['EBAF','SW','LW','N'], values):
        need(base[label]['period']=='2005-07/2015-06' and base[label]['unit']=='W/m2'
             and v==float(base[label]['value'])==float(all40[k]), 'reference '+label)
    need(float(raw['netDown']) == float(base['raw']['value']), 'raw net')
    for row in rows:
        budget(*(float(row[k]) for k in fields))
    try:
        budget(incoming, ref+1, olr, net)
    except ValueError:
        pass
    else:
        raise ValueError('bad closure accepted')
    pairs = []
    for row in [all40, all41]:
        sw,lw,total = (float(row[k]) for k in ['CRE_SW','CRE_LW','CRE_net'])
        need(abs(sw+lw-total) <= .100001 and sw < 0 < lw, 'CRE closure')
        # Ed4.1 clear total-area components are inferred at displayed precision.
        r,l,n = ref+sw,olr+lw,net-total
        if row is all40:
            r,l,n = (float(clear40[k]) for k in fields[1:])
            need(abs(r-ref-sw)<.100001 and abs(l-olr-lw)<.100001, 'clear sky')
        pairs.append(dict(edition=row['edition'],clear='sample' if row is all40 else 'total_inferred',
                          SWdown=incoming,clearSWup=r,clearLWup=l,clearNet=n,
                          CRE_SW=sw,CRE_LW=lw,CRE_net=total,componentMinusNet=round(sw+lw-total,4)))
    return values, pairs


def check_snapshots():
    header = ROOT/'src/Radiation.h'
    need(hashlib.sha256(header.read_bytes()).hexdigest()==RADIATION, 'radiation header digest')
    path = ROOT/'research/planetary/ice-albedo/history.csv'
    need(hashlib.sha256(path.read_bytes()).hexdigest()==HISTORY, 'history digest')
    return {(int(x['feedbackPermille']),int(x['tick'])): x for x in table(path)}


def bridge_check(exe, snapshots):
    for f in FEEDBACK:
        cfg = dict(seed=42, sourceRegion=47, interval=1, mapInterval=1, iceFeedbackPermille=f)
        run = json.loads(subprocess.check_output([exe,json.dumps(cfg),'--earth-ocean']))
        need(run['schema']==21 and all(run['settings'][k]==v for k,v in cfg.items())
             and run['settings']['shortEvents']==1, 'schema or settings')
        rows = run['history']
        need(len(rows)==513, 'incomplete replay')
        for t,x in enumerate(rows):
            p = x['planet']
            h = snapshots[f,t]
            need(t==x['tick'] and all(p[k]==int(h[k]) for k in
                ('icePermille','albedoUsed','absorbedPermille','emissionMilliK','greenhouseMilliK',
                 'fluxPermille','pressurePa','climateMilliK','ageMilliMa')), (f,t,'planet'))
            need(x['temperatureMilliK']==int(h['meanMilliK']) and
                 x['marine']['openingAirMmol' if t else 'airMmol']==int(h['openingAirMmol']), (f,t,'surface or stock'))
        need(rows[-1]['planet']['fluxPermille']==1000, 'modern flux')


def probe(build, mode, incident, albedos):
    engine = Path(os.environ['AIVERSE_ROOT']).resolve()
    with tempfile.TemporaryDirectory(dir=build) as temp:
        exe = Path(temp)/'probe'
        subprocess.run([os.environ.get('CXX','c++'),'-std=c++20','-Wall','-Wextra','-Werror',
                        f'-DAIVERSE_NUMERIC_FLOAT={mode}','-I',ROOT/'src',
                        '-isystem',engine,'-isystem',engine/'libraries/include',
                        HERE/'probe.cpp','-o',exe],check=True)
        out = subprocess.check_output([exe],text=True,input=''.join(f'{incident} {a}\n' for a in albedos))
    result = {}
    for line in out.splitlines():
        a,s,r,q,t,te,s0 = map(float,line.split())
        need(abs(s-incident)<1e-10 and abs(r+q-s)<1e-10 and abs(r-s*a/1000)<1e-10
             and abs(SIGMA*t**4-q)<1e-9, 'fixed incoming or thermal closure')
        need(abs(s0-3.828e26/(16*math.pi*149597870700**2))<1e-9, 'orbital normalization')
        result[int(a)] = (r,q,t,te/1000,s0)
    need(set(result)==set(albedos), 'probe coverage')
    return result


def compare(values, snapshots, flux):
    s,r_obs,l_obs,n_obs = values
    rows = []
    for label,a in [('earthOcean_'+str(f),int(snapshots[f,512]['albedoUsed'])) for f in FEEDBACK] + [
            ('lower_albedo_bracket',math.floor(1000*r_obs/s)),
            ('upper_albedo_bracket',math.ceil(1000*r_obs/s))]:
        r,q,t,te,s0 = flux[a]
        if label.startswith('earthOcean'):
            f = int(label.split('_')[1])
            need(te*1000 == int(snapshots[f,512]['emissionMilliK']), 'emission replay')
        # This is a closure proxy. The SDK has no transported outgoing LW field.
        lw = SIGMA*te**4
        exact = 255*((1000-a)/710)**.25
        need(0 <= exact-te < .1000001, 'emission quantization')
        rows.append(dict(case=label,albedoPermille=a,nominalSWdown=s0,matchedSWdown=s,
                         SWup=r,SWupBias=r-r_obs,absorbed=q,absorbedBias=q-(s-r_obs),
                         effectiveK=t,emissionK=te,LWproxy=lw,LWproxyBias=lw-l_obs,
                         proxyNet=q-lw,proxyNetBias=q-lw-n_obs,requiredLW=q-n_obs,
                         netAtObservedLW=q-l_obs,normalizationLoss=q-SIGMA*exact**4,
                         truncationLoss=SIGMA*exact**4-lw))
    return rows


def matched_controls(values):
    """External column at the observed Bond ratio. Float and integer endpoints."""
    s,r,l,n = values
    alpha = r/s
    rows = []
    def add(case, reflect, outgoing):
        q = s-reflect
        rows.append(dict(case=case,SWdown=s,albedo=reflect/s,SWup=reflect,absorbed=q,
                         LWup=outgoing,net=q-outgoing,netMinusConstraint=q-outgoing-n,
                         LWminusObserved=outgoing-l,emittingK=(outgoing/SIGMA)**.25))
    add('observed_rounded',r,l)
    add('required_at_published_net',r,s-r-n)
    add('radiative_equilibrium',r,s-r)
    # Continuous extension only. A native permille cannot encode this exact ratio.
    exact = SIGMA*255**4*(1-alpha)/.710
    add('SDK_continuous_norm',r,exact)
    add('SDK_norm_floor_absorption',r,SIGMA*255**4*math.floor(1000*(1-alpha))/710)
    need(abs(rows[1]['net']-n)<1e-10 and abs(rows[2]['net'])<1e-10, 'matched controls')
    return rows


def component_checks():
    # Keep diagnostic contrasts separate: surface emission, TOA CRE, and G differ.
    skin = table(HERE/'skin/paired.csv')
    need(len(skin)==33, 'skin groups')
    for i in range(0,len(skin),3):
        globe,land,sea = skin[i:i+3]
        need([r['mask'] for r in (globe,land,sea)]==['all','land','sea'],'mask order')
        need(int(globe['pairs'])==int(land['pairs'])+int(sea['pairs']),'paired counts')
        diff = float(globe['delta_Wm2'])
        need(abs(diff-(float(globe['skin_Wm2'])-float(globe['airProxy_Wm2'])))<2e-8,'skin sign')
        need(abs(diff-sum(float(r['areaFraction'])*float(r['delta_Wm2'])
                          for r in (land,sea)))<1e-7,'skin area weights')
    need(skin[0]['start']=='2005-07' and skin[0]['end']=='2015-06'
         and int(skin[0]['pairs'])==120*94*192,'skin support')
    bounds = table(HERE/'uncertainty.csv')
    need({r['quantity']:float(r['size']) for r in bounds if r['meaning']=='1sigma'}
         =={'SWdown':.1,'SWup':1.,'LWup':2.}, 'ERB Fig 2.2')
    need(len([r for r in bounds if r['meaning']=='95pct_conditional_heat_constraint'
              and float(r['size'])==.1])==1, 'EEI definition')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write',action='store_true')
    parser.add_argument('--tables-only',action='store_true',help='check saved results without C++ or external observations')
    args = parser.parse_args()
    component_checks()
    values, pairs = observations()
    output('clouds.csv', pairs, args.write and not args.tables_only)
    s,r,l,n = values
    output('matched.csv', matched_controls(values), args.write and not args.tables_only)
    diag = table(HERE/'ice/pairs.csv')
    if not args.tables_only:
        build = Path(os.environ['BUILD_ROOT']).resolve()
        snapshots = check_snapshots()
        albedos = sorted({int(x['albedoPermille']) for x in diag} | {math.floor(1000*r/s), math.ceil(1000*r/s)})
        modes = []
        for mode in (0,1):
            bridge_check(build/'native'/f'specimens{mode}', snapshots)
            flux = probe(build,mode,s,albedos)
            for x in diag:
                need(abs(flux[int(x['albedoPermille'])][0]-float(x['reflectedWm2']))<1e-9, 'ice cross-check')
            modes.append(compare(values,snapshots,flux))
        need(modes[0]==modes[1], 'mode mismatch')
        output('toa.csv',modes[0],args.write)
    rows = table(HERE/'toa.csv')
    need(len(rows)==5,'TOA size')
    for x in rows:
        a = int(x['albedoPermille'])
        q = s*(1-a/1000)
        proxy = SIGMA*float(x['emissionK'])**4
        for key,v in dict(matchedSWdown=s,SWup=s-q,absorbed=q,SWupBias=s-q-r,
                          absorbedBias=q-s+r,LWproxy=proxy,LWproxyBias=proxy-l,
                          requiredLW=q-n,netAtObservedLW=q-l,proxyNet=q-proxy,
                          proxyNetBias=q-proxy-n).items():
            need(abs(float(x[key])-v)<1e-6, 'saved '+key)
        need(abs(float(x['normalizationLoss'])+float(x['truncationLoss'])-q+proxy)<2e-6, 'decomposition')
    need(float(rows[-2]['SWup']) < r < float(rows[-1]['SWup']), 'observed albedo bracket')
    print('TOA sign, closure, CERES reference, cloud and emission controls passed')


if __name__ == '__main__':
    main()
