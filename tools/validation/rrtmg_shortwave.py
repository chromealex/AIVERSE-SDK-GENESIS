# Per-band shortwave planetary albedo of GENESIS column profiles from RRTMG-SW.
#   python3 rrtmg_shortwave.py <genesis_column> <sw_driver> grid.json [earth]
# SW_LWP sets the cloud liquid water path (g/m2, default 60).
import json, math, subprocess, sys, itertools, os
from multiprocessing import Pool
COL, DRV, OUT = (sys.argv+["","",""])[1:4]
T=[200,230,260,280,290,300,315,330]
WET=[0,0.5,1]
CO2=[0,4.2e-4,4e-3,0.04,0.3,0.97]
COLUMN=[0.3,1,3]
OX=[0,1]
LWP=float(os.environ.get('SW_LWP','60'))
def ozone(x):   # Earth-like O3 vmr at pressure fraction x = p/ps
    return 8e-6*math.exp(-(math.log(x/0.01)/1.1)**2)
def o3norm():
    # 300 DU = 2.687e20*300 molecules/cm2 ; column of vmr v over dp: v*dp/(g*m)*NA
    n=2000; s=0
    for i in range(n):
        x1=10**(-4+4*i/n); x2=10**(-4+4*(i+1)/n)
        s+=ozone(math.sqrt(x1*x2))*(x2-x1)*101325/9.80665/0.02896*6.022e23/1e4
    return 300*2.687e16/s
K=o3norm()
def case(args):
    t,w,c,col,ox=args
    dry=col*101325
    prof=json.loads(subprocess.run([COL,str(t),str(c*dry),str((1-c)*dry),str(w),'9.80665','200'],capture_output=True,text=True,check=True).stdout)
    lev=prof['levels']; lay=prof['layers']; ps=lev[0][0]
    lines=[str(len(lay))]
    for p,tt in lev: lines.append('%.8e %.6f'%(max(p,1e-3)/100,tt))
    for i,L in enumerate(lay):
        x=L['pm']/ps
        h2o=min(L['ev']/max(L['pm']-L['ev'],1e-9),10.0)   # vapour-dominated tops: at most 10 per dry molecule
        cld=1.0 if (w>0 and 0.6<=x<=0.85) else 0.0
        lines.append('%.8e %.6f %.6e %.6e %.6e %.6e %.1f %.4f'%(L['pm']/100,L['tm'],h2o,ox*K*ozone(x),c,0.21*ox,cld,LWP if cld else 0))
    lines.append('%.6f'%t)
    return lines
def run(chunk):
    inp=[str(len(chunk))]
    for a in chunk: inp+=case(a)
    r=subprocess.run([DRV],input='\n'.join(inp)+'\n',capture_output=True,text=True,check=True)
    rows=[[float(v) for v in l.split()] for l in r.stdout.strip().split('\n')]
    return [rows[14*i:14*i+14] for i in range(len(chunk))]
if __name__=='__main__':
    grid=list(itertools.product(T,WET,CO2,COLUMN,OX))
    if len(sys.argv)>4 and sys.argv[4]=='earth': grid=[(288,1,4.2e-4,1,1)]
    chunks=[grid[i:i+12] for i in range(0,len(grid),12)]
    with Pool(4) as p: res=sum(p.map(run,chunks),[])
    json.dump({'T':T,'wet':WET,'co2':CO2,'column':COLUMN,'ox':OX,'lwp':LWP,'grid':grid,'bands':res},open(OUT,'w'))
