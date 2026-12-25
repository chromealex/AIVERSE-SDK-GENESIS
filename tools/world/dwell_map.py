#!/usr/bin/env python3
"""Draws what dwell_told wrote: the same place in some of its years, one beside the other. dwell_map.py IN.json OUT.png [YEAR ...] (none: six even ones); --name TITLE;
--side: not from above but from the side, a strip through the middle of the place, in its last year."""
import json, math, random, sys
from PIL import Image, ImageDraw, ImageFont

def font(size):
    for f in ("DejaVuSans.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        try: return ImageFont.truetype(f, size)
        except OSError: pass
    return ImageFont.load_default()

def ground(d, half, px):
    n, h, wet = d["n"], d["high"], d["wet"]; img = Image.new("RGB", (n, n)); p = img.load()
    for y in range(n):
        for x in range(n):
            i = y*n+x; e = h[y*n+min(x+1, n-1)]-h[y*n+max(x-1, 0)]; s = h[min(y+1, n-1)*n+x]-h[max(y-1, 0)*n+x]; k = 1+max(-.35, min(.3, (e-s)*.10)); v = max(0, min(1, h[i]/28))
            c = (96+40*v, 112+18*v, 70+26*v) if wet[i] <= .02 else (52, 92-10*min(wet[i], 2), 118)
            p[x, n-1-y] = tuple(int(max(0, min(255, q*(k if wet[i] <= .02 else 1)))) for q in c)
    m = n*d["c"]/2; a = (m-half)/(2*m)*n; return img.resize((px, px), Image.BICUBIC, box=(a, a, n-a, n-a))

COLOURS = {1: (70, 150, 220), 2: (222, 178, 70), 4: (196, 84, 52), 8: (236, 226, 206), 16: (120, 104, 128)}
def trees(d, year):
    """The trunks that stand in that year, each a little higher or lower than the next."""
    tall, apart, thick = d.get("tree", (0, 8, 0)); r = random.Random(7); out = []
    for x, y, gone in d.get("trunks", []):
        size = .8+.35*r.random()
        if gone > year: out.append((x, y, tall*size, thick*size, apart*.42*size))
    return out

def side(d, title):
    """Seen from the south: a strip of 24 m through the houses, trunks behind them."""
    year = d["years"][-1][0]; homes = [s for s in d["sites"] if s["from"] <= year < s["to"]]; mid = max((s["y"] for s in homes), key=lambda y: sum(abs(o["y"]-y) < 12 for o in homes)); row = [s for s in homes if abs(s["y"]-mid) < 12]
    xs = sorted(s["x"] for s in row); cx = xs[len(xs)//2]; half = 85; W, S = 1500, 2; tall = d.get("tree", (0,))[0]; f = W/(2*half); n, c = d["n"], d["c"]; m = n*c/2
    def height(x, y): a = max(0, min(n-1.001, (x+m)/c-.5)); b = max(0, min(n-1.001, (y+m)/c-.5)); i, j = int(a), int(b); u, v = a-i, b-j; h = d["high"]; i2, j2 = min(i+1, n-1), min(j+1, n-1); return (h[j*n+i]*(1-u)+h[j*n+i2]*u)*(1-v)+(h[j2*n+i]*(1-u)+h[j2*n+i2]*u)*v
    line = [height(cx-half+k, mid) for k in range(2*half+1)]; low = min(line)-4; H = int((max(line)-low+max(tall, 12)*1.12+6)*f); img = Image.new("RGB", (W*S, H*S), (188, 208, 218)); g = ImageDraw.Draw(img); at = lambda x, z: ((x-cx+half)*f*S, (H-(z-low)*f)*S)
    for x, y, t, w, r in sorted(trees(d, year), key=lambda q: -q[1]):
        if abs(x-cx) > half+10 or not -14 < y-mid < 30: continue
        back = max(0, min(1, (y-mid+14)/44)); mix = lambda q: tuple(int(a+(b-a)*back*.62) for a, b in zip(q, (188, 208, 218))); z = height(x, mid)-.3
        g.polygon([at(x-w/2, z), at(x+w/2, z), at(x+w*.1, z+t), at(x-w*.1, z+t)], fill=mix((92, 72, 54))); x0, y0 = at(x-r, z+t); x1, y1 = at(x+r, z+t*.5); g.ellipse((x0, y0, x1, y1), fill=mix((70, 108, 62)))
    for s in sorted(row, key=lambda s: -s["y"]):
        z = height(s["x"], mid); fl = s.get("floor", 0); w = s["wide"]/2; c1 = (164, 112, 66) if fl > 0 else (112, 66, 48)
        if fl > 0:
            if s.get("on"): [g.line([at(s["x"], z+fl*.55), at(s["x"]+k*w*.8, z+fl)], fill=(70, 52, 38), width=5) for k in (-1, 1)]
            else: [g.line([at(s["x"]+k*w*.9, z), at(s["x"]+k*w*.9, z+fl)], fill=(70, 52, 38), width=6) for k in (-1, 0, 1)]
            g.line([at(s["x"]-w-.8, z+fl), at(s["x"]+w+.8, z+fl)], fill=(60, 44, 32), width=7)
        g.rectangle((*at(s["x"]-w, z+fl+s["high"]*.72), *at(s["x"]+w, z+fl)), fill=c1, outline=(34, 24, 18), width=2); g.polygon([at(s["x"]-w-.5, z+fl+s["high"]*.7), at(s["x"], z+fl+s["high"]*1.15), at(s["x"]+w+.5, z+fl+s["high"]*.7)], fill=(196, 170, 112) if fl > 0 else (120, 96, 66), outline=(34, 24, 18))
    g.polygon([at(cx-half+k, h) for k, h in enumerate(line)]+[(W*S, H*S), (0, H*S)], fill=(98, 92, 62)); img = img.resize((W, H), Image.LANCZOS); out = Image.new("RGB", (W, H+40), (24, 24, 22)); out.paste(img, (0, 40)); g = ImageDraw.Draw(out); g.text((12, 8), title or "вид сбоку", fill=(244, 240, 230), font=font(22)); x, y = W-20-10*f, H+40-16; g.line((x, y, x+10*f, y), fill=(240, 236, 226), width=3); g.text((x, y-24), "10 м", fill=(240, 236, 226), font=font(15)); return out

def panel(d, base, year, half, px):
    S = 2; img = base.resize((px*S, px*S)); g = ImageDraw.Draw(img); f = px*S/(2*half); at = lambda q: (px*S/2+q[0]*f, px*S/2-q[1]*f); now = lambda o: o["from"] <= year < o["to"]
    for x, y, t, w, r in trees(d, year):
        if abs(x) < half and abs(y) < half: u, v = at((x, y)); e = max(3, r*f*.62); g.ellipse((u-e, v-e, u+e, v+e), fill=(58, 92, 52), outline=(46, 76, 42))
    for w in filter(now, d["ways"]):
        g.line([at(q) for q in w["line"]], fill=(206, 202, 194) if w["paved"] or w["bridge"] else (176, 148, 106), width=max(2, int(w["w"]*f)), joint="curve")
    for r in filter(now, d["rings"]):
        for l in r["dry"]: g.line([at(q) for q in l], fill=(58, 44, 36), width=max(3, int(2.4*f)), joint="curve")
        for q in r["gates"]: x, y = at(q); e = 3.2*f; g.ellipse((x-e, y-e, x+e, y+e), fill=(206, 184, 140))
    for s in filter(now, d["sites"]):
        c, z = math.cos(s["turn"]), math.sin(s["turn"]); a, b = s["wide"]/2, s["deep"]/2; box = [at((s["x"]+u*c-v*z, s["y"]+u*z+v*c)) for u, v in ((-a, -b), (a, -b), (a, b), (-a, b))]
        if not s["needs"] and s.get("floor", 0) > 0: e = .35*s["floor"]*f; g.polygon([(x+e, y+e) for x, y in box], fill=(30, 34, 24)); g.polygon(box, fill=(226, 160, 78), outline=(30, 20, 16)); continue
        if not s["needs"]: g.polygon(box, fill=(92-min(s["storeys"], 6)*8, 58, 44), outline=(30, 20, 16)); continue
        many = bin(s["needs"]).count("1") > 1; col = (150, 70, 150) if many else COLOURS[s["needs"]]
        if s["needs"] == 1: x, y = at((s["x"], s["y"])); e = max(6, 2.4*f); g.ellipse((x-e, y-e, x+e, y+e), fill=col, outline=(20, 30, 50), width=2)
        elif s["shell"] == 0: g.polygon(box, outline=col); g.line(box+box[:1], fill=col, width=4)
        else: g.polygon(box, fill=col, outline=(30, 20, 16))
    img = img.resize((px, px), Image.LANCZOS); g = ImageDraw.Draw(img); y = min(d["years"], key=lambda y: abs(y[0]-year)); text = f"год {year:.0f}   жителей {y[1]}, домов {y[2]}"; g.rectangle((0, 0, px, 30), fill=(24, 24, 22)); g.text((10, 5), text, fill=(240, 236, 226), font=font(17)); return img

def main():
    a = sys.argv[1:]; title = ""
    if "--name" in a: i = a.index("--name"); title = a[i+1]; del a[i:i+2]
    flat = "--side" in a; a = [v for v in a if v != "--side"]; d = json.load(open(a[0]))
    if flat: side(d, title).save(a[1]); return
    ys = d["years"]; years = [float(v) for v in a[2:]] or [ys[round(i*(len(ys)-1)/5)][0] for i in range(6)]
    far = max([60]+[max(abs(s["x"]), abs(s["y"])) for s in d["sites"]]); half = min(d["n"]*d["c"]/2, far+35); px = 560; base = ground(d, half, px); cols = 3; rows = -(-len(years)//cols); top, foot = 44 if title else 0, 40
    out = Image.new("RGB", (cols*px+(cols-1)*6, top+rows*px+(rows-1)*6+foot), (16, 16, 15)); g = ImageDraw.Draw(out)
    if title: g.text((12, 8), title, fill=(244, 240, 230), font=font(23))
    for i, y in enumerate(years): out.paste(panel(d, base, y, half, px), (i % cols*(px+6), top+i//cols*(px+6)))
    x = 12; y = out.height-30
    for name, c in (("дом", (84, 58, 44)), ("дом на высоте", (226, 160, 78)), ("колодец", COLOURS[1]), ("склад", COLOURS[2]), ("работа с огнём", COLOURS[4]), ("сход, святилище", COLOURS[8]), ("кладбище", COLOURS[16]), ("несколько нужд", (150, 70, 150)), ("ограда", (90, 70, 58)), ("тропа", (176, 148, 106)), ("мощёная", (206, 202, 194))):
        g.rectangle((x, y+2, x+16, y+18), fill=c); g.text((x+23, y), name, fill=(230, 226, 216), font=font(16)); x += 23+g.textlength(name, font=font(16))+22
    g.text((out.width-190, y), f"сторона {2*half:.0f} м", fill=(230, 226, 216), font=font(16)); out.save(a[1])
main()
