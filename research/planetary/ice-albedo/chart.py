"""Plot the measured history without interpolation between missing runs."""
import csv
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

base = Path(__file__).resolve().parent
with (base/'history.csv').open() as stream:
    rows = [dict((k,int(v)) for k,v in row.items()) for row in csv.DictReader(stream)]
colors = {0:'#ad4c0a', 500:'#007c73', 1000:'#4247af'}
svg = ET.Element('svg', xmlns="http://www.w3.org/2000/svg", viewBox="0 0 1100 1040",
                 width="1100",height="1040",style="background:white;font-family:Arial,sans-serif")


def label(x,y,value,size=14,color='#233249',align='start',weight='400'):
    t = ET.SubElement(svg,'text',x=str(x),y=str(y),fill=color,
                      style=f'font-size:{size}px;font-weight:{weight};text-anchor:{align}')
    t.text = str(value)


def line(x,y,x2,y2,c='#d9e1eb'):
    ET.SubElement(svg,'line', x1=str(x),x2=str(x2),y1=str(y),y2=str(y2),stroke=c)


def panel(x,y,w,h,key,title,unit,low,high,ticks,scale=1,step=False):
    first,last = ticks[0],ticks[-1]
    X = lambda t: x+w*(t-first)/(last-first)
    Y = lambda v: y+h*(high-v)/(high-low)
    label(x,y-15,title+'  ·  '+unit,16,weight='600')
    for v in [low,(low+high)/2,high]:
        line(x,Y(v),x+w,Y(v))
        label(x-10,Y(v)+5,f'{v:g}',13,align='end')
    for t in ticks:
        line(X(t),y,X(t),y+h)
        label(X(t),y+h+18,t,13,align='middle')
    for f,c in colors.items():
        data = [r for r in rows if r['feedbackPermille']==f and first<=r['tick']<=last]
        path = []
        for r in data:
            u,v = X(r['tick']),Y(r[key]*scale)
            assert y-0.01<=v<=y+h+0.01
            if step and path:
                path.append(f'H{u:.2f}V{v:.2f}')
            else:
                path.append(('L' if path else 'M')+f'{u:.2f},{v:.2f}')
        ET.SubElement(svg,'path',d=''.join(path),fill='none',stroke=c,
                      style='stroke-width:2.5;stroke-linejoin:round')
    if key=='region47MilliK':
        ET.SubElement(svg,'path',d=f'M{x},{Y(273.16)}h{w}',stroke='#43516a',
                      style='stroke-dasharray:6 5')


ET.SubElement(svg,'rect',width='1100',height='1040',fill='#ffffff')
label(52,46,'GENESIS    /    Лёд, вода и популяция',27,weight='700')
label(52,77,'earthOcean   ·   схема 21   ·   seed 42   ·   район 47   ·   по горизонтали шаг модели',16)
for i,(f,c) in enumerate(colors.items()):
    x = 706+i*118
    line(x,41,x+22,41,c)
    label(x+28,46,f'{f} ‰',16,c,weight='700')
full = [0,55,128,256,384,469,512]
panel(90,140,935,145,'iceCells','Ледяной покров','% площади',0,100,full,100/2048)
panel(90,365,430,135,'albedoUsed','Использованное альбедо','‰',250,570,[0,128,256,384,512])
panel(600,365,425,135,'absorbedPermille','Поглощённый поток','‰ опорного',300,750,[0,128,256,384,512])
panel(90,580,430,135,'region47MilliK','Температура района 47','K',245,325,[31,55,128,256,384,512],.001)
panel(600,580,425,135,'region47Liquid','Жидкая вода в районе 47','индекс',0,1,[0,63,136,256,363,512],.001,True)
panel(90,805,935,120,'population','Глобальная численность','индекс модели, шаги 45–115',0,4,[45,52,57,64,73,90,106,115],1,True)
label(52,987,'Пунктир показывает порог SDK 273,160 K. Температура показана с шага 31 после начального перегрева.',15)
label(52,1012,'После шага 106 во всех трёх опытах численность остаётся нулевой до конца расчёта на шаге 512.',15)
ET.indent(svg)
output = ET.tostring(svg,encoding='utf-8')+b'\n'
path = base/'history.svg'
if '--write' in sys.argv:
    path.write_bytes(output)
if path.read_bytes()!=output:
    raise SystemExit('chart mismatch')
