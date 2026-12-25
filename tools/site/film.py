# Cuts the shots of tools/site/film.js for the strip of the atlas: examples/site/film/*.webp and film.json, chapter by chapter where
# the camera stood, so that the page shows no picture of a place that was moved since. Says which places came out dark.
#   python3 tools/site/film.py SHOTS
import glob,json,os,sys
from PIL import Image,ImageStat
S=sys.argv[1];D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../examples/site/film');os.makedirs(D,exist_ok=True)
tab=json.load(open(D+'/film.json')) if os.path.exists(D+'/film.json') else {};dark=[]
for f in sorted(glob.glob(S+'/*.json')):
    q=json.load(open(f));n=os.path.basename(f)[:-5]
    if q['world'] in ('venus','titan') and q['part']!='a-story0': continue      # an even haze: the map made by radar tells more
    im=Image.open(f'{S}/{n}.png').convert('RGB');w,h=im.size;k=min(w/264,h/184);x,y=(w-264*k)/2,(h-184*k)/2
    im=im.crop((round(x),round(y),round(w-x),round(h-y)));light=ImageStat.Stat(im.convert('L').crop((im.width//4,im.height//4,im.width*3//4,im.height*3//4))).mean[0]
    im.resize((264,184),Image.LANCZOS).save(f'{D}/{n}.webp',quality=76,method=6)
    tab.setdefault(q['world'],{})[q['part']]=q['at']
    if light<28 or q['high']<20: dark.append(f"{n}: light {light:.0f} of 255, the star {q['high']} degrees high, share {q['share']:.2f}")
open(D+'/film.json','w').write(json.dumps(tab,separators=(',',':'),sort_keys=True)+'\n')
print(sum(map(len,tab.values())),'pictures',sum(os.path.getsize(f) for f in glob.glob(D+'/*.webp'))//1024,'KB');print('\n'.join(dark))
