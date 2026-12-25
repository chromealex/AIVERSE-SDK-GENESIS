"""Shortwave absorption of CO2-rich airs for src/ExoplanetShortwave.h.

RRTMG-SW, which made the tables (rrtmg_shortwave.py), is fitted to Earth's air:
its CO2 k-distributions leave out most of the near-infrared absorption of an air
that is mostly CO2 (THAI Ben2: albedo 0.24 against the GCMs' 0.18-0.22; 8 bar
of CO2 under a 3300 K star reflects 0.33 against 0.23 line by line). This script
keeps RRTMG for an air with Earth's CO2 (420 ppm) and takes the change from more
CO2 from the HITRAN 2016 CO2 k-distributions of ExoRT (Wolf et al. 2022, the
radiation of ExoCAM: 68 bins, 8 g-points, 500 cm-1 cut with the
Perrin & Hartmann 1989 sub-Lorentzian wings; CO2-CO2 near-infrared
collision-induced absorption of the same package), in an Eddington two-stream
(Meador & Weaver 1980; delta-scaled clouds, Joseph et al. 1976) on the same dry
profiles of this column, with Rayleigh scattering of air per mass as RRTMG has it:
    X(share) = X_RRTMG(420 ppm) + X_ExoRT(share) - X_ExoRT(420 ppm)
for X = R0, T, Rs of every band, clear, overcast and under the thick deck, at
every surface temperature, wetness, column and oxygen of the table, water
vapour (ExoRT's HITRAN 2016 H2O k-distributions) in both airs, the gas with
the larger optical depth in each bin keeping its g-points and the other as its
equivalent grey extinction (as ExoRT n68equiv). The change of a dry air at 10
Earth columns (dryAt10) serves columns past the table.

Inputs: ExoRT (github.com/storyofthewolf/ExoRT, commit 0e30c4d)
  data/kdist/n68co2/hitran2016/n68_8gpt_co2_hitran16_Nnu1e4_c500_subL_q1_grrtm.nc,
  data/kdist/n68h2o/hitran2016/n68_8gpt_h2o_hitran16_Nnu1e4_c25_voigt_noplinth_q0_grrtm.nc
  data/cia/n68equiv/CO2-CO2_cia_sw_n68.nc, source/src.n68equiv/radgrid.F90,
  data/solar/raw/g2v_sun.txt (in-band weights), and genesis_column for profiles.
Usage: co2_shortwave.py <ExoRT dir> <genesis_column> <src/ExoplanetShortwave.h>
(rewrites the header's table in place and appends the dryAt10 table)."""
import json, math, re, subprocess, sys
from multiprocessing import Pool
import numpy as np, netCDF4
EX, COL, HDR = sys.argv[1:4]
src=open(EX+'/source/src.n68equiv/radgrid.F90').read()
blk=src[src.index('data wavenum_edge'):]; blk=blk[blk.index('/')+1:]; blk=blk[:blk.index('/')]
EDGE=np.array([float(x) for x in re.findall(r'[0-9]+\.[0-9]*(?:E[+-][0-9]+)?',re.sub(r'!.*','',blk))]); assert len(EDGE)==69
blk=src[src.index('data g_weight_8gpt'):]; GW=np.array([float(x) for x in blk[blk.index('/')+1:blk.index('/',blk.index('/')+1)].split(',')])
kd=netCDF4.Dataset(EX+'/data/kdist/n68co2/hitran2016/n68_8gpt_co2_hitran16_Nnu1e4_c500_subL_q1_grrtm.nc')
K=np.log(np.maximum(np.array(kd['data'][:],dtype=np.float64),1e-60))      # T,P,G,B (cm2/molecule)
kw=netCDF4.Dataset(EX+'/data/kdist/n68h2o/hitran2016/n68_8gpt_h2o_hitran16_Nnu1e4_c25_voigt_noplinth_q0_grrtm.nc')
KW=np.log(np.maximum(np.array(kw['data'][:],dtype=np.float64),1e-60))
KT=np.arange(100,501,25.0); LP=np.arange(-2,4.0001,0.1)                    # radgrid.F90 tgrid, log10pgrid (mb)
cia=netCDF4.Dataset(EX+'/data/cia/n68equiv/CO2-CO2_cia_sw_n68.nc')
CT=np.array(cia['temp'][:],dtype=np.float64); CS=np.array(cia['sigma'][:],dtype=np.float64)  # cm-1 amagat-2
LO=[2600.0,3250.0,4000.0,4650.0,5150.0,6150.0,7700.0,8050.0,12850.0,16000.0,22650.0,29000.0,38000.0,820.0]
HI=[3250.0,4000.0,4650.0,5150.0,6150.0,7700.0,8050.0,12850.0,16000.0,22650.0,29000.0,38000.0,50000.0,2600.0]
sun=np.loadtxt(EX+'/data/solar/raw/g2v_sun.txt',skiprows=1); snu=1e4/sun[::-1,0]; sfl=sun[::-1,1]*sun[::-1,0]**2/1e4
def flux(a,b):
    m=(snu>=a)&(snu<=b); return np.trapezoid(sfl[m],snu[m]) if m.sum()>1 else 0.0
# weight of ExoRT bin i inside RRTMG band j
W=np.zeros((14,68))
for j in range(14):
    for i in range(68):
        a,b=max(LO[j],EDGE[i]),min(HI[j],EDGE[i+1])
        if b>a: W[j,i]=flux(a,b)
    W[j]/=max(flux(LO[j],HI[j]),1e-30)
BINS=[i for i in range(68) if W[:,i].sum()>0]
XS,WS=np.polynomial.legendre.leggauss(6); MU=0.5*(XS+1); WM=MU*WS; WM/=WM.sum()   # sunlit hemisphere, flux-weighted
GROUND=np.array([0.0,0.5,1.0])
def kgas(K,p,t):
    x=np.clip(np.log10(p/100),LP[0],LP[-1]); tt=np.clip(t,KT[0],KT[-1])
    i=min(int((x-LP[0])/0.1),len(LP)-2); fx=(x-LP[i])/0.1
    j=min(int((tt-KT[0])/25),len(KT)-2); ft=(tt-KT[j])/25
    return np.exp((1-ft)*((1-fx)*K[j,i]+fx*K[j,i+1])+ft*((1-fx)*K[j+1,i]+fx*K[j+1,i+1]))
def ciaco2(t):          # [layers, bins]
    tt=np.clip(t,CT[0],CT[-1]); j=np.clip(np.searchsorted(CT,tt)-1,0,len(CT)-2); f=(tt-CT[j])/(CT[j+1]-CT[j])
    return (1-f)[:,None]*CS[j]+f[:,None]*CS[j+1]
def layers(tau,om,g,mu):
    # Eddington two-stream of homogeneous layers, delta-scaled; arrays broadcast over (g-point, mu)
    f=g*g; tau=(1-om*f)*tau; om=(1-f)*om/(1-om*f); g=(g-f)/(1-f); om=np.minimum(om,0.999999)
    g1=(7-om*(4+3*g))/4; g2=-(1-om*(4-3*g))/4; g3=(2-3*g*mu)/4; g4=1-g3
    k=np.sqrt(np.maximum(g1*g1-g2*g2,1e-12)); mu=np.where(np.abs(k*mu-1)<1e-3,mu*1.002,mu)
    e1=np.exp(-k*tau); e2=e1*e1; ed=np.exp(-tau/mu); den=k+g1+(k-g1)*e2
    Rd=g2*(1-e2)/den; Td=2*k*e1/den; a1=g1*g4+g2*g3; a2=g1*g3+g2*g4; c=om/((1-k*k*mu*mu)*den)
    Rb=c*((1-k*mu)*(a2+k*g3)-(1+k*mu)*(a2-k*g3)*e2-2*k*(g3-a2*mu)*ed*e1)
    Tb=-c*((1+k*mu)*(a1+k*g4)*ed-(1-k*mu)*(a1-k*g4)*e2*ed-2*k*(g4+a1*mu)*e1)
    return Rd,Td,np.maximum(Rb,0),np.maximum(Tb,0),ed
def profile(t,col,share,wet):
    dry=col*101325
    return json.loads(subprocess.run([COL,str(t),str(share*dry),str((1-share)*dry),str(wet),'9.80665','200'],capture_output=True,text=True,check=True).stdout)
def albedo(t,col,share,lwp,wet=0):
    """A[band 14][ground 3] of a dry air with this CO2 share (Rayleigh + CO2 + cloud)."""
    pr=profile(t,col,share,wet); lev=pr['levels']; ev=np.array([L['ev'] for L in pr['layers']])
    p=np.array([max(l[0],1e-3) for l in lev]); T=np.array([l[1] for l in lev]); ps=p[0]
    pm=np.sqrt(p[:-1]*p[1:]); tm=0.5*(T[:-1]+T[1:]); dp=p[:-1]-p[1:]
    md=44.01*share+28.96*(1-share)
    xv=ev/pm; mt=xv*18.015+(1-xv)*md                             # with vapour
    ncol=dp/(9.80665*mt*1e-3/6.022e23)/1e4                       # molecules/cm2
    nh2o=ncol*xv; ncol=ncol*(1-xv)
    path=dp/9.80665/(pm*md*1e-3/(8.314462618*tm))*100           # layer thickness (cm): rho = p m / R T
    ama=273.15/tm*(pm*share/101325)
    kk=np.array([kgas(K,pm[i],tm[i]) for i in range(len(pm))])  # L,G,B
    kh=np.array([kgas(KW,pm[i],tm[i]) for i in range(len(pm))])
    x=pm/ps; cl=(x>=0.6)&(x<=0.85); ctau=np.zeros_like(pm)
    if lwp>0: ctau[cl]=3*lwp*1e-3/(2*1000*1e-5)*dp[cl]/dp[cl].sum()
    A=np.zeros((68,3))
    for b in BINS:
        nu=0.5*(EDGE[b]+EDGE[b+1]); lam=1e4/max(nu,1)
        # Rayleigh of Earth's air per mass, as RRTMG: CO2's stronger scattering is added
        # in ExoplanetColumn.h reflect(), so it stays out of the change.
        tr=0.0088*lam**-4.05*dp/101325; tc=ciaco2(tm)[:,b]*ama*ama*path if share>0 else 0*tm
        acc=np.zeros(3)
        # Water and CO2 in one bin: the gas with the larger column optical depth keeps its
        # g-points, the other enters as its equivalent grey extinction (as ExoRT n68equiv).
        tC=kk[:,:,b]*(ncol*share)[:,None]; tW=kh[:,:,b]*nh2o[:,None]
        if (tW@GW).sum()>(tC@GW).sum(): tC,tW=tW,tC
        grey=-np.log(np.maximum(np.exp(-tW)@GW,1e-300))
        ta=tC+(grey+tc)[:,None]                                   # L,G
        tau=(ta+tr[:,None]+ctau[:,None])[:,:,None]+0*MU[None,None,:]   # L,G,M
        sc=(tr[:,None,None]+ctau[:,None,None])
        om=np.where(tau>0,sc/np.maximum(tau,1e-30),0); gg=np.where(sc>0,0.85*ctau[:,None,None]/np.maximum(sc,1e-30),0)
        Rd,Td,Rdir,Tdir,ed=layers(tau,om,gg,MU[None,None,:])
        Rb=GROUND[:,None,None]+0*tau[0][None]; Ab=Rb.copy()
        for i in range(len(pm)-1,-1,-1):
            U=ed[i]*Ab+Tdir[i]*Rb
            Ab=Rdir[i]+Td[i]*U/(1-Rd[i]*Rb); Rb=Rd[i]+Td[i]*Td[i]*Rb/(1-Rd[i]*Rb)
        A[b]=(Ab*GW[None,:,None]*WM[None,None,:]).sum(axis=(1,2))
    return W@A                                                  # 14 bands x 3 grounds
def fit(A):
    R0=A[:,0]; x=A[:,2]-R0; y=A[:,1]-R0
    Rs=np.where(np.abs(x-y)>1e-9,(x-2*y)/np.where(np.abs(x-y)>1e-9,x-y,1),0); Rs=np.clip(Rs,0,1)
    return np.stack([R0,x*(1-Rs),Rs],axis=1)                    # 14 x 3
REF=4.2e-4
def node(args):
    t,col,share,wet=args
    out=[]
    for lwp in (0,60,200):
        out.append(fit(albedo(t,col,share,lwp,wet))-fit(albedo(t,col,REF,lwp,wet)))
    return np.concatenate(out,axis=1)                           # 14 x 9
if __name__=='__main__':
    h=open(HDR).read()
    cut=h.find('\n// CO2 change at 10 Earth columns')
    if cut>0: h=h[:cut]+'\n}\n'
    dims=[int(v) for v in re.search(r'nt=(\d+), nw=(\d+), nc=(\d+), nl=(\d+), no=(\d+), bands=(\d+)',h).groups()]
    nt,nw,nc,nl,no,nb=dims
    arr=lambda name: [float(v) for v in re.search(r'%s\[[a-z]+\]=\{([^}]*)\}'%name,h).group(1).split(',')]
    temps=arr('temps'); co2=[10**v-1e-4 for v in arr('co2')]; cols=[10**v for v in arr('column')]
    m=re.search(r'(table\[nt\]\[nw\]\[nc\]\[nl\]\[no\]\[bands\]\[9\]=\{)(.*?)(\n\};)',h,re.S)
    flat=np.array([int(v) for v in re.findall(r'\d+',m.group(2))],dtype=np.float64)/1e4
    tab=flat.reshape(nt,nw,nc,nl,no,nb,9)
    ref=int(np.argmin([abs(c-REF) for c in co2]))
    wets=arr('wets')
    jobs=[(t,l,c,w) for t in temps for l in cols for c in co2[ref+1:] for w in wets]+[(t,10.0,c,0.0) for t in temps for c in co2[ref+1:]]
    with Pool(4) as p: res=p.map(node,jobs)
    d={j:r for j,r in zip(jobs,res)}
    new=tab.copy()
    for it,t in enumerate(temps):
        for il,l in enumerate(cols):
            for ic in range(ref+1,nc):
                for iw,w in enumerate(wets):
                    new[it,iw,ic,il,:,:,:]=np.clip(tab[it,iw,ref,il,:,:,:]+d[(t,l,co2[ic],w)][None,:,:],0,1)
    rows=[]
    def emit(a,depth):
        if depth==7: return str(int(round(a*10000)))
        return '{'+','.join(emit(x,depth+1) for x in a)+'}'
    body=',\n'.join(emit(new[i],1) for i in range(nt))
    h=h[:m.start(2)]+'\n'+body+h[m.end(2):]
    note=('// CO2-rich airs: RRTMG at 420 ppm plus the change from more CO2 of ExoRT\'s HITRAN 2016\n'
          '// k-distributions (tools/validation/co2_shortwave.py).\n')
    if 'co2_shortwave.py' not in h.split('namespace')[0]: h=h.replace('namespace aiverse::genesis::exoplanet::shortwave {',note+'namespace aiverse::genesis::exoplanet::shortwave {',1)
    ten=['{'+','.join('{'+','.join(str(int(round(v*1e5))) for v in d[(t,10.0,c,0.0)][b])+'}' for b in range(nb))+'}' for t in temps for c in co2[ref+1:]]
    h=h.rstrip()
    assert h.endswith('}')
    h=h[:-1]+('// CO2 change at 10 Earth columns (x 1e-5, may be negative) over [nt][CO2 shares above 420 ppm][bands][9],\n'
              '// added to the 3-column entries for thicker airs.\n'
              'inline constexpr int nc10=%d;\ninline constexpr int dryAt10[nt][nc10][bands][9]={\n%s\n};\n}\n')%(nc-ref-1,
              ',\n'.join('{'+','.join(ten[it*(nc-ref-1):(it+1)*(nc-ref-1)])+'}' for it in range(nt)))
    open(HDR,'w').write(h)
