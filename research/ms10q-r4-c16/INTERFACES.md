# C16 · R4 · read-only

report.summarize(rows) → dict. Вход по С17 7ed92254, строки в памяти.
Минимальный синтетический пример отказа

    dict(scope="reference",index=0,seed=42,mode=0,plan="a"*64,
         status="rejected",reason="budget",stage="tree")

Для midpoint index 0…90, для grid 0…6022 и direction forward/reverse
по адресу канонической сетки. status exported с sha256 и gates
(имя проверки → pass/fail). Строка pass требует все локальные проверки.
Опциональные stage_ms, bytes, triangles. q1_ms — пять измерений после
прогрева, warmed и sequential истинны. До согласования адаптера С17
неизвестные схемы отклонять. Результат не присваивает техническую приёмку.
Детали причин и адреса наружу не выводятся. Нет записи в пакет.

После фиксации источников запуск из этого каталога

    python3 -B report.py "$PACKAGE_SHA" "$FREEZE_SHA" "$JOURNAL"

Требуются полные Git SHA, непустой research/ms10q-r4-c23/FREEZE.md
и JSONL в research/ms10q-r4-c17/. Проверить привязку сборки к FREEZE
у С17 отдельно. Одна архитектура и один пакет на вызов. Стадии из
С23 b8dfa9c5. stats.elapsed_ns С11 учитывается как instrumented в мс.
Группы gates для адаптера — geometry, smooth, detail, boundary,
materials, joint. Недостающие проверки учитываются как unknown.
Причины вне списка бюджетов агрегируются по стадии как other.
Индекс сетки после отражения должен совпадать у обоих направлений.
Точный адаптер и источники времени требуют сверки с итоговой схемой С17.
