# Экспорт существ и растений в Blender, Unity и Unreal

`genesis_export` (`examples/Export.cpp`) превращает вектор Morphospace (животное или растение)
или целый мир в GLB для импорта в другие редакторы. Пункт ROADMAP —
этап 2, «Export a species as a plain asset (mesh, skeleton, animations, material)».

```sh
cmake --build "$BUILD_ROOT/genesis" --target genesis_export
# один вид
genesis_export asset morphospace/references/quadruped.json out/quadruped.glb
# весь мир: все линии травоядных, хищник, летун, ползун, пловец и все ярусы растений
genesis_export world earth out/earth            # пресет или путь к JSON-запросу `world`
```

`world` вызывает метод плагина `world` (как демо-сцена), берёт те же породы, что сцена
запекает (`examples/scene/Lineage.h`), и растения из `plantPlans[].vector`. Каждый ассет
строится в отдельном процессе: падение или зависание мешера (дольше `--budget`, по умолчанию
120 с) стоит одного ассета, и он перестраивается трубками. Результат:

```
out/earth/world.json            манифест: файл, вектор и паспорт каждого ассета
out/earth/creatures/*.glb       grazer_line0, grazer_line1, predator, flyer, crawler, swimmer
out/earth/plants/*.glb          canopy_branched, shrub_branched, ground_tuft, aquatic_frond
out/earth/vectors/*.json        векторы morphospace/1 (повторить экспорт или открыть в Studio)
```

Рядом с каждым `x.glb` лежит `x.glb.json`: мешер, грани, кости, клипы, походка (рисунок,
длина шага, скорость, цикл) и подъём начала координат. Земля: 10 ассетов за 3 минуты на
4 ядрах в облаке (летун и пловец ушли на трубки по бюджету 60 с).

## Что в файле

| | |
|---|---|
| Единицы и оси | метры, +Y вверх, +Z вперёд (родная система glTF; импортёры сами переводят в Z-up и сантиметры) |
| Начало координат | на земле: нижняя точка позы покоя на y = 0, по оси тела |
| Меш | один меш, один примитив на материал, имя = имя ассета |
| Скелет (животные) | кость на станцию каждой части; имена `root`, `body_0`, `neck_1`, `limb0_L_2`, `sensor1_R_0`… (роль части, номер, сторона `_L`/`_R`, номер сустава) |
| Анимации | ходячие: `Walk` (на месте), `WalkRootMotion` (корень едет), `Idle`; прочие органы: `Swim`, `Slither`, `Flap`, `Glide`, `Snap`, `Sway` |
| Материалы | PBR metallic-roughness, `<ассет>_<покров>` (`predator_fur`, `shrub_branched_leaf`), текстуры цвета, шероховатости и нормалей внутри файла, цвет вершин `COLOR_0` |
| Растения | статичный меш без скелета (ветер — шейдером движка) |
| Метаданные | `scenes[0].extras`: `kind`, `mesher`, `seed`, `generator`; `asset.generator` = `AIVERSE GENESIS genesis_export` |

Животных строит SDF-мешер (`src/Bake.h`, лестница разрешений, как в демо-сцене).
Растения и животные с `--tubes` строит `src/MorphTubes.h`: каждая часть — своя замкнутая
трубка с куполами на концах. Трубки перекрываются в местах соединения (это не Q1-поверхность),
зато строятся за миллисекунды и не ломаются на сотнях листьев толщиной в доли миллиметра.
`--loft` строит лофт-мешер `src/MorphLoft.h`: шея, голова и клюв продолжают тело одной трубкой,
перья — плоские лопасти в плоскости крыла или хвоста; так экспортируются птицы (`--loft --manoeuvres`
добавляет Soar, Hover, Dive, BankLeft, BankRight). `genesis_export player out.glb [--height M]
[--build B]` пишет фигуру игрока-гуманоида (`src/MorphHumanoid.h`) с клипами Walk, Run, Idle, Crouch.

## USD и USDZ

`--usdz` пишет рядом с GLB пакет `x.usdz` (один файл: слой и текстуры), `--usda` — текстовый
слой `x.usda` и текстуры в `textures/`; `world --usdz` добавляет `.usdz` к каждому ассету и в
манифест. Содержимое то же, что в GLB (`src/MorphUsd.h`):

| | |
|---|---|
| Сцена | `metersPerUnit = 1`, `upAxis = Y`, 60 кадров в секунду; корень `SkelRoot` (растения — `Xform`) |
| Скелет | `UsdSkel` Skeleton: суставы по путям (`root/body_0/neck_0…`), bind = поза покоя |
| Анимации | по `SkelAnimation` на клип (Walk, WalkRootMotion, Idle, Swim…), к скелету привязан первый |
| Меш | треугольники, нормали, `st`, `displayColor`, 4 влияния на вершину |
| Материалы | `UsdPreviewSurface` на каждую пару (покров, цвет части): текстура цвета, умноженная на цвет части (в glTF это делает `COLOR_0`), шероховатость и металл из карты, карта нормалей |

USDZ открывают Blender (File → Import → USD), Unreal (USD Stage или импорт), Unity (пакет
USD), Omniverse, Houdini и Reality Composer / Quick Look. Проверка — `tests/usd_check.py`
(Python с `usd-core`): все валидаторы OpenUSD (то, что запускает `usdchecker`: композиция,
метаданные, привязки UsdSkel и материалов, подмножества, правила пакета USDZ), разбиение
граней по материалам, текстуры находятся, веса в сумме 1, поза покоя скинится в себя, клип
двигает меш, земля на y = 0. В CI проверяется вместе с `export_engines` (`-DGENESIS_USD_PYTHON`).

## Blender

File → Import → glTF 2.0. Получается арматура `<имя>_skeleton`, меш с группами вершин и
модификатором Armature, действия по клипам (Walk, Idle…) и материалы с текстурами. Существо
стоит на полу. Blender 4.2+ добавляет объект `Icosphere`: это форма отображения костей.

## Unity

Unity не читает glTF без пакета. Поставьте **glTFast** (Package Manager → Add package by name →
`com.unity.cloud.gltfast`) и положите `.glb` в `Assets`. Для Mecanim: в инспекторе импорта
Animation Method = Mecanim, затем Rig → Generic; клипы `Walk`, `Idle`… появятся под ассетом.
Скорость шага для `Walk` без root motion — `gait.speed` из `x.glb.json`. Альтернатива без
пакета — FBX из Blender (ниже).

## Unreal Engine 5

Перетащите `.glb` в Content Browser (импорт Interchange, UE 5.1+): создаются Skeletal Mesh,
Skeleton, Physics Asset, Animation Sequence на каждый клип и материалы с текстурами; растения —
Static Mesh. Масштаб переводится в сантиметры автоматически. Для `WalkRootMotion` включите
Enable Root Motion в Animation Sequence.

## FBX

Если пайплайн студии требует FBX: `python tests/blender_import.py x.glb --fbx out/` (Python
с модулем `bpy`, `pip install bpy`) импортирует GLB в Blender и пишет FBX с анимацией и
встроенными текстурами.

## Проверка

CTest `export_engines` (`tests/export_engines.py`): четвероногое (SDF, клипы ходьбы), кактус и
трава (статичные растения), морская звезда (трубки, `Swim`), ярусы растений Земли через
`world`. Для каждого файла: структура (`examples/gltf_check.py`), имена меша, костей и
материалов уникальны, поза покоя на y = 0, метры, растения без скина, паспорт совпадает с GLB;
с `GLTF_VALIDATOR_DIR` — Khronos glTF Validator без ошибок и предупреждений. С
`-DGENESIS_BLENDER_PYTHON=<python с bpy>` каждый файл импортируется в Blender 5.3 headless:
арматура, веса у всех вершин, действия, текстуры, земля, клип двигает меш, FBX туда и обратно.

### Проверка трёх ролей

Для повторения возьмите нативную сборку SDK и новый каталог результата.
На Linux замените расширение модуля на `.so`, на Windows на `.dll`.

```sh
cmake --build "$BUILD_ROOT/native" --target studio_host specimens0 genesis_export
python3 -B tests/studio_species.py "$BUILD_ROOT/native/studio_host" \
  "$BUILD_ROOT/native/genesis_studio.dylib" "$BUILD_ROOT/native/specimens0" \
  "$BUILD_ROOT/native/genesis_export" "$BUILD_ROOT/native" "$BUILD_ROOT/import-check"
```

[Запрос в Studio](studio.md#закрепить-три-вида-для-экспорта) даёт три роли.
В результате пять файлов. `producer-0.glb`, `grazer-0.glb` и `predator-0.glb`
получены из `form.vector` через `genesis_export asset --tubes`.
`locked-grazer-0.glb` и `locked-predator-0.glb` получены из сохранённых рецептов
через `world.py --locked --lod 2`. У этих двух способов различаются сетки
и скелеты. Текстуры дерева из внешнего кэша здесь не нужны.

**Unity.** В пустом проекте с `com.unity.cloud.gltfast` поместите эти пять
файлов в `Assets`, а [GenesisImport.cs](../tests/GenesisImport.cs) в
`Assets/Editor`. Закройте редактор и запустите

```sh
"$UNITY_EDITOR" -batchmode -nographics -quit -projectPath "$UNITY_PROJECT" \
  -executeMethod GenesisImport.Check -logFile "$BUILD_ROOT/import.log"
```

В Unity 6000.0.71f1 с glTFast 6.22.0 на macOS получено `GENESIS import OK`.
У всех пяти моделей есть компоненты отрисовки и материалы. Дерево статично.
У четырёх животных проверены скелет, привязанные кости, ненулевые длины
`Idle`, `Walk`, `WalkRootMotion` и изменение поворота костей между началом
и 40% цикла `Walk`. Проверка выполняется отдельно от CTest.
Цвет текстур и качество движений в окне редактора она не оценивает.

**Unreal, Stage 2 / S27.** Проверены пять входных GLB и логика сравнения
отчётов. Unreal Editor не запускался. Импорт в UE пока не подтверждён.
Для повторения без редактора нужны Python и NumPy.

```sh
python3 -B tests/unreal_import.py --preflight "$BUILD_ROOT/import-check" \
  --offline-report "$BUILD_ROOT/unreal-source.json"
python3 -B tests/test_unreal_import.py
```

Параметр `--offline-report` необязателен. Укажите свободное имя файла.
В отчёте `mode=offline` и `editor_run=false`. Для каждой роли записаны
SHA-256 и число вершин. Для животных дополнительно записаны длительность
и шесть горизонтальных смещений корня для каждого клипа. Всего это
72 отсчёта для четырёх животных. Положения получены линейной интерполяцией
ключей GLB.

Проверка рассчитана на пять экспортов GENESIS. Скрипт проверяет связность
сцены и иерархии костей, уникальность их имён без учёта регистра, наличие
весов, индексов суставов, слотов материалов и UV для привязанных текстур.
Для встроенных PNG проверяются границы буфера, сигнатура и конец файла.
Декодирование пикселей и внешний вид материалов требуют отдельной проверки.
Повторный канал одной кости для одного свойства отклоняется. Статическое
дерево имеет 54 586 вершин.
У четырёх животных поворачиваются ноги на `Walk`. На `Walk` и `Idle`
нет горизонтального смещения корня. Измерения ниже получены из исходных GLB.

| Ассет | Вершины | Кости | Смещение корня за цикл WalkRootMotion, см |
|---|---:|---:|---:|
| grazer-0 | 9597 | 73 | 50,275 |
| predator-0 | 5244 | 61 | 34,022 |
| locked-grazer-0 | 4871 | 27 | 70,628 |
| locked-predator-0 | 5111 | 27 | 45,180 |

**Прогон с редактором.** Используйте закрытый тестовый проект UE 5.6
с поддержкой glTF Interchange и включённым Python Editor Script Plugin.
`UE_EDITOR` указывает на исполняемый файл UnrealEditor или UnrealEditor-Cmd,
`UE_PROJECT` — на файл `.uproject`. Выберите новое имя отчёта.
[Запуск скрипта в полном редакторе](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python?application_version=5.6)
через `-ExecutePythonScript` требует графического окружения.

```sh
python3 -B tests/unreal_import.py --preflight "$BUILD_ROOT/import-check" \
  --editor "$UE_EDITOR" --project "$UE_PROJECT" --report "$BUILD_ROOT/unreal-import.json"
```

Запуск ограничен 20 минутами. Успех требует завершения редактора без ошибки
и нового полного отчёта с `mode=editor`. Хеши пяти файлов в процессе
редактора должны совпасть с хешами предварительной проверки. Итоговый
JSON содержит версию UE, виртуальную папку проекта, хеши входных файлов,
число мешей, клипы и измерения корня.
[AnimPoseExtensions](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AnimPoseExtensions?application_version=5.6)
считывает шесть поз каждого клипа с шагом в 20% длительности.
Для каждой анимированной кости ноги на `Walk` сравниваются шесть углов
локального поворота относительно начальной позы (`leg_degrees`). В GLB
между ключами используется сферическая интерполяция по кратчайшей дуге.
Имена сопоставляются без учёта регистра. Допуск для каждого угла равен
большему из 2° и 5%. Это предварительный порог до запуска UE 5.6.
Хотя бы один угол должен превышать 0,52°. Для проверки оси и направления отчёт
хранит также относительные кватернионы `leg_xyzw` в системе родителя
(`q(t) × inverse(q(0))`) и начальные локальные смещения костей `leg_cm`.
В пяти тестовых файлах анимация смещения есть только у корня.
По смещениям ног независимо от вращений выбирается одна из 48 перестановок
осей со сменой знаков. Норма ошибки по всем смещениям должна быть не
больше 5% нормы исходных смещений. При отсутствии единственного решения
проверка завершается ошибкой. Произвольный поворот локальных базисов
импортёром этот тест не поддерживает.

При отражении системы координат векторная часть кватерниона получает
дополнительный минус. Угловое расстояние между относительными вращениями
сравнивается с тем же допуском, что и амплитуда. Эквивалентные записи
`q` и `−q` дают нулевое расстояние. Проверка не выявляет расхождения
между отсчётами. Для сопоставления нужны новые отчёты с обоими полями.
На `Walk` и `Idle`
допустим горизонтальный уход менее 1 мм. Для `WalkRootMotion`
сравнивается смещение от начальной позиции в плоскости XZ в GLB
с XY в UE по каждому из шести отсчётов. Допуск равен большему из 5%
и 0,5 см. Для длительности клипа принят допуск 1/30 с. Оба допуска
выбраны для этого теста с учётом возможного пересэмплирования.
Направление, вид материалов и контакт стоп оцениваются отдельно.

Для интерактивного импорта в открытом тестовом проекте UE5 с поддержкой glTF
и плагином Python задайте перед запуском редактора переменные окружения
`GENESIS_SDK` и `GENESIS_GLB` для корня SDK и каталога с этими пятью файлами.
В Python-консоли редактора выполните

```python
import os, runpy
check = runpy.run_path(os.path.join(os.environ["GENESIS_SDK"], "tests", "unreal_import.py"))
folder = check["import_set"](os.environ["GENESIS_GLB"])
```

[Сценарий](../tests/unreal_import.py) создаёт новую папку содержимого
`/Game/Genesis_<id>` с отдельной подпапкой для каждого файла.
[AssetImportTask](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AssetImportTask?application_version=5.6)
сохраняет импорт без замены существующих ресурсов. Новый набор остаётся
в проекте для осмотра, в том числе при неполном импорте. Для повторной
проверки без записи вызовите `check["verify_set"](folder)`. Сравнение масштаба с исходными GLB выполняет только запуск из командной строки.
[EditorAssetSubsystem](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorAssetSubsystem?application_version=5.6)
загружает объекты из подпапок. Проверяются тип меша и назначенные материалы,
для дерева отсутствие клипов, для каждого животного свой скелет и связь
с ним трёх клипов положительной длины. Имена клипов должны совпасть
с `Idle`, `Walk`, `WalkRootMotion` или иметь префикс через подчёркивание.
В просмотре анимации дополнительно убедитесь, что
на `Walk` двигаются кости ног, на `Idle` животное остаётся на месте, а
`WalkRootMotion` продвигает корень. Запишите версию редактора и импортёра,
имя файла, полученные клипы, предупреждения и снимок позы при отклонении.

## Ограничения

- USDZ пишется с текстовым слоем `.usda` внутри (спецификация это разрешает; Quick Look на iOS
  предпочитает `.usdc` и может потребовать конвертации `usdcat`).

- Летуны на SDF-мешере не укладываются в бюджет (крылья, см. `docs/morph-runtime.md`) и в
  `world` выходят трубками; пловцы — тоже.
- Трубки перекрываются в суставах: для крупного плана нужен SDF-меш или ретопология.
- Особи одной линии отличаются только размером, длиной ног и окраской (`Lineage.h` `look`):
  экспорт даёт тело линии, масштаб и оттенок задаёт игра.
- Дерево «canopy» Земли — 34 м по плану яруса: это реальный масштаб, не ошибка единиц.
