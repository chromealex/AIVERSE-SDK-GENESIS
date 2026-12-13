"""Deterministic SVG figures derived exclusively from the CSV outputs."""
import csv
import math
import sys
from pathlib import Path

root = Path(sys.argv[1])
blue, orange, ink, muted = '#096778', '#ba481d', '#132e42', '#486078'


def read(name):
    with (root / (name+'.csv')).open() as stream:
        return list(csv.DictReader(stream))


def text(x, y, msg, size=16, fill=ink, anchor='start', weight=400):
    items.append(f'<text x="{x:.2f}" y="{y:.2f}" font-size="{size}" fill="{fill}" '
                 f'text-anchor="{anchor}" font-weight="{weight}">{msg}</text>')


def line(x, y, a, b, color='#d7e3eb', width=1):
    items.append(f'<path d="M{x:.2f} {y:.2f} L{a:.2f} {b:.2f}" stroke="{color}" stroke-width="{width}"/>')


def start(title, subtitle, source):
    items.clear()
    items.append('<svg xmlns="http://www.w3.org/2000/svg" width="1040" height="620" '
                 'viewBox="0 0 1040 620" font-family="Arial, sans-serif">')
    items.append('<rect width="1040" height="620" fill="#ffffff"/>')
    text(36, 46, title, 28, weight=700)
    text(36, 78, subtitle, 17, muted)
    for x, name, color in [(36, 'GENESIS', blue), (180, source, orange)]:
        line(x, 112, x+24, 112, color, 5)
        text(x+34, 118, name, 16, color, weight=700)


def save(name):
    (root / (name+'.svg')).write_text('\n'.join(items+['</svg>','']), encoding='utf-8')


def curve(data, color):
    points = ' '.join(f'{x:.2f},{y:.2f}' for x, y in data)
    items.append(f'<polyline points="{points}" stroke="{color}" stroke-width="3" fill="none"/>')
    for x, y in data:
        items.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="4" fill="{color}"/>')


items = []
start('Температура воздуха и поверхности', 'Годовые средние   /   12 равноплощадных полос   /   июль 2005 — июнь 2015', 'NCEP–NCAR R1')
text(86, 164, 'Воздух  ·  давление, гПа', 18, weight=700)
text(585, 164, 'Поверхность  ·  температура, K', 18, weight=700)


def xp(t):
    return 86+4*(t-195)


def yp(p):
    return 192+328*math.log(p/10)/math.log(100)


def xl(lat):
    return 585+(lat+70)*2.85


def yl(t):
    return 520-6*(t-250)


for p in (10, 20, 50, 100, 200, 500, 1000):
    text(74, yp(p)+5, p, 15, muted, 'end')
    line(86, yp(p), 506, yp(p))
for t in range(200, 301, 20):
    text(xp(t), 545, t, 15, muted, 'middle')
for t in range(250, 306, 10):
    text(573, yl(t)+5, t, 15, muted, 'end')
    line(585, yl(t), xl(70), yl(t))
for lat in range(-60, 61, 30):
    text(xl(lat), 545, str(lat)+'°', 15, muted, 'middle')
for key, col in [('NCEP_K', orange), ('model_K', blue)]:
    curve([(xp(float(r[key])), yp(float(r['hPa']))) for r in read('profile') if r[key]], col)
    curve([(xl(float(r['lat_deg'])), yl(float(r[key]))) for r in read('latitude')
           if r['field'] == 'skin_K'], col)
text(86, 578, 'Температура, K  ·  14 общих уровней', 16, muted)
text(585, 578, 'Широта  ·  с юга на север', 16, muted)
save('profiles')

start('Потоки на верхней границе атмосферы', 'Вт/м²   /   сезонный расчёт   /   входящий поток задан по CERES', 'CERES EBAF 4.1')
values = {r['flux']: r for r in read('toa') if r['test'] == 'zones12'}
for i, (key, title) in enumerate([('SWdown', 'Солнце ↓'), ('SWup', 'Отражение ↑'), ('LWup', 'Тепловой ↑')]):
    y = 172+100*i
    text(36, y+28, title, 18, weight=700)
    for j, (field, color) in enumerate([('model_W_m2', blue), ('CERES_W_m2', orange)]):
        v = float(values[key][field])
        length = v*2
        items.append(f'<rect x="202" y="{y+30*j}" width="{length:.2f}" height="22" fill="{color}"/>')
        text(212+length, y+17+j*30, f'{v:.2f}', 17, color, weight=700)
line(36, 468, 1004, 468)
text(36, 502, 'Остаток энергии  ·  вниз положительный', 18, weight=700)
for x, field, color, label in [(36, 'model_W_m2', blue, 'GENESIS'), (300, 'CERES_W_m2', orange, 'CERES')]:
    v = float(values['netDown'][field])
    text(x, 540, f'{label}   {v:+.6f}', 19, color, weight=700)
text(36, 583, 'Для CERES принят опубликованный дисбаланс. Округление трёх потоков даёт 0,8 Вт/м².', 16, muted)
save('energy')
