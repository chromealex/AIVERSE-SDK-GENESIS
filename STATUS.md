# GENESIS SDK · состояние

Обновлено 14 декабря 2026. Этот файл заменяет `docs/handoff.md` (81 КБ, журнал
координаторов C1…C25). Журнал и весь научный трек перенесены в репозиторий
исследований, см. «Научный трек» ниже. План работ — [ROADMAP.md](ROADMAP.md).

## Что это

Плагин `genesis` для AIVERSE: задаёшь параметры планеты, популяции эволюционируют
под эти условия, плагин возвращает рецепты существ и растений. Меши, скелеты и
текстуры пока строятся офлайн в Python (`examples/bake.py`, `fauna*.py`, `grow.py`).

## Версия и API

SDK 0.1.0 ([CHANGELOG.md](CHANGELOG.md)). Схема ответа каждого метода, её стабильность
и закрепление `"schema"` в запросе описаны в [docs/api.md](docs/api.md); метод `api`
возвращает эту таблицу, тест `api_0/1` сверяет её с ответами. Руководство разработчика —
[docs/guide.md](docs/guide.md), пример игры — [examples/game](examples/game/README.md).
**Меняя ответ метода, поднимите схему в методе, в `src/Api.h`, в docs/api.md и CHANGELOG.md.**

## Что работает

| Метод | Ответ |
|---|---|
| `simulate`, `generate`, `anatomy`, `grow` | распределения признаков, морфы и станции профиля, рецепт роста дерева |
| `biosphere` | одна популяция деревьев в сообществе продуцентов, травоядных, хищников и редуцентов (схема 4) |
| `fauna` | травоядное от общего предка (схема 5) |
| `origins`, `physiology` | план тела потребителя, органы и движение (схемы 6, 7) |
| `world` | одна планета + бриф дизайнера (`seed`, `style`, `creatures` с ролью, числом видов, ногами, «страшностью», размером, `budgetMs`) → набор видов с итоговыми чертами и невыполненными требованиями; рецепты `biosphere` и `fauna` внутри, планы тела и растений, история эволюции (схема 30, [docs/world.md](docs/world.md)) |
| `ecosystem` | ECS-популяция Core 2.1 без климата и химии, побайтная паритетность режимов ([docs/ecosystem.md](docs/ecosystem.md)) |
| `morphospace` | ECS-снимок для генератора тела `morphospace/` (Python) |
| `bodyplan` | пять планов тела планеты (травоядное, хищник, летун, ползун, пловец) из параметров планеты: на Земле олень, волк, птица, насекомое, рыба, на других — свои ([docs/bodyplan.md](docs/bodyplan.md)); виды рождаются эволюцией от одного морского основателя — мутации, отбор, линии и родословная, на Земле сходятся к тем же пяти ([docs/evolution.md](docs/evolution.md)); `world` (схема 30) и `ecosystem` с `niche` их используют |
| `plantplan` | четыре яруса растений планеты (деревья, кустарник, почва, водоросли) из её параметров: на Земле лиственные деревья, кусты, трава, ламинария; в жаре и засухе — колонны-суккуленты и розетки, в холоде — хвоя и подушки, цвет листвы от спектра звезды ([docs/plantplan.md](docs/plantplan.md)); `world` (схема 29) и демо-сцена их используют |

Агент AIVERSE Studio вызывает `world` сам: Studio-плагин `studio/` (ABI
`aiverse-studio-plugin-1`, MCP-операции `genesis_world`, `genesis_world_options`,
`genesis_populate` — заселить карту по описанию, `genesis_form_mesh` — черновой 3D-меш плана,
[docs/studio.md](docs/studio.md)) и навык [skills/genesis-world](skills/genesis-world/SKILL.md).
Тот же пакет даёт дизайнеру окно **«Планета»** (`studio/panel/`): ползунки планеты, на каждый шаг
пересчёт планов животных и растений с подсветкой изменений, 3D-черновик выбранного животного
(фоновый мешер, кэш по вектору плана) и кнопка «Заселить карту». Проверено headless
(`tests/studio_panel.mjs`: Chromium + настоящий модуль), в живой Studio — нет.

**Живая демо-сцена** `examples/scene/` ([docs/scene.md](docs/scene.md)): пресет планеты →
`world` → `ecosystem` → террейн, море, растения из планов планеты, стадо с генами особей, походкой `gait`, хищниками,
летунами, пловцами и ползунами; поведение каждой ниши выводится из её плана и планеты ([docs/behavior.md](docs/behavior.md)), тела —
GLB из C++ мешера по плану ниши с клипами походки, запечённые по линиям и закэшированные на диске (летуны пока примитивы); в окне
AIVERSE (Renderer3D + PRISMA, InputFlow). Запуск `examples/scene/run.sh`; собирается
отдельно от тестов, потому что тянет весь рантайм движка (~7 мин первая сборка).

**Живой мир для игры** `src/Living.h` ([docs/living.md](docs/living.md)): стриминг регионов,
дальние стада построением на пути, ближние — агентами, реакция на игрока (бегство, привыкание,
приручение, охота, нападение хищников), LOD по экранному размеру; около 2,6 тыс. животных вокруг
игрока на Земле при тике 55 мкс. В сцене пока не рисуется.

Ответы детерминированы и совпадают побайтно в каждом числовом режиме.
`src/` — около 2,8 тыс. строк (до разделения ~12,5 тыс.).

## Сборка и проверка

```sh
git clone https://github.com/chromealex/AIVERSE "$AIVERSE_ROOT"
git -C "$AIVERSE_ROOT" checkout c5e0fffd57dd87bfadba64f05ce50342fc02ab11
cmake -S . -B "$BUILD_ROOT/genesis" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/genesis" -j
ctest --test-dir "$BUILD_ROOT/genesis"
```

CTest по умолчанию: 40/40 (включая `morph_parity`, `morph_export`, `morph_sheet`) в режимах 0 и 1 (`plugin`, `api`, `game`, `ecosystem`, `ecosystem_forms`, `bodyplan`, `bodyplan_forms`, `evolution_parity`, `plantplan`, `plantplan_forms`, `scene`, `scene_parity`, `scene_bake`, `living`, `living_parity`, `snapshot`, `studio_plugin`, `studio_package`, `q1_control`,
`q1_events`, `q1_membership`, `q1_negative`, `q1_control_parity`). На Linux в
облаке сборка занимает около 5 минут на 4 ядрах. GitHub Actions (`.github/workflows/ci.yml`) запускает ту же сборку и CTest на каждый PR.

## Известные проблемы

- **Приёмка Morphospace Q1 не пройдена.** Она запускается с
  `-DGENESIS_MORPH_ACCEPTANCE=ON`: `q1_references` 2 из 28, `morphospace_0/1`
  падают на `arthropod` (`unmatched crossing incidence`). Причины: швы трубчатого
  CSG-мешера и крепления конечностей на лучах проверки сечений. Идёт порт мешера
  на C++ (SDF), см. [критерии Q1](docs/morphospace-q1.md) и
  [docs/morph-runtime.md](docs/morph-runtime.md). Скелет, скин, UV, материалы и
  GLB уже в C++ (`src/Morph{Rig,Uv,Materials,Textures,Glb,Gait}.h`, CLI `morph export`):
  GLB побайтно совпадает с Python, ходячие получают клипы `gait`, тест `morph_export`.
- Текстуры деревьев качаются с `dl.polyhaven.org`; в облачном окружении хост
  закрыт прокси, поэтому GLB деревьев там не запекаются.
- Пин движка `c5e0fffd` отстаёт от текущего AIVERSE; обновление — этап 0 ROADMAP.
- Хищник в `world` — художественная производная тела оленя и пока выглядит как
  оленёнок. Демо-сцена рисует планы тела (`bodyplan`) через C++ мешер (`examples/scene/Bake.h`),
  кроме летунов: их крылья мешер не строит за 5 минут. Мешер на части планов оставляет
  сложенные грани или теряет тонкие части; сцена обходит это лестницей разрешений, см.
  [docs/scene.md](docs/scene.md). Печь GLB `world.py` по-прежнему рисует оленя. Навык предложен в каталог движка как
  `aiverse-genesis-world` ([AIVERSE PR #578](https://github.com/chromealex/AIVERSE/pull/578)).
  Studio-плагин загружен настоящим `aiversemcp` (Linux, Dev mode): `tools/list` и
  `tools/call` работают; не проверены dylib в живой Studio на macOS, окно «Планета» в Studio
  (только headless) и ход модели агента. Плотности `genesis_populate` — эвристика (правило
  Дамута, покрытие ярусов), не симуляция.
  Оценка времени `budgetMs` откалибрована на одной облачной машине.
- Код SDK под лицензией Apache-2.0 (`LICENSE`, `NOTICE`), 30 исходных моделей — CC0.

## Научный трек

Virtual Earth (геохимия, океан, атмосфера, история планеты), молекулярный трек
и опыты `coevolution`/`intelligence` удалены из SDK 14 декабря 2026 (790 файлов)
и заморожены. Они готовы к отдельному репозиторию `AIVERSE-GENESIS-research`:
git bundle с историей (58 коммитов, `git filter-repo` от `b16b160`), который
собирается и проходит свои тесты. Последнее состояние со всем треком в этом
репозитории — коммит `b16b160` ветки `codex/genesis-sdk-integration`.

## Ветки

Инвентаризация и решения по ~635 ссылкам — [docs/branch-inventory.md](docs/branch-inventory.md).
Работа идёт в `codex/genesis-sdk-integration`, PR вливаются туда.
