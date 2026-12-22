#!/usr/bin/env python3
"""Orbits of planets, moons, small bodies and artificial satellites for examples/solar/solar.js.

    python3 -I tools/solar/orbits.py --moons WAKUSEI/dist/data --belts belts.json --outer COSMOS/public/data/outer
        --satellites COSMOS/public/data/orbital/catalog.json [--out examples/solar]

Nothing here is executed from those checkouts, their tables are read as text. Writes
  orbits.json  one ellipse per named body, already turned into the host's own frame (x: longitude 0, y: north pole, z: 90 W);
  names.json   names of those bodies in the site's languages;
  main.bin, kuiper.bin, satellites.bin  16 bytes a body: float32 semi-major axis (in the host's equatorial radii), then uint16
               e, inclination, node, argument of periapsis, mean anomaly (all / 65536; angles of a full turn, inclination of a half),
               then uint8 class and uint8 brightness;
  satellites.txt  the satellites' names, one a line, in the same order.
Sources and terms: docs/solar.md.
"""
import argparse, json, math, pathlib, re, struct, sys

RAD, AU = math.pi / 180, 149597870.7
LANGS = "ru en es pt fr de zh ja".split()
KM = dict(sun=695700, earth=6378.137, mars=3396.19, jupiter=71492, saturn=60268, uranus=25559, neptune=24764, pluto=1188.3)
POLE = dict(sun=(286.13, 63.87), earth=(0, 90), mars=(317.681, 52.887), jupiter=(268.057, 64.495), saturn=(40.589, 83.537), uranus=(257.311, -15.175), neptune=(299.36, 43.46), pluto=(132.993, -6.163))   # IAU: the pole north of the ecliptic, as on the maps
MOONS_JD, BELT_JD, SAT_JD = 2461041.5, 2461200.5, 2461330.5     # 2026-01-01, 2026-06-09, 2026-10-17
# Standish's mean elements of 1800-2050 at J2000 and their change in a century: a, e, i, L, longitude of perihelion, node
PLANETS = dict(mercury=((.38709927, .20563593, 7.00497902, 252.25032350, 77.45779628, 48.33076593), 149472.67411175), venus=((.72333566, .00677672, 3.39467605, 181.97909950, 131.60246718, 76.67984255), 58517.81538729),
               earth=((1.00000261, .01671123, -.00001531, 100.46457166, 102.93768193, 0), 35999.37244981), mars=((1.52371034, .09339410, 1.84969142, -4.55343205, -23.94362959, 49.55953891), 19140.30268499),
               jupiter=((5.20288700, .04838624, 1.30439695, 34.39644051, 14.72847983, 100.47390909), 3034.74612775), saturn=((9.53667594, .05386179, 2.48599187, 49.95424423, 92.59887831, 113.66242448), 1222.49362201),
               uranus=((19.18916464, .04725744, .77263783, 313.23810451, 170.95427630, 74.01692503), 428.48202785), neptune=((30.06992276, .00859048, 1.77004347, -55.12002969, 44.96476227, 131.78422574), 218.45945325),
               pluto=((39.48211675, .24882730, 17.14001206, 238.92903833, 224.06891629, 110.30393684), 145.20780515))
# Russian names set by hand; they go before Wikidata's.
RU = dict(x.strip().split(" ", 1) for x in """Callirrhoe Каллирое; Themisto Фемисто; Megaclite Мегаклите; Taygete Тайгете; Chaldene Халдене; Harpalyke Гарпалике; Kalyke Калике; Iocaste Иокасте;
Erinome Эриноме; Isonoe Исоное; Praxidike Праксидике; Autonoe Автоное; Thyone Тионе; Hermippe Гермиппе; Aitne Этне; Eurydome Эвридоме; Euanthe Эванте;
Euporie Эвпорие; Orthosie Ортозие; Sponde Спонде; Kale Кале; Pasithee Пазифее; Hegemone Гегемоне; Mneme Мнеме; Aoede Аойде; Thelxinoe Тельксиное;
Arche Архе; Kallichore Каллихоре; Helike Гелике; Carpo Карпо; Eukelade Эвкеладе; Cyllene Киллене; Kore Коре; Herse Герсе; Dia Дия; Eirene Эйрене;
Philophrosyne Филофросине; Eupheme Эвфеме; Valetudo Валетудо; Pandia Пандия; Ersa Эрса; Methone Мефона; Polydeuces Полидевк; Pallene Паллена; Daphnis
Дафнис; Anthe Анфа; Aegaeon Эгеон; Ymir Имир; Paaliaq Палиак; Tarvos Тарвос; Ijiraq Иджирак; Suttungr Суттунг; Kiviuq Кивиок; Mundilfari Мундильфари;
Albiorix Альбиорикс; Skathi Скади; Erriapus Эррипо; Siarnaq Сиарнак; Thrymr Трюм; Narvi Нарви; Aegir Эгир; Bebhionn Бефинд; Bergelmir Бергельмир;
Bestla Бестла; Farbauti Фарбаути; Fenrir Фенрир; Fornjot Форньот; Hati Хати; Hyrrokkin Гирроккин; Kari Кари; Loge Логи; Skoll Сколль; Surtur Сурт;
Jarnsaxa Ярнсакса; Greip Грейп; Tarqeq Таркек; Gridr Грид; Angrboda Ангрбода; Skrymir Скримир; Gerd Герд; Eggther Эгтер; Beli Бели; Gunnlod Гуннлёд;
Thiazzi Тьяцци; Alvaldi Альвальди; Geirrod Гейррёд; Portia Порция; Rosalind Розалинда; Belinda Белинда; Perdita Пердита; Mab Маб; Cupid Купидон;
Caliban Калибан; Sycorax Сикоракса; Prospero Просперо; Setebos Сетебос; Stephano Стефано; Trinculo Тринкуло; Francisco Франциско; Margaret Маргарита;
Ferdinand Фердинанд; Hippocamp Гиппокамп; Pholus Фол; Arrokoth Аррокот; Hermione Гермиона; Lomia Ломия; Chicago Чикаго; Themis Фемида; Dinkinesh
Динкинеш; Donaldjohanson Дональдджохансон; Masursky Мазурский; Torifune Торифунэ; Florence Флоренс; Apollo Аполлон; Golevka Голевка; Eurybates
Эврибат; Polymele Полимела; Leucus Левк; Orus Ор; Patroclus Патрокл; Agamemnon Агамемнон; Nestor Нестор; Priamus Приам; Diomedes Диомед; Odysseus
Одиссей; Ajax Аякс; Menelaus Менелай; Aneas Эней; Anchises Анхис; Chariklo Харикло; Nessus Несс; Asbolus Асбол; Hylonome Хилонома; Echeclus Эхекл;
Bienor Биенор; Thereus Терей; Ixion Иксион; Mani Мани; Albion Альбион; Leleakuhonua Лелеакухонуа; Chaos Хаос; Typhon Тифон;
Ryugu Рюгу; Kamo`oalewa Камоалева; Varda Варда; Huya Уйя""".replace("\n", " ").split(";"))
COMETS = {k.replace("_", " "): v for k, v in (x.strip().split(" ", 1) for x in """1P/Halley Комета Галлея;
2P/Encke Комета Энке;
7P/Pons-Winnecke Комета Понса — Виннеке;
8P/Tuttle Комета Туттля;
9P/Tempel_1 Комета Темпеля 1;
12P/Pons-Brooks Комета Понса — Брукса;
13P/Olbers Комета Ольберса;
17P/Holmes Комета Холмса;
19P/Borrelly Комета Борелли;
21P/Giacobini-Zinner Комета Джакобини — Циннера;
29P/Schwassmann-Wachmann_1 Комета Швассмана — Вахмана 1;
45P/Honda-Mrkos-Pajdusakova Комета Хонда — Мркоса — Пайдушаковой;
46P/Wirtanen Комета Виртанена;
55P/Tempel-Tuttle Комета Темпеля — Туттля;
67P/Churyumov-Gerasimenko Комета Чурюмова — Герасименко;
73P/Schwassmann-Wachmann_3 Комета Швассмана — Вахмана 3;
81P/Wild_2 Комета Вильда 2;
96P/Machholz_1 Комета Макхольца 1;
103P/Hartley_2 Комета Хартли 2;
109P/Swift-Tuttle Комета Свифта — Туттля;
C/1995_O1_(Hale-Bopp) Комета Хейла — Боппа;
C/2020_F3_(NEOWISE) Комета NEOWISE;
C/2011_W3_(Lovejoy) Комета Лавджоя""".split(";"))}
CRAFT = {"25544": ("iss", "ISS", "МКС"), "48274": ("tiangong", "Tiangong", "Тяньгун"), "20580": ("hubble", "Hubble", "Хаббл"), "5": ("vanguard-1", "Vanguard 1 (1958)", "Авангард-1 (1958)"), "25989": ("xmm-newton", "XMM-Newton", "XMM-Newton"), "25867": ("chandra", "Chandra", "Чандра")}   # satellites with a name on the picture
DWARFS = "ceres haumea makemake eris sedna quaoar orcus gonggong".split()


def table(path, name):
    s = open(path, encoding="utf8").read(); s = s[s.index("=", s.index("export const " + name)) + 1:]; s = re.sub(r"^\s*//.*$", "", s, flags=re.M)
    s = re.sub(r"([{,]\s*)([A-Za-z_]\w*):", r'\1"\2":', s) if name.endswith("ELEMENTS") else s; s = re.sub(r"\bepoch,", '"epoch": 1780963200000,', s)
    return json.JSONDecoder().raw_decode(re.sub(r",(\s*[\]}])", r"\1", s).lstrip())[0]


def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def unit(a): n = math.sqrt(sum(x * x for x in a)); return [x / n for x in a]
def basis(pole):                         # axes of a plane given by its pole: x at its node on the Earth's equator (ICRF)
    r, d = pole[0] * RAD, pole[1] * RAD; z = [math.cos(d) * math.cos(r), math.cos(d) * math.sin(r), math.sin(d)]; x = [-math.sin(r), math.cos(r), 0]; return [x, cross(z, x), z]
ECL = [[1, 0, 0], [0, math.cos(23.43928 * RAD), math.sin(23.43928 * RAD)], [0, -math.sin(23.43928 * RAD), math.cos(23.43928 * RAD)]]
def body(pole):                          # the viewer's axes of a body as rows, in ICRF
    x, y, z = basis(pole); return [x, z, [-v for v in y]]
def through(rows, v): return [sum(a * b for a, b in zip(r, v)) for r in rows]
def matrix(host, frame):                 # from coordinates in `frame` to the viewer's; column major for WebGL
    b = body(POLE[host]); return [round(through(b, frame[k])[i], 7) for k in range(3) for i in range(3)]


def ellipse(host, frame, i, node, peri):
    i, node, peri = i * RAD, node * RAD, peri * RAD; b = body(POLE[host]); out = []
    for w in (peri, peri + math.pi / 2):
        c, s = math.cos(w), math.sin(w); v = [c * math.cos(node) - s * math.sin(node) * math.cos(i), c * math.sin(node) + s * math.cos(node) * math.cos(i), s * math.sin(i)]
        out += [round(x, 5) for x in through(b, [sum(v[k] * frame[k][j] for k in range(3)) for j in range(3)])]
    return out


def pack(rows):                          # a, e, i, node, peri, M (turns), class, brightness
    q = lambda x: int(round((x % 1) * 65536)) & 65535
    return b"".join(struct.pack("<f5H2B", a, min(65535, int(e * 65536)), min(65535, int(i / 180 * 65536)), q(n / 360), q(w / 360), q(m), c, max(0, min(255, int(h)))) for a, e, i, n, w, m, c, h in rows)


def called(names):
    """Names from Wikidata (names.txt), in Russian ours first; a designation is the same in every language."""
    sys.path.insert(0, str(pathlib.Path(__file__).parent)); import names as wiki; have = wiki.read(); words = {}
    for lang in LANGS:
        w = {k: have[k][1][lang] for k in names if k in have and lang in have[k][1]}
        if lang == "ru": w.update((k, s) for k, v in names.items() if (s := RU.get(v) or COMETS.get(v)))
        words[lang] = {k: w[k] for k, v in names.items() if k in w and w[k] != v}
    return words


def main():
    p = argparse.ArgumentParser(); [p.add_argument("--" + n, type=pathlib.Path, required=True) for n in ("moons", "belts", "outer", "satellites")]; p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); o = p.parse_args()
    hosts, names = {}, {}
    def put(host, key, name, a, e, m, n, el, km, kind): hosts.setdefault(host, []).append([key, name, round(a, 5), round(e, 6), round(m % 360, 4), n, *el, km, kind]); names[key] = name
    # Moons: JPL mean elements at 2026-01-01 in their own reference plane.
    for r in table(o.moons / "moon-catalogue.js", "MOON_CATALOGUE_ROWS"):
        if not r[9] or r[4] not in KM: continue
        f = r[9]; frame = ECL if f[0] == 0 else basis(f[12:14]); put(r[4], r[0], r[1] or r[2], f[2] / KM[r[4]], f[3], f[5], round(360 / f[8], 8), ellipse(r[4], frame, f[6], f[7], f[4]), r[10], r[18])
    t = (MOONS_JD - 2451545) / 36525; R = KM["sun"]
    for k, ((a, e, i, L, pi, node), rate) in PLANETS.items(): put("sun", k, k.capitalize(), a * AU / R, e, L + rate * t - pi, round(rate / 36525, 8), ellipse("sun", ECL, i, node, pi - node), None, "dwarf" if k == "pluto" else "planet")
    near = lambda m, n, jd: m + n * (MOONS_JD - jd)
    for k, v in table(o.moons / "dwarf.js", "DWARF_ELEMENTS").items():
        if k in DWARFS: put("sun", k, k.capitalize(), v["a"] * AU / R, v["e"], near(v["m"], v["n"], BELT_JD), v["n"], ellipse("sun", ECL, v["i"], v["node"], v["w"]), None, "dwarf")
    comets = {v["id"] for v in table(o.moons / "comets.js", "COMET_TABLE")}
    for v in table(o.moons / "minor.js", "MINOR_ELEMENTS").items():
        k, v = v
        if k not in comets: put("sun", k, k.capitalize(), v["a"] * AU / R, v["e"], near(v["m"], v["n"], v["epoch"] / 86400000 + 2440587.5), v["n"], ellipse("sun", ECL, v["i"], v["node"], v["w"]), None, "asteroid")
    for v in table(o.moons / "asteroids.js", "ASTEROID_TABLE"):
        x = v["elements"]; key = v["id"] if v["id"] not in names else v["id"] + "-" + str(v["number"])
        if key not in names: put("sun", key, v["name"]["en"], x["a"] * AU / R, x["e"], near(x["ma"], x["n"], x["epochJd"]), x["n"], ellipse("sun", ECL, x["i"], x["node"], x["peri"]), v.get("diameterKm") and v["diameterKm"] / 2, "asteroid")
    for v in table(o.moons / "comets.js", "COMET_TABLE"):
        if v["e"] < 1 and v.get("a") and v["a"] < 400: n = .9856076686 / v["a"] ** 1.5; put("sun", v["id"], v["fullName"], v["a"] * AU / R, v["e"], n * (MOONS_JD - v["tp"]), round(n, 8), ellipse("sun", ECL, v["i"], v["node"], v["w"]), None, "comet")
    # Belts: real orbits of real bodies.
    d = json.loads(o.belts.read_text()); rows = []; kinds = {}; col = d["columns"]; back = lambda m, a, jd: (m + .9856076686 / a ** 1.5 * (MOONS_JD - jd)) / 360
    kuiper = []
    for r in d["rows"]:
        r = dict(zip(col, r)); c = d["classes"][r["class"]]["id"]; row = (r["a_au"] * AU / R, r["e"], r["i_deg"], r["node_deg"], r["peri_deg"], back(r["M_deg"], r["a_au"], r["epoch_jd"]), {"main": 0, "hilda": 1, "trojan": 2}.get(c, 3), r["H"] * 10)
        if c in ("main", "hilda", "trojan"): rows.append(row)
    (o.out / "main.bin").write_bytes(pack(rows)); meta = json.loads((o.outer / "tnos.json").read_text()); raw = (o.outer / "tnos.bin").read_bytes(); s = meta["stride"]
    for k in range(meta["count"]):
        a, e, i, node, w, m, off, h, c = struct.unpack_from(f"<{s}f", raw, k * s * 4)
        if e < .97: kuiper.append((a * AU / R, e, i, node, w, back(m, a, meta["epochBaseJD"] + off), {0: 0, 1: 0, 2: 1, 3: 1, 4: 1, 5: 2, 6: 2}.get(int(c), 3), h * 10))
    (o.out / "kuiper.bin").write_bytes(pack(kuiper))
    # Artificial satellites: mean elements of the snapshot, brought to one date with the drift the Earth's bulge gives.
    cat = json.loads(o.satellites.read_text()); F = cat["fields"]; sats, lines = [], []; J2, RE, MU = 1.08262668e-3, 6378.137, 398600.4418
    import datetime
    for r in cat["rows"]:
        r = dict(zip(F, r))
        if not r["hasElements"] or r["elementSource"] != "celestrak-gp": continue
        jd = datetime.datetime.fromisoformat(r["epochUTC"][:19] + "+00:00").timestamp() / 86400 + 2440587.5 + float("0" + r["epochUTC"][19:-1]) / 86400; n = r["meanMotionRevPerDay"] * 2 * math.pi / 86400; a = (MU / n / n) ** (1 / 3); e = r["eccentricity"]; ci = math.cos(r["inclinationDeg"] * RAD)
        k = 1.5 * J2 * (RE / a / (1 - e * e)) ** 2 * n; dt = (SAT_JD - jd) * 86400; g = r["groups"] or []
        kind = {"rocket-body": 5, "debris": 6, "unknown": 6}.get(r["objectClass"]); name = r["name"]
        if kind is None: kind = 1 if name.startswith("STARLINK") else 2 if re.match(r"NAVSTAR|GPS|GALILEO|GSAT0|BEIDOU|COSMOS.*\(7|GLONASS", name) or any("gnss" in x or "nav" in x for x in g) else 3 if abs(r["meanMotionRevPerDay"] - 1.0027) < .02 and e < .02 else 0 if r["isActive"] else 4
        sats.append((a / RE, e, r["inclinationDeg"], r["raanDeg"] - k * ci * dt / RAD, r["argPerigeeDeg"] + k * (2 - 2.5 * (1 - ci * ci)) * dt / RAD, r["meanAnomalyDeg"] / 360 + r["meanMotionRevPerDay"] * dt / 86400, kind, {"LARGE": 200, "MEDIUM": 120}.get(r["rcsSize"], 60))); lines.append(name)
        if r["norad"] in CRAFT:
            key, en, ru = CRAFT[r["norad"]]; s = sats[-1]; days = s[0] and r["meanMotionRevPerDay"] * 360
            put("earth", key, en, s[0], s[1], s[5] * 360 + days * (MOONS_JD - SAT_JD), round(days, 6), ellipse("earth", [[1, 0, 0], [0, 1, 0], [0, 0, 1]], s[2], s[3], s[4]), None, "craft"); RU[en] = ru
    (o.out / "satellites.bin").write_bytes(pack(sats)); (o.out / "satellites.txt").write_text("\n".join(lines))
    (o.out / "orbits.json").write_text(json.dumps(dict(jd=MOONS_JD, satellitesJd=SAT_JD, fields="id name a e M n Px Py Pz Qx Qy Qz radiusKm kind".split(), ecliptic=matrix("sun", ECL), equator=matrix("earth", [[1, 0, 0], [0, 1, 0], [0, 0, 1]]), hosts=hosts), ensure_ascii=False, separators=(",", ":")).replace("],[", "],\n["))
    (o.out / "names.json").write_text(json.dumps(words := called(names), ensure_ascii=False, separators=(",", ":")))
    from collections import Counter
    print({h: len(v) for h, v in hosts.items()}, "main", len(rows), "kuiper", len(kuiper), "satellites", len(sats), Counter(s[6] for s in sats)); print({k: len(v) for k, v in words.items()}, "no Russian:", [n for k, n in names.items() if k not in words["ru"] and not re.match(r"S/|\d", n)])


if __name__ == "__main__": main()
