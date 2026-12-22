"""Pictures of 4 x 4 cells from above by overview.cpp (g++ -std=c++20 -O2 -I<repository> overview.cpp -o overview). raw14: the cells of pack.py out of zlib."""
import os,collections,subprocess,concurrent.futures as cf,glob
from PIL import Image
g=collections.defaultdict(list)
for p in glob.glob('raw14/*/*.bin'):
    x,y=map(int,os.path.basename(p)[:-4].split('-')); g[os.path.basename(os.path.dirname(p)),x>>2,y>>2].append(p)
os.makedirs('cells/over',exist_ok=True)
def one(k):
    t='/tmp/ov-%d-%d.rgb'%k[1:]; subprocess.run(['./overview',t]+g[k],check=True)
    Image.frombytes('RGB',(512,1024),open(t,'rb').read()).save('cells/over/%d-%d.jpg'%k[1:],quality=84,subsampling=0); os.remove(t)
with cf.ThreadPoolExecutor(4) as e: print(len(list(e.map(one,g))),'blocks')
