"""How much of a town stands in its middle, for middleOf() in examples/world/AbodeNation.h.

    ROUND=1 N=96 C=400 metro BODY LATER 16e6 330 30 sixteen.json     (the program that writes what metro_field.py reads; one town for each number of people)
    python3 tools/world/metro_middle.py sixteen.json more.json ...

Every file is a town of src/Metro.h with ground enough round it. Out comes, for a piece as wide as the pattern of the scene
round the dearest place, how many people could live in the floor that stands there, and the straight line through all the
towns in logarithms: that many = a * people^b. Beside it the ground on which a tower pays, km2, and how fast that grows.
"""
import json
import math
import sys

WIDE = 6240     # metres, kWide in examples/world/AbodeTall.h
DEAR = 2.43     # hours a year for a m2 of floor from which on a tower pays, in the numbers of Metro.h: kBase + kUp over kPaid of AbodeTallPlaces.h


def line(points):
    xs, ys = [math.log(x) for x, _ in points], [math.log(y) for _, y in points]
    mx, my = sum(xs) / len(xs), sum(ys) / len(ys)
    b = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sum((x - mx) ** 2 for x in xs)
    return math.exp(my - b * mx), b


def main():
    middle, dear = [], []
    for name in sys.argv[1:]:
        with open(name) as f:
            d = json.load(f)
        n, side, price, built = d['n'], d['c'], d['floor'], d['built']
        k = round(WIDE / side)
        y0, x0 = divmod(max(range(n * n), key=lambda i: price[i]), n)
        near = [(y0 + y - k // 2) % n * n + (x0 + x - k // 2) % n for y in range(k) for x in range(k)]
        holds = sum(built[i] for i in near) * d['people'] / sum(built)
        pays = sum(p > DEAR for p in price) * (side / 1000) ** 2
        middle.append((d['people'], holds))
        dear.append((d['people'], pays))
        print(f"{d['people']:.0f} people: the middle has floor for {holds:.0f}, {pays:.1f} km2 are dear enough for towers")
    if len(middle) > 1:
        print('the middle = %.4g * people^%.3f; dear ground = %.3g * people^%.2f' % (*line(middle), *line(dear)))


if __name__ == '__main__':
    main()
