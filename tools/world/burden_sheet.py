#!/usr/bin/env python3
"""One sheet out of what burden_sheet wrote: burden_sheet.py DIR OUT.jpg PEOPLE.DEED.CRAFT[=caption] ..."""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

COLUMNS, WIDE, HIGH, LINES = 3, 640, 560, 84


def font(size):
    for path in ("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/Library/Fonts/Arial Unicode.ttf"):
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def numbers(path):
    with open(path, encoding="utf-8") as lines:
        return dict(line.rstrip("\n").split("\t")[:2] for line in lines)


def told(name, v):
    people = name.split(".")[0].capitalize()
    if "arms" in v:
        return f"{people}: {v['n']} шт., лопастей {v['arms']}, высота {float(v['high']):.0f} м, {float(v['kW']):.0f} кВт"
    parts = [f"{people}: {v['n']} шт., высота {float(v['high']):.1f} м, ширина {float(v['across']):.1f} м, {v['skin']}"]
    parts += [f"рёбер {v['ribs']}"] * (v["ribs"] != "0") + [f"шипов {int(v['points']) * max(8, int(v['ribs']))}"] * (v["points"] != "0") + [f"ног {v['legs']}"] * (v["legs"] != "0")
    return ", ".join(parts)


def main():
    where, out, names = sys.argv[1], sys.argv[2], sys.argv[3:]
    rows = -(-len(names) // COLUMNS)
    sheet = Image.new("RGB", (COLUMNS * WIDE, rows * (HIGH + LINES)), (24, 24, 26))
    draw, big, small = ImageDraw.Draw(sheet), font(22), font(15)
    for i, item in enumerate(names):
        name, _, caption = item.partition("=")
        x, y = i % COLUMNS * WIDE, i // COLUMNS * (HIGH + LINES)
        with Image.open(os.path.join(where, name + ".ppm")) as picture:
            sheet.paste(picture.resize((WIDE, HIGH), Image.LANCZOS), (x, y))
        draw.text((x + 12, y + HIGH + 10), caption or name, font=big, fill=(240, 240, 236))
        draw.text((x + 12, y + HIGH + 46), told(name, numbers(os.path.join(where, name + ".tsv"))), font=small, fill=(176, 176, 170))
    sheet.save(out, quality=90)


if __name__ == "__main__":
    main()
