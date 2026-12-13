"""Standalone plots from the archived ledger. No external fonts or graphics libraries."""
from pathlib import Path
import csv
import math
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parent
INK,TEAL,RED,BLUE,GRID = "#18324c","#007963","#b54220","#385aba","#d9e3eb"


def rows(name):
    with (ROOT/name).open() as f:
        return list(csv.DictReader(f))


def label(x,y,t,size=16,color=INK,anchor="start",weight=400):
    return f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}" fill="{color}" font-weight="{weight}">{t}</text>'


def line(x,y,a,b,color=GRID,width=1,dash="none"):
    return f'<path d="M{x},{y} L{a},{b}" stroke="{color}" stroke-width="{width}" stroke-dasharray="{dash}"/>'


def curve(points,col):
    pts = " ".join(f"{x:.2f},{y:.2f}" for x,y in points)
    return f'<polyline points="{pts}" stroke="{col}" fill="none" stroke-width="3" stroke-linejoin="round"/>'


def write(name,title,parts):
    src = [f'<svg xmlns="http://www.w3.org/2000/svg" width="1060" height="530" viewBox="0 0 1060 530"><title>{title}</title>',
           '<rect width="1060" height="530" fill="white"/><g font-family="Arial, sans-serif">',
           label(34,44,title,25,weight=700),*parts,"</g></svg>"]
    blob = ("\n".join(src)+"\n").encode()
    ET.fromstring(blob)
    path = ROOT/name
    if "--write" in sys.argv:
        path.write_bytes(blob)
    assert blob==path.read_bytes()


def resolution():
    data = [r for r in rows("grid.csv") if r["seed"]=="42" and r["region"]=="47"
            and r["steps"]=="16" and r["scale"]!="0"]
    fixed = [r for r in rows("units.csv") if r["fixed_packet_C"]=="4"]
    g = [label(34,76,"Район 47   /   seed 42   /   16 подшагов за условный год   /   по вертикали — шаг первого нуля")]
    y = lambda n: 434-3.3*(n-50)
    for i,(name,case,col) in enumerate([("Базовый","base",BLUE),("Без ледовой связи","iceOff",TEAL),
                                      ("Без газообмена","exchangeOff",RED)]):
        a = 84+i*335
        g.append(label(a+119,123,name,19,col,"middle",700))
        for tick in range(60,141,20):
            g.extend([line(a-10,y(tick),a+248,y(tick)),label(a-16,y(tick)+5,tick,14,INK,"end")])
        baseline = {int(r["first_zero"]) for r in fixed if r["case"]==case}
        assert len(baseline)==1
        b = y(baseline.pop())
        g.append(line(a,b,a+237,b,INK,2,"5 4"))
        points = []
        for j,r in enumerate(r for r in data if r["case"]==case):
            n = int(r["first_zero"])
            x = a+j*79
            points.append((x,y(n)))
            g.extend([label(x,459,"×"+r["scale"],15,INK,"middle"),
                      label(x,y(n)-11,n,16,col,"middle",700),
                      f'<circle cx="{x}" cy="{y(n)}" r="5" fill="{col}"/>'])
        g.append(curve(points,col))
    g.extend([line(50,498,94,498,INK,2,"5 4"),label(104,503,"Неизменная когорта 4 ммоль C"),
              line(469,498,513,498,TEAL,3),label(525,503,"Масса когорты уменьшается от 4 до 0,004 ммоль C")])
    write("resolution.svg","Когда исчезает последняя учётная единица",g)


def gap():
    data = [r for r in rows("balance.csv") if r["case"]=="iceOff" and 92<=int(r["tick"])<=167]
    x = lambda t: 112+(t-92)*12
    y = lambda b: 138+49*(2-math.log10(b))
    g = [label(34,76,"Район 47   /   без ледовой связи   /   живой углерод в ммоль C, логарифмическая шкала"),
         f'<rect x="{x(102)}" y="115" width="{x(136)-x(102)}" height="330" fill="#ecf1fd"/>',
         label(x(119),133,"Нет местной жидкой воды",15,BLUE,"middle",700)]
    for k in range(-4,3):
        g.extend([line(110,y(10**k),1014,y(10**k)),label(97,y(10**k)+5,f"{10**k:g}".replace(".",","),14,INK,"end")])
    for t in (92,102,112,122,133,136,147,157,167):
        g.append(label(x(t),466,t,14,INK,"middle"))
    for s,col in [("0",TEAL),("1000",RED)]:
        pts = [(x(int(r["tick"])),y(float(r["live"]))) for r in data if r["scale"]==s and float(r["live"])>0]
        g.append(curve(pts,col))
    g += [label(x(133)-8,299,"Шаг 133 · ноль",16,RED,"end",700),
          line(x(133),303,x(133),440,RED,1.5,"4 4"),
          label(x(136)+10,408,"Шаг 136 · вода возвращается",16,BLUE),
          line(52,501,92,501,TEAL,3),label(104,506,"Непрерывная модель"),
          line(376,501,416,501,RED,3),label(426,506,"Когорты ×1000 до первого нуля"),label(992,506,"Шаг",16,INK,"end")]
    write("return.svg","Возобновление роста зависит от смысла малого остатка",g)


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    resolution()
    gap()
