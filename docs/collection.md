# GENESIS · 30 исходных моделей

**10 растений, 10 животных и 10 людей** при 1 g после 192 поколений. Нажмите на кадр, чтобы открыть PNG 2048 × 2048. Высота учитывает всю геометрию, включая обувь и рога. Камера кадрирует каждую модель отдельно.

Модели основаны на разных исходных сетках [Poly Haven](https://polyhaven.com/models/nature) и [Grab3D](https://grab3d.com/) с лицензией [CC0](https://creativecommons.org/publicdomain/zero/1.0/). Это статические рендеры. Некоторые материалы и позы пока выглядят искусственно. Для десяти людей использованы разные модели одного вида.

[Параметры, размеры и SHA-256](collection/results.json) · [Источники](../examples/sources.json) · [Орбита и питание](ecology.md) · [Обзор похожих проектов](related.md)

## Как получить GLB

Для восстановления земных моделей достаточно Python 3.10+ и NumPy. Скрипт загружает исходные файлы по HTTPS с проверкой SHA-256, применяет сохранённые параметры и сверяет результат с эталоном. Выберите новый каталог для вывода.

```sh
python3 examples/restore.py all "$BUILD_ROOT/models" --cache "$BUILD_ROOT/cache"
```

Вместо `all` можно указать `plants`, `animals`, `people` или имя одного образца из таблицы.

## Как повторить опыт

Для нового расчёта нужны [плагин и Renderbench](model.md). Первый запуск создаёт контрольную коллекцию. Второй показывает, как получить один образец с другой орбитой и длиной суток.

```sh
python3 examples/collection.py "$BUILD_ROOT/native/specimens0" "$AIVERSE_BENCH" all "$BUILD_ROOT/earth" --cache "$BUILD_ROOT/cache"
python3 tests/check_collection.py "$BUILD_ROOT/native/specimens0" "$BUILD_ROOT/cache" "$BUILD_ROOT/earth"
python3 examples/collection.py "$BUILD_ROOT/native/specimens0" "$AIVERSE_BENCH" tiger "$BUILD_ROOT/outer" --cache "$BUILD_ROOT/cache" --planet '{"orbitMilliAU":1400,"dayHours":36}'
```

У каждого образца есть GLB, снимок PNG, параметры сцены, студийный фон и отчёт JSON. Три базовые схемы отбора и пять высотных зон задают пропорции. Для разных форм растений и животных генератор меняет расположение зон. Указанная в каталоге диета используется при включении расширенного режима. Вид, позу и исходную геометрию задаёт модель.

## Растения

| | |
|---|---|
| [![Дерево](collection/tree.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/tree.png) | [![Колчанное дерево](collection/quiver_tree_01.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/quiver_tree_01.png) |
| [Дерево](https://polyhaven.com/a/tree_small_02) · 4.712 м · `tree` | [Колчанное дерево](https://polyhaven.com/a/quiver_tree_01) · 2.808 м · `quiver_tree_01` |
| [![Папоротник](collection/fern_02.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/fern_02.png) | [![Крапива](collection/nettle_plant.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/nettle_plant.png) |
| [Папоротник](https://polyhaven.com/a/fern_02) · 0.443 м · `fern_02` | [Крапива](https://polyhaven.com/a/nettle_plant) · 0.136 м · `nettle_plant` |
| [![Барвинок](collection/periwinkle_plant.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/periwinkle_plant.png) | [![Кустарник](collection/shrub_03.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/shrub_03.png) |
| [Барвинок](https://polyhaven.com/a/periwinkle_plant) · 0.275 м · `periwinkle_plant` | [Кустарник](https://polyhaven.com/a/shrub_03) · 0.416 м · `shrub_03` |
| [![Одуванчик](collection/dandelion_01.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/dandelion_01.png) | [![Урсиния](collection/flower_ursinia.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/flower_ursinia.png) |
| [Одуванчик](https://polyhaven.com/a/dandelion_01) · 0.170 м · `dandelion_01` | [Урсиния](https://polyhaven.com/a/flower_ursinia) · 0.170 м · `flower_ursinia` |
| [![Хрустальная травка](collection/crystalline_iceplant.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/crystalline_iceplant.png) | [![Гацания](collection/flower_gazania.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/flower_gazania.png) |
| [Хрустальная травка](https://polyhaven.com/a/crystalline_iceplant) · 0.084 м · `crystalline_iceplant` | [Гацания](https://polyhaven.com/a/flower_gazania) · 0.046 м · `flower_gazania` |

## Животные

| | |
|---|---|
| [![Олень](collection/deer.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/deer.png) | [![Медведь](collection/bear.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/bear.png) |
| [Олень](https://grab3d.com/models/animals/deer/) · 1.675 м · `deer` | [Медведь](https://grab3d.com/models/animals/bear/) · 1.222 м · `bear` |
| [![Лиса](collection/fox.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/fox.png) | [![Кролик](collection/rabbit.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/rabbit.png) |
| [Лиса](https://grab3d.com/models/animals/fox/) · 0.777 м · `fox` | [Кролик](https://grab3d.com/models/animals/rabbit/) · 0.443 м · `rabbit` |
| [![Слон](collection/elephant.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/elephant.png) | [![Тигр](collection/tiger.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/tiger.png) |
| [Слон](https://grab3d.com/models/animals/elephant/) · 3.328 м · `elephant` | [Тигр](https://grab3d.com/models/animals/tiger/) · 1.217 м · `tiger` |
| [![Лебедь](collection/swan.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/swan.png) | [![Полярная сова](collection/snowy-owl.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/snowy-owl.png) |
| [Лебедь](https://grab3d.com/models/animals/swan/) · 1.239 м · `swan` | [Полярная сова](https://grab3d.com/models/animals/snowy-owl/) · 0.591 м · `snowy-owl` |
| [![Кенгуру](collection/kangaroo.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/kangaroo.png) | [![Коза](collection/goat.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/goat.png) |
| [Кенгуру](https://grab3d.com/models/animals/kangaroo/) · 1.575 м · `kangaroo` | [Коза](https://grab3d.com/models/animals/goat/) · 1.139 м · `goat` |

## Люди

| | |
|---|---|
| [![Мужчина в футболке](collection/human.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/human.png) | [![Женщина в свитере](collection/woman-in-sweater.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/woman-in-sweater.png) |
| [Мужчина в футболке](https://grab3d.com/models/characters/man-in-t-shirt/) · 1.760 м · `human` | [Женщина в свитере](https://grab3d.com/models/characters/woman-in-sweater/) · 1.631 м · `woman-in-sweater` |
| [![Судья](collection/judge.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/judge.png) | [![Фигуристка](collection/ice-skater.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/ice-skater.png) |
| [Судья](https://grab3d.com/models/characters/judge/) · 1.661 м · `judge` | [Фигуристка](https://grab3d.com/models/characters/ice-skater/) · 1.681 м · `ice-skater` |
| [![Учитель](collection/teacher.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/teacher.png) | [![Механик](collection/mechanic.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/mechanic.png) |
| [Учитель](https://grab3d.com/models/characters/teacher/) · 1.760 м · `teacher` | [Механик](https://grab3d.com/models/characters/mechanic/) · 1.780 м · `mechanic` |
| [![Исследовательница](collection/jungle-explorer.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/jungle-explorer.png) | [![Пилот](collection/female-pilot.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/female-pilot.png) |
| [Исследовательница](https://grab3d.com/models/characters/jungle-explorer/) · 1.681 м · `jungle-explorer` | [Пилот](https://grab3d.com/models/characters/female-pilot/) · 1.701 м · `female-pilot` |
| [![Турист](collection/hiker.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/hiker.png) | [![Гитарист](collection/guitarist.jpg)](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/earth/guitarist.png) |
| [Турист](https://grab3d.com/models/characters/hiker/) · 1.780 м · `hiker` | [Гитарист](https://grab3d.com/models/characters/guitarist/) · 1.780 м · `guitarist` |
