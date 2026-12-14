# С20 · автономный API

sh research/ms10q-r41-c20/run.sh с внешним BUILD_ROOT. Только нужные
модули С23/1/2/6/7/19 по SHA и SHA256 из R4 FREEZE. Проверки сечений
берутся из 997392c2675c4f3fe136ab3e354ab833330d89ba, check.py.
Внешние накладки С1/2/19 по точным SHA как аргументы tree=SHA,
refine=SHA, extract=SHA. Никаких изменений SDK. Локальный audit.py
cases() выдаёт параметры, attempt(case) возвращает строку измерений.
JSON на выходе, статус 1 при любом отрицательном исходе. Совместимость
с С23 через config, lattice, field.prepare, union.prepare, refine.prepare,
tree.build, extract.extract. Проверяем поверхность до атрибуции.
