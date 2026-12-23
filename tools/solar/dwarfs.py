"""Dwarf planets without a map, their moons and the moons of asteroids: tables for moons.py, which writes them into moons.json and orbits.json.

Nobody has seen these worlds from near. Measured are sizes, brightness, colours and orbits; the relief is worked out, and the captions say so.
Where on its orbit a moon stands today is only roughly known: the periods of twenty years ago carry an error of days by now.

Counted are the moons the IAU recognises: Quaoar's second one, seen once in June 2025, waits for a second sight.
Sources, read on 2026-12-23 by way of Wikipedia's pages of each body: Brown & Schaller 2007 and Holler et al. 2021 (Eris, Dysnomia); Proudfoot et al. 2024 and
Ortiz et al. 2017 (Haumea, Hi'iaka, Namaka, the ring); Pereira et al. 2023 (rings of Quaoar); Morgado et al. 2021 (Chariklo and its rings); Braga-Ribas et al. 2025 (Quaoar, Weywot); Ortiz et al. 2023 (Chiron), Lellouch et al. 2013 (Varuna), Souami et al. 2020 (Varda), Levine et al. 2021 (Ixion), Rommel et al. 2023 (Mani); Brown & Butler 2018, 2023 (Orcus, Vanth); Kiss et al. 2019 (Gonggong,
Xiangliu); Parker et al. 2016 (Makemake's moon); Pal et al. 2012 (Sedna); Daly et al. 2023, Richardson et al. 2024 (Dimorphos); Belton et al. 1996 (Dactyl).
"""
import math

import orbits as sky

SEEN = {
    "world": "Размер, блеск и цвет измерены с Земли и с орбиты. Вблизи там никто не был: рельеф и грунт рассчитаны.",
    "ringed": "Размер, блеск и цвет измерены с Земли и с орбиты. Вблизи там никто не был: рельеф и грунт рассчитаны. Кольца нашли по затмениям звёзд: их радиус, ширина и плотность измерены, цвет и глыбы рассчитаны.",
    "faintly": "Размер, блеск и цвет измерены с Земли и с орбиты. Вблизи там никто не был: рельеф и грунт рассчитаны. Кольца нашли по затмениям звёзд: их радиус, ширина и плотность измерены, цвет и глыбы рассчитаны. Слабые части колец показаны вдесятеро плотнее, чем они есть.",
    "moon": "Размер и орбита измерены, место на орбите сегодня приблизительное. Форма в деталях, цвет, кратеры и грунт рассчитаны: вблизи этот спутник никто не снимал.",
    "faint": "Измерены блеск и период обращения. Размер оценён по блеску, наклон орбиты и место на ней условные, остальное рассчитано: вблизи этот спутник никто не снимал.",
    "dart": "Размеры и орбита измерены после удара аппарата DART. Форма в деталях, валуны и грунт рассчитаны, кратера от удара здесь нет.",
    "dactyl": "Размеры измерены по снимкам «Галилео» 1993 года. Период обращения, форма в деталях, кратеры и грунт рассчитаны.",
}
FAR = [-243, -233, -223]
name = lambda ru, en, es=None, pt=None, fr=None, de=None, zh=None, ja=None: {k: v for k, v in dict(en=en, ru=ru, es=es, pt=pt, fr=fr, de=de, zh=zh, ja=ja).items() if v}

# id: names, order on the wheel, diameters (or one), mass kg or None, day in hours, year in days, distance, 10^6 km, B-V, V-R, albedo, temperature, craters, caption, words
WORLDS = {
    "orcus": (None, 261, (910,), 5.478e20, 10.5, 89557, 5860, .68, .37, .23, FAR, .55, "world",
              "Двойник Плутона наоборот: тоже делает два оборота вокруг Солнца, пока Нептун делает три, но всегда оказывается на другой стороне. Его спутник Вант вдвое меньше его самого."),
    "haumea": (None, 262, (2122, 1688, 1036), 3.952e21, 3.9153, 103410, 6450, .64, .33, .66, [-241, -232, -223], .3, "ringed",
               "Крутится так быстро, один оборот за 3,9 часа, что вытянулась в яйцо. Покрыта чистым водяным льдом, у неё два спутника и кольцо."),
    "quaoar": (None, 263, (1166.6, 1110.6, 1020), 1.212e21, 17.6788, 105495, 6535, .94, .64, .124, [-239, -229, -220], .55, "faintly",
               "Красноватый мир за Плутоном. Его кольца лежат там, где по расчётам давно должны были слипнуться в спутник."),
    "makemake": (None, 264, (1434, 1434, 1420), 2.69e21, 22.83, 111845, 6796, .868, .449, .82, [-243, -237, -233], .2, "world",
                 "Яркий мир, покрытый метановым льдом, рыжеватый от солнечного света. Спутник нашли в 2015 году: он в 1300 раз тусклее."),
    "gonggong": (None, 265, (1230,), 1.75e21, 22.4, 199716, 10100, 1.38, .86, .14, FAR, .5, "world",
                 "Один из самых красных миров Солнечной системы: на нём следы метанового льда, который свет превратил в смолы. Год длится почти 550 лет."),
    "eris": (None, 266, (2326,), 1.638e22, 378.86, 204000, 10125, .78, .45, .96, [-243, -231, -217], .12, "world",
             "Чуть меньше Плутона, но тяжелее его. Из-за её открытия в 2005 году Плутон перестали считать планетой. Белая, как свежий снег: это замёрзшая атмосфера."),
    "sedna": (None, 267, (995,), None, 10.27, 4160000, 75700, 1.24, .78, .32, [-261, -250, -240], .5, "world",
              "Уходит от Солнца в 900 раз дальше Земли и возвращается через 11 с лишним тысяч лет. Спутников у неё не нашли."),
    "chariklo": (None, 268, (287.6, 270.4, 198.2), 6.3e18, 7.004, 22827, 2355, .80, .48, .037, [-213, -199, -183], .7, "ringed",
                 "Первый малый мир, у которого нашли кольца: в 2013 году он закрыл собой звезду, и та погасла не один раз, а пять. Летит между Сатурном и Ураном."),
    "chiron": (None, 269, (252, 218, 136), None, 5.918, 18523, 2049, .704, .36, .16, [-213, -198, -173], .6, "world",
               "То ли астероид, то ли комета: летит между Сатурном и Ураном и временами окутывается газом и пылью. Вокруг него, похоже, есть кольца, но они ещё меняются, поэтому здесь их нет."),
    "salacia": (None, 270, (838,), 4.5e20, 131.857, 100073, 6311, .66, .40, .041, [-233, -228, -223], .6, "world",
                "Тёмная, как асфальт, и очень большая для своей известности. Они со спутником Актеей всегда смотрят друг на друга одной стороной."),
    "varuna": (None, 271, (954, 668, 467), None, 6.343572, 101981, 6391, .88, .62, .127, [-233, -228, -223], .55, "world",
               "Оборачивается за шесть с небольшим часов и от этого вытянулась. Легче воды: внутри, похоже, много пустот."),
    "varda": (None, 272, (778, 706, 496), 2.35e20, 138.0198, 112870, 6838, .886, .55, .099, [-233, -228, -223], .55, "world",
              "Названа в честь королевы звёзд у Толкина, а её спутник Ильмарэ в честь её служанки. Кружат друг около друга за шесть дней без малого."),
    "ixion": (None, 273, (726.8, 697, 668), None, 12.4, 90604, 5909, 1.06, .61, .106, [-218, -213, -208], .55, "world",
              "Делает два оборота вокруг Солнца, пока Нептун делает три, как Плутон. Заметно красноватый."),
    "mani": (None, 274, (824, 796, 770), None, 14.251, 98429, 6244, .69, .38, .10, [-218, -213, -208], .6, "world",
             "Когда он закрывал звёзды, на краю заметили впадину: 320 км в ширину и 45 в глубину. Назван в честь бога Луны у скандинавов."),
}
KIND = dict.fromkeys(("chariklo", "chiron", "salacia", "varuna", "varda", "ixion", "mani"), "asteroid")       # the others are dwarf planets
# Rings: edges of rings.png (small_rings.py), km; the place in them on the lit side; its words
RINGS = {
    "haumea": (2230, 2345, [2287, 40, -5], "Кольцо", "Ширина 70 км. Частица обходит Хаумеа один раз, пока та трижды обернётся вокруг себя."),
    "quaoar": (2480, 4160, [4057.2, 0, -5], "Два кольца", "Внешнее в одном месте сгущается в дугу. Оба лежат дальше предела, за которым обломки обычно слипаются в спутник."),
    "chariklo": (379, 402, [385.9, 40, 5], "Два кольца", "Внутреннее шириной около 7 км, внешнее не шире километра, между ними 14 км пустоты."),
}
# id: host, names, diameters, a km, e, days, (i, node, frame) or None: over the host's equator, peri, M, date of M, B-V, V-R, albedo, day in hours or None: one side to the host, caption, words
MOONS = {
    "vanth": ("orcus", name("Вант", "Vanth", zh="亡卫一", ja="ヴァンス"), (442.5,), 8999.8, .0009, 9.539154, (105.03, 53.49, "equator"), 274.5, None, None, .75, .42, .08, None, "moon",
              "Почти вдвое меньше самого Орка. Они кружат вокруг общей точки в пустоте, как Плутон и Харон."),
    "hiiaka": ("haumea", name("Хииака", "Hiʻiaka", fr="Hiʻiaka", zh="妊卫一", ja="ヒイアカ"), (480, 360, 286), 49371, .0542, 49.462, (77.394, 13.110, "ecliptic"), 98.34, 154.53, 2454615, .64, .34, .74, 9.68, "moon",
               "Обломок ледяной коры Хаумеа, выбитый древним столкновением. Оборачивается вокруг себя за 9,7 часа, а вокруг Хаумеа за 49 дней."),
    "namaka": ("haumea", name("Намака", "Namaka", zh="妊卫二", ja="ナマカ"), (150,), 25506, .2179, 18.2783, (69.005, 23.725, "ecliptic"), 118.35, 185.19, 2454615, .64, .34, .65, 19, "moon",
               "Младший из двух спутников Хаумеа, тоже изо льда. Его орбиту раскачивает и сестра Хииака, и вытянутая Хаумеа."),
    "weywot": ("quaoar", name("Вейвот", "Weywot", zh="创卫一", ja="ウェイウォット"), (164, 146, 130), 13329, .0111, 12.42727, (13.62, 353.3, "ecliptic"), 97, 79, 2454000, .85, .55, .036, None, "moon",
               "Тёмный, как сажа, спутник Квавара. Назван в честь сына бога Квавара из мифов народа тонгва."),
    "mk2": ("makemake", name("S/2015 (136472) 1", "S/2015 (136472) 1"), (175,), 22250, 0, 18.02, (75, None, "ecliptic"), 0, None, None, .75, .42, .04, None, "faint",
            "Единственный известный спутник Макемаке. Самой планеты он темнее во много раз, поэтому его долго не замечали в её сиянии."),
    "xiangliu": ("gonggong", name("Сянлю", "Xiangliu", zh="共卫一", ja="相柳"), (100,), 24021, .2908, 25.22073, (83.08, 31.99, "equator"), None, None, None, .85, .5, .2, None, "faint",
                 "Назван в честь девятиголового змея, слуги бога воды Гун-гуна. Гораздо менее красный, чем сама планета."),
    "dysnomia": ("eris", name("Дисномия", "Dysnomia", es="Disnomia", pt="Disnomia", fr="Dysnomie", zh="阋卫一", ja="ディスノミア"), (615,), 37273, .0062, 15.785899, (45.49, 126.17, "equator"), 180.83, None, None, .9, .55, .05, None, "moon",
                 "Темнее угля рядом с белоснежной Эридой. Они всегда смотрят друг на друга одной стороной."),
    "actaea": ("salacia", name("Актея", "Actaea", es="Actea", pt="Acteia", fr="Actée", de="Aktaia", ja="アクタイア"), (393,), 5700, .008, 5.49389, (17.2, 108.9, "ecliptic"), None, None, None, .75, .42, .021, None, "moon",
               "Почти вдвое меньше Салации и ещё темнее: отражает два процента света. Названа в честь морской нимфы."),
    "ilmare": ("varda", name("Ильмарэ", "Ilmarë", ja="イルマレ"), (403,), 4815, .016, 5.750824, (77.4, None, "ecliptic"), None, None, None, .85, .52, .068, None, "moon",
               "Чуть больше половины Варды в поперечнике, поэтому вместе они почти двойной мир."),
    "dimorphos": ("didymos", name("Диморф", "Dimorphos", es="Dimorfo", pt="Dimorfo", zh="孪小星", ja="ディモルフォス"), (.192, .148, .118), 1.152, .0274, 11.3675 / 24, None, 0, None, None, .80, .48, .23, 11.3675, "dart",
                  "Первое небесное тело, орбиту которого изменили люди: 26 сентября 2022 года в него врезался аппарат DART. Осенью 2026 года сюда прилетел европейский аппарат «Гера»."),
    "dactyl": ("ida", name("Дактиль", "Dactyl", es="Dáctilo", zh="艾卫", ja="ダクティル"), (1.6, 1.4, 1.2), 90, 0, 1.17, (8, None, "host"), 0, None, None, .80, .47, .20, None, "dactyl",
               "Первый спутник астероида, который увидели люди: его нашли на снимке «Галилео», сделанном на пролёте мимо Иды в 1993 году."),
}
# How the axis of a body stands: right ascension and declination of the pole it turns round. Without a measurement: the plane of its largest moon.
POLES = {"quaoar": (259.82, 53.45), "chariklo": (151.03, 41.81), "didymos": None, "ida": (168.76, -87.12), "sedna": (270, 66.56), "chiron": (160.2, 27.8), "varuna": (54, -65), "ixion": (270, 66.56), "mani": (270, 66.56)}   # Sedna, Ixion, Mani: nobody knows
BELT = {"didymos": .365, "ida": 15.7}                                       # hosts with a measured body: their radius, km
G = 6.6743e-11


def normal(i, node, frame):
    """The pole of an orbit, ICRF."""
    i, node = math.radians(i), math.radians(node); v = [math.sin(i) * math.sin(node), -math.sin(i) * math.cos(node), math.cos(i)]; f = sky.ECL if frame == "ecliptic" else [[1, 0, 0], [0, 1, 0], [0, 0, 1]]
    v = [sum(v[k] * f[k][j] for k in range(3)) for j in range(3)]; return math.degrees(math.atan2(v[1], v[0])) % 360, math.degrees(math.asin(v[2]))


def plane(k, dice):
    at = MOONS[k][6]
    return (at[0], at[1] if at[1] is not None else round(360 * next(dice)), at[2]) if at else (0, 0, "host")


def pole(host, draw):
    if POLES.get(host): return POLES[host]
    if host == "didymos": lon, lat = math.radians(310), math.radians(-80.7); v = [math.cos(lat) * math.cos(lon), math.cos(lat) * math.sin(lon), math.sin(lat)]; v = [sum(v[k] * sky.ECL[k][j] for k in range(3)) for j in range(3)]; return math.degrees(math.atan2(v[1], v[0])) % 360, math.degrees(math.asin(v[2]))
    first = next(k for k in MOONS if MOONS[k][0] == host); return normal(*plane(first, draw(first)))


def mean(size): d = size if len(size) == 3 else size * 3; return (d[0] * d[1] * d[2]) ** (1 / 3) / 2
def tint(bv, vr, albedo):
    bright = .13 + .30 * albedo; t = [max(1, 10 ** (.4 * (vr - .36))), 1, min(1, 10 ** (-.4 * (bv - .65)))]; full = .2126 * t[0] + .7152 * t[1] + .0722 * t[2]; return [round(bright * x / full, 3) for x in t]


def rows(draw):
    """{host: rows of orbits.json}, in the host's own axes and radii."""
    out = {}
    for k, (host, called, size, a, e, days, _, peri, M, date, *rest) in MOONS.items():
        dice = draw(k); p = pole(host, draw); i, node, frame = plane(k, dice); sky.POLE[host] = p
        frame = {"ecliptic": sky.ECL, "equator": [[1, 0, 0], [0, 1, 0], [0, 0, 1]], "host": sky.basis(p)}[frame]; R = BELT.get(host) or mean(WORLDS[host][2]); n = 360 / days
        if peri is None: peri = 360 * next(dice)
        M = 360 * next(dice) if M is None else M + n * (sky.MOONS_JD - date)
        out.setdefault(host, []).append([k, called["en"], round(a / R, 5), e, round(M % 360, 4), round(n, 8), *sky.ellipse(host, frame, i, node, peri), round(mean(size), 4), "regular"])
    return out


def bodies(draw, names, langs):
    out = []; link = lambda page: [f"https://en.wikipedia.org/wiki/{page}"]
    page = dict(orcus="Orcus_(dwarf_planet)", eris="Eris_(dwarf_planet)", sedna="Sedna_(dwarf_planet)", chariklo="10199_Chariklo", gonggong="Gonggong_(dwarf_planet)", haumea="Haumea", quaoar="Quaoar", makemake="Makemake", vanth="Vanth_(moon)", hiiaka="Hi%CA%BBiaka_(moon)", namaka="Namaka_(moon)", weywot="Weywot", mk2="Makemake", xiangliu="Xiangliu_(moon)", dysnomia="Dysnomia_(moon)", dimorphos="Dimorphos", dactyl="243_Ida", chiron="2060_Chiron", salacia="120347_Salacia", actaea="Actaea_(moon)", varuna="20000_Varuna", varda="174567_Varda", ilmare="174567_Varda", ixion="28978_Ixion", mani="307261_M%C3%A1ni")
    for k, (_, order, size, mass, day, year, far, bv, vr, albedo, warm, craters, said, text) in WORLDS.items():
        R = mean(size); most = max(size); d = size if len(size) == 3 else size * 3; g = G * mass / (R * 1000) ** 2 if mass else 4 / 3 * math.pi * G * 1900 * R * 1000
        facts = {"radiusKm": round(R, 1), **({"massKg": mass, "densityKgM3": round(mass / (4 / 3 * math.pi * (R * 1e3) ** 3)), "escapeKmS": round(math.sqrt(2 * G * mass / (R * 1e3)) / 1000, 2)} if mass else {}), "gravityMs2": float(f"{g:.3g}"), "dayHours": day, "yearDays": year, "distanceKm": far * 10 ** 6, "temperatureC": warm, "moons": sum(m[0] == k for m in MOONS.values())}
        out.append({"id": k, "name": {"en": k.capitalize(), **{l: names[l][k] for l in langs if k in names.get(l, {})}}, "kind": KIND.get(k, "dwarf"), "parent": "sun", "order": order, "blurb": text, "facts": facts, "highlights": [{"title": RINGS[k][3], "text": RINGS[k][4], "ring": True}] if k in RINGS else [], "source": {"color": "measured", "relief": "drawn", "links": link(page[k])}, "caption": SEEN[said] + ("" if mass else " Масса не измерена, тяжесть прикинута."),
            "view": {"type": "rock", "axes": [round(x / most, 3) for x in d], "map": False, "color": tint(bv, vr, albedo), "from": [15, 40], "start": .03, "craters": craters, "spots": .06 if albedo > .5 else .14, "smooth": 1, "grit": .3, "spinHours": day, "pole": [round(x, 2) for x in pole(k, draw)], **({"rings": [round(x / round(R, 1), 6) for x in RINGS[k][:2]], "ringAt": RINGS[k][2]} if k in RINGS else {})}, "small": True, "ready": True})
    warm = {"didymos": [-93, -73, -53], "ida": [-123, -93, -73]}
    for k, (host, called, size, a, e, days, _, _, _, _, bv, vr, albedo, day, said, text) in MOONS.items():
        R = mean(size); dice = draw(k + " shape"); u, w = next(dice), next(dice); rounded = R > 200
        shape = [x / max(size) for x in size] if len(size) == 3 else [1, .985, .97] if rounded else [1, .78 + .18 * u, (.78 + .18 * u) * (.86 + .12 * w)]; density = {"dimorphos": 1440, "dactyl": 2600, "dysnomia": 700}.get(k, 1000)
        view = {"type": "rock", "axes": [round(x, 3) for x in shape], "map": False, "color": tint(bv, vr, albedo), "from": [10, 45], "start": .05 if rounded else .2, "craters": .2 if k == "dimorphos" else .8, "spots": .12, "grit": .9 if R < 3 else .5}
        if rounded: view["smooth"] = 1
        elif k == "hiiaka": view["smooth"] = .6
        if day: view["spinHours"] = day; view["pole"] = [round(x, 2) for x in pole(host, draw)]
        facts = {"radiusKm": round(R, 4), "gravityMs2": float(f"{4 / 3 * math.pi * G * density * R * 1000:.3g}"), "yearDays": round(days, 4), "distanceKm": round(a, 1) if a < 100 else round(a), "temperatureC": warm.get(host, FAR), "dayHours": round(day or days * 24, 3)}
        if k == "namaka": del facts["dayHours"]                             # it tumbles, nobody knows how fast
        if said == "faint": facts["radiusGuess"] = True
        out.append({"id": k, "name": called, "kind": "moon", "parent": host, "order": 200, "blurb": text, "facts": facts, "highlights": [], "source": {"color": "drawn", "relief": "drawn", "links": link(page[k])}, "caption": SEEN[said], "view": view, "small": True, "ready": True})
    return out
