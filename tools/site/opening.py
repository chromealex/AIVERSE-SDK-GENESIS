# Cuts the shots of tools/site/opening.js out for the page: examples/site/open/*.webp and open.json.
import json,glob,os,sys
from PIL import Image,ImageDraw,ImageFilter
S=sys.argv[1];D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../examples/site/open');os.makedirs(D,exist_ok=True);tab={}
H=1000;R=.38*H;half=int(R*1.25)
def mask(n,k,soft):
    m=Image.new('L',(n,n),0);d=ImageDraw.Draw(m);r=n/2*k;d.ellipse((n/2-r,n/2-r,n/2+r,n/2+r),fill=255);return m.filter(ImageFilter.GaussianBlur(n*soft))
BIG={'saturn','sun','uranus'}
SKIP={'eros','ida','itokawa','toutatis','atlas','daphnis', 'pan', 'arrokoth', 'hydra'}      # long ones, which the round cut would maim, and those with Saturn behind them, which is elsewhere an hour later
for f in sorted(glob.glob(S+'/*.json')):
    if os.path.basename(f)[:-5] in SKIP: continue
    n=os.path.basename(f)[:-5];q=json.load(open(f));id=q['body']
    if n.split('-')[-1].isdigit() and n.startswith('earth-'): id='earth'
    im=Image.open(f'{S}/{n}.png').convert('RGB').crop((H//2-half,H//2-half,H//2+half,H//2+half))
    im.putalpha(mask(half*2,.93 if n in BIG else .86,.012));im.save(f'{D}/{n}.webp',quality=80,method=6,alpha_quality=60)
    if n.startswith('earth-'): tab['earth']={'lat':q['lat'],'east':48.70}
    else: tab[n]={'lat':q['lat'],'lon':q['lon'],'sun':q['sun']}
    print(n,q['share'],round(q['d'],1),os.path.getsize(f'{D}/{n}.webp'))
open(f'{D}/open.json','w').write(json.dumps(tab,separators=(',',':'))+'\n')
