#!/usr/bin/env python3
"""The sheet of roofs over many: peoples across, their two ages downwards.  hall_sheet.py HALLS-DIR ROWS.tsv OUT.jpg TITLE
ROWS.tsv: id, name, line under the kiln town, under the engine town, why."""
import sys
from PIL import Image, ImageDraw, ImageFont
def font(size, bold=True): return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if bold else ''), size)
halls, rows, out, title = sys.argv[1:5]; rows = [l.rstrip('\n').split('\t') for l in open(rows, encoding='utf-8') if l.strip()]; W, h, left, top = 560, 420, 165, 130
def wrap(d, text, f, wide):
    row, all_ = '', []
    for w in text.split():
        if row and d.textlength(row + ' ' + w, font=f) > wide: all_.append(row); row = w
        else: row = (row + ' ' + w).strip()
    return all_ + [row]
sheet = Image.new('RGB', (left + len(rows) * (W + 10), top + 2 * (h + 44) + 170), (24, 27, 33)); d = ImageDraw.Draw(sheet); d.text((20, 18), title, font=font(34), fill='white')
for k, age in enumerate(('Город\nс печами', 'Город\nс машинами', 'Почему')): d.multiline_text((14, top + k * (h + 44) + (h // 2 - 20 if k < 2 else 6)), age, font=font(19), fill=(240, 170, 90), spacing=6)
for n, (who, name, a, b, because) in enumerate(rows):
    x, y = left + n * (W + 10), top; d.text((x + 4, 84), name, font=font(25), fill=(240, 170, 90))
    for e, said in enumerate((a, b)): sheet.paste(Image.open(f'{halls}/{who}.h{e}.ppm').resize((W, h), Image.LANCZOS), (x, y)); d.text((x + 4, y + h + 8), said, font=font(18, False), fill=(215, 215, 215)); y += h + 44
    for k, row in enumerate(wrap(d, because, font(18, False), W - 8)): d.text((x + 4, y + 6 + k * 25), row, font=font(18, False), fill=(235, 235, 235))
sheet.save(out, quality=90)
