import json, math, itertools, sys
# rrtmg_shortwave.py output -> table without the airs RRTMG cannot do (next lower CO2 share)
#   python3 sw_clean.py grid.json clean.json
d=json.load(open(sys.argv[1]))
T,W,C,L,O=d['T'],d['wet'],d['co2'],d['column'],d['ox']
idx={tuple(g):i for i,g in enumerate(d['grid'])}
def ok(r):
    if any(not math.isfinite(v) for v in r): return False
    for o in (0,3):
        a0,a5,a1=r[o:o+3]
        if not (-1e-6<=a0<=a5+1e-6 and a5<=a1+1e-6 and a1<=1.0001): return False
        u=a5-a0; v=a1-a0
        if v>1e-3:
            Rs=(v-2*u)/(v-u); t=v*(1-Rs)
            if not (-0.05<=Rs<=1 and -1e-6<=t<=1.0001): return False
    return True
bad=0; filled=0
out={}
L2=L
for t,w,col,o in itertools.product(T,W,L2,O):
    for ci,c in enumerate(C):
        rows=d['bands'][idx[(t,w,c,col,o)]]
        new=[]
        for b,r in enumerate(rows):
            if ok(r): new.append(r); continue
            bad+=1
            k=ci-1
            while k>=0 and not ok(out[(t,w,C[k],col,o)][b]): k-=1
            new.append(out[(t,w,C[k],col,o)][b]); filled+=1
        out[(t,w,c,col,o)]=new
print('bad',bad,'filled',filled)
def fit(r,o):
    R0=r[o]; u=r[o+1]-R0; v=r[o+2]-R0
    if v<=1e-3: return [max(R0,0),max(v,0),0.0]
    Rs=min(max((v-2*u)/(v-u),0.0),0.99); return [R0,v*(1-Rs),Rs]
for k in out: out[k]=[fit(r,0)+fit(r,3) for r in out[k]]
json.dump({'T':T,'wet':W,'co2':C,'column':L2,'ox':O,'lwp':d['lwp'],'grid':[list(k) for k in out],'bands':list(out.values())},open(sys.argv[2],'w'))
