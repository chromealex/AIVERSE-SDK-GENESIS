#!/usr/bin/env python3
"""Draws what dwell_told wrote: the same place in some of its years, one beside the other. dwell_map.py IN.json OUT.png [YEAR ...] (none: six even ones); --name TITLE"""
import json, math, sys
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
def panel(d, base, year, half, px):
    S = 2; img = base.resize((px*S, px*S)); g = ImageDraw.Draw(img); f = px*S/(2*half); at = lambda q: (px*S/2+q[0]*f, px*S/2-q[1]*f); now = lambda o: o["from"] <= year < o["to"]
    for w in filter(now, d["ways"]):
        g.line([at(q) for q in w["line"]], fill=(206, 202, 194) if w["paved"] or w["bridge"] else (176, 148, 106), width=max(2, int(w["w"]*f)), joint="curve")
    for r in filter(now, d["rings"]):
        l = [at(q) for q in r["line"]]; g.line(l+l[:1], fill=(58, 44, 36), width=max(3, int(2.4*f)), joint="curve")
        for q in r["gates"]: x, y = at(q); e = 3.2*f; g.ellipse((x-e, y-e, x+e, y+e), fill=(206, 184, 140))
    for s in filter(now, d["sites"]):
        c, z = math.cos(s["turn"]), math.sin(s["turn"]); a, b = s["wide"]/2, s["deep"]/2; box = [at((s["x"]+u*c-v*z, s["y"]+u*z+v*c)) for u, v in ((-a, -b), (a, -b), (a, b), (-a, b))]
        if not s["needs"]: g.polygon(box, fill=(92-min(s["storeys"], 6)*8, 58, 44), outline=(30, 20, 16)); continue
        many = bin(s["needs"]).count("1") > 1; col = (150, 70, 150) if many else COLOURS[s["needs"]]
        if s["needs"] == 1: x, y = at((s["x"], s["y"])); e = max(6, 2.4*f); g.ellipse((x-e, y-e, x+e, y+e), fill=col, outline=(20, 30, 50), width=2)
        elif s["shell"] == 0: g.polygon(box, outline=col); g.line(box+box[:1], fill=col, width=4)
        else: g.polygon(box, fill=col, outline=(30, 20, 16))
    img = img.resize((px, px), Image.LANCZOS); g = ImageDraw.Draw(img); y = min(d["years"], key=lambda y: abs(y[0]-year)); text = f"год {year:.0f}   жителей {y[1]}, домов {y[2]}"; g.rectangle((0, 0, px, 30), fill=(24, 24, 22)); g.text((10, 5), text, fill=(240, 236, 226), font=font(17)); return img

def main():
    a = sys.argv[1:]; title = ""
    if "--name" in a: i = a.index("--name"); title = a[i+1]; del a[i:i+2]
    d = json.load(open(a[0])); ys = d["years"]; years = [float(v) for v in a[2:]] or [ys[round(i*(len(ys)-1)/5)][0] for i in range(6)]
    far = max([60]+[max(abs(s["x"]), abs(s["y"])) for s in d["sites"]]); half = min(d["n"]*d["c"]/2, far+35); px = 560; base = ground(d, half, px); cols = 3; rows = -(-len(years)//cols); top, foot = 44 if title else 0, 40
    out = Image.new("RGB", (cols*px+(cols-1)*6, top+rows*px+(rows-1)*6+foot), (16, 16, 15)); g = ImageDraw.Draw(out)
    if title: g.text((12, 8), title, fill=(244, 240, 230), font=font(23))
    for i, y in enumerate(years): out.paste(panel(d, base, y, half, px), (i % cols*(px+6), top+i//cols*(px+6)))
    x = 12; y = out.height-30
    for name, c in (("дом", (84, 58, 44)), ("колодец", COLOURS[1]), ("склад", COLOURS[2]), ("работа с огнём", COLOURS[4]), ("сход, святилище", COLOURS[8]), ("кладбище", COLOURS[16]), ("несколько нужд", (150, 70, 150)), ("ограда", (90, 70, 58)), ("тропа", (176, 148, 106)), ("мощёная", (206, 202, 194))):
        g.rectangle((x, y+2, x+16, y+18), fill=c); g.text((x+23, y), name, fill=(230, 226, 216), font=font(16)); x += 23+g.textlength(name, font=font(16))+22
    g.text((out.width-190, y), f"сторона {2*half:.0f} м", fill=(230, 226, 216), font=font(16)); out.save(a[1])
main()
