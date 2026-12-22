"""Pictures of plates, road signs, shop signs and posters for examples/world/Street.h: layers 8 to 11, each 1024 x 1024 (form under look).

    python3 tools/street/signs.py OUT

Numbers on plates are made up in forms no country gives out (they begin with 00 or hold a letter that is never used); shops and posters
are made up too and carry no brand. Rows of a layer are kits of countries as examples/planet/Street.h numbers them.
"""
import math
import random
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

KITS = ('eu', 'fr', 'ru', 'us', 'jp', 'uk', 'ng', 'asia')
SANS, BOLD, MONO = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', '/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf'
JAPAN = '/usr/share/fonts/opentype/ipafont-gothic/ipag.ttf'
S = 4                                        # drawn larger, then averaged


def font(size, face=BOLD):
    return ImageFont.truetype(face, int(size))


def fit(d, box, text, color, face=BOLD, most=999, stretch=False):
    x0, y0, x1, y1 = box
    size = min((y1 - y0) * 1.25, most)
    while size > 6:
        f = font(size, face)
        a = d.textbbox((0, 0), text, font=f)
        if a[2] - a[0] <= x1 - x0 and a[3] - a[1] <= y1 - y0:
            break
        size *= .94
    d.text(((x0 + x1 - a[2] - a[0]) / 2, (y0 + y1 - a[3] - a[1]) / 2), text, font=f, fill=color)


def save(im, out, layer):
    look = np.asarray(im.convert('RGBA').resize((1024, 1024), Image.LANCZOS))
    form = np.zeros((1024, 1024, 4), np.uint8)
    form[:] = (128, 128, 90, 255)
    Image.fromarray(np.vstack([look, form])).save(f'{out}/cars_{layer}.webp', quality=88, method=6, exact=True)


# ---- plates

def plates(out):
    W, H = 256 * S, 64 * S
    im = Image.new('RGBA', (W * 4, H * 16), (200, 200, 200, 255))
    r = random.Random(7)
    for kit in range(8):
        for k in range(8):
            t = Image.new('RGBA', (W, H), (226, 227, 224, 255))
            d = ImageDraw.Draw(t)
            n = lambda c: ''.join(str(r.randrange(10)) for _ in range(c))  # noqa: E731
            l = lambda c, of='ABCDEFGHJKLMNPRSTVWX': ''.join(r.choice(of) for _ in range(c))  # noqa: E731
            name, b, ink = KITS[kit], 5 * S, (16, 17, 20, 255)
            if name in ('eu', 'fr', 'uk'):
                d.rectangle((0, 0, 26 * S, H), fill=(12, 50, 130, 255))
                if name == 'fr':
                    d.rectangle((W - 26 * S, 0, W, H), fill=(12, 50, 130, 255))
                text = {'fr': f'OO-{n(3)}-{l(1)}O', 'uk': f'{l(1)}Q00 Q{l(2)}', 'eu': f'{l(2)} 00{n(2)} Q'}[name]
                if name == 'uk' and k % 2:
                    d.rectangle((26 * S, 0, W, H), fill=(228, 190, 30, 255))
                fit(d, (32 * S, 9 * S, W - (32 if name == 'fr' else 8) * S, H - 9 * S), text, ink, MONO)
            elif name == 'ru':
                fit(d, (8 * S, 9 * S, 186 * S, H - 9 * S), f'{r.choice("АВЕКМНОРСТУХ")}000{l(2, "АВЕКМНОРСТУХ")}', ink, MONO)
                d.line((192 * S, 3 * S, 192 * S, H - 3 * S), fill=ink, width=2 * S)
                fit(d, (198 * S, 7 * S, 250 * S, 38 * S), '00', ink, MONO)
                fit(d, (198 * S, 42 * S, 226 * S, 56 * S), 'RUS', ink)
                for i, c in enumerate(((240, 240, 240), (20, 50, 150), (180, 20, 20))):
                    d.rectangle((230 * S, (43 + i * 4) * S, 248 * S, (47 + i * 4) * S), fill=(*c, 255))
            elif name == 'us':
                d.rectangle((0, 0, W, 15 * S), fill=[(30, 60, 130, 255), (150, 30, 30, 255), (40, 90, 60, 255), (226, 227, 224, 255)][k % 4])
                fit(d, (14 * S, 18 * S, W - 14 * S, H - 5 * S), f'0{l(3)} 0{n(2)}', [(24, 40, 100, 255), ink][k % 2], MONO)
            elif name == 'jp':
                green = (20, 80, 50, 255)
                if k % 3 == 2:
                    d.rectangle((0, 0, W, H), fill=(225, 190, 40, 255))
                    green = ink
                fit(d, (70 * S, 5 * S, 190 * S, 22 * S), f'見本 {r.choice((300, 500, 580))}', green, JAPAN)
                fit(d, (14 * S, 28 * S, 40 * S, 54 * S), r.choice('あかさたなはま'), green, JAPAN)
                fit(d, (50 * S, 24 * S, W - 10 * S, H - 5 * S), f'00-{n(2)}', green, MONO)
            elif name == 'ng':
                fit(d, (20 * S, 15 * S, W - 20 * S, H - 8 * S), f'QQQ-{n(3)}{l(2)}', (24, 50, 130, 255), MONO)
                d.rectangle((0, 0, 20 * S, H), fill=(30, 120, 60, 255))
            else:
                fit(d, (12 * S, 9 * S, W - 12 * S, H - 9 * S), f'{l(2)} 0{n(1)} Q {n(4)}', ink, MONO)
            d.rounded_rectangle((S, S, W - S, H - S), 7 * S, outline=(30, 30, 32, 255), width=int(1.6 * S))
            i = kit * 8 + k
            im.paste(t, (i % 4 * W, i // 4 * H))
    save(im, out, 8)


# ---- road signs: what stands on a post in a cell of 128 x 128, nothing around it

RED, BLUE, WHITE, BLACK, YELLOW, GREEN = (178, 22, 24, 255), (16, 70, 160, 255), (236, 236, 232, 255), (18, 18, 20, 255), (244, 190, 20, 255), (14, 100, 60, 255)


def walker(d, x, y, h, c, face=1):
    """A person who goes, h high, by strokes."""
    p = lambda a, b: (x + a * h * face, y + b * h)  # noqa: E731
    w = max(2, int(h * .11))
    d.ellipse((*p(-.02 - .085 * face, -.50), *p(-.02 + .085 * face, -.33)) if face > 0 else (x - .065 * h, y - .5 * h, x + .105 * h, y - .33 * h), fill=c)
    for a in ([(-.01, -.28), (0, .05), (.13, .26), (.15, .50)], [(0, .05), (-.09, .28), (-.24, .47)], [(-.01, -.26), (.15, -.10), (.24, .0)], [(-.02, -.26), (-.14, -.08), (-.13, .06)]):
        d.line([p(*q) for q in a], fill=c, width=w, joint='curve')
    d.line([p(-.01, -.28), p(0, .06)], fill=c, width=int(w * 1.7))


def road(out):
    C = 128 * S
    im = Image.new('RGBA', (C * 8, C * 8), (128, 128, 128, 0))
    for kit, name in enumerate(KITS):
        for k in range(8):
            t = Image.new('RGBA', (C, C), (120, 120, 120, 0))
            d = ImageDraw.Draw(t)
            u = C / 128
            q = lambda *a: tuple(v * u for v in a)  # noqa: E731
            disc = lambda a, b, r1=58, r2=46: (d.ellipse(q(64 - r1, 64 - r1, 64 + r1, 64 + r1), fill=a), d.ellipse(q(64 - r2, 64 - r2, 64 + r2, 64 + r2), fill=b))  # noqa: E731
            if k == 0:                        # give way, or stop
                if name in ('us', 'ng', 'asia'):
                    a = [q(64 + 60 * math.cos(math.pi / 8 + i * math.pi / 4), 64 + 60 * math.sin(math.pi / 8 + i * math.pi / 4)) for i in range(8)]
                    d.polygon(a, fill=WHITE)
                    d.polygon([((x - 64 * u) * .93 + 64 * u, (y - 64 * u) * .93 + 64 * u) for x, y in a], fill=RED)
                    fit(d, q(16, 44, 112, 84), 'STOP', WHITE)
                elif name == 'jp':
                    d.polygon([q(4, 12), q(124, 12), q(64, 116)], fill=WHITE)
                    d.polygon([q(9, 15), q(119, 15), q(64, 110)], fill=RED)
                    fit(d, q(34, 24, 94, 50), '止まれ', WHITE, JAPAN)
                else:
                    d.polygon([q(4, 12), q(124, 12), q(64, 116)], fill=RED)
                    d.polygon([q(24, 24), q(104, 24), q(64, 93)], fill=WHITE)
            elif k == 1:                      # no entry
                disc(RED, RED)
                d.rectangle(q(22, 53, 106, 75), fill=WHITE)
            elif k == 2:                      # parking
                if name == 'us':
                    d.rounded_rectangle(q(26, 4, 102, 124), 6 * u, fill=WHITE, outline=GREEN, width=int(3 * u))
                    fit(d, q(34, 14, 94, 50), '2 HR', GREEN)
                    fit(d, q(32, 56, 96, 78), 'PARKING', GREEN)
                    fit(d, q(32, 84, 96, 100), '8AM – 6PM', GREEN)
                else:
                    d.rounded_rectangle(q(10, 10, 118, 118), 8 * u, fill=WHITE)
                    d.rounded_rectangle(q(14, 14, 114, 114), 6 * u, fill=BLUE)
                    fit(d, q(30, 24, 98, 104), 'P', WHITE)
            elif k == 3:                      # no parking
                if name == 'us':
                    d.rounded_rectangle(q(26, 4, 102, 124), 6 * u, fill=WHITE, outline=RED, width=int(3 * u))
                    fit(d, q(36, 14, 92, 44), 'NO', RED)
                    fit(d, q(32, 50, 96, 74), 'PARKING', RED)
                    fit(d, q(34, 82, 94, 104), 'ANY TIME', RED)
                else:
                    disc(RED, BLUE)
                    d.line((*q(31, 31), *q(97, 97)), fill=RED, width=int(12 * u))
                    if name == 'ru':
                        d.line((*q(97, 31), *q(31, 97)), fill=RED, width=int(12 * u))
            elif k == 4:                      # speed
                n = {'us': '25', 'uk': '20', 'jp': '30', 'ru': '40', 'ng': '50', 'asia': '40'}.get(name, '30')
                if name == 'us':
                    d.rounded_rectangle(q(20, 4, 108, 124), 6 * u, fill=WHITE, outline=BLACK, width=int(3 * u))
                    fit(d, q(30, 12, 98, 30), 'SPEED', BLACK)
                    fit(d, q(30, 34, 98, 52), 'LIMIT', BLACK)
                    fit(d, q(32, 58, 96, 116), n, BLACK)
                else:
                    disc(RED, WHITE, 58, 45)
                    fit(d, q(33, 38, 95, 90), n, BLUE if name == 'jp' else BLACK)
            elif k == 5:                      # one way
                if name == 'us':
                    d.rectangle(q(4, 40, 124, 88), fill=BLACK)
                    d.polygon([q(12, 52), q(92, 52), q(92, 44), q(118, 64), q(92, 84), q(92, 76), q(12, 76)], fill=WHITE)
                    fit(d, q(20, 56, 88, 72), 'ONE WAY', BLACK)
                else:
                    a = (6, 40, 122, 88) if name in ('fr', 'eu', 'jp', 'ru') else (14, 14, 114, 114)
                    d.rounded_rectangle(q(*a), 5 * u, fill=BLUE, outline=WHITE, width=int(2 * u))
                    d.polygon([q(20, 58), q(82, 58), q(82, 48), q(108, 64), q(82, 80), q(82, 70), q(20, 70)], fill=WHITE)
            elif k == 6:                      # crossing for walkers
                if name == 'us':
                    d.polygon([q(64, 2), q(126, 64), q(64, 126), q(2, 64)], fill=BLACK)
                    d.polygon([q(64, 6), q(122, 64), q(64, 122), q(6, 64)], fill=(190, 220, 40, 255))
                    walker(d, 64 * u, 64 * u, 66 * u, BLACK)
                else:
                    d.rounded_rectangle(q(8, 8, 120, 120), 6 * u, fill=WHITE)
                    d.rounded_rectangle(q(12, 12, 116, 116), 5 * u, fill=BLUE)
                    d.polygon([q(64, 18), q(110, 108), q(18, 108)], fill=WHITE)
                    for i in range(4):
                        d.polygon([q(30 + i * 19, 106), q(40 + i * 19, 106), q(44 + i * 14, 92), q(36 + i * 15, 92)], fill=BLACK)
                    walker(d, 64 * u, 68 * u, 52 * u, BLACK)
            else:                             # where a bus stops
                a, b, word = {'ru': (YELLOW, BLACK, 'А'), 'us': (BLUE, WHITE, 'BUS'), 'jp': (WHITE, BLUE, 'バス'), 'uk': (RED, WHITE, 'BUS'), 'fr': ((20, 110, 90, 255), WHITE, 'BUS'), 'eu': (YELLOW, GREEN, 'H')}.get(name, (BLUE, WHITE, 'BUS'))
                if name in ('jp', 'eu', 'uk'):
                    disc(b, a, 58, 52)
                else:
                    d.rounded_rectangle(q(10, 6, 118, 122), 8 * u, fill=a)
                fit(d, q(26, 14, 102, 48), word, b, JAPAN if name == 'jp' else BOLD)
                d.rounded_rectangle(q(30, 54, 98, 94), 6 * u, fill=b)
                d.rounded_rectangle(q(35, 59, 93, 78), 3 * u, fill=a)
                for x in (44, 84):
                    d.ellipse(q(x - 7, 87, x + 7, 101), fill=b)
            im.paste(t, (k * C, kit * C))
    save(im, out, 9)


# ---- shops

SHOPS = dict(
    eu=('+', 'CAFÉ', 'BAR', 'HOTEL', 'OPTIK', 'PIZZA', 'BLUMEN', 'BÄCKER'),
    fr=('+', 'CAFÉ', 'TABAC', 'HÔTEL', 'OPTIQUE', 'BISTROT', 'FLEURS', 'BOULANGERIE'),
    ru=('+', 'КОФЕ', 'ПРОДУКТЫ', 'ОТЕЛЬ', 'ОПТИКА', 'СТОЛОВАЯ', 'ЦВЕТЫ', 'ПЕКАРНЯ'),
    us=('Rx', 'COFFEE', 'DELI', 'HOTEL', 'OPTICAL', 'PIZZA', 'FLORIST', 'BAKERY'),
    jp=('薬', '喫茶', '居酒屋', 'ホテル', 'メガネ', 'ラーメン', '花', '歯科'),
    uk=('+', 'TEA', 'THE CROWN', 'HOTEL', 'OPTICIAN', 'CHIPPY', 'FLORIST', 'BAKERY'),
    ng=('+', 'CAFE', 'FASHION', 'HOTEL', 'PHONES', 'SUYA', 'SALON', 'BAKERY'),
    asia=('+', 'CAFE', 'MARKET', 'HOTEL', 'OPTICAL', 'NOODLES', 'FLOWERS', 'TAILOR'))


def shops(out):
    C = 128 * S
    im = Image.new('RGBA', (C * 8, C * 8))
    r = random.Random(3)
    tones = [((112, 24, 28), (240, 225, 190)), ((24, 34, 52), (232, 226, 210)), ((238, 234, 222), (30, 30, 32)), ((20, 62, 46), (236, 214, 150)), ((30, 30, 31), (236, 236, 230)), ((188, 122, 30), (32, 22, 14)), ((226, 220, 214), (150, 36, 60)), ((70, 44, 28), (242, 220, 180))]
    for kit, name in enumerate(KITS):
        for k, word in enumerate(SHOPS[name]):
            a, b = tones[(k * 3 + kit * 5) % 8]
            if name in ('jp', 'ng', 'asia'):
                a, b = r.choice([((190, 28, 24), (250, 244, 230)), ((244, 214, 40), (30, 24, 20)), ((24, 70, 160), (246, 246, 242)), ((244, 242, 236), (180, 24, 24)), ((20, 120, 70), (248, 246, 236))])
            face = JAPAN if name == 'jp' else BOLD
            t = Image.new('RGBA', (C, C), (*a, 255))
            d = ImageDraw.Draw(t)
            u = C / 128
            if word == '+':
                d.rectangle((0, 0, C, C), fill=(232, 236, 232, 255))
                g = (12, 140, 70, 255) if name != 'ng' else (180, 30, 30, 255)
                for q in ((48, 14, 80, 114), (14, 48, 114, 80)):
                    d.rectangle([v * u for v in q], fill=g)
            else:
                d.rounded_rectangle((6 * u, 6 * u, C - 6 * u, C - 6 * u), 5 * u, outline=(*b, 255), width=int(1.5 * u))
                if name == 'jp' and len(word) <= 4:      # down the sign
                    h = 108 / len(word)
                    for i, c in enumerate(word):
                        fit(d, (28 * u, (10 + i * h) * u, 100 * u, (10 + (i + .92) * h) * u), c, (*b, 255), face)
                else:
                    parts = word.split(' ') if ' ' in word else [word]
                    h = min(44, 96 / len(parts))
                    for i, w in enumerate(parts):
                        y = 64 + (i - len(parts) / 2) * h
                        fit(d, (13 * u, (y + 4) * u, 115 * u, (y + h - 4) * u), w, (*b, 255), face)
                    for y in (30, 98):
                        d.line((40 * u, y * u, 88 * u, y * u), fill=(*b, 255), width=int(1.2 * u))
            im.paste(t, (k * C, kit * C))
    save(im, out, 10)


# ---- posters: sixteen of nobody

def posters(out):
    W, H = 256 * S // 2, 256 * S // 2          # shown as 0.8 x 1.5 m
    im = Image.new('RGBA', (W * 4, H * 4))
    r = np.random.default_rng(12)
    y, x = np.mgrid[0:H, 0:W] / H
    for k in range(16):
        a, b, c = (np.array(v, float) for v in [((20, 40, 80), (240, 150, 90), (250, 230, 200)), ((230, 225, 215), (200, 60, 40), (30, 30, 34)), ((10, 60, 60), (220, 200, 120), (250, 250, 245)), ((250, 200, 60), (230, 90, 60), (40, 30, 60)),
                                                ((30, 28, 36), (170, 120, 200), (245, 240, 250)), ((190, 215, 225), (60, 110, 140), (20, 40, 60)), ((245, 240, 230), (120, 150, 90), (50, 60, 40)), ((120, 20, 40), (240, 180, 160), (255, 245, 235))][k % 8])
        p = a + (b - a) * np.clip(y * 1.2 - .1, 0, 1)[..., None] ** 1.4
        if k % 4 == 0:                        # sun over hills
            p = np.where((np.hypot(x - .62, (y - .36) * 1.8) < .16)[..., None], c, p)
            for i in range(4):
                e = .52 + .09 * i + .05 * np.sin(x * (5 + 2 * i) + r.uniform(0, 6)) + .02 * np.sin(x * 17 + i)
                p = np.where((y > e)[..., None], a * (.85 - .16 * i) + b * .22 * (3 - i) / 3, p)
        elif k % 4 == 1:                      # a cup from the side, on a disc
            p = np.where((np.hypot(x - .5, (y - .45) * 1.8) < .36)[..., None], b * .5 + c * .5, p)
            cup = (np.abs(x - .47) < .19 - .10 * np.clip((y - .38) / .22, 0, 1) ** 2) & (y > .38) & (y < .58)
            ear = np.abs(np.hypot(x - .66, (y - .45) * 1.8) - .065) < .018
            p = np.where((cup | ear | ((np.abs(x - .47) < .26) & (np.abs(y - .60) < .010)))[..., None], c, p)
        elif k % 4 == 2:                      # circles of a concert
            for i in range(9):
                u, v, q = r.uniform(.05, .95), r.uniform(.05, .70), r.uniform(.05, .22)
                p = np.where((np.hypot(x - u, (y - v) * 1.8) < q)[..., None], p * .45 + (b if i % 2 else c) * .55, p)
        else:                                 # a town of blocks
            for i in range(12):
                u, w, h = i / 12, .1, r.uniform(.15, .5)
                p = np.where(((x > u) & (x < u + w) & (y > .75 - h) & (y < .75))[..., None], (a if i % 2 else b) * .6 + c * .3 * r.uniform(0, 1), p)
                win = ((x * 70 % 1) > .5) & ((y * 40 % 1) > .5)
                p = np.where(((x > u + .01) & (x < u + w - .01) & (y > .77 - h) & (y < .74) & win)[..., None], c * .8, p)
        t = Image.fromarray(np.clip(p, 0, 255).astype(np.uint8)).convert('RGBA')
        d = ImageDraw.Draw(t)
        # a stretched word: the picture is squeezed to a square
        lo = .78 if k % 4 != 3 else .80
        word = ['LUMA', 'AROMA', 'SOLO', 'NOVA', 'ALTO', 'MOKA', 'TEMPO', 'URBA', 'ORA', 'VITA', 'LENTO', 'ARKA', 'MARE', 'GUSTO', 'OPUS', 'FOLIO'][k]
        w = Image.new('RGBA', (W, H // 2), (0, 0, 0, 0))
        fit(ImageDraw.Draw(w), (W * .10, H * .10, W * .90, H * .42), word, (*c.astype(int), 255))
        w = w.crop(w.getbbox()).resize((int(W * .8), int(H * .10)))
        t.alpha_composite(w, (int(W * .1), int(H * lo)))
        for i in range(2):
            d.rectangle((W * .1, H * (.915 + .03 * i), W * (.1 + .8 * r.uniform(.5, 1)), H * (.925 + .03 * i)), fill=(*c.astype(int), 255))
        im.paste(t, (k % 4 * W, k // 4 * H))
    save(im, out, 11)


if __name__ == '__main__':
    for f in (plates, road, shops, posters):
        f(sys.argv[1])
