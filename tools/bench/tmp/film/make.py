import json,glob,os,subprocess,sys,bisect
from multiprocessing import Pool
from PIL import Image,ImageDraw,ImageFont
M=json.load(open('/tmp/v/meta.json')); F=M['FPS']; W,H=960,540; I='/usr/share/fonts/opentype/inter/'
big=ImageFont.truetype(I+'Inter-Medium.otf',25); mid=ImageFont.truetype(I+'Inter-Regular.otf',27)
CARDS=[(8.594+.9,'Это рассказ по теории Большого взрыва. Он основан на фактах, но не претендует на точную научную достоверность.'),(11.154+.9,'Это не видеозапись: вся симуляция идёт в реальном времени на движке AIVERSE.')]
keys=[sorted((float(os.path.basename(p)[2:-4]),p) for p in glob.glob('/tmp/v/c/%d-*.jpg'%k)) for k in range(4)]
fin=Image.open('/tmp/v/finale.png').convert('RGB').resize((W,H)) if os.path.exists('/tmp/v/finale.png') else None
def wrap(d,t,f,w):
    L=['']
    for x in t.split():
        if d.textlength(L[-1]+' '+x,font=f)>w: L.append(x)
        else: L[-1]=(L[-1]+' '+x).strip()
    return L
def card(t):
    im=Image.new('RGB',(W,H)); d=ImageDraw.Draw(im); L=wrap(d,t,mid,680)
    for i,l in enumerate(L): d.text((W/2,H/2+(i-(len(L)-1)/2)*40),l,font=mid,fill=(235,240,250),anchor='mm')
    return im
def frame(i):
    s=i/F; k=next((k for k,(a,b) in enumerate(M['V']) if a<s<b),None)
    if k is None: im=Image.open('/tmp/v/f/s-%.4f.jpg'%s).convert('RGB')
    else:
        K=keys[k]
        if not K: return i
        j=bisect.bisect_right(K,(s,'~'))-1; j=max(j,0); a=K[j]; b=K[min(j+1,len(K)-1)]; im=Image.open(a[1]).convert('RGB').resize((W,H)); g=(s-a[0])/(b[0]-a[0]) if b[0]>a[0] else 0
        if g>0: im=Image.blend(im,Image.open(b[1]).convert('RGB').resize((W,H)),min(1,g))
    v=M['veil'][i]
    if v: im=Image.blend(im,Image.new('RGB',(W,H),[(0,0,0),(236,228,196),(230,236,243)][v[1]]),min(1,v[0]))
    if fin and s>M['LOGO']-1.6: im=Image.blend(im,fin,min(1,(s-M['LOGO']+1.6)/1.6))
    n=max(j for j,c in enumerate(M['ch']) if c[0]<=s+1e-6); t0=s-M['ch'][n][0]; a=min(1,t0/.5)
    if s<M['LOGO']-1.6 and a>0:
        sh=Image.new('L',(W,60),0); d=ImageDraw.Draw(sh); d.text((26,30),M['ch'][n][1],font=big,fill=int(255*a),anchor='lm')
        im.paste((0,0,0),(1,H-61),sh); im.paste((245,248,255),(0,H-62),sh)
    p='/tmp/v/o/%05d.jpg'%i; im.save(p,quality=90); return i
if __name__=='__main__':
    os.makedirs('/tmp/v/o',exist_ok=True); N=len(M['veil'])
    if len(sys.argv)>1: a,b=map(int,sys.argv[1:3]); R=range(a,b)
    else: R=range(N)
    with Pool(3) as p: p.map(frame,R,chunksize=40)
    for i,(t,x) in enumerate(CARDS): card(x).save('/tmp/v/card%d.png'%i)
