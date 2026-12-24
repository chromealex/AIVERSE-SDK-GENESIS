"""The page on phones and tablets: one border between the narrow and the wide layout, a large tablet held upright on the narrow side of it
(upright() in examples/site.py), and the small words of examples/site/phone.js in every language.

    python3 tests/phone.py
"""
import importlib.util
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EX = ROOT / "examples"
spec = importlib.util.spec_from_file_location("genesis_site", EX / "site.py")
site = importlib.util.module_from_spec(spec)
spec.loader.exec_module(site)
bad = []


def check(ok, what):
    if not ok:
        bad.append(what)


def matches(query, w, h):
    """Does a list of media queries hold for a window? Only the words the site uses for its two layouts."""
    def one(part):
        for name, value in re.findall(r"\(([a-z-]+): ?([a-z0-9.]+?)(?:px)?\)", part):
            if name == "orientation":
                ok = value == ("portrait" if h >= w else "landscape")
            else:
                side = w if name.endswith("width") else h
                ok = side <= float(value) if name.startswith("max") else side >= float(value)
            if not ok:
                return False
        return True
    return any(one(p) for p in query.split(","))


# window: is it the page of a phone?
WINDOWS = {(390, 844): True, (844, 390): False, (744, 1133): True, (820, 1180): True, (834, 1210): True, (1024, 1366): True, (1032, 1376): True,
           (1180, 820): False, (1366, 1024): False, (1440, 900): False, (1920, 1080): False, (1200, 1600): False}
narrow, wide = (re.match(r"@media ?(.*)\{", site.upright("@media" + q + "{"))[1] for q in ("(max-width:820px)", "(min-width:821px)"))
for (w, h), phone in WINDOWS.items():
    check(matches(narrow, w, h) == phone, f"{w}x{h}: the narrow styles")
    check(matches(wide, w, h) != phone, f"{w}x{h}: the wide styles")
both = re.match(r"@media ?(.*)\{", site.upright("@media(max-width:820px),(max-height:500px){"))[1]
check(matches(both, 844, 390) and matches(both, 1024, 1366) and not matches(both, 1366, 1024), "a list keeps its other questions")
check("orientation" in site.upright("matchMedia('(max-width:820px)')"), "matchMedia")
check(site.upright("a = innerWidth < 821 ? 1 : 2").count("GENESIS_TALL") and "!(" in site.upright("if (innerWidth > 820) go()"), "innerWidth")
check(site.upright("глубина 820 метров, width:820px") == "глубина 820 метров, width:820px", "other numbers stay")

# No question about the border is left out, in no script and no style of the page.
for f in sorted(p for d in ("site", "atlas", "craft", "places", "solar", "world") for p in (EX / d).rglob("*") if p.suffix in (".js", ".css") and "lang" not in p.parts):
    t = site.upright(f.read_text(encoding="utf-8"))
    for q in re.findall(r"\((?:max-width: ?820|min-width: ?821)px\)[^{;]*", t):
        check("orientation" in q or "1101px" in q, f"{f.relative_to(EX)}: {q[:60]}")
    check(not re.search(r"\b(?:innerWidth|clientWidth|W) ?[<>]=? ?82[01]\b", t), f"{f.relative_to(EX)}: a width compared by a word upright() does not know")

css, js, fall = ((EX / f).read_text(encoding="utf-8") for f in ("site/phone.css", "site/phone.js", "world/fall.js"))
check(not re.search(r"(?:^|[},])\.explore\.phone \.pace\b", css), "phone.css: .pace is a line of the clocks too, name the one of the slider (.lift .pace)")
check("brief" in fall and ".g-fall .brief{display:none}" in fall, "fall.js: the short clocks are for phones only")
check("to-spots" in js and "to-spots" in css, "phone: the button of places")
for lang in sorted((EX / "atlas/lang").glob("*.js")):
    t = lang.read_text(encoding="utf-8")
    for w in ("Земля", "Места"):
        check(re.search(rf"[\"']{w}[\"']\s*:", t), f"{lang.name}: no «{w}»")
print("\n".join(bad) if bad else "phones and tablets: one border, tablets held upright are on the side of phones")
sys.exit(bool(bad))
