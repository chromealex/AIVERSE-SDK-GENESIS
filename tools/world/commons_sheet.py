#!/usr/bin/env python3
"""The sheets of what towns build together, out of what commons_sheet wrote.  commons_sheet.py PICTURES-DIR OUT-DIR id [id ...]: one card for each people, and all of them on one."""
import os, re, sys
from PIL import Image, ImageDraw, ImageFont
def font(size, bold=True): return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if bold else ''), size)
pictures, out, ids = sys.argv[1], sys.argv[2], sys.argv[3:]
table = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'peoples_table.h')).read()
rows = {m[0]: m for m in re.findall(r'\{"(\w+)","([^"]+)",([\d.]+),([\d.]+),([\d.]+),([\d.-]+),([\d.]+),([\d.]+)', table)}
deeds = dict(gather='Сход', revere='Святилище', forge='Мастерская', trade='Рынок', store='Склад', tend='Хлев', wall='Стена и ворота', mill='Мельница', quay='Причал')
def wrap(d, text, f, wide):
    row, all_ = '', []
    for w in text.split():
        if d.textlength(row + ' ' + w, font=f) > wide and row: all_.append(row); row = w
        else: row = (row + ' ' + w).strip()
    return all_ + ([row] if row else [])
def comma(v, n=1):
    t = f'{float(v):.{n}f}'
    return (t.rstrip('0').rstrip('.') if '.' in t else t).replace('.', ',')
def head(who): _, name, tall, kg, g, warm, sea, atm = rows[who]; return name, f'рост {comma(tall)} м, {comma(kg, 0)} кг; тяжесть {comma(g, 2)} земной, {comma(warm, 0)} °C, воздух {comma(atm)} земного; город на 1500 жителей'
told = {w: {l.split('\t')[0]: l.rstrip('\n').split('\t')[1:] for l in open(f'{pictures}/{w}.tsv')} for w in ids}
dark, amber, pale, white = (24, 27, 33), (240, 170, 90), (165, 172, 182), (232, 234, 238)
def picture(who, deed, W, H):
    f = f'{pictures}/{who}.{deed}.ppm'
    if os.path.exists(f): return Image.open(f).resize((W, H), Image.LANCZOS)
    return Image.new('RGB', (W, H), (34, 38, 46))
W, H, T, gap = 560, 490, 178, 14
for who in ids:
    sheet = Image.new('RGB', (3 * W + 4 * gap, 96 + 3 * (H + T)), dark); d = ImageDraw.Draw(sheet); name, line = head(who); d.text((gap, 12), name, font=font(34), fill='white'); d.text((gap, 58), line, font=font(18, False), fill=pale)
    for n, (deed, title) in enumerate(deeds.items()):
        x, y = gap + n % 3 * (W + gap), 96 + n // 3 * (H + T); size, why = told[who][deed]; sheet.paste(picture(who, deed, W, H), (x, y)); d.text((x, y + H + 6), title, font=font(21), fill=amber); d.text((x, y + H + 34), size, font=font(15, False), fill=pale)
        for k, row in enumerate(wrap(d, why, font(16, False), W - 4)[:5]): d.text((x, y + H + 57 + k * 22), row, font=font(16, False), fill=white)
    sheet.save(f'{out}/{who}.jpg', quality=90)
w, h, t = 400, 350, 118; sheet = Image.new('RGB', (len(deeds) * (w + 8) + 8, 84 + len(ids) * (h + t + 44)), dark); d = ImageDraw.Draw(sheet); d.text((12, 20), 'Что строят вместе пять непохожих рас: одна и та же мера, форму находит расчёт', font=font(36), fill='white')
for j, who in enumerate(ids):
    y = 84 + j * (h + t + 44); name, line = head(who); d.text((12, y + 2), name, font=font(27), fill=amber); d.text((24 + d.textlength(name, font=font(27)), y + 10), line, font=font(19, False), fill=pale)
    for n, (deed, title) in enumerate(deeds.items()):
        x = 8 + n * (w + 8); size, why = told[who][deed]; sheet.paste(picture(who, deed, w, h), (x, y + 40)); first = '. '.join(why.split('. ')[:2 if why.startswith(('Печи', 'Лодке', 'Крутит', 'Перелезть')) else 1]).rstrip('.'); d.text((x + 2, y + h + 44), title, font=font(20), fill='white')
        for k, row in enumerate(wrap(d, first, font(16, False), w - 6)[:4]): d.text((x + 2, y + h + 70 + k * 20), row, font=font(16, False), fill=white)
sheet.save(f'{out}/all.jpg', quality=88)
