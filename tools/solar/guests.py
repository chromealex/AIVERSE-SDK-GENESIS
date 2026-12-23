"""Guests from other stars: 'Oumuamua, Borisov and 3I/ATLAS, for moons.py, which writes them into moons.json and orbits.json.

Orbits are JPL's (Small-Body Database, the rows of examples/solar/small/comets.json): hyperbolas, so `a` here is the way from the pericentre to the centre
divided by e-1, positive, and the mean anomaly is not an angle that comes round but grows for ever. Nobody has seen any of the three as more than a dot
inside its own light: sizes come from brightness, shapes from its changes, the ground is worked out, and the captions say so.

Sources, read on 2026-12-23: Mashchenko 2019 (arXiv 1906.03696) and Jewitt & Seligman 2022 (2209.08182) for 'Oumuamua; Jewitt et al. 2020 (1912.05422),
Bodewits et al. 2020 for Borisov; the Hubble pictures of the nucleus of 3I/ATLAS (2601.21569) and Wikipedia's pages for where they came from.
"""
import json, math, pathlib

import orbits as sky

SMALL = pathlib.Path(__file__).resolve().parents[2] / "examples/solar/small/comets.json"
GAUSS = math.degrees(.01720209895)                                          # degrees a day at one astronomical unit
name = lambda en, ru, zh=None, ja=None: {k: v for k, v in dict(en=en, ru=ru, zh=zh, ja=ja).items() if v}

# id: key in comets.json, names, full size km, B-V, V-R, albedo, hours of the light curve, density kg/m3, order, craters, grit, look, words, highlights, caption, links
GUESTS = {
    "oumuamua": dict(key="2017 U1", name=name("1I/ʻOumuamua", "1I/Оумуамуа", "1I/奥陌陌", "1I/オウムアムア"), size=(.115, .111, .019), bv=.75, vr=.52, albedo=.10, hours=8.1, density=2000, craters=.5, grit=.35, smooth=.55,
        text="Первый гость от другой звезды, которого заметили люди. Его увидели в октябре 2017 года, когда он уже улетал, и наблюдали меньше трёх месяцев. Вернуться он не может.",
        highlights=[("Форма неизвестна", "В телескоп была видна только точка. Её блеск менялся в десять с лишним раз, значит, тело очень вытянутое или плоское. По лучшему расчёту это диск примерно 115 на 111 на 19 метров, он здесь и показан. Возможна и форма сигары."),
                    ("Лишнее ускорение", "Он уходил от Солнца чуть быстрее, чем велит тяготение. Так толкает испаряющийся лёд, но ни пыли, ни газа рядом с ним не нашли. Причина до сих пор не доказана."),
                    ("Откуда и куда", "Прилетел со стороны Веги в созвездии Лиры со скоростью 26 км/с, 9 сентября 2017 года прошёл в 38 млн км от Солнца, ближе Меркурия, и уходит к созвездию Пегаса.")],
        caption="Измерены орбита, блеск и цвет. Форма неизвестна: показан плоский диск, один из возможных вариантов. Размер оценён по блеску, рельеф и грунт рассчитаны.",
        links=["https://arxiv.org/abs/1906.03696", "https://arxiv.org/abs/2209.08182", "https://ssd.jpl.nasa.gov/tools/sbdb_lookup.html#/?sstr=2017%20U1"]),
    "borisov": dict(key="2019 Q4", name=name("2I/Borisov", "2I/Борисов", "2I/鲍里索夫", "2I/ボリソフ"), size=(1.0, .8, .74), bv=.80, vr=.47, albedo=.04, hours=None, coma=dict(dust=.7, gas=.5, tailKm=1500000), density=500, craters=.12, grit=.9, smooth=.25,
        text="Первая настоящая комета от другой звезды. Её нашёл 30 августа 2019 года любитель астрономии Геннадий Борисов в телескоп, который сделал сам.",
        highlights=[("Очень холодная родина", "В её газе в несколько раз больше угарного газа, чем у обычных комет. Такой лёд сохраняется только там, где почти всегда холоднее −250 °C."),
                    ("Ядра никто не видел", "Его закрывала пыль. По снимкам «Хаббла» поперечник ядра от 400 метров до 1 километра. Форма здесь нарисована."),
                    ("Откуда и куда", "Прилетела со стороны Кассиопеи со скоростью 32 км/с, 8 декабря 2019 года прошла в 300 млн км от Солнца, за орбитой Марса, и уходит к созвездию Телескопа."),
                    ("Хвост у Солнца", "Так комета выглядела в декабре 2019 года. Лёд на солнце превращается в газ и уносит пыль. Длина хвоста взята со снимков, яркость нарисована: глаз увидел бы его слабее.", 2458830.5, 3e9)],
        caption="Измерены орбита, цвет пыли и состав газа. Размер оценён по снимкам «Хаббла», форма, рельеф и грунт рассчитаны: ядро никто не видел.",
        links=["https://arxiv.org/abs/1912.05422", "https://arxiv.org/abs/2006.01242", "https://ssd.jpl.nasa.gov/tools/sbdb_lookup.html#/?sstr=2019%20Q4"]),
    "atlas-3i": dict(key="2025 N1", name=name("3I/ATLAS", "3I/ATLAS"), size=(3.8, 2.3, 2.0), bv=.80, vr=.50, albedo=.04, hours=16.2, coma=dict(dust=1, gas=1, tailKm=12000000), density=500, craters=.2, grit=.9, smooth=.25,
        text="Третий гость от другой звезды и самый быстрый: до встречи с Солнцем он летел со скоростью 58 км/с. Его нашли 1 июля 2025 года телескопом в Чили. Возможно, он старше Солнца.",
        highlights=[("Комета из сухого льда", "Телескоп «Джеймс Уэбб» увидел в его газе намного больше углекислого газа, чем воды. Среди наших комет такие почти не встречаются."),
                    ("Почти три километра", "По снимкам «Хаббла» поперечник ядра около 2,6 км, если оно такое же тёмное, как у других комет. По блеску видно, что одна сторона примерно вдвое длиннее другой. Форма в деталях нарисована."),
                    ("Откуда и куда", "Прилетел со стороны Стрельца. 3 октября 2025 года прошёл в 29 млн км от Марса, 29 октября в 203 млн км от Солнца, 16 марта 2026 года в 54 млн км от Юпитера и уходит к созвездию Близнецов."),
                    ("Хвосты у Солнца", "Так комета выглядела в начале ноября 2025 года. Желтоватый хвост из пыли, голубой из газа, который сдувает солнечный ветер. Длина взята со снимков, яркость нарисована: глаз увидел бы их слабее.", 2460985.5, 2.2e10)],
        caption="Измерены орбита, состав газа и блеск. Размер ядра оценён по снимкам «Хаббла», форма, рельеф и грунт рассчитаны: вблизи его никто не снимал.",
        links=["https://arxiv.org/abs/2601.21569", "https://ssd.jpl.nasa.gov/tools/sbdb_lookup.html#/?sstr=2025%20N1"]),
}


def elements():
    table = json.loads(SMALL.read_text(encoding="utf8")); rows = next(v for v in (table if isinstance(table, dict) else {"": table}).values() if isinstance(v, list) and v and isinstance(v[0], list))
    return {k: next(r for r in rows if r[0] == g["key"]) for k, g in GUESTS.items()}


def rows():
    """Rows of orbits.json: the anomaly at its date, degrees, is not taken by the circle."""
    out = []
    for k, (_, _, q, e, i, node, peri, tp, *_) in elements().items():
        a = q / (e - 1); n = GAUSS / a ** 1.5
        out.append([k, GUESTS[k]["name"]["en"], round(a * sky.AU / sky.KM["sun"], 5), e, round(n * (sky.MOONS_JD - tp), 5), round(n, 10), *sky.ellipse("sun", sky.ECL, i, node, peri), None, "guest"])
    return out


def bodies(draw, tint):
    out = []
    for order, (k, (_, _, q, e, *_)) in enumerate(elements().items()):
        g = GUESTS[k]; size = g["size"]; R = (size[0] * size[1] * size[2]) ** (1 / 3) / 2; dice = draw(k)
        view = {"type": "rock", "axes": [round(x / max(size), 3) for x in size], "map": False, "color": tint(g["bv"], g["vr"], g["albedo"]), "from": [32, 40], "start": .2, "craters": g["craters"], "spots": .12, "grit": g["grit"], "smooth": g["smooth"],
                "spinHours": g["hours"] or 12, "pole": [round(360 * next(dice)), round(math.degrees(math.asin(2 * next(dice) - 1)))]}
        if "coma" in g: view["coma"] = g["coma"]                            # examples/world/Glow.h: strengths are drawn, the tail is about as long as on pictures
        facts = {"radiusKm": round(R, 4), "radiusGuess": True, "gravityMs2": float(f"{4 / 3 * math.pi * 6.6743e-11 * g['density'] * R * 1000:.3g}"), **({"dayHours": g["hours"]} if g["hours"] else {}), "perihelionKm": round(q * sky.AU)}
        out.append({"id": k, "name": g["name"], "kind": "comet", "guest": True, "parent": "sun", "order": 90 + order, "blurb": g["text"], "facts": facts, "highlights": [{"title": h[0], "text": h[1], **({"jd": h[2], "aside": True, "go": {"distance": h[3]}} if len(h) > 2 else {})} for h in g["highlights"]],
                    "source": {"color": "measured", "relief": "drawn", "links": g["links"]}, "caption": g["caption"], "view": view, "small": True, "ready": True})
    return out
