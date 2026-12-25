#!/usr/bin/env python3
"""The plan of places of Verenitsa from the numbers of city.py: python3 tools/eola/scheme.py OUT.png"""
import math
import sys

from PIL import Image, ImageDraw, ImageFont

from city import HULLS, deck

W, H, K = 2000, 1500, .66
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf"
INK, PALE, HULL, WOOD, RED = "#20302e", "#5d6f6b", "#7fae9f", "#a9825a", "#b4562a"
NAMES = ["Западный причал", "Мастерские", "Сады", "Старшая: рынок, собрание", "Дома", "Школа, лечебница", "Восточный причал"]
MARKS = [("1", -1330, 250, "Причал: пять мостков веером, воздушные лодки"), ("2", -640, 78, "Висячие мосты между куполами, около 130 м каждый"), ("3", -330, -62, "Терраса у перил: первый кадр стоя"),
         ("4", 0, -130, "Рынок на верхней террасе старшего купола"), ("5", 0, 20, "Зал под куполом: видно нутро с рёбрами"), ("6", 452, -90, "Жилая улица, внутри два дома"), ("7", 1130, 330, "Смотровая площадка над облаками")]


def main(out):
    im = Image.new("RGB", (W, H), "#f3efe6")
    d = ImageDraw.Draw(im)
    f = lambda n, bold=False: ImageFont.truetype(FONT % ("-Bold" if bold else ""), n)
    d.text((70, 46), "Вереница: схема мест", INK, f(46, True))
    d.text((70, 108), "Город из семи куполов на планете Эола. Размеры в метрах, вид сверху и сбоку.", PALE, f(25))
    at = lambda x, y: (W / 2 + x * K, 420 - y * K)
    for a, b in zip(HULLS, HULLS[1:]):
        d.line([at(a[0], a[1]), at(b[0], b[1])], WOOD, 7)
    for h, way in ((HULLS[0], math.pi), (HULLS[-1], 0)):
        for i in range(5):
            t, r = way + (i - 2) * .36, deck(h, 0)[1]
            d.line([at(h[0] + r * math.cos(t), h[1] + r * math.sin(t)), at(h[0] + (r + 74) * math.cos(t), h[1] + (r + 74) * math.sin(t))], WOOD, 5)
    for h, name in zip(HULLS, NAMES):
        x, y = at(h[0], h[1])
        r = h[3] * K
        d.ellipse([x - r, y - r, x + r, y + r], HULL, INK, 3)
        for i in range(28):
            t = 2 * math.pi * i / 28
            d.line([x, y, x + r * math.cos(t), y + r * math.sin(t)], "#6c9b8c", 1)
        q = deck(h, 0)[1] * K
        d.ellipse([x - q, y - q, x + q, y + q], None, WOOD, 3)
    side = lambda x, z: (W / 2 + x * K, 830 - z * K)
    for a, b in zip(HULLS, HULLS[1:]):
        za, ra, _ = deck(a, 0)
        zb, rb, _ = deck(b, 0)
        d.line([side(a[0] + ra, za), side(b[0] - rb, zb)], WOOD, 4)
    for h, name in zip(HULLS, NAMES):
        d.ellipse([*side(h[0] - h[3], h[2] + h[4]), *side(h[0] + h[3], h[2] - h[4] * .8)], HULL, INK, 3)
        for k in range(h[5]):
            z, r, _ = deck(h, k)
            d.rectangle([*side(h[0] - r, z), *side(h[0] + r, z - 6)], WOOD)
        z, r, _ = deck(h, h[5] - 1)
        d.polygon([side(h[0] - r * .9, z - 6), side(h[0] + r * .9, z - 6), side(h[0] + r * .35, z - 6 - h[3] * .52)], "#d8b06a", INK)
        d.text((side(h[0], 0)[0], 1012), f"⌀ {2*h[3]}", INK, f(22, True), anchor="mm")
        line = name.split(": ")
        for i, t in enumerate(line):
            d.text((side(h[0], 0)[0], 1042 + i * 26), t, PALE, f(19), anchor="mm")
    for n, x, y, _ in MARKS:
        a, b = at(x, y)
        d.ellipse([a - 19, b - 19, a + 19, b + 19], RED, "#f3efe6", 3)
        d.text((a, b), n, "white", f(23, True), anchor="mm")
    for i, (n, _, _, what) in enumerate(MARKS):
        x, y = (70, 1130 + i * 46) if i < 4 else (1040, 1130 + (i - 4) * 46)
        d.ellipse([x, y, x + 34, y + 34], RED)
        d.text((x + 17, y + 17), n, "white", f(20, True), anchor="mm")
        d.text((x + 50, y + 17), what, INK, f(24), anchor="lm")
    d.text((70, 1345), "Парус под нижней террасой разворачивает цепь к ветру. Держит город гелий: семь куполов поднимают около 58 тысяч тонн.", INK, f(23))
    d.text((70, 1385), "Облачная палуба на 2–2,5 км ниже, башни облаков вырастают до высоты города. Внутри будут места 4, 5 и 6.", INK, f(23))
    im.save(out)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else sys.exit(__doc__))
