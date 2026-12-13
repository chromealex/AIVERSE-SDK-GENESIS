"""Generate two self-contained SVGs from reviewed outputs, with no plotting dependency."""
import sys
import html
from pathlib import Path
from audit import table

INK, MUTED, TEAL, RED, BLUE = "#132E44", "#4A6073", "#007669", "#B7492B", "#285DB4"
S = []


def rect(x, y, w, h, color, radius=0):
    S.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radius}" fill="{color}"/>')


def label(x, y, title, size=15, color=INK, bold=False, align="start"):
    S.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}" font-weight="{700 if bold else 400}" '
             f'text-anchor="{align}">{html.escape(title)}</text>')


def start(height, title, subtitle):
    S.clear()
    S.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="{height}" '
             f'viewBox="0 0 1000 {height}" font-family="Arial, Helvetica, sans-serif"><title>{title}</title>')
    rect(0, 0, 1000, height, "#F6F9FC")
    rect(30, 30, 6, 62, TEAL)
    label(52, 55, title, 26, bold=True)
    label(52, 86, subtitle, 16, MUTED)


def finish(file):
    S.append("</svg>")
    text = "\n".join(S)+"\n"
    if sys.argv[1:] == ["--write"]:
        Path(file).write_text(text, encoding="utf-8")
    elif text != Path(file).read_text(encoding="utf-8"):
        raise ValueError(file+" changed")


def residuals():
    start(607, "Тепловой баланс гигантов", "Невязка в процентах от опубликованного теплового излучения OLR")
    for x, color, desc in [(34, RED, "Только поглощение SDK"), (349, TEAL, "С добавлением опубликованного внутреннего потока")]:
        rect(x, 118, 17, 13, color, 3)
        label(x+26, 130, desc, 16)
    zero, scale = 745, 8
    for value in range(-70, 11, 10):
        x = zero+scale*value
        rect(x, 168, 1, 299, MUTED if value == 0 else "#DBE4EC")
        label(x, 160, f"{value}%", 13, MUTED, align="middle")
    names = {"Jupiter": "Юпитер", "Saturn": "Сатурн", "Uranus": "Уран", "Neptune": "Нептун"}
    for i, row in enumerate(r for r in table("energy.csv") if r["name"] in names):
        y = 201+75*i
        label(33, y+7, names[row["name"]], 18, bold=True)
        for j, field in enumerate(("solar_only_gap_Wm2", "net_with_internal_Wm2")):
            pct = 100*float(row[field])/float(row["OLR_ref_Wm2"])
            color, dy = (TEAL if j else RED), y-18+23*j
            width = max(1, abs(scale*pct))
            rect(round(zero-width if pct < 0 else zero, 3), dy, round(width, 3), 15, color, 2)
            label(958, dy+13, f"{pct:+.2f} %".replace(".", ","), 17, color, True, "end")
    rect(30, 482, 940, 102, "#E4EDF5", 8)
    label(48, 510, "Ноль соответствует равенству притока и OLR. Отрицательная невязка означает дефицит.", 16, bold=True)
    label(48, 538, "Внутренний поток выведен из наблюдаемого бюджета. Его добавление не проверяет модель недр.", 15)
    label(48, 564, "Орбита, эпоха и роль колец различаются. Данные и определения приведены в energy.csv и outer/heat.csv.", 15)
    finish("residuals.svg")


def coverage():
    start(797, "Какие величины можно проверить", "Числа показывают охват входами и сопоставимыми данными. Это не рейтинг точности.")
    heads = ["S(a)", "Q", "ASR", "OLR", "Fint", "Приливы", "Профиль"]
    label(34, 130, "Объект", 16, bold=True)
    for i, text in enumerate(heads):
        label(290+101*i, 130, text, 16, bold=True, align="middle")
    profile = {r["name"] for r in table("outer/levels.csv")}
    energy = table("energy.csv")
    values = [[bool(r[f]) for f in ("beam_axis_Wm2", "Q_Wm2", "ASR_Wm2", "OLR_ref_Wm2",
                                    "internal_ref_Wm2", "tidal_ref_Wm2")]+[r["name"].lower() in profile]
              for r in energy]
    names = [r["name"] for r in energy[:14]]+["Экзопланеты (19)"]
    for i, name in enumerate(names):
        y = 145+i*32
        label(34, y+20, name, 16, bold=i == 14)
        for j in range(len(heads)):
            n = int(values[i][j]) if i < 14 else sum(r[j] for r in values[14:])
            color = TEAL if j < 3 else BLUE
            rect(243+101*j, y, 94, 27, color if n else "#E1E9F0", 4)
            label(290+101*j, y+19, str(n) if n else "—", 16, "white" if n else MUTED, True, "middle")
    for x, color, desc in [(35, TEAL, "Расчёт SDK"), (252, BLUE, "Справочная опора"), (563, "#E1E9F0", "Нет оценки в этой проверке")]:
        rect(x, 650, 16, 14, color, 3)
        label(x+25, 663, desc, 16)
    label(35, 700, "S(a) — поток при r = a, Q — средний приход, ASR — поглощение, OLR — тепловой выход.", 16)
    label(35, 730, "Fint включает внутренние источники. Отдельная доля приливов не определена. Профиль — узлы SDK.", 16)
    label(35, 760, "Земля ограничена геометрией по разделению задач. Для лун использована орбита родителя.", 16)
    finish("coverage.svg")


if __name__ == "__main__":
    residuals()
    coverage()
