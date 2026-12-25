#!/usr/bin/env python3
"""The sheet of late houses: peoples across, their three ages downwards.  later_sheet.py VILLAGES-DIR LATER-DIR ROWS.tsv OUT.jpg TITLE
ROWS.tsv: id, name, line under the village, under the kiln town, under the engine town, why."""
import sys
from PIL import Image, ImageDraw, ImageFont
def font(size, bold=True): return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if bold else ''), size)
villages, later, rows, out, title = sys.argv[1:6]
rows = [l.rstrip('\n').split('\t') for l in open(rows, encoding='utf-8') if l.strip()]
W, left, high = 560, 165, (400, 694, 694)
def wrap(d, text, f, wide):
    row, all_ = '', []
    for w in text.split():
        if row and d.textlength(row + ' ' + w, font=f) > wide: all_.append(row); row = w
        else: row = (row + ' ' + w).strip()
    return all_ + [row]
top, why = 130, 190; H = top + sum(h + 44 for h in high) + why
sheet = Image.new('RGB', (left + len(rows) * (W + 10), H), (24, 27, 33)); d = ImageDraw.Draw(sheet); d.text((20, 18), title, font=font(34), fill='white')
y = top
for h, age in zip(high, ('Первая\nдеревня', 'Город\nс печами', 'Город\nс машинами')): d.multiline_text((14, y + h // 2 - 20), age, font=font(19), fill=(240, 170, 90), spacing=6); y += h + 44
d.text((14, y + 6), 'Почему', font=font(21), fill=(240, 170, 90))
for n, (who, name, a, b, c, because) in enumerate(rows):
    x, y = left + n * (W + 10), top; d.text((x + 4, 84), name, font=font(25), fill=(240, 170, 90))
    for h, f, said in zip(high, (f'{villages}/{who}.p.ppm', f'{later}/{who}.0.ppm', f'{later}/{who}.1.ppm'), (a, b, c)):
        im = Image.open(f); k = max(W / im.width, h / im.height); im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS); u, v = (im.width - W) // 2, (im.height - h) // 2; sheet.paste(im.crop((u, v, u + W, v + h)), (x, y)); d.text((x + 4, y + h + 8), said, font=font(18, False), fill=(215, 215, 215)); y += h + 44
    for k, row in enumerate(wrap(d, because, font(18, False), W - 8)): d.text((x + 4, y + 6 + k * 25), row, font=font(18, False), fill=(235, 235, 235))
sheet.save(out, quality=90)
