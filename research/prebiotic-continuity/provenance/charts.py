"""Directed in time, no arrow asserts lineage."""
from html import escape
from observer import contacts


def draw(histories, example):
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1240" height="1100" '
             'viewBox="0 0 1240 1100" font-family="Arial,sans-serif">',
             '<title>Графы контактов на соседних срезах</title>',
             '<rect width="1240" height="1100" fill="#f3f6fa"/>']

    def label(x, y, text, size=16, strong=False, color="#263e53"):
        parts.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" '
                     f'font-weight="{700 if strong else 400}">{escape(text)}</text>')

    def line(x1, y1, x2, y2, kind):
        color = {"strong": "#007966", "weak": "#285cc5", "ambiguous": "#ac470e"}[kind]
        dash = "" if kind != "weak" else ' stroke-dasharray="4 3"'
        parts.append(f'<path d="M{x1} {y1}L{x2} {y2}" stroke="{color}" stroke-width="2.5"{dash}/>')

    label(26, 42, "С5   /   Графы наблюдаемых связей", 28, True)
    label(26, 73, "В каждом примере время идёт сверху вниз. В строке 16 ячеек кольца. "
          "Линии соединяют пересекающиеся маски на соседних срезах.")
    cards = (
        ("C1", "Перемещение и рост"),
        ("C2", "Независимый возврат"),
        ("C3", "Временное наложение"),
        ("C4", "Разделение"),
        ("C5", "Объединение"),
        ("C6", "Перемычка над порогом"),
        ("C7", "Пропущен кадр t = 1"),
        ("C8", "Неоднозначная связь"),
        ("C9_keep", "Удержание либо замена"),
        ("C9_chance", "Случайность либо среда"),
        ("C10", "Ложные связи отброшены"),
        ("reset", "Сброс в С5 при t = 32"),
    )
    for k, (code, title) in enumerate(cards):
        x, y = 24+402*(k % 3), 100+198*(k // 3)
        parts.append(f'<rect x="{x}" y="{y}" width="386" height="182" rx="11" fill="white"/>')
        label(x+16, y+28, code.split("_")[0] + "   " + title, 18, True)
        frames = histories[code, "raw"] if code != "reset" else example[31:35]
        old_points = {}
        for step, frame in enumerate(frames):
            yy = y+57+35*(frame.t-frames[0].t)
            label(x+16, yy+5, f"{frame.t}", 14)
            points = {a.key: x+60+20*a.cells[len(a.cells)//2] for a in frame.arcs}
            if step:
                for e in contacts(frames[step-1], frame):
                    if e.j is not None:
                        line(old_points[e.left], yy-28, points[e.right], yy-7, e.support)
            occupied = {i for a in frame.arcs for i in a.cells}
            for i in range(16):
                color = "#26475f" if i in occupied else "#dce6ee"
                parts.append(f'<rect x="{x+51+20*i}" y="{yy-7}" width="18" height="14" '
                             f'rx="2" fill="{color}"/>')
            old_points = points
    label(26, 925, "Свидетельство контакта", 18, True)
    for i, (kind, caption) in enumerate((("strong", "Сильное"), ("weak", "Слабое"),
                                        ("ambiguous", "Несколько вариантов"))):
        xx = 308+234*i
        line(xx, 919, xx+36, 919, kind)
        label(xx+48, 925, caption)
    label(26, 965, "Тёмные клетки обозначают локальную область при S ≥ 0,35. В C1 дуга переходит через границу кольца. "
          "В C3 сливаются маски.")
    label(26, 997, "Для C9 показаны два графа. Каждый допускает два разных объяснения. "
          "У связей нет подтверждённого направления передачи вещества.")
    label(26, 1029, "В опыте reset показаны четыре среза для seed 42. Полную историю см. в reset.csv. "
          "Разрыв цепи наблюдений не восстанавливается по сходству.")
    label(26, 1061, "Линии показывают связь областей, привязка концов к срединным ячейкам условна. "
          "Точная геометрия и оценка связи доступны в таблицах.")
    return "\n".join(parts + ["</svg>", ""])
