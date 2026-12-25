"""Lights and built land of the whole Earth: OUT/world. world.py EARTH_AT_NIGHT.jpg OUT, after built.py.

EARTH_AT_NIGHT: NASA's Black Marble, 4096 x 2048, the poles above and below. Its light is gathered into the built land of
ESA WorldCover, for the picture is coarser than the towns that shine in it.
  light-<x>-<y>.jpg  4 x 2 squares of 2048, square root of the light
  built-<x>.jpg      2 squares of 2048, square root of the built share
  built/<r>-<c>.png  squares of 6 degrees, 1440 a side (460 m), five bits, only where anything is built"""
import glob, os, re, sys
from multiprocessing import Pool
import numpy as np
from PIL import Image
from scipy import ndimage

W, H = 8192, 4096
night, out = sys.argv[1], sys.argv[2] + '/world'


def place(f):
    m = re.search(r'([NS])(\d\d)([EW])(\d{3})', f)
    return int(m[2]) * (1 if m[1] == 'N' else -1), int(m[4]) * (1 if m[3] == 'E' else -1)


FILES = {place(f): f for f in glob.glob('built/*.npy')}


def square(k):
    r, c = k
    south, west, a = 84 - 6 * r, -180 + 6 * c, np.zeros((1440, 1440), np.uint8)
    for i in range(2):
        for j in range(2):
            f = FILES.get((south + 3 * (1 - i), west + 3 * j))
            if f:
                a[i * 720:i * 720 + 720, j * 720:j * 720 + 720] = np.load(f)
    q = np.round(np.sqrt(a / 255) * 31).astype(np.uint8)
    q[a < 4] = 0
    if (q > 4).sum() < 40:
        return 0
    Image.fromarray(q * 8).save(f'{out}/built/{r}-{c}.png', optimize=True)
    return 1


def save(a, name):
    Image.fromarray(np.round(255 * np.sqrt(a.clip(0, 1))).astype(np.uint8)).save(f'{out}/{name}.jpg', quality=88)


if __name__ == '__main__':
    os.makedirs(out + '/built', exist_ok=True)
    coarse = np.zeros((3600, 7200), np.float32)
    for (la, lo), f in FILES.items():
        y, x = (87 - la) * 20, (lo + 180) * 20
        coarse[y:y + 60, x:x + 60] = np.load(f).reshape(60, 12, 60, 12).mean((1, 3)) / 255
    built = np.asarray(Image.fromarray(coarse).resize((W, H), Image.BILINEAR)).clip(0, 1)
    n = np.asarray(Image.open(night).convert('RGB')).astype(np.float32) / 255
    # The picture has bluish land under moonlight; lamps are what is warmer than that.
    lamps = np.maximum(0, n[..., 0] * .7 + n[..., 1] * .3 - .02 - .42 * np.maximum(n[..., 2] - n[..., 0] * .75, 0) - .03) / .42
    lamps = np.asarray(Image.fromarray(lamps).resize((W, H), Image.BICUBIC)).clip(0, 1)
    around = ndimage.gaussian_filter(built, 2.2)
    gathered = np.where(around > .004, np.minimum(built / np.maximum(around, 1e-4), 3), 1)
    light = (lamps * (.2 + .8 * gathered)).clip(0, 1)
    light[int(H * 150 / 180):] = 0      # nobody lives there, the ice only shines back
    # A town narrower than a pixel of the picture keeps its brightness on the pixel where it stands.
    wide, most = (ndimage.maximum_filter(a, 5, mode='wrap') for a in (light, built))
    light = np.maximum(wide * np.minimum(1, (built + .015) / (most + .015)) ** .8, light * .55)
    for y in range(2):
        for x in range(4):
            save(light[y * 2048:y * 2048 + 2048, x * 2048:x * 2048 + 2048], f'light-{x}-{y}')
    half = built.reshape(H // 2, 2, W // 2, 2).mean((1, 3))
    for x in range(2):
        save(half[:, x * 2048:x * 2048 + 2048], f'built-{x}')
    with Pool(4) as p:
        print(sum(p.map(square, [(r, c) for r in range(30) for c in range(60)])), 'squares')
