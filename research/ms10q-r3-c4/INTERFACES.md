# С4 → С17, С7, С23

Из 32f5331f взять morphospace_sections_s11.py, добавить его каталог к
PYTHONPATH вместе с research/ms10q-sections-c17, tests и корнем SDK.
Старый модуль morphospace_sections_s1 и обязательный morphospace_boundary
оставить прежними. Вызывать validate(data,plan,audit) и сравнивать
report["version"] == "S1.1". Возвращает ValueError на isolated plane contact.
Фиксация c447e308. Метрики и schedule не менялись.

## С7 · входящий и один исходящий шов

```sh
export PYTHONPATH="$PWD/research/ms10q-sections-c17:$PWD/tests:$PWD/research/ms10q-events-package:$PWD"
python3.11 -B research/ms10q-r3-c4/planes.py 2b38112d68edf63a6f6a1b1e28e1cb493aa92fda
```

Синтетика в planes.py. Входящая граница занимает слот начала некорневого
участника, даже если его начало находится внутри отрезка родителя.
Если потомок начинается ровно там, уже две разные границы. У С7
_terminal_groups учитывает только исходящие, получено 0 вместо 2 плоскостей.
Сверить весь связный компонент конечных слотов с S1.schedule.
На 13 экспортированных планах (36 назначений) и 169 остальных (512)
совпадение всех ключей, центров, радиусов и рамок. Здесь проверены планы,
без повторной генерации 169 отказов. Снимок 8aa61dec С7 имеет тот же код.
