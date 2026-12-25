#!/usr/bin/env python3
"""The small moons of the giants and of Pluto as bodies of the scene: examples/solar/moons.json, and their pictures.

    python3 tools/solar/moons.py                       # moons.json from the tables below and orbits.json
    python3 tools/solar/moons.py --thumbs BUILD        # and examples/solar/moons/<id>.webp; BUILD: a folder for the drawing program (g++, Pillow)

Every moon of orbits.json that has no entry in bodies.json gets one here, in the same form. Nobody has seen these moons from near:
measured are the size, for some the length against the width, the turn and the colour. The shape and the ground are worked out
(examples/planet/Moonlet.h, Rock.h) and the caption of each says so. Sizes without a measurement follow from the brightness H
with an albedo of 0.06 for the captured moons; `facts.radiusGuess` marks them, `facts.dayHours` is there only when it was measured.

Sources: Grav et al. 2015, ApJ 809, 3 (sizes and albedos, NEOWISE); Denk & Mottola 2019, Icarus 322, 80 (turns and lengths of Saturn's
captured moons); Graykowski & Jewitt 2018, AJ 155, 184 (colours); Hedman et al. 2020, AJ 159, 129 (Saturn's inner moons); Thomas et al.
1998, Icarus 135, 360 (Metis, Adrastea); Karkoschka 2001, Icarus 151, 69 and 2003, Icarus 162, 400 (inner moons of Uranus and Neptune);
Farkas-Takacs et al. 2017, AJ 154, 119 (captured moons of Uranus); Weaver et al. 2016, Science 351, aae0030 (Kerberos, Styx); H and the rest
as listed by the Minor Planet Center and JPL, by way of Wikipedia's tables of December 2026.
"""
import argparse, json, math, pathlib, re, subprocess, sys, zlib

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import dwarfs
import guests

ROOT = pathlib.Path(__file__).resolve().parents[2]
SOLAR = ROOT / "examples/solar"
UNIT = dict(jupiter=71492, saturn=60268, uranus=25559, neptune=24764, pluto=1188.3)

# id: diameter, km; half axes against each other or None; geometric albedo or None
MEASURED = {
    "metis": (43, (60, 40, 34), .063), "adrastea": (16.4, (20, 16, 14), .05),
    "himalia": (170, (205.6, 141.3, 135), .057), "elara": (79.9, None, .046), "pasiphae": (57.8, None, .044), "sinope": (35, None, .042), "lysithea": (42.2, None, .036),
    "carme": (46.7, None, .035), "ananke": (29.1, None, .038), "leda": (21.5, None, .034), "callirrhoe": (9.6, None, .052), "kalyke": (6.9, None, .029), "praxidike": (7, None, .029),
    "aegaeon": (.66, (.70, .25, .20), .15), "methone": (2.9, (1.94, 1.29, 1.21), .5), "pallene": (4.46, (2.88, 2.08, 1.84), .5), "anthe": (1.8, (1, .7, .665), .5), "polydeuces": (3.06, (1.75, 1.55, 1.31), .6),
    "albiorix": (28.6, (1.34, 1, .92), .062), "siarnaq": (39.3, (1.17, 1, .9), .05),
    "cordelia": (39.6, (50, 36, 36), .07), "ophelia": (43.3, (54, 38, 38), .07), "bianca": (50.9, (64, 46, 46), .065), "cressida": (79, (92, 74, 74), .07), "desdemona": (64.3, (90, 54, 54), .08),
    "juliet": (94.4, (150, 74, 74), .075), "portia": (134.9, (156, 126, 126), .07), "rosalind": (72, None, .072), "cupid": (17.8, None, .07), "belinda": (80.2, (128, 64, 64), .08), "perdita": (26.6, None, .07), "puck": (162, (1, .98, .96), .11),
    "caliban": (42, None, .22), "sycorax": (157, (1.12, 1, .93), .065), 
    "naiad": (66, (96, 60, 52), .072), "thalassa": (82, (108, 100, 52), .091), "despina": (150, (180, 148, 128), .09), "galatea": (176, (204, 184, 144), .079), "hippocamp": (34.8, None, .09), "nereid": (340, (1.08, 1, .92), .24),
    "kerberos": (12, None, .56), "styx": (10.4, (16, 9, 8), .65),
}
# Length against width at least, from the light curves of Cassini: Denk & Mottola 2019; the third axis is drawn.
LONG = dict(kiviuq=2.32, ijiraq=1.08, paaliaq=1.05, tarqeq=1.32, bebhionn=1.41, erriapus=1.51, tarvos=1.08, bestla=1.47, skathi=1.27, skoll=1.14, hyrrokkin=1.27, greip=1.18, suttungr=1.18, thrymr=1.21, mundilfari=1.43, hati=1.42, bergelmir=1.13, loge=1.04, ymir=1.37, fornjot=1.11)
HOURS = dict(himalia=7.7819, kiviuq=21.97, ijiraq=13.03, paaliaq=18.79, tarqeq=76.13, siarnaq=10.18785, albiorix=13.33, bebhionn=16.33, erriapus=28.15, tarvos=10.691, narvi=10.21, bestla=14.6238, skathi=11.10, hyrrokkin=12.76, suttungr=7.67,
             thrymr=38.79, mundilfari=6.74, hati=5.45, bergelmir=8.13, kari=7.70, ymir=11.9222, kerberos=5.31 * 24, styx=3.24 * 24)
# B-V, V-R; the Sun has .65, .36. A single B-R is shared out as in most of them.
COLOUR = dict(himalia=(.62, .40), sinope=(.77, .48), lysithea=(.72, .41), carme=(.76, .48), leda=(.66, .43), themisto=(.80, .48), megaclite=(.82, .44), taygete=(.84, .47), chaldene=(.82, .50), harpalyke=(.70, .42), kalyke=(.69, .46), iocaste=(.86, .38), erinome=(.72, .42),
              isonoe=(.78, .53), praxidike=(.71, .32), autonoe=(.72, .51), thyone=(.71, .45), hermippe=(.73, .49), callirrhoe=(.81, .23), eukelade=(.79, .50), cyllene=(.73, .46), tarvos=(.71, .42), albiorix=(.80, .50), erriapus=(.78, .41), bebhionn=(.61, .51),
              caliban=(.81, .47), sycorax=(.81, .54), prospero=(.81, .51), setebos=(.78, .49), stephano=(.97, .66), halimede=(.89, .56), nereid=(.67, .38), metis=(1.0, .62), adrastea=(1.0, .60),
              **{k: (v * .62, v * .38) for k, v in dict(ijiraq=1.40, narvi=1.29, aegir=1.30, bergelmir=1.10, bestla=1.32, fornjot=1.40, hyrrokkin=1.23, tarqeq=1.37).items()})
# Absolute brightness of those whose size nobody measured.
H = {}
for row in """callirrhoe 14.0;themisto 13.3;megaclite 15.1;taygete 15.6;chaldene 16.0;harpalyke 15.9;iocaste 15.4;erinome 16.0;isonoe 15.9;autonoe 15.5;thyone 15.8;hermippe 15.5;aitne 16.0;eurydome 16.2;euanthe 16.4;euporie 16.3;orthosie 16.6;sponde 16.7;
kale 16.1;pasithee 16.8;hegemone 15.6;mneme 16.3;aoede 15.5;thelxinoe 16.3;arche 16.2;kallichore 16.2;helike 15.9;carpo 16.2;eukelade 15.9;cyllene 16.3;kore 16.6;herse 16.5;dia 16.2;eirene 15.8;philophrosyne 16.6;eupheme 16.5;valetudo 17.0;pandia 16.3;ersa 16.0;
kiviuq 12.7;ijiraq 13.2;paaliaq 11.7;bebhionn 15.0;erriapus 13.7;tarvos 13.1;tarqeq 14.8;skoll 15.4;hyrrokkin 14.3;greip 15.3;mundilfari 14.5;gridr 15.8;bergelmir 15.2;jarnsaxa 15.6;narvi 14.5;suttungr 14.5;hati 15.4;eggther 15.4;farbauti 15.8;thrymr 14.3;
bestla 14.6;angrboda 16.1;aegir 15.5;beli 16.1;gerd 15.9;gunnlod 15.7;skathi 14.3;skrymir 15.5;alvaldi 15.6;kari 14.5;geirrod 15.9;fenrir 15.8;surtur 15.7;loge 15.4;ymir 12.2;thiazzi 15.9;fornjot 14.7;
francisco 12.9;stephano 11.6;trinculo 12.7;margaret 12.7;prospero 10.6;setebos 10.6;ferdinand 12.4;s-2023-u-1 13.7;s-2025-u-1 13.6;mab 11.1;halimede 9.9;sao 11.0;s-2002-n-5 11.2;laomedeia 10.8;psamathe 10.8;neso 10.7;s-2021-n-1 12.1""".replace("\n", "").split(";"):
    k, v = row.split(); H[k] = float(v)
SHEETS = {
    "2003 J": "2 16.7,4 16.7,9 16.9,10 16.9,12 17.1,16 16.3,18 16.4,19 16.6,23 16.7,24 16.6", "2010 J": "1 16.5,2 17.4,3 17.2,4 17.2,5 17.9,6 16.5", "2011 J": "1 16.8,2 16.9,3 16.3,4 16.9,5 17.2,6 16.9", "2016 J": "1 17.0,3 16.7,4 17.3",
    "2017 J": "1 16.8,2 16.8,3 16.7,5 16.6,6 16.4,7 16.6,8 17.1,9 16.1,10 17.0,11 17.1,12 17.3,13 17.0,14 17.0,15 17.1,16 17.2,17 17.2,18 16.8", "2018 J": "2 16.5,3 17.3,4 16.7,5 17.1", "2021 J": "1 17.3,2 17.3,3 17.2,4 17.4,5 16.8,6 17.3,7 17.3,8 16.9", "2022 J": "1 17.0,2 17.5,3 17.3", "2024 J": "1 16.9",
    "2004 S": "7 15.5,12 15.9,13 16.3,17 16.0,21 16.2,24 16.0,26 15.7,28 15.8,29 15.7,31 15.6,34 16.1,36 16.2,37 15.9,39 16.1,40 16.3,41 16.3,42 16.1,43 16.3,44 15.8,45 16.0,46 16.4,47 16.3,48 16.0,49 16.0,50 16.4,51 16.1,52 16.5,53 16.2,54 16.1,55 16.5,56 15.8,57 16.2,58 15.8,59 16.4,60 16.5,61 16.3",
    "2005 S": "4 15.7,5 16.4,6 16.3,7 16.4", "2006 S": "1 15.7,3 15.7,9 16.5,10 16.4,11 16.5,12 16.2,13 16.1,14 16.5,15 16.2,16 16.5,17 16.0,18 16.1,19 16.1,20 15.8,21 16.7,22 16.7,23 16.4,24 16.8,25 16.4,26 16.5,27 16.3,28 16.3,29 16.4", "2007 S": "2 15.6,3 15.7,5 16.2,6 16.4,7 16.2,8 16.0,9 16.1,10 16.1,11 16.3",
    "2019 S": "1 15.3,2 16.5,3 16.2,4 16.5,5 16.7,6 15.7,7 16.3,8 16.3,9 16.3,10 16.7,11 16.3,12 16.3,13 16.7,14 16.3,15 16.6,16 16.7,17 15.9,18 16.6,19 16.5,20 16.7,21 16.2,22 16.7,23 16.7,24 16.1,25 16.4,26 16.5,27 16.7,28 16.3,29 16.5,30 16.8,31 16.5,32 15.7,33 16.3,34 16.8,35 16.7,36 16.8,37 16.7,38 16.7,39 16.7,40 16.6,41 16.9,42 15.9,43 16.5,44 16.4",
    "2020 S": "1 15.9,2 16.9,3 16.4,4 17.0,5 16.6,6 16.6,7 16.8,8 16.4,9 16.0,10 16.9,11 16.9,12 16.8,13 16.5,14 16.7,15 16.7,16 16.5,17 16.3,18 16.6,19 16.8,20 16.6,21 16.7,22 16.6,23 16.6,24 16.8,25 17.0,26 16.6,27 16.4,28 16.7,29 16.8,30 16.7,31 16.5,32 16.7,33 16.9,34 16.5,35 16.7,36 16.6,37 16.6,38 16.1,39 16.7,40 16.6,41 16.6,42 16.7,43 16.9,44 16.8,45 16.6,46 16.8,47 16.7,48 16.8,49 16.9",
    "2023 S": "1 16.6,2 16.7,3 16.5,4 16.4,5 16.7,6 16.4,7 15.9,8 16.7,9 16.7,10 16.7,11 16.9,12 16.9,13 16.6,14 16.8,15 16.8,16 16.8,17 17.1,18 16.8,19 17.0,20 16.7,21 16.9,22 16.3,23 16.4,24 16.7,25 17.0,26 16.9,27 16.5,28 16.9,29 16.7,30 16.7,31 17.0,32 17.2,33 16.8,34 16.6,35 16.8,36 16.8,37 16.9,38 17.0,39 16.8,40 16.9,41 16.7,42 16.7,43 16.4,44 16.6,45 16.9,46 16.8,47 17.0,48 16.6,49 16.7,50 16.9,51 16.8,52 16.9,53 16.8,54 17.0,55 16.9,56 17.1,57 17.2,58 16.9,59 16.9,60 16.8,61 16.6,62 16.9,63 16.0",
}
for sheet, rows in SHEETS.items():
    for r in rows.split(","): n, v = r.split(); H[f"s-{sheet.lower().replace(' ', '-')}-{n}"] = float(v)

GROUP = {       # how a family came to be; Russian is the key of the page's dictionaries
    "himalia": "Осколок группы Гималии. Когда-то Юпитер поймал один крупный астероид, а столкновение разбило его на части.",
    "carme": "Осколок группы Карме. Все её спутники одного красноватого цвета и летят навстречу вращению Юпитера.",
    "ananke": "Осколок группы Ананке. Она летит навстречу вращению Юпитера и, вероятно, осталась от одного разбитого астероида.",
    "pasiphae": "Спутник группы Пасифе, самой дальней у Юпитера. Летит навстречу его вращению по сильно вытянутой орбите.",
    "norse": "Спутник скандинавской группы Сатурна. Летит навстречу вращению планеты: он пойман, а не родился рядом с ней.",
    "inuit": "Спутник инуитской группы Сатурна. Её тела красноватые и летят по похожим орбитам, наклонённым примерно на 46°.",
    "gallic": "Спутник галльской группы Сатурна. Орбиты у неё похожи, поэтому тела считают осколками одного предка.",
    "carpo": "Одиночка на сильно наклонённой орбите Юпитера: притяжение Солнца раскачивает её, но не отрывает от планеты.",
    "inner:uranus": "Тёмный спутник у самых колец Урана. Соседи так близко, что через миллионы лет некоторые из них столкнутся.",
    "inner:neptune": "Спутник у самых колец Нептуна. Вероятно, собран из обломков первых спутников, которые погубил захват Тритона.",
    "prograde": "Пойманный спутник на далёкой вытянутой орбите. Один оборот вокруг планеты занимает годы.",
    "retrograde": "Пойманный спутник: летит навстречу вращению планеты, далеко от неё. Один оборот занимает годы.",
}
WORDS = {
    "himalia": "Самый большой из дальних спутников Юпитера, 205 на 141 км. Пойманный астероид: летит в 160 радиусах от планеты и оборачивается вокруг себя за 7 ч 47 мин.",
    "elara": "Второй по величине в группе Гималии, около 80 км. Тёмный, как уголь: отражает меньше пяти процентов света.",
    "metis": "Ближайший к Юпитеру спутник. Обгоняет вращение планеты: облетает её за 7 часов. Пыль с него питает главное кольцо.",
    "adrastea": "Крошечный спутник у края главного кольца Юпитера. Удары метеоритов выбивают из него пыль, из которой состоит кольцо.",
    "themisto": "Летит одна между большими и дальними спутниками Юпитера. Её открыли в 1975 году, потеряли и нашли снова в 2000-м.",
    "valetudo": "Летит против потока: её орбита пересекает орбиты встречных спутников Юпитера, и однажды она с кем-нибудь столкнётся.",
    "methone": "Гладкое яйцо длиной около 4 км без единого кратера на снимках «Кассини». Вероятно, это рыхлая ледяная пыль.",
    "pallene": "Гладкий ледяной спутник длиной меньше 6 км. Пыль с него образует тонкое кольцо вдоль всей орбиты.",
    "anthe": "Меньше двух километров в поперечнике. Летит внутри дуги из пыли, которую сама и создаёт.",
    "aegaeon": "Вытянутый камень длиной 1,4 км внутри дуги кольца G. Самый тёмный из внутренних спутников Сатурна.",
    "polydeuces": "Делит орбиту с Дионой: летит в 60° позади неё, в точке, где притяжение Сатурна и Дионы уравновешено.",
    "s-2009-s-1": "Комок льда в кольце B, поперечником около 300 метров. Его выдала тень на кольцах в 2009 году.",
    "s-2009-s-2": "Второй известный комок льда в кольце B. «Кассини» снял его в 2009 году, а спутником его признали только в июне 2026-го.",
    "ymir": "Крупнейший после Фебы из встречных спутников Сатурна, около 19 км. По кривой блеска видно, что форма его угловатая.",
    "kiviuq": "Самый вытянутый из известных спутников: длина больше ширины по меньшей мере в 2,3 раза. Возможно, это два тела, которые касаются друг друга.",
    "puck": "Крупнейший из внутренних спутников Урана, 162 км. «Вояджер-2» снял его издали: тёмный, почти круглый, с большими кратерами.",
    "sycorax": "Самый большой пойманный спутник Урана, около 157 км, и заметно краснее самой планеты.",
    "mab": "Летит внутри внешнего кольца Урана и сама снабжает его пылью. Размер её точно не известен.",
    "nereid": "340 км в поперечнике и самая вытянутая орбита среди крупных спутников: от 1,4 до 9,7 млн км от Нептуна.",
    "hippocamp": "Возможно, осколок Протея: миллиарды лет назад в него ударила комета. Найден на снимках «Хаббла» в 2013 году.",
    "naiad": "Ближайший к Нептуну спутник. Проходит мимо Талассы то сверху, то снизу, и потому они не сталкиваются.",
    "neso": "Один из самых далёких спутников в системе: уходит от Нептуна на 70 млн км и возвращается через 27 лет.",
    "kerberos": "Два тела, которые мягко столкнулись и слиплись: 19 км в длину. «Новые горизонты» сняли его в 2015 году.",
    "styx": "Самый маленький спутник Плутона, 16 на 9 на 8 км. Вращается быстро и лежит почти на боку.",
}
SEEN = {        # who was seen as more than a point
    "far": "Размер, цвет и орбита измерены. Таких снимков, где видна поверхность, нет: форма, кратеры и грунт рассчитаны.",
    "long": "Размер и вытянутость измерены. Поверхность вблизи никто не снимал: форма в деталях, кратеры и грунт рассчитаны.",
    "point": "Измерены орбита и блеск. Размер оценён по блеску, форма, цвет, кратеры и грунт рассчитаны: вблизи этот спутник никто не снимал.",
    "pale": "Размер и орбита измерены. Таких снимков, где видна поверхность, нет: форма, цвет, кратеры и грунт рассчитаны.",
    "hue": "Измерены орбита, блеск и цвет. Размер оценён по блеску, форма, кратеры и грунт рассчитаны: вблизи этот спутник никто не снимал.",
    "turning": "Измерены орбита и блеск, вытянутость найдена по его колебаниям. Размер оценён по блеску, форма в деталях, кратеры и грунт рассчитаны.",
    "shadow": "Измерена орбита, размер оценён по тени на кольце. Место на орбите, форма, цвет и грунт рассчитаны: вблизи этот спутник никто не снимал.",
    "lump": "Измерена только орбита. Размер не оценён никем и взят как у соседа, форма, цвет и грунт рассчитаны: вблизи этот спутник никто не снимал.",
    "egg": "Размер и форма измерены «Кассини». Грунт вблизи рассчитан.",
}
LANGS = "ru en es pt fr de zh ja".split()


def draw(name):
    """Numbers 0..1 that belong to a name."""
    n = 0
    while True: yield zlib.crc32(f"{name}/{n}".encode()) / 2 ** 32; n += 1


def entry(host, row, names, cold):
    k, title, a, e, _, n, *_rest = row; km, family = row[12], row[13]; dice = draw(k)
    size, axes, albedo = MEASURED.get(k, (None, None, None)); known = size is not None
    if size is None:
        size = .3 if k in ("s-2009-s-1", "s-2009-s-2") else round(1329 / math.sqrt(.06) * 10 ** (-H[k] / 5), 1) if k in H else None
        if k == "mab": size = 12         # as bright as ice or twice as wide: nobody knows
        if k in ("prospero", "setebos", "stephano", "francisco", "trinculo", "margaret", "ferdinand"): size = dict(prospero=50, setebos=47, stephano=32, francisco=22, trinculo=18, margaret=20, ferdinand=21)[k]
        if size is None: raise SystemExit(f"{k}: neither a size nor a brightness; add it to the tables")
    near = family in ("inner", "regular"); long = LONG.get(k); u, w = next(dice), next(dice)
    if axes: shape = [axes[0] / max(axes), axes[1] / max(axes), axes[2] / max(axes)]
    elif long: shape = [1, 1 / long, (.84 + .12 * w) / long]
    else: shape = [1, .74 + .22 * u, (.74 + .22 * u) * (.84 + .13 * w)]
    bv, vr = COLOUR.get(k, (.66, .37) if near else (.70 + .10 * next(dice), .41 + .08 * next(dice)))
    if albedo is None: albedo = .06 if not near else .35 if host == "saturn" else .08
    bright = .13 + .30 * min(1, albedo); tint = [max(1, 10 ** (.4 * (vr - .36))), 1, 10 ** (-.4 * (bv - .65))]; full = .2126 * tint[0] + .7152 * tint[1] + .0722 * tint[2]
    icy = host == "saturn" and near; egg = k in ("methone", "pallene", "anthe", "aegaeon"); R = size / 2
    view = {"type": "rock", "axes": [round(x, 3) for x in shape], "map": False, "color": [round(bright * t / full, 3) for t in tint], "from": [10, round(20 + 60 * next(dice)) * (1 if next(dice) < .5 else -1)],
            "start": .02 if egg else .2, "craters": 0 if egg else round((.95 if R > 20 else .8 if R > 5 else .6) * (.6 if icy else 1), 2), "spots": .03 if egg else .14}
    if egg: view.update(smooth=1, grit=.12)
    elif R < 3: view["grit"] = .7
    if k in ("kerberos", "kiviuq"): view.update(lobe=.66 if k == "kerberos" else .9, axes=[1, .92, .86], **{"from": [10, 75]})
    if not near: view["spinHours"] = HOURS.get(k) or round(6 + 9 * next(dice), 2); view["pole"] = [round(360 * next(dice)), round(math.degrees(math.asin(2 * next(dice) - 1)))]
    density = {"jupiter": 1800, "saturn": 600 if near else 1000, "uranus": 1200, "neptune": 1200, "pluto": 1300}[host]       # an assumption; it only tells the walker how light he is
    if k == "himalia": density = 1630
    facts = {"radiusKm": round(R, 3), "gravityMs2": float(f"{4 / 3 * math.pi * 6.6743e-11 * density * R * 1000:.3g}"), "yearDays": round(360 / n, 4), "distanceKm": round(a * UNIT[host]), "temperatureC": cold}
    if not known: facts["radiusGuess"] = True
    day = 360 / n * 24 if near else HOURS.get(k)
    if k in ("kerberos", "styx"): view["spinHours"] = day = HOURS[k]; view["pole"] = [round(360 * next(dice)), 20]
    if day: facts["dayHours"] = round(day, 3)
    said = SEEN["egg" if egg and k != "anthe" else "long" if axes or known and (long or k == "kerberos") else "turning" if long or k == "kiviuq" else ("far" if k in COLOUR else "pale") if known else "hue" if k in COLOUR else "point"]
    if k == "s-2009-s-1": said = SEEN["shadow"]
    if k == "s-2009-s-2": said = SEEN["lump"]
    if k != "himalia": said += " Тяжесть прикинута по обычной плотности льда и камня."       # Himalia's mass is known from its pull on its neighbours
    text = WORDS.get(k) or GROUP.get(f"{family}:{host}") or GROUP[family]
    return {"id": k, "name": {"en": title, **{l: names[l][k] for l in LANGS if k in names.get(l, {})}}, "kind": "moon", "parent": host, "order": 200, "blurb": text, "facts": facts,
            "highlights": [], "source": {"color": "measured" if k in COLOUR else "drawn", "relief": "drawn", "links": ["https://ssd.jpl.nasa.gov/sats/phys_par/"]}, "caption": said, "view": view, "small": True, "ready": True}


def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--thumbs", type=pathlib.Path); ap.add_argument("--size", type=int, default=176); a = ap.parse_args()
    read = lambda n: json.loads((SOLAR / n).read_text(encoding="utf8")); bodies = read("bodies.json")["bodies"]; have = {b["id"] for b in bodies}; names = read("names.json"); out = []
    # Orbits that orbits.py's sources lack: a clump in Saturn's ring B, the moons of dwarf planets and asteroids. Written once more on every run.
    sky = read("orbits.json"); hosts = sky["hosts"]; own = dwarfs.rows(draw); hosts["saturn"] = [r for r in hosts["saturn"] if r[0] != "s-2009-s-1"]
    hosts["saturn"].insert(next(i for i, r in enumerate(hosts["saturn"]) if r[0] == "s-2009-s-2"), ["s-2009-s-1", "S/2009 S 1", round(116914 / UNIT["saturn"], 5), 0.0, round(360 * next(draw("s-2009-s-1 phase")), 4), round(360 / .47203, 8), 1.0, -0.0, -0.0, 0.0, -0.0, -1.0, None, "inner"])
    hosts["sun"] = [r for r in hosts["sun"] if r[13] != "guest"] + guests.rows()
    hosts.update(own); (SOLAR / "orbits.json").write_text(json.dumps(sky, ensure_ascii=False, separators=(",", ":")).replace("],[", "],\n["), encoding="utf8")
    for host, rows in hosts.items():
        if host == "sun" or host in own: continue
        cold = [b["facts"]["temperatureC"] for b in bodies if b["parent"] == host and b["kind"] == "moon" and "temperatureC" in b["facts"]]
        out += [entry(host, r, names, sorted(cold)[len(cold) // 2]) for r in rows if r[13] != "craft" and r[0] not in have]
    out += dwarfs.bodies(draw, names, LANGS) + guests.bodies(draw, dwarfs.tint)
    for b in out: b["name"].setdefault("ru", b["name"]["en"])
    (SOLAR / "moons.json").write_text('{"bodies":[\n' + ",\n".join(json.dumps(b, ensure_ascii=False, separators=(",", ":")) for b in out) + "\n]}\n", encoding="utf8")
    print(len(out), "moons,", sum("radiusGuess" in b["facts"] for b in out), "sizes from brightness")
    if a.thumbs:
        from PIL import Image
        a.thumbs.mkdir(parents=True, exist_ok=True); raw = a.thumbs / "raw"; raw.mkdir(exist_ok=True); program = a.thumbs / "moon_thumbs"
        subprocess.run(["g++", "-std=c++20", "-O3", str(ROOT / "tools/solar/moon_thumbs.cpp"), str(ROOT / "examples/planet/Open.cpp"), "-lpthread", "-o", str(program)], check=True)
        subprocess.run([str(program), str(SOLAR / "moons.json"), str(raw), str(a.size)], check=True); (SOLAR / "moons").mkdir(exist_ok=True)
        for b in out: Image.frombytes("RGBA", (a.size, a.size), (raw / f"{b['id']}.rgba").read_bytes()).save(SOLAR / f"moons/{b['id']}.webp", quality=82, method=6)


if __name__ == "__main__": main()
