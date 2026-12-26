#!/usr/bin/env python3
# What the model of a great city (src/Metro.h) found for Verna, square by square, written down for the scene: examples/world/AbodeMetro.h.
# The same ground with more and more people on it: the scene takes the one that comes nearest to how many live there in its year (cityFor() in AbodeTall.h).
#   for m in 750000 1500000 3000000 6000000: ROUND=1 N=48 C=130 metro_told BODY RIDE $m 330 6 $m.json;  metro_field.py *.json examples/world/AbodeMetro.h      (from few people to many)
# The piece of a city there is 6.24 km wide and goes on for ever. Nothing is moved or sorted here; the whole is only shifted by some squares, so that the greatest middle lies where the pictures of the city look.
import json, statistics, sys

all_ = [json.load(open(p)) for p in sys.argv[1:-1]]; n, c = all_[0]["n"], all_[0]["c"]; assert all(t["n"] == n and t["c"] == c for t in all_)
uses = ("shop", "home", "desk", "store", "works")  # in the order of grown::kUses


class City:
    def __init__(self, told):
        x, y = told["centres"][0][:2]; self.told = told  # moved by whole squares so that the greatest middle of all lies at 2535, 3575
        self.east, self.north = round(2535 / c - x / c - n / 2), round(3575 / c - y / c - n / 2)
        self.squares = [((j - self.north) % n) * n + (i - self.east) % n for j in range(n) for i in range(n)]
        self.cover = statistics.median(b / s for b, s in zip(told["built"], told["storeys"])); self.now, self.film = told["film"][-1], told["film"][1:-1]

    def middles(self):
        return [((x + (n / 2 + self.east) * c) % (n * c), (y + (n / 2 + self.north) * c) % (n * c), many, seats) for x, y, many, _, _, seats, *_ in self.told["centres"]]


cities = [City(t) for t in all_]; most = max(len(q.told["centres"]) for q in cities); now, years = cities[0].now, all_[0]["years"][-1][0]


def row(q, get, scale, bits=8):
    return "{" + ",".join(str(min((1 << bits) - 1, max(0, round(get(q, k) * scale)))) for k in q.squares) + "}"


def field(name, note, get, scale, bits=8):
    return f"/// {note}\ninline constexpr std::uint{bits}_t {name}[kCities][kCells*kCells]{{" + ",".join(row(q, get, scale, bits) for q in cities) + "};\n"


out = f"""#pragma once
// Written by tools/world/metro_field.py out of src/Metro.h: what each square of Verna's city is worth, what is done there and how it grew, for more and more people. Not to be edited by hand.
#include <cstdint>
namespace genesis::world::abode::grown {{
/// Squares along the side, metres of one, years since the first village.
inline constexpr int kCells={n}; inline constexpr double kCellM={c}, kYears={years};
/// How many cities of so many heads on a km2, the emptiest first.
inline constexpr int kCities={len(cities)}, kMost={most}; inline constexpr double kPeople[kCities]{{{",".join(str(round(t["people"] / t["km2"])) for t in all_)}}};
"""
out += field("kFloor", "What a m2 of floor costs there, hundredths of the unit of src/Metro.h.", lambda q, k: q.told["floor"][k], 100, 16)
out += field("kFloors", "How much floor over a m2 of ground, hundredths of a m2.", lambda q, k: q.told["built"][k], 100, 16)
out += field("kCover", "What share of the ground houses stand on, a hundredth of the middle square.", lambda q, k: q.told["built"][k] / q.told["storeys"][k] / q.cover, 100)
out += field("kBlinds", "What share of the houses has no windows, of 255.", lambda q, k: q.told["blinds"][k], 255)
out += field("kGreats", "What share of the plots is one great room, of 255.", lambda q, k: q.told["greats"][k], 255)
out += "/// What the floor is used for, of 255: " + ", ".join(uses) + ".\ninline constexpr std::uint8_t kUsed[kCities][%d][kCells*kCells]{" % len(uses) + ",".join("{" + ",".join(row(q, lambda q, k: q.told[u][k], 255) for u in uses) + "}" for q in cities) + "};\n"
out += "/// How many lived there at a quarter, a half and three quarters of the time, a hundredth of those of today.\ninline constexpr std::uint8_t kThen[kCities][3][kCells*kCells]{" + ",".join("{" + ",".join(row(q, lambda q, k: min(2, f[k] / max(q.now[k], 1)), 100) for f in q.film) + "}" for q in cities) + "};\n"
out += "/// Where many go: metres east and north, comers a day, seats in the halls there on a full evening; how many such middles there are.\nstruct Middle { double x, y, comes, seats; }; inline constexpr Middle kMiddles[kCities][kMost]{" + ",".join("{" + ",".join("{%.0f,%.0f,%.0f,%.0f}" % m for m in q.middles()) + "}" for q in cities) + "}; inline constexpr int kMiddleCount[kCities]{" + ",".join(str(len(q.middles())) for q in cities) + "};\n"
open(sys.argv[-1], "w").write(out + "} // namespace genesis::world::abode::grown\n"); print(len(out), "bytes;", [(round(q.told["people"]), len(q.middles())) for q in cities])
