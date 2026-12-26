#!/usr/bin/env python3
# What the model of a great city (src/Metro.h) found for Verna, square by square, written down for the scene: examples/world/AbodeMetro.h.
# GIVEN(verna-people): the 1,500,000 on 39 km2; src/Nation.h is to tell it for the year of the scene.
#   ROUND=1 N=48 C=130 metro_told BODY RIDE 1500000 330 6 verna.json;  metro_field.py verna.json examples/world/AbodeMetro.h
# The piece of a city there is 6.24 km wide and goes on for ever. Nothing is moved or sorted here; the whole is only shifted by some squares, so that the greatest middle lies where the pictures of the city look.
import json, statistics, sys

told = json.load(open(sys.argv[1])); n, c = told["n"], told["c"]; EAST, NORTH = 42, 3  # squares
at = lambda i, j: ((j - NORTH) % n) * n + (i - EAST) % n  # the square of the model that lies at i, j here: its middle at (i + .5) * c, (j + .5) * c
squares = [at(i, j) for j in range(n) for i in range(n)]; cover = statistics.median(b / s for b, s in zip(told["built"], told["storeys"]))
def field(name, note, get, scale, bits=8):
    v = [min((1 << bits) - 1, max(0, round(get(q) * scale))) for q in squares]; return f"/// {note}\ninline constexpr std::uint{bits}_t {name}[kCells*kCells]{{" + ",".join(map(str, v)) + "};\n"
now = told["film"][-1]; years = told["years"][-1][0]; film = told["film"][1:-1]
uses = ("shop", "home", "desk", "store", "works")  # in the order of grown::kUses
out = f"""#pragma once
// Written by tools/world/metro_field.py out of src/Metro.h: what each square of Verna's city is worth, what is done there and how it grew. Not to be edited by hand.
#include <cstdint>
namespace genesis::world::abode::grown {{
/// Squares along the side, metres of one, years since the first village.
inline constexpr int kCells={n}; inline constexpr double kCellM={c}, kYears={years};
"""
out += field("kFloor", "What a m2 of floor costs there, hundredths of the unit of src/Metro.h.", lambda q: told["floor"][q], 100, 16)
out += field("kFloors", "How much floor over a m2 of ground, hundredths of a m2.", lambda q: told["built"][q], 100, 16)
out += field("kCover", "What share of the ground houses stand on, a hundredth of the middle square.", lambda q: told["built"][q] / told["storeys"][q] / cover, 100)
out += field("kBlinds", "What share of the houses has no windows, of 255.", lambda q: told["blinds"][q], 255)
out += field("kGreats", "What share of the plots is one great room, of 255.", lambda q: told["greats"][q], 255)
out += "/// What the floor is used for, of 255: " + ", ".join(uses) + ".\ninline constexpr std::uint8_t kUsed[%d][kCells*kCells]{" % len(uses) + ",".join("{" + ",".join(str(round(told[u][q] * 255)) for q in squares) + "}" for u in uses) + "};\n"
out += "/// How many lived there at a quarter, a half and three quarters of the time, a hundredth of those of today.\ninline constexpr std::uint8_t kThen[%d][kCells*kCells]{" % len(film) + ",".join("{" + ",".join(str(min(200, round(100 * f[q] / max(now[q], 1)))) for q in squares) + "}" for f in film) + "};\n"
out += "/// Where many go: metres east and north, comers a day, seats in the halls there on a full evening.\nstruct Middle { double x, y, comes, seats; }; inline constexpr Middle kMiddles[]{" + ",".join(f"{{{(x + (n / 2 + EAST) * c) % (n * c):.0f},{(y + (n / 2 + NORTH) * c) % (n * c):.0f},{many:.0f},{seats:.0f}}}" for x, y, many, _, _, seats, *_ in told["centres"]) + "};\n"
open(sys.argv[2], "w").write(out + "} // namespace genesis::world::abode::grown\n"); print(len(out), "bytes;", [q[:3] + q[5:6] for q in told["centres"]])
