#!/usr/bin/env python3
"""The sheet of peoples and their houses out of what peoples_homes wrote.  peoples_sheet.py PICTURES-DIR LINES.txt OUT.jpg TITLE [WHY.tsv [ROWS.tsv]]"""
import os, re, sys
from PIL import Image, ImageDraw, ImageFont
def font(size, bold=True): return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if bold else ''), size)
pictures, lines, out, title = sys.argv[1:5]
why = dict(l.rstrip('\n').split('\t', 1) for l in open(sys.argv[5])) if len(sys.argv) > 5 else {}
table = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'peoples_table.h')).read()
rows = re.findall(r'\{"(\w+)","([^"]+)",([\d.]+)', table)
if len(sys.argv) > 6: rows = [l.rstrip('\n').split('\t') for l in open(sys.argv[6])]
info = {l.split('\t')[0]: dict(p.split('=', 1) for p in l.rstrip('\n').split('\t') if '=' in p) for l in open(lines)}
W, H, cols = 460, 740, 7
def wrap(d, text, f, wide):
    row, all_ = '', []
    for w in text.split():
        if d.textlength(row + ' ' + w, font=f) > wide and row: all_.append(row); row = w
        else: row = (row + ' ' + w).strip()
    return all_ + [row]
sheet = Image.new('RGB', (W * cols, H * ((len(rows) + cols - 1) // cols) + 74), (24, 27, 33)); d = ImageDraw.Draw(sheet); d.text((16, 18), title, font=font(30), fill='white')
for n, (who, name, tall) in enumerate(rows):
    x, y = n % cols * W, 74 + n // cols * H; t = info.get(who, {}); d.text((x + 10, y + 4), name, font=font(20), fill=(240, 170, 90))
    said = f"рост {float(tall):.1f} м, живут {t['heads']}, комнат {t['rooms']}, {t['m2']} м²".replace('.', ',') if 'net' in t else 'дом не выгоден'
    d.text((x + 10, y + 30), said, font=font(15, False), fill=(200, 200, 200))
    for k, row in enumerate(wrap(d, why.get(who, ''), font(15, False), W - 20)[:4]): d.text((x + 10, y + 52 + k * 19), row, font=font(15, False), fill=(235, 235, 235))
    for part, dy in (('p', 130), ('q', 432)):
        f = f'{pictures}/{who}.{part}.ppm'
        if os.path.exists(f): sheet.paste(Image.open(f), (x + 8, y + dy))
sheet.save(out, quality=87)
