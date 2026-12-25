#!/usr/bin/env python3
"""A village of dwell_told seen from a height, year by year.  dwell_view.py out.json picture.png YEAR=words ...   (YEAR counts from the first; numpy, Pillow)
Places, sizes, heights, trees and the outline of every stem are those of the file; the houses are plain blocks with a roof, for their shape is found elsewhere. Trees between the eye and the middle are left out."""
import json,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFont
told=json.load(open(sys.argv[1])); n,c=told['n'],told['c']; high=np.array(told['high']).reshape(n,n); first=told['years'][0][0]; W,H,S=1200,700,2; pi=np.pi
kSky=np.array((190,206,214)); kStem={2:(150,116,78),3:(168,128,92),4:(168,166,160),6:(188,186,180),7:(126,146,96),9:(110,112,118)}
def ground(x,y): a=np.clip((x+n*c/2)/c-.5,0,n-1.01); b=np.clip((y+n*c/2)/c-.5,0,n-1.01); i,j=int(a),int(b); u,v=a-i,b-j; return (high[j,i]*(1-u)+high[j,i+1]*u)*(1-v)+(high[j+1,i]*(1-u)+high[j+1,i+1]*u)*v
def view(year,middle,back,up,look):
    tri,col=[],[]
    def quad(p,k): tri.append((p[0],p[1],p[2])); tri.append((p[0],p[2],p[3])); col.extend((k,k))
    def ring(x,y,r0,z0,r1,z1,k,sides=10):
        a=np.arange(sides+1)*2*pi/sides; q=lambda r,z,t:(x+r*np.cos(t),y+r*np.sin(t),z)
        for i in range(sides): quad((q(r0,z0,a[i]),q(r0,z0,a[i+1]),q(r1,z1,a[i+1]),q(r1,z1,a[i])),k)
    def house(s,z,shade):
        t,w,d,h=s['turn'],s['wide']/2,s['deep']/2,s['high']; e=np.cos(t),np.sin(t); q=lambda a,b,zz:(s['x']+a*e[0]-b*e[1],s['y']+a*e[1]+b*e[0],zz); wall=z+h*.55
        P=[(-w,-d),(w,-d),(w,d),(-w,d)]
        for i in range(4): a,b=P[i],P[(i+1)%4]; quad((q(*a,z),q(*b,z),q(*b,wall),q(*a,wall)),np.array((196,170,126))*shade); f=1.12; g=.25; quad((q(a[0]*f,a[1]*f,wall-.15),q(b[0]*f,b[1]*f,wall-.15),q(b[0]*g,b[1]*g,z+h),q(a[0]*g,a[1]*g,z+h)),np.array((142,96,62))*shade)
    r=np.random.default_rng(3)
    for s in told['sites']:
        if s['needs'] or not s['from']<=year<s['to'] or np.hypot(s['x']-middle[0],s['y']-middle[1])>230: continue
        g=ground(s['x'],s['y']); z=g+s['floor']; house(s,z,r.uniform(.88,1.1))
        if s['floor']<=0: continue
        R=np.sqrt(s['wide']*s['deep']/pi+4)*1.05; ring(s['x'],s['y'],R,z-.3,R,z,(150,120,80),12); ring(s['x'],s['y'],R,z,.1,z,(178,148,102),12)
        if s['posts']>0:
            for a in range(6): u=a*pi/3+s['turn']; ring(s['x']+R*.85*np.cos(u),s['y']+R*.85*np.sin(u),.13,g-.5,.13,z,(150,120,84),4)
        elif s['on']>0:
            for a in range(6): u=a*pi/3; p=(s['x'],s['y'],z-R*.9); b=(s['x']+R*.8*np.cos(u),s['y']+R*.8*np.sin(u),z-.2); o=np.array((-np.sin(u),np.cos(u),0))*.1; quad((np.subtract(p,o),np.add(p,o),np.add(b,o),np.subtract(b,o)),(140,110,76))
    for s in told['stems']:
        if not s['from']<=year<s['to']: continue
        g=ground(s['x'],s['y']); q=s['r']; m=len(q)-1; k=kStem.get(s['stuff'],(160,150,140))
        for i in range(m): ring(s['x'],s['y'],q[i],g-.5+(s['high']+.5)*i/m,q[i+1],g-.5+(s['high']+.5)*(i+1)/m,k,14)
        if s['foot']>q[0]*1.02: ring(s['x'],s['y'],s['foot'],g-.3,q[0],g+(s['foot']-q[0])*1.2,(150,146,138),14)
    tall,_,thick=told['tree']
    for x,y,gone in told['trunks']:
        along=(x-middle[0])*np.cos(look)+(y-middle[1])*np.sin(look); aside=abs((y-middle[1])*np.cos(look)-(x-middle[0])*np.sin(look))
        if gone<=year or np.hypot(x-middle[0],y-middle[1])>300 or (along>6 and aside<(back+8-along)*.75+8): continue
        h=tall*r.uniform(.8,1.1); g=ground(x,y); ring(x,y,thick/2,g-.5,thick*.08,g+h*.85,(104,84,66),6); k=np.array((86,128,68))*r.uniform(.85,1.12); R=h*.17
        for b in range(3):
            o=(x+r.normal(0,R*.4),y+r.normal(0,R*.4)); w=R*r.uniform(.55,.8); z=g+h*.8+r.normal(0,R*.3); a=[(np.sin(j*pi/4)*w,z-np.cos(j*pi/4)*w*.75) for j in range(5)]
            for j in range(4): ring(*o,max(a[j][0],.02),a[j][1],max(a[j+1][0],.02),a[j+1][1],k,7)
    q=12
    for x in np.arange(middle[0]-300,middle[0]+300,q):
        for y in np.arange(middle[1]-300,middle[1]+300,q): quad([(a,b,ground(a,b)) for a,b in((x,y),(x+q,y),(x+q,y+q),(x,y+q))],np.array((124,138,88))*r.uniform(.97,1.03))
    P=np.array(tri,float); C=np.array(col,float); N=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); N/=np.linalg.norm(N,axis=1)[:,None]+1e-12
    eye=np.array((middle[0]+back*np.cos(look),middle[1]+back*np.sin(look),0.)); eye[2]=ground(*eye[:2])+up; to=np.array((*middle,ground(*middle)+7)); f=to-eye; f/=np.linalg.norm(f); rt=np.cross(f,(0,0,1)); rt/=np.linalg.norm(rt); u_=np.cross(rt,f)
    V=P-eye; X,Y,D=V@rt,V@u_,V@f; ok=(D>2).all(1); N[(N*V.mean(1)).sum(1)>0]*=-1; C,N,X,Y,D=[a[ok] for a in (C,N,X,Y,D)]; w,h=W*S,H*S; F=h*1.25; sx=w/2+X/D*F; sy=h/2-Y/D*F
    light=.52+.5*np.clip(N@np.array((-.5,-.45,.74)),0,1); fog=1-np.exp(-D.mean(1)/520); col=np.clip(C*light[:,None]*(1-fog[:,None])+kSky*fog[:,None],0,255).astype(np.uint8); zb=np.zeros((h,w),np.float32); im=np.empty((h,w,3),np.uint8); im[:]=kSky
    for i in np.argsort(D.mean(1)):
        x0,x1=int(max(0,sx[i].min())),int(min(w-1,sx[i].max()))+1; y0,y1=int(max(0,sy[i].min())),int(min(h-1,sy[i].max()))+1
        if x1<=x0 or y1<=y0: continue
        a,b,e=zip(sx[i],sy[i]); den=(b[1]-e[1])*(a[0]-e[0])+(e[0]-b[0])*(a[1]-e[1])
        if abs(den)<1e-9: continue
        gx=np.arange(x0,x1,dtype=np.float32); gy=np.arange(y0,y1,dtype=np.float32)[:,None]; u=((b[1]-e[1])*(gx-e[0])+(e[0]-b[0])*(gy-e[1]))/den; v=((e[1]-a[1])*(gx-e[0])+(a[0]-e[0])*(gy-e[1]))/den; t=1-u-v; iz=u/D[i,0]+v/D[i,1]+t/D[i,2]; z=zb[y0:y1,x0:x1]; m=(u>=-1e-6)&(v>=-1e-6)&(t>=-1e-6)&(iz>z); z[m]=iz[m]; im[y0:y1,x0:x1][m]=col[i]
    return Image.fromarray(im).resize((W,H),Image.LANCZOS)
if __name__=='__main__':
    shots=[a.split('=',1) for a in sys.argv[3:]]
    def middle(year):      # where most stems stand close together in that year, before the first of them where most houses do
        on=[s for s in told['stems'] if s['from']<=year<s['to']] or [s for s in told['sites'] if not s['needs'] and s['from']<=year<s['to']]; near=lambda s:sum(np.hypot(s['x']-t['x'],s['y']-t['y'])<60 for t in on); best=max(on,key=near); about=[s for s in on if np.hypot(s['x']-best['x'],s['y']-best['y'])<60]; return np.mean([s['x'] for s in about]),np.mean([s['y'] for s in about])
    try: font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',26)
    except OSError: font=ImageFont.load_default()
    across=2 if len(shots)>1 else 1; rows=(len(shots)+across-1)//across; sheet=Image.new('RGB',(W*across,(H+50)*rows),(246,246,242)); pen=ImageDraw.Draw(sheet)
    for i,(y,words) in enumerate(shots): x,z=i%across*W,i//across*(H+50); sheet.paste(view(first+float(y),middle(first+float(y)),95,34,-2.2),(x,z+50)); pen.text((x+16,z+10),words,font=font,fill=(30,30,30))
    sheet.save(sys.argv[2])
