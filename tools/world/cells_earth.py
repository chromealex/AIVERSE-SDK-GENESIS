"""Pictures of what cells_earth said (docs/earth-houses.md): a block cut open through its middle, one beside another.

    python3 tools/world/cells_earth.py OUT.png "LABEL" a.json ["LABEL" b.json ...] [--columns N]
"""
import json
import sys
from PIL import Image, ImageDraw, ImageFont

# Colours of the stuffs of src/Fabric.h by number; own ground apart.
PAINT = {0: (176, 128, 92), 1: (214, 206, 190), 2: (96, 110, 58), 3: (178, 134, 92), 4: (172, 84, 60), 5: (138, 134, 128), 6: (176, 172, 164), 9: (214, 232, 244), 10: (142, 98, 58), 11: (196, 160, 92), 12: (218, 190, 110), 13: (84, 140, 70), 19: (170, 215, 225), 24: (206, 158, 108)}
OWN = [(122, 94, 70), (104, 98, 92)]


def font(size):
    for name in ("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default()


def draw(d, size=11):
    """Cubes seen from above and the side; the near quarter is taken away, so that the hollow shows."""
    nx, ny, nz, s, ground = d["nx"], d["ny"], d["nz"], d["s"], d["ground"]
    a, b, h = size, size // 2, size
    img = Image.new("RGB", ((nx + ny) * a + 2 * a, (nx + ny) * b + nz * h + 2 * h), (236, 240, 244))
    pen = ImageDraw.Draw(img)
    at = lambda x, y, z: s[(z * ny + y) * nx + x] if 0 <= x < nx and 0 <= y < ny and 0 <= z < nz and not (x >= nx // 2 and y >= ny // 2) else 0
    base = {i + 1: OWN[i] if i < 2 else PAINT.get(k[0], (200, 60, 200)) for i, k in enumerate(d["kinds"])}
    shade = lambda c, k: tuple(min(255, int(v * k)) for v in c)
    for z in range(max(0, ground - 11), nz):
        for y in range(ny):
            for x in range(nx):
                k = at(x, y, z)
                if not k:
                    continue
                px, py = ny * a + (x - y) * a + a, (x + y) * b + (nz - z) * h
                c, tight = base[k], d["kinds"][k - 1][2]
                if k > 2 and not tight:
                    c = shade(c, .82)
                line = shade(c, .72) if k > 2 else None
                if not at(x, y, z + 1):
                    pen.polygon([(px, py - h), (px + a, py + b - h), (px, py + 2 * b - h), (px - a, py + b - h)], fill=shade(c, 1.08), outline=line)
                if not at(x, y + 1, z):
                    pen.polygon([(px - a, py + b - h), (px, py + 2 * b - h), (px, py + 2 * b), (px - a, py + b)], fill=shade(c, .74), outline=line)
                if not at(x + 1, y, z):
                    pen.polygon([(px, py + 2 * b - h), (px + a, py + b - h), (px + a, py + b), (px, py + 2 * b)], fill=shade(c, .9), outline=line)
    return img


def main():
    args = sys.argv[1:]
    columns = int(args[args.index("--columns") + 1]) if "--columns" in args else 2
    if "--columns" in args:
        del args[args.index("--columns"):args.index("--columns") + 2]
    out, pairs = args[0], list(zip(args[1::2], args[2::2]))
    wide, high, text = 520, 420, font(17)
    rows = (len(pairs) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * wide, rows * (high + 34)), (236, 240, 244))
    pen = ImageDraw.Draw(sheet)
    for i, (label, file) in enumerate(pairs):
        x, y = i % columns * wide, i // columns * (high + 34)
        if file != "-":
            with open(file, encoding="utf-8") as f:
                img = draw(json.load(f))
            img.thumbnail((wide - 8, high), Image.LANCZOS)
            sheet.paste(img, (x + (wide - img.width) // 2, y + 30 + high - img.height))
        pen.text((x + 10, y + 6), label, font=text, fill=(30, 30, 34))
    sheet.save(out)


if __name__ == "__main__":
    main()
