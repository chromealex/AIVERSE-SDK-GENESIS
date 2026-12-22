#!/usr/bin/env python3
"""Names of the bodies in the site's languages: tools/solar/names.txt, read by orbits.py.

    python3 tools/solar/names.py            asks Wikidata again for the items named in names.txt and writes the file anew

A line is: key, Wikidata item, then language=name for each name that differs from the English one, tabs between. The labels
of Wikidata are in the public domain (CC0). `clean` drops what is not a name: numbers, provisional designations, a label
left in another script.
"""
import json, pathlib, re, urllib.parse, urllib.request

FILE = pathlib.Path(__file__).with_name("names.txt")
ASK = {"ru": ["ru"], "es": ["es"], "pt": ["pt-br", "pt"], "fr": ["fr"], "de": ["de"], "zh": ["zh", "zh-cn", "zh-hans"], "ja": ["ja"]}   # in order of preference
SCRIPT = {"ru": r"[а-яё]", "zh": r"^[\u4e00-\u9fff·]+$", "ja": r"[\u3040-\u30ff\u4e00-\u9fff]"}
SIMPLE = str.maketrans("衛靈馬頭魚爾颱穀羅", "卫灵马头鱼尔台谷罗")
WRONG = {("triton", "de"), ("hippocamp", "zh"), ("leleakuhonua", "ja"), ("chaos", "zh")}           # a number, a description, a nickname, a disambiguation


def clean(key, english, labels):
    out = {}
    for lang, order in ASK.items():
        if (key, lang) in WRONG: continue
        for source in order:
            s = re.sub(r"^\(?\d+\)?\s+|\s*\(.*\)$", "", labels.get(source, "")).strip()
            if lang == "zh": s = s.translate(SIMPLE)
            if not s or re.search(r"\d|/", s) or not re.search(SCRIPT.get(lang, "."), s, re.I): continue
            if s != english: out[lang] = s
            break
    return out


def read():
    """key: (item, {language: name})"""
    rows = (l.rstrip("\n").split("\t") for l in open(FILE, encoding="utf8") if l.strip() and l[0] != "#")
    return {r[0]: (r[1], dict(x.split("=", 1) for x in r[2:])) for r in rows}


def write(rows):
    FILE.write_text("# Wikidata labels, CC0 1.0; made by names.py\n" + "".join("\t".join([k, q, *(f"{l}={s}" for l, s in w.items())]) + "\n" for k, (q, w) in sorted(rows.items())), encoding="utf8")


if __name__ == "__main__":
    rows = read(); items = sorted({q for q, _ in rows.values()}); labels = {}
    hosts = json.loads((pathlib.Path(__file__).parents[2] / "examples/solar/orbits.json").read_text(encoding="utf8"))["hosts"]; english = {r[0]: r[1] for v in hosts.values() for r in v}
    for i in range(0, len(items), 50):
        q = urllib.parse.urlencode(dict(action="wbgetentities", format="json", props="labels", languages="|".join(sorted({s for v in ASK.values() for s in v})), ids="|".join(items[i:i + 50])))
        with urllib.request.urlopen(urllib.request.Request("https://www.wikidata.org/w/api.php?" + q, headers={"User-Agent": "genesis-names/1"})) as r: labels.update({k: {l: x["value"] for l, x in v["labels"].items()} for k, v in json.load(r)["entities"].items()})
    write({k: (q, clean(k, english[k], labels[q])) for k, (q, _) in rows.items()})
