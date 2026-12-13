"""SVGs from complete study output. Coordinates are deterministic."""
import csv
from statistics import mean
from xml.etree import ElementTree as ET

INK, GRAY, LINE = '#182942', '#4a6074', '#d2dde4'
TEAL, BLUE, ORANGE = '#007666', '#2854be', '#b74816'


def svg(title, subtitle, width=1000, height=510):
    s = ET.Element('svg', xmlns="http://www.w3.org/2000/svg", viewBox=f'0 0 {width} {height}',
                   width=str(width), height=str(height))
    ET.SubElement(s, 'title').text = title
    ET.SubElement(s, 'rect', width=str(width), height=str(height), fill='#f8fbfc')
    label(s, 36, 43, title, size=25, bold=True)
    label(s, 36, 71, subtitle, GRAY, size=15)
    return s


def label(s, x, y, txt, color=INK, size=13, anchor='start', bold=False):
    a = {'font-family':'Arial, sans-serif', 'font-size':str(size),
         'font-weight':'bold' if bold else 'normal', 'text-anchor':anchor}
    ET.SubElement(s, 'text', x=str(x), y=str(y), fill=color, **a).text = str(txt)


def line(s, x, y, u, v, color=LINE, w=1, dash='none'):
    ET.SubElement(s, 'line', x1=str(x), y1=str(y), x2=str(u), y2=str(v),
                  stroke=color, **{'stroke-width':str(w), 'stroke-dasharray':dash})


def write(s, out, name):
    ET.indent(s)
    ET.ElementTree(s).write(out/name, encoding='utf-8')


def curves(out, frames):
    s = svg('Discovery slows in both encodings',
            'Distinct response tables absent at founding  /  mean across 16 seeds  /  24 evaluations per generation')
    arms = [('fixed','Fixed', TEAL), ('changing','Changing',BLUE), ('random','Random search',ORANGE),
            ('point','Point only',GRAY)]
    for i, (_, name, color) in enumerate(arms):
        x = 68 + 207*i
        line(s,x,106,x+29,106,color,3)
        label(s,x+39,111,name,color,15,bold=True)
    for rep, x0, name in [('dag',78,'Dependency graph'),('tape',565,'Register tape')]:
        label(s,x0,150,name,size=17,bold=True)
        for k in range(0,251,50):
            line(s,x0,425-k,x0+352,425-k)
            label(s,x0-10,430-k,k,GRAY,anchor='end')
        for t in range(0,1025,256):
            label(s,x0+t*352/1024,448,t,GRAY,anchor='middle')
        label(s,x0+176,482,'Generation',GRAY,15,'middle')
        for arm, _, color in arms:
            subset = [r for r in frames if r['rep']==rep and r['arm']==arm]
            last = (x0,425)
            for t in range(64,1025,64):
                v = mean(r['novel'] for r in subset if r['t']==t)
                pt = (x0+t*352/1024,425-v)
                line(s,*last,*pt,color,2.7)
                last = pt
            label(s,last[0]+7,last[1]+(11 if arm=='fixed' else -1),f'{v:.1f}',color,13,bold=True)
    write(s,out,'discovery.svg')


def tree(out, log):
    s = svg('Early descent and exchanges',
            'Fixed graph run  /  seed 0  /  all 24 slots at generations 0–10  /  node labels are entity IDs',
            width=1130,height=804)
    for i, (name,c) in enumerate([('Primary parent', GRAY), ('Donor', ORANGE),
                                    ('Founder response', BLUE), ('Other response', TEAL)]):
        x = 44+i*251
        line(s,x,107,x+27,107,c,3,'4 3' if i==1 else 'none')
        label(s,x+37,112,name,c,15,bold=True)
    subset = log[:24*11]
    # Order siblings together, preserving entity IDs and all donor links.
    rank = {-1: 0}
    for t in range(11):
        group = sorted(subset[t*24:(t+1)*24], key=lambda r: rank[r['parent']])
        rank.update({r['id']: j for j, r in enumerate(group)})

    def xy(i):
        return 95+95*(i//24), 168+26*rank[i]
    for t in range(11):
        label(s,xy(24*t)[0],144,f't = {t}',GRAY,13,'middle')
    for key in ('parent','donor'):
        for r in subset:
            if r[key] >= 0:
                line(s,*xy(r[key]),*xy(r['id']),
                     *[(GRAY,1,'none'),(ORANGE,2.5,'5 3')][key=='donor'])
    for r in subset:
        x,y = xy(r['id'])
        color = BLUE if r['mask'] in (170,204) else TEAL
        b = ET.SubElement(s,'rect',x=str(x-14),y=str(y-10),width='28',height='20',rx='5',fill=color)
        ET.SubElement(b,'title').text = f"Mask {r['mask']} · {r['operation']} · line {r['line']}"
        label(s,x,y+4,r['id'],'white',11,'middle',True)
    write(s,out,'pedigree.svg')


def space(out):
    s = svg('Exchange reduces divergence under neutral sampling',
            'Absolute frequency gap at generation 64  /  mean ± SE across 128 seeds  /  SDK sites 62 and 63',
            height=460)
    with (out/'C_summary.csv').open() as f:
        data = {(r['mode'],r['metric']):r for r in csv.DictReader(f) if r['t']=='64'}
    for x, name, color in [(200,'Origin tag', BLUE),(435,'Initially balanced marker',TEAL)]:
        line(s,x,110,x+33,110,color,10)
        label(s,x+46,115,name,color,15,bold=True)
    for k in range(5):
        x = 200+170*k
        line(s,x,135,x,410)
        label(s,x,431,k/4,GRAY,anchor='middle')
    for i, arm in enumerate(('isolated','limited','free','contact','refound','local')):
        y = 154+i*46
        label(s,38,y+9,arm.capitalize(),size=15,bold=True)
        for j, (metric,color) in enumerate([('gap',BLUE),('passive_gap',TEAL)]):
            r = data[arm,metric]
            x = 200+680*float(r['mean'])
            d = 680*float(r['se'])
            v = y+j*16
            line(s,200,v,x,v,color,10)
            line(s,x-d,v,x+d,v,INK,2)
            label(s,x+d+10,v+4,f"{float(r['mean']):.3f}",color)
    write(s,out,'isolation.svg')
