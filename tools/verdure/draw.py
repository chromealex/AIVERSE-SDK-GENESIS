# The picture of docs/verdure.md: verdure0 plants.json; python3 tools/verdure/draw.py plants.json plants.jpg (wants Pillow and DejaVu Sans).
import json,math,random,sys
from PIL import Image,ImageDraw,ImageFont
d=json.load(open(sys.argv[1])); SS=2
F=lambda n:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',n*SS)
W,H=560,430; cols=[0,2,3,4]; img=Image.new('RGB',((W*4+40)*SS,(H*4+90)*SS),(247,246,241)); dr=ImageDraw.Draw(img)
def vec(a,b,t):return tuple(x+t*y for x,y in zip(a,b))
def norm(v):
    n=math.sqrt(sum(x*x for x in v)) or 1;return tuple(x/n for x in v)
def cross(a,b):return(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def turn(dirn,ang,az):
    u=norm(cross(dirn,(0,1,0) if abs(dirn[1])<.95 else (1,0,0)));v=cross(dirn,u)
    s=tuple(math.cos(az)*x+math.sin(az)*y for x,y in zip(u,v));return norm(tuple(math.cos(ang)*x+math.sin(ang)*y for x,y in zip(dirn,s)))
def build(k,rng):
    parts=[]; F_=k['forks']; H0=k['stem']['L']; parts.append(('stem',(0,0,0),(0,H0,0),k['foot']/2,k['stemGreen']>.05))
    total=1;n=1
    for a in (k['axis'] if F_>1 else []): n*=max(1,a['many']); total+=n
    if F_==1: total=sum(b['many'] for b in k['boughs'])
    keep=min(1,(5000/total)**(1/max(1,F_-1))) if F_>1 else 1
    def grow(o,dr_,a,level,r):
        e=vec(o,dr_,a['L'])
        last=level==F_-1
        if a['wide']>a['thick'] and a['green']>.05: parts.append(('blade',o,e,a['wide'],a['green']))
        else: parts.append(('rod',o,e,max(r,a['thick']/2),a['green']>.05))
        if last:return
        c=k['axis'][level+1]; m=c['many']*(keep if level+1<=F_-1 else 1); m=max(1,int(m)+(rng.random()<m%1)); base=rng.random()*6.28
        for i in range(m):
            t=(i+.6)/m; az=base+(math.pi*(i%2) if c['rows']>.5 else i*2.4); grow(vec(o,dr_,a['L']*(.25+.75*t)),turn(dr_,c['angle'],az),c,level+1,r*.45)
    if F_:
        i=0; lone=sum(b['many'] for b in k['boughs'])<1.01
        for h,b in enumerate(k['boughs']):
            m=(h==0) if lone else max(0,int(b['many'])+(rng.random()<b['many']%1))
            for j in range(m):
                f=[.12,.5,1][h]+(rng.random()-.5)*[.2,.3,.0][h]-(.12*rng.random() if h==2 and m>1 else 0); az=i*2.4+rng.random()*.4; i+=1
                grow((0,H0*f,0),turn((0,1,0),b['angle'],az),b,0,k['bough'])
    return parts
def put(k,x0,y0,scale,rng):
    P=build(k,rng); P.sort(key=lambda p:p[1][2]+p[2][2])
    pr=lambda q:(x0+q[0]*scale+q[2]*.18*scale,y0-q[1]*scale+q[2]*.10*scale)
    for kind,a,b,w,g in P:
        A,B=pr(a),pr(b); depth=max(-1,min(1,(a[2]+b[2])/2/max(.1,k['tall'])*1.5)); L=.82+.18*depth+(rng.random()-.5)*.12
        if kind=='blade':
            t_=norm(tuple(q-o for o,q in zip(a,b))); u=norm(cross(t_,(0,1,0) if abs(t_[1])<.98 else (0,0,1))); v=cross(u,t_); roll=(rng.random()-.5)*1.2; hw=w*(.8+.2*rng.random())/2; n_=tuple(hw*(math.cos(roll)*x+math.sin(roll)*y) for x,y in zip(u,v))
            pts=[pr(tuple(o+(q-o)*t+s_*m for o,q,m in zip(a,b,n_))) for t,s_ in ((0,0),(.12,.55),(.3,.9),(.5,1),(.7,.85),(.88,.45),(1,0),(.88,-.45),(.7,-.85),(.5,-1),(.3,-.9),(.12,-.55))]
            dr.polygon(pts,fill=tuple(int(c*L) for c in (98,148,72)))
        else:
            col=tuple(int(c*L) for c in ((120,150,84) if g else (128,104,80))); r0=max(.5*SS,w*scale); r1=r0*(.45 if kind=='stem' else .5)
            dx,dy=B[0]-A[0],B[1]-A[1]; n=math.hypot(dx,dy) or 1; nx,ny=-dy/n,dx/n
            dr.polygon([(A[0]+nx*r0,A[1]+ny*r0),(B[0]+nx*r1,B[1]+ny*r1),(B[0]-nx*r1,B[1]-ny*r1),(A[0]-nx*r0,A[1]-ny*r0)],fill=col)
def person(x,y,s):
    h=1.75*s; c=(60,60,66); dr.ellipse((x-h*.065,y-h,x+h*.065,y-h*.87),fill=c); dr.rounded_rectangle((x-h*.11,y-h*.85,x+h*.11,y-h*.45),radius=max(1,h*.05),fill=c); dr.rectangle((x-h*.09,y-h*.5,x-h*.015,y),fill=c); dr.rectangle((x+h*.015,y-h*.5,x+h*.09,y),fill=c)
heads=['Тёплая влажная суша','Прохладная влажная','Холодная','Тёплая сухая']
dr.text((20*SS,14*SS),'Растения, которые выбрал отбор. Рядом человек 1,75 м; в каждой клетке свой масштаб; цвет условный',font=F(20),fill=(30,30,30))
def fmt(v,n=1):return (f'{v:.{n}f}').replace('.',',')
for i,p in enumerate(d['planets']):
    order=sorted([q for q in p['places'] if q['ground']==0],key=lambda q:-q['C']); warm=[q for q in order if q['C']>=(order[0]['C']-8)]; warm.sort(key=lambda q:-q['rain']); rest=[q for q in order if q not in warm]; row=(warm[:1]+rest[:1]+rest[-1:]+warm[-1:])
    for j,q in enumerate(row):
        X=(20+j*W)*SS;Y=(60+i*H)*SS; dr.rounded_rectangle((X,Y,X+(W-12)*SS,Y+(H-14)*SS),radius=8*SS,fill=(255,255,255))
        dr.text((X+12*SS,Y+8*SS),f"{p['name']}. {fmt(q['C'])} °C, осадки {int(q['rain'])} мм",font=F(15),fill=(40,40,40))
        ks=[k for k in q['kinds'] if k['green']>.05][:3]
        if not ks: dr.text((X+12*SS,Y+200*SS),'ничего не выжило',font=F(16),fill=(150,60,40)); continue
        ks.sort(key=lambda k:k['tall'])
        def half(k):
            if not k['forks']: return k['foot']
            r=0
            for b in k['boughs']:
                a=b['angle'];x=b['L']*math.sin(min(a,1.57))
                for c in k['axis'][1:]: a=.6*a+.6*c['angle'];x+=.6*c['L']*math.sin(min(a,1.57))
                r=max(r,x)
            return max(r,k['foot'])
        box=[]
        for k in ks:
            P=build(k,random.Random(5)); X_=[e+g*(p[3]/2 if p[0]=='blade' else 0) for p in P for e in (p[1][0]+.18*p[1][2],p[2][0]+.18*p[2][2]) for g in (-1,1)]; box.append((min(X_+[-k['foot']]),max(X_+[k['foot']]),max(max(p[1][1],p[2][1])+.15*(p[3] if p[0]=='blade' else 0) for p in P)))
        gap=.06*max(1.75,max(b[2] for b in box)); wide=.42+sum(b[1]-b[0]+gap for b in box); tall=max([1.75]+[b[2] for b in box])
        s=min((H-115)*SS/(tall*1.04),(W-60)*SS/wide); y=Y+(H-62)*SS; x=X+((W-12)*SS-wide*s)/2; person(x+.2*s,y,s); x+=(.42+gap)*s
        for k,b in zip(ks,box): put(k,x-b[0]*s,y,s,random.Random(5)); x+=(b[1]-b[0]+gap)*s
        dr.rectangle((X+2*SS,y,X+(W-14)*SS,Y+(H-22)*SS),fill=(255,255,255)); dr.rectangle((X-6*SS,Y+(H-14)*SS+1,X+(W-6)*SS,Y+(H+60)*SS),fill=(247,246,241)); dr.line((X+8*SS,y,X+(W-20)*SS,y),fill=(170,160,140),width=SS)
        t='; '.join(fmt(k['tall'],1 if k['tall']>=1 else 2)+' м' for k in ks); dr.text((X+12*SS,Y+(H-56)*SS),f"высота {t}",font=F(13),fill=(70,70,70)); dr.text((X+12*SS,Y+(H-38)*SS),f"зелени {fmt(q['green'])} м²/м², прирост {fmt(q['grows'])} кг/м² в год, запас {fmt(q['kg'])} кг/м²",font=F(13),fill=(70,70,70))
img=img.resize((img.width*3//4,img.height*3//4),Image.LANCZOS); img.save(sys.argv[2],quality=88)
