"""What the published site shows and the desktop application does not: the battle station of the film (the owner, Dec 24 2026) and the warship beside it.

    remove(DATA)      in the unpacked site: its numbers, pictures, buttons and words in every language; then every text is searched for its names,
                      and one that is left stops the build
A new thing that stays on the site: its id into AWAY, its names into NAMES.
"""
import json
import re

AWAY = ("film-death-star", "film-star-destroyer")
NAMES = re.compile(r"death.?star|звезд\w+.{0,2}смерти|todesstern|estrella de la muerte|estrela da morte|étoile (?:de la )?mort\b|デス.?スター|死星"
                   r"|star.?destroyer|разрушител\w+ .{0,30}импери|зв[её]здн\w+ разрушител|sternenzerstörer|destructor estelar|destroyer estelar|destroyer stellaire|スター.?デストロイヤー|歼星舰", re.I)
LANGUAGES = ("en", "de", "es", "fr", "pt", "ja", "zh")
# Words of the other places of that film which tell of the station: what stands there instead, in Russian and in the order of LANGUAGES.
SAID = {
    "Звезда, у которой повстанцы взорвали «Звезду смерти»": ("Звезда, у которой прячется база повстанцев", "The star where the rebels hide their base", "Der Stern, bei dem die Rebellen ihre Basis verstecken",
        "La estrella donde los rebeldes esconden su base", "L’étoile près de laquelle les rebelles cachent leur base", "A estrela onde os rebeldes escondem a sua base", "反乱軍が基地を隠す星系の恒星", "反抗军在这颗恒星旁藏着基地"),
    "Вокруг неё ходит красный гигант Явин. На его четвёртой луне прячется база повстанцев, и боевая станция империи летит туда, чтобы уничтожить луну одним выстрелом.": ("Вокруг неё ходит красный гигант Явин. На его четвёртой луне прячется база повстанцев.",
        "The red giant planet Yavin goes round it. A rebel base hides on its fourth moon.", "Um ihn kreist der rote Riese Yavin. Auf seinem vierten Mond versteckt sich eine Basis der Rebellen.",
        "A su alrededor gira el gigante rojo Yavin. En su cuarta luna se esconde una base rebelde.", "La géante rouge Yavin tourne autour d’elle. Une base rebelle se cache sur sa quatrième lune.",
        "Em torno dela gira o gigante vermelho Yavin. Na sua quarta lua esconde-se uma base rebelde.", "そのまわりを赤い巨大惑星ヤヴィンが回っている。第4の月に反乱軍の基地が隠れている。", "红色巨行星雅文环绕着它。反抗军的基地就藏在它的第四颗卫星上。"),
    "Газовая планета, вокруг которой ходит «Звезда смерти»": ("Газовая планета, у которой есть луна в джунглях", "A gas planet with a moon of jungles", "Ein Gasplanet mit einem Dschungelmond",
        "Un planeta gaseoso con una luna de selvas", "Une planète gazeuse avec une lune couverte de jungle", "Um planeta gasoso com uma lua de selvas", "ジャングルの月をもつガス惑星", "拥有一颗丛林卫星的气态行星"),
    "Огромная красная планета без твёрдой поверхности. Боевая станция обходит её, чтобы увидеть четвёртую луну и выстрелить.": ("Огромная красная планета без твёрдой поверхности. База повстанцев стоит на её четвёртой луне.",
        "A huge red planet without solid ground. The rebel base stands on its fourth moon.", "Ein riesiger roter Planet ohne festen Boden. Die Basis der Rebellen liegt auf seinem vierten Mond.",
        "Un enorme planeta rojo sin suelo sólido. La base rebelde está en su cuarta luna.", "Une immense planète rouge sans sol ferme. La base rebelle se trouve sur sa quatrième lune.",
        "Um enorme planeta vermelho sem solo firme. A base rebelde fica na sua quarta lua.", "固い地面のない巨大な赤い惑星。反乱軍の基地は第4の月にある。", "一颗没有固体表面的巨大红色行星。反抗军的基地位于它的第四颗卫星上。"),
}


def edit(f, change):
    text = f.read_text(encoding="utf-8")
    new = change(text)
    if new != text:
        f.unlink()                                  # it may be a link to the checkout
        f.write_text(new, encoding="utf-8")


def remove(out):
    films = out / "films"
    page = (films / "films.js").read_text(encoding="utf-8")
    gone = ""
    for id_ in AWAY:
        found = re.findall(rf"\n  '{id_}': \{{.*?(?=\n  '[a-z0-9-]+': \{{|\n\}};)", page, flags=re.S)
        if len(found) != 1:
            raise SystemExit(f"films.js: the words of {id_} stand there {len(found)} times: look at without.py")
        gone += found[0]
        page = page.replace(found[0], "")
        for f in (films / "pictures").glob(id_ + "*"):
            f.unlink()
    page = re.sub(r"\n/// A place whose id stands here.*?\nconst AWAY = \[[^\]]*\];", "\nconst AWAY = [];", page, flags=re.S)
    for old, new in SAID.items():
        if page.count(old) != 1:
            raise SystemExit(f"films.js: `{old[:60]}` stands there {page.count(old)} times: look at without.py")
        page = page.replace(old, new[0])
    edit(films / "films.js", lambda _: page)

    def fewer(text):
        q = json.loads(text)
        for s in q["systems"]:
            s["planets"] = [p for p in s["planets"] if p["id"] not in AWAY]
            for p in s["planets"]:
                if p.get("moons"):
                    p["moons"] = [m for m in p["moons"] if m["id"] not in AWAY]
        return json.dumps(q, ensure_ascii=False, separators=(",", ":"))
    edit(films / "systems.json", fewer)

    # A word goes when only the part cut away used it.
    pages = "".join(f.read_text(encoding="utf-8") for f in out.rglob("*.js") if "lang" not in f.parts and "far" not in f.parts and f.name != "films.js") + page
    lost = {w for w in re.findall(r"'((?:[^'\\]|\\.)*)'", gone) if re.search("[а-яё]", w, re.I) and w not in pages}
    for i, code in enumerate(LANGUAGES, 1):
        def words(text):
            for old, new in SAID.items():
                text = re.sub(re.escape(json.dumps(old, ensure_ascii=False)) + r':"(?:[^"\\]|\\.)*"', lambda _: json.dumps(new[0], ensure_ascii=False) + ":" + json.dumps(new[i], ensure_ascii=False), text)
            return "".join(line for line in text.splitlines(True) if not any(line.startswith(json.dumps(w, ensure_ascii=False) + ":") for w in lost))
        edit(out / "atlas" / "lang" / f"{code}.js", words)
    (out / "world" / "destroyer.bin").unlink(missing_ok=True)      # the hull of the warship
    # Notes in the code name it too.
    for name in ("world/world.js", "films/films.js", "films/lift.js", "explore.css", "index.html"):
        edit(out / name, lambda t: re.sub(r"Death Star", "station", t))
    for name in ("CREDITS.txt", "solar/CREDITS.md"):
        edit(out / name, lambda t: re.sub(r"Права на фильм и на образ «Звезды смерти» (.*?отношения не имеют\.) Модель станции .*", r"Права на фильм \1", t))
    left = [f"{f.relative_to(out)}: {m[0]}" for f in out.rglob("*") if f.is_file() and f.suffix in (".js", ".json", ".css", ".html", ".md", ".txt", ".csv", ".svg") and "far" not in f.relative_to(out).parts
            for m in [NAMES.search(f.read_text(encoding="utf-8", errors="ignore"))] if m]
    left += [str(f.relative_to(out)) for f in out.rglob("*") if any(i in f.name for i in AWAY)]
    left += [f"{f.relative_to(out)}: {m[0].decode()}" for f in out.rglob("*.wasm") for m in [re.search(rb"[Dd]eath.?[Ss]tar", f.read_bytes())] if m]      # its rooms: a scene built with it
    if left:
        raise SystemExit("what stays on the site alone is still in the application:\n  " + "\n  ".join(left[:20]))
