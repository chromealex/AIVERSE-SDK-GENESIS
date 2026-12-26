#!/usr/bin/env python3
"""The sheet of what peoples_taste wrote: above the house a people likes, below the one its neighbours of the same people take (PARTS=ab: above the house by use alone).  peoples_taste.py PICTURES-DIR LINES.txt OUT.jpg TITLE [IDS,WITH,COMMAS [COLUMNS]]"""
import os, re, sys
from PIL import Image, ImageDraw, ImageFont
def font(size, bold=True): return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if bold else ''), size)
pictures, lines, out, title = sys.argv[1:5]
names = dict(re.findall(r'\{"(\w+)","([^"]+)",[\d.]+', open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'peoples_table.h')).read()))
info = {l.split('\t')[0]: dict(p.split('=', 1) for p in l.rstrip('\n').split('\t') if '=' in p) for l in open(lines)}
ids = [i for i in (sys.argv[5].split(',') if len(sys.argv) > 5 else names) if 'use' in info.get(i, {})]; cols = int(sys.argv[6]) if len(sys.argv) > 6 else 5
ways = {'shell': 'цельная оболочка', 'outlines': 'слитые комнаты'}; crowns = {'ribs': 'рёбра', 'funnel': 'раструб', 'rings': 'ярусы', 'horns': 'рога'}
W, H, top = 440, 340, 74; cell = 2 * H + 62; sheet = Image.new('RGB', (W * cols + 8 * (cols - 1), top + (cell + 10) * ((len(ids) + cols - 1) // cols)), (24, 27, 33)); d = ImageDraw.Draw(sheet); d.text((14, 20), title, font=font(26), fill='white')
for n, who in enumerate(ids):
    x, y = n % cols * (W + 8), top + n // cols * (cell + 10); t = info[who]; a, b = map(float, t['use'].split('>')); kind = t['crown'].split('/')[0]; k = float(t['k']); painted = t['coat'] != '-1/-1/0'
    d.text((x + 8, y + 2), names[who], font=font(19), fill=(240, 170, 90))
    said = 'один разум, красота не нужна' if k == 0 else 'тот же дом' + (', окрашен' if painted else '') if a == b and kind == '-' else (f'польза меньше на {100 * (1 - b / a):.0f}%' if b < a * .995 else 'польза та же') + (f', {crowns[kind]}' if kind != '-' else '')
    said = ways.get(t['way'].split('>')[1], 'выращенный дом') + '; ' + said + f"; стоят {t['stands'].replace('/', ' из ')}"
    d.text((x + 8, y + 28), said, font=font(13, False), fill=(215, 215, 215))
    for i, part in enumerate(os.environ.get('PARTS', 'bc')):
        f = f'{pictures}/{who}.{part}.ppm'
        if os.path.exists(f): sheet.paste(Image.open(f), (x, y + 56 + i * (H + 3)))
sheet.save(out, quality=88)
