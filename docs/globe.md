# Планета целиком: `genesis_globe` и `examples/atlas/orbit.js`

Генератор рисует планету по числам модели, просмотрщик показывает её с орбиты и непрерывно спускается к
грунту, до сантиметров. Детали привязаны к месту на планете: при спуске они только добавляются.

```sh
genesis_globe '{"planet":"toi-700d"}' OUT                                         # 2–3 МБ, 3–8 с
genesis_globe '{"planet":"earth"}' OUT --relief examples/planets/earth-relief.bin --color examples/planets/earth-color.jpg --cover examples/planets/earth-cover.jpg  # материки, леса и пустыни по измерениям
genesis_globe '{"planet":"mars"}' OUT --relief examples/planets/mars-relief.bin --color examples/planets/mars-color.jpg
```

`examples/atlas.py` делает это сам для каждой планеты и снимает портрет `globe/orbit.jpg`. С `--globe-only` он
делает только это для уже собранного атласа: `python3 examples/atlas.py --bin BUILD --out atlas --globe-only mars earth`
(имена папок; без имён — все).

## Что из модели, а что условно

| Из модели | Условно (рисунок от зерна `--seed`) |
|---|---|
| Радиус, тяжесть, воздух, дымка и облачный покров, цвет света звезды | Очертания материков, хребтов и кратеров |
| Доля моря и полярных льдов, климат по широтам или вокруг подзвёздной точки | Рисунок облаков и циклонов |
| Где хватает тепла и влаги деревьям и травам, цвет листа, размер кроны | Всё мельче пикселя карты, около 20 км |
| Минералы и цвет грунта, снег, дюны | Тон грунта внутри одной породы |

Венера: крупные формы взяты из высот «Магеллана», всё уже примерно 20 км дорисовано. На равнинах это низкие складки шириной 1,25 км через 10-13 км (средние по
Креславскому и Базилевскому, 1998; где идёт каждая и её высота в десятки метров придуманы), вблизи плиты и щебень, как на снимках «Венер». Дюны стоят только в трёх полях,
у которых есть имена: Аль-Уззы, Менат и Нингаль; высота дюн неизвестна и взята небольшой.

Наблюдать поверхность экзопланет нельзя: подпись `view.caption` каждый раз говорит, что условно. У Земли
рельеф измерен ([ниже](#высоты-земли)), леса, травы, ледники и цвет пустынь сняты спутниками; климат и облака
посчитаны моделью.

| Планета | По измерениям | Источник (карты USGS Astrogeology в общественном достоянии) |
|---|---|---|
| Земля | доли деревьев, трав и льда | ESA WorldCover 2021 v200, 10 м; в карте шаг 20 км. Антарктиды в данных нет, она покрыта льдом |
| Земля | цвет голого грунта | композит Copernicus Sentinel-2 из того же набора; в карте шаг 10 км, под растениями средний цвет почвы |
| Марс | рельеф | MGS MOLA DEM, 463 м; в карте шаг 10 км, высоты через 8 м; просмотрщик на AIVERSE берёт [1,85 км, местами 463 и 232 м](moon-heights.md#марс) |
| Марс | цвет поверхности, полярные шапки | Viking Global Color Mosaic, 925 м; в карте шаг 5 км; просмотрщик на AIVERSE добавляет [светлоту с шагом 1,85 км, у Олимпа 232 м](moon-heights.md#светлота-по-снимкам) |
| Венера | рельеф | Magellan Global Topography, 4641 м; 8 % пробелов закрыты соседними высотами |

Карты Земли собирает `tools/site/earth_cover.py`. Лицензия CC BY 4.0, указывать обязательно: © ESA WorldCover
project 2021 / Contains modified Copernicus Sentinel data (2021) processed by ESA WorldCover consortium.

Мозаика Viking сдвинута в синий, поэтому тон восстановлен по красному каналу: светлые и тёмные области
измерены, оттенок подобран. Поверхность Венеры из космоса не видна: с орбиты показаны облака, их рисунок
условный (тёмные рукава от экватора, полосы, светлые полярные воротники), контраст ближе к ультрафиолетовым
снимкам, чем к глазу. Всё мельче шага карт нарисовано.

## Карты

| Файл | Содержимое |
|---|---|
| `globe.json` | числа планеты: радиус, воздух, звезда, доли моря, льда, облаков, цвета грунта и листьев |
| `height.bin` | высоты 2048 × 1024, `int16`: метры / 2 над морем, метры / 8 под ним; разности по строке, zlib |
| `life.jpg` | деревья, травы, лёд; с `--cover` измеренные |
| `ground.jpg` | рыхлый песок, тёплый месяц, тон грунта |
| `clouds.jpg` | плотные облака, перистые: плоская картина неба |
| `cloud-layer.jpg` | то же небо для объёмных облаков, только на планетах с отдельными облаками: количество (край облака на 0,2), перистые, высота верха в слое. Сам слой в `globe.json`, ключ `clouds`: `baseM`, `topM` (метры над морем), `windMS`, `cells` |
| `color.jpg` | измеренный цвет поверхности, корень из отражения; только с `--color` |

Проекция равнопромежуточная: первая строка у северного полюса, слева 180° з. д. У приливно захваченной
планеты звезда стоит над 0° с. ш., 0° в. д.

`src/Globe.h`: плиты и пояса гор на столкновениях, реки размывают рельеф (stream power, Braun & Willett 2013);
у малых сухих миров вместо плит щиты, рифт и кратеры. Дождь приходит от моря, облака вытянуты ветром ячеек и
циклонов.

Слой облаков считается из климата планеты: основание там, где поднятый воздух доходит до точки росы, верх у
тропопаузы (0,745 температуры грунта). Доля неба под облаками та же, с которой посчитан климат в `src/Exoplanet.h`. Башни стоят
там, где поднимается тёплый влажный воздух, толстые слои вдоль фронтов, низкие пелены над холодной водой; у
приливно захваченной планеты облака собраны под звездой. Ветер меняет направление в каждой ячейке циркуляции (`cells`
на полушарие, 0 у захваченных: одна струя вдоль экватора). Рисунок облаков внутри этих правил условный.

Это только картинка: в симуляцию ничего не возвращается, результат не зависит от числа потоков.

## Высоты Земли

`examples/atlas/heights.js` подгружает измеренные высоты по частям, от грубых к подробным, и `orbit.js` строит на них
грунт. Плитка ждёт свои высоты до 1,5 с, потом печётся по тому, что есть, и плавно меняется, когда они пришли. Без
сети или при сбое остаётся карта `height.bin` с шагом 20 км. На высоте больше 2500 км ничего не загружается.

```js
await view.heightAt(27.988, 86.925);   // {height: 8788, water: null, step: 30, survey: {name: "Everest", height: 8849}}
const earth = GenesisHeights.open({base: "heights/"}); await earth.at(lat, lon);   // то же без просмотрщика
```

`height` — метры над уровнем моря, дно со знаком минус; `water` — уровень воды в этом месте или `null` на суше;
`step` — расстояние между измерениями, метры. Без сети обещание отклоняется. Мельче `step` рельеф дорисован, об этом говорит `view.caption`.

| Где | Источник | Шаг |
|---|---|---|
| Суша от 60° ю. ш. до 60° с. ш. | SRTM, EU-DEM; местами 3DEP, данные Австрии, Норвегии, Канады, Австралии и других | 30 м, местами 2–20 м |
| Арктика | ArcticDEM | 5 м |
| Лёд Антарктиды и Гренландии | Copernicus DEM GLO-90, осреднён | 2 км |
| Дно морей | ETOPO1 | 2 км |
| Сибирь и острова без съёмки точнее | GMTED2010 | 250 м |

Плитки — открытый набор [Terrain Tiles](https://registry.opendata.aws/terrain-tiles) (Mapzen, AWS Open Data), без ключа и
оплаты; браузер берёт их прямо из хранилища AWS, на сайте их нет. [Условия источников](https://github.com/tilezen/joerd/blob/master/docs/attribution.md) требуют
подписи: она в `GenesisHeights.CREDITS` и в `NOTICE`. В папке `examples/atlas/heights/` (3 МБ) лежит то, чего в плитках нет:

- поверхность льда: под Гренландией и Антарктидой в крупных плитках высота скального ложа;
- поправка ArcticDEM: в плитках он отсчитан от эллипсоида, это до 70 м выше уровня моря;
- суша ниже уровня моря, уровни Каспия (−27 м) и Мёртвого моря (−411 м, съёмка 2000 года; сейчас озеро ниже);
- 58 вершин и впадин по геодезическим измерениям: сетка 30 м срезает острую вершину на 5–540 м.

Собирает её и `examples/planets/earth-relief.bin` скрипт `tools/globe/earth_heights.py`.

Сверка: высшая или низшая точка модели у 55 из 58 мест отличается от измеренной не больше чем на 13 м (Винсон
на 55 м, впадины Милуоки и Моллой на 90 м); это работа поправок, сами плитки ниже. Без поправок: Москва 148 м, Лхаса 3652 м, Восток
3492 м (3488), Купол А 4083 м (4093), впадина Ассаль −151 м (−155). Бездна Челленджера −10 935 м задана поправкой, в
ETOPO1 −10 832 м. Проверка без сети: CTest `heights`.

Снег в горах Земли не измерен: его граница посчитана по широте и высоте (около 3 км в Альпах, 5,8 км у Эвереста), потому что модель
климата в средних широтах теплее настоящей.

### Линия берега

Радар и лидар у берега ошибаются: море в плитках стоит от −5 до +5 м. Поэтому в сцене на AIVERSE на Земле линию моря даёт не
высота, а открытая карта: слой `water` темы `base` Overture Maps (OpenStreetMap, ODbL), плитка 11-го уровня, точки через 5 м
(`examples/planet/Shore.h`). Это та же линия, что у городов, поэтому грунт, море, прибой и улицы сходятся на одном берегу.

- Суша по карте стоит выше воды; польдеры ниже моря остаются как были. Радар оставлял у воды уступ в 1–3 м, поэтому низкий берег
  (до 3 м, до 6,5 м всё слабее) сходит к морю песком: 7 см на метр в первых 14 м. **Этот пляж нарисован.** Обрывы и съёмка лидаром остаются как есть.
- Дно от линии уходит вниз: 3 м в 60 м от берега, около 8 м в 240 м, дальше дно ETOPO1. **Этот склон нарисован**, измерена только
  линия; где есть съёмка дна (США, Англия), остаётся она.
- Реки, лагуны и доки, где высота меньше 2 м, полны морской водой; выше 4 м река остаётся рекой карты.
- У рек, проток и доков дно илистое (`Heights::silt()`), и муть уходит до 240 м в море; у лагун песок. Где ил на самом деле, карта не знает: это **правило, а не измерение**.
- Складки, которые рельеф добавляет между измерениями, у кромки почти сходят на нет, и пляж переходит в дно без ступеньки.
  Раньше дно могло обрываться сразу на метр-два, и прибой упирался в ступеньку.
- С высоты больше примерно 30 км и без сети берег прежний, по высотам. Проверка: CTest `planet_ground`.

Не измерено или неточно: озёра показаны как ровная суша на высоте воды; в старом просмотрщике береговая линия у отмелей и лагун гуляет до 2 км;
вулканы и ледники сняты в 2000–2015 годах; выше 85° с. ш. дно по карте с шагом 20 км.

## Просмотрщик

На живых планетах стоят леса, от травы под ногами до горизонта. Их ведёт `examples/atlas/forest.js`, слой рядом с `orbit.js`.

| Что | Откуда |
|---|---|
| Где лес | Доля деревьев из карт модели; рощи и поляны рисованные. Гуще в низинах и у воды, реже на крутых склонах, нет там, где лето холоднее 7 °C |
| Какие деревья | Главный вид, рост, крона и цвет листа из плана растений модели; один-два спутника и возраст условные |
| Ближе 24 крон | Модели в трёх степенях подробности |
| До нескольких километров | Карточки: каждая модель при загрузке снимается с 8 сторон и 3 высот, свет тот же |
| Дальше | Земля сама получает цвет, высоту и неровность крон |

У каждого дерева есть своё место на решётке планеты и свой номер; оно стоит, если номер меньше густоты леса в этом
месте. Поэтому с любой высоты стоят одни и те же деревья. У опушек деревья моложе, между взрослыми растёт подрост.

Дуб, ель и куст сделаны в Terra (движок AIVERSE), пальма и пучки травы в Blender (`tools/blender/foliage.py`,
`plants.py`). Листья бесцветные, цвет даёт план планеты. Файлы лежат в `plants/` рядом с `orbit.js` и загружаются при
спуске ниже 90 км, только нужные виды; другое место задаёт `plants` в настройках.

```sh
npm i meshoptimizer && node tools/plants/decode.mjs trees.glb WORK    # деревья из GLB, который пишет Terra
python3 tools/plants/pack.py WORK examples/atlas/plants
python3 tools/blender/plants.py WORK --web examples/atlas/plants      # пальма и трава; нужен пакет bpy, около 3 минут
```

```js
const view = await GenesisOrbit.mount(canvas, {maps: "earth/globe/", anchor: {x: .5, y: .5, radius: .4}});
await view.show("mars/globe/");
view.layout({x: .7, y: .5, radius: .3});                                    // доли холста, радиус от высоты
view.go({lat: 28, lon: 86, distance: 60000, tilt: 60, heading: 0, hour: 9}); // метры и градусы
view.interact(true);                                                          // отдать управление, false — вернуть на орбиту
view.state(); view.home(); view.caption; view.dispose();
```

`interactive: false` — фон страницы: планета сама медленно вращается, колесо, свайпы и щелчки остаются странице.
С управлением мышь: тащить — вращать, колесо — приближать к точке под курсором, правая кнопка — наклонять. Клавиши: WASD, `+` и
`-`, `J` и `L` двигают звезду, `H` — горизонт, `Home` — обратно на орбиту. На сенсорном экране — один и два пальца.
Если холст ниже окна, колесо прокручивает страницу, пока по холсту не щёлкнули; `wheel: "always"` и `"focus"` задают это явно.

Планета разбита на участки (куб из шести квадродеревьев), каждый участок один раз печёт на видеокарте свои
высоты, нормали и цвет. Октава шума принадлежит длине волны, а не ступени зума, узлы решётки считаются в целых
числах, поэтому камень, кратер или овраг остаётся на месте с любой высоты. Воздух считается по Hillaire (2020) из
рассеяния и дымки модели.

Участки, которые понадобятся на шаг ниже и при повороте, пекутся заранее, пока у видеокарты есть время. Планета после
рывка мышью вращается по инерции. Просмотрщик не ждёт видеокарту: высота грунта приходит через пару кадров, в очереди
стоит не больше двух кадров. Если кадр не успевает, падает число пикселей и новых участков за кадр, рельеф остаётся.

### Кратеры

Форму даёт `craters()` в `orbit.js`, по одному слою размеров на октаву: при вдвое меньшем поперечнике кратеров вчетверо больше, как на древней
поверхности Луны. У каждого свой возраст: свежий глубокий, с острым неровным валом, осыпями на стенках, бугристыми выбросами и светлыми
лучами, старый стёрт до пологой чаши. Край не бывает кругом: его ведут три шума, привязанные к самому кратеру, каждый десятый вытянут косым ударом.
Глубина простой чаши — пятая часть поперечника. Начиная с 18 км на Луне (размер обратен силе тяжести, у ледяных тел в семь раз меньше)
стенки сползают террасами, дно плоское, в середине горка. Воздух не пропускает мелкие тела: на Марсе нет кратеров мельче нескольких
метров, под воздухом Земли мельче двухсот. Там, где рельеф и цвет не измерены, те же кратеры заполняют размеры от 16 до 65 км, между октавами и картой.
Места и возраст этих кратеров условны, измерены только крупные на телах с картой высот. Подробности внутри кратера появляются, когда на них
хватает текселей. Уступы ищет `tools/bench/orbit_ground.mjs`. У астероидов неровный край делает `craters()` в `examples/solar/rock.js`.

Облака с высоты больше 130 км — один слой с восемью октавами деталей, ниже — объёмные.

Плавность на настоящей видеокарте меряет `node tools/bench/orbit_descent.mjs --maps earth/globe`: он сам открывает
Chrome, спускается колесом до травы и печатает время кадра на каждой высоте.

Картинка обработана, как снимок: баланс белого частично убирает цвет звезды и воздуха, вид из космоса
очищен от части дымки, издалека рельеф подчёркнут тенью.

## Грунт вблизи

Всё, что мельче пятидесяти метров, рисует слой `examples/atlas/ground.js`, один на все твёрдые тела. Приближение только добавляет
детали: место каждого камня и зерна взято из решётки на планете, а не из зума.

- **Образцы** сняты с настоящих моделей (`tools/blender/ground.py`): рябь песка, галька, комья почвы, плиты лавы, скала,
  лунный реголит, песчинки, пыль, кристаллы. Они ложатся в трёх размерах: метры, ладонь, монета. Копии повёрнуты и сдвинуты клетка за
  клеткой, поэтому узор не повторяется. Два больших размера входят в сам рельеф (`height.end`): плиты и галька загораживают
  друг друга и бросают тень. Мелкие зёрна добавляет пиксель экрана.
- **Камни** — двенадцать моделей из того же скрипта, от 2 см до 7 м, в пяти степенях подробности. Где лежит камень, насколько там каменисто
  и какой высоты грунт, считает шейдер высот; камера стоит на камне, а не внутри него.
- **Склоны** круче 37° — голая скала, образцы ложатся на них сбоку и не растягиваются.

Что лежит на теле, решает `bodyOf` по `globe.json`:

| Тело | Рыхлое | Обычное | Голое | Откуда |
|---|---|---|---|---|
| Венера | щебень | плиты | плиты | снимки Венеры-9, -10, -13, -14: плиты и камни, мало грунта |
| Марс и сухие миры с воздухом | песок с рябью | галька в пыли | слоистые плиты | снимки марсоходов |
| Живые и влажные миры | песок | почва с трещинами | скала | условно |
| Без воздуха (меньше 60 Па) | реголит | реголит | скала | снимки с Луны |

Другой выбор задаёт `look` в `globe.json`: `{"look": {"loose": "sand", "plain": "pebbles", "bare": "slabs", "stones": [3, 1, 4], "stony": 0.5,
"dust": 0.5, "largest": 4}}` (`stones` — доли угловатых, окатанных и плоских камней). Какой именно камень лежит в точке, нарисовано, а не
измерено.

Файлы лежат в папке `ground/` рядом с `orbit.js` (6,6 МБ); тело берёт из них 3–4 МБ, и только ниже 20 км.

```sh
python3 tools/blender/ground.py examples/atlas/ground   # нужен пакет bpy; около 10 минут, --only sand,rock для части
```

Виды песка, почвы, камня и снега и всё, что мельче сантиметра, берутся из [макроматериалов](macro-materials.md) на основе MACRO движка.

## Вода

Поверхность морей живёт в `examples/atlas/water.js`, рядом с `orbit.js`. Волны считаются из спектра ветровых волн
Elfouhaily (1997) и зыби, преобразованием Фурье на видеокарте, в пяти полосах длин от 2,3 км до сантиметра. Ветер и
тяжесть берутся из `globe.json` планеты. Полоса появляется, когда её волны становятся видны, остальные при этом не
меняются: на подлёте детали только добавляются. Волны, которых ещё не видно, дают шероховатость, от неё с орбиты
получается блик звезды.

Вода отражает небо планеты и преломляет настоящее дно: под мелкой водой видны песок, камни и сетка света. У берега волны
встают, рушатся и оставляют пену и мокрый песок. Камера качается на волнах. Открытое море над глубоким дном не печёт
своих участков, они общие. При «меньше движения» в системе волны стоят. Погружение под воду берёт ту же поверхность:
`glsl.waves`, `waves(view)`, `t.bed`.

Прозрачность воды одна на все планеты (чистый океан), приливов и течений нет, прибой нарисован по глубине, а не решён.

## Ограничения

- Карта грубее 20 км: заливы, острова и долины меньше этого нарисованы везде, кроме Земли.
- У венерианских облаков и глубоких оболочек виден верх облаков, поверхности под оболочкой нет.
- Нужен WebGL 2 с рендером в `float`; без него страница оставляет `orbit.jpg`.

Проверка: CTest `globe_0`, `globe_1`, `globe_parity` (доли моря, льда, леса и облаков, повторяемость, измеренный
рельеф без изменений).

## Layers: ice, stones, seas in files of their own

A part of the ground can live next to `examples/atlas/orbit.js` in its own file. The file is named in `LAYERS` (or in the
view option `layers`), registers itself in `window.GenesisLayers` and brings pieces of GLSL for named slots of the
height, colour and screen shaders, functions that set its uniforms, and its own models for the shadows and the picture.
The contract stands at `LAYERS` in `orbit.js`. After a change to heights run
`node tools/bench/orbit_ground.mjs --maps <planet>/globe`: it finds steps in the ground.

## Animals: `examples/atlas/fauna.js`

Below 9 km a planet whose stage is `animals` shows herds, and birds or other flyers above them. The planet is divided
into cells of about 1.3 km; the number of a cell decides whether a herd lives there, which species and how many, so the
herds stay in place whatever the camera does. A herd needs suitable ground (`life.jpg`, `ground.jpg`), dry and even. The
animals stand on the heights of the tile that is drawn, cast shadows, graze, look round and walk; flyers circle and flap.
`WHO` in `fauna.js` says who lives where.

- **Earth: real species in the lands where they live**: plains zebra, savanna elephant, Masai giraffe, American bison,
  Przewalski's horse, reindeer, red deer, dromedary, guanaco, black kite, turkey vulture. The place of a single herd is
  drawn, not observed; the lands are rough boxes around the ranges.
- **Other planets: the grazer, predator and flyer the model works out** (`atlas.json`), always labelled as computed. The
  model gives sizes, legs, cover and colours. Faces, patterns and feathers are drawn, and `tone` darkens the skin so that
  it fits the light of the scene.
- Mars, Venus and every planet below the stage `animals` stay empty. Life under water is not part of this layer.

`view.fauna.near()` lists the herds in sight with their place on the canvas, `await view.fauna.find(body)` gives a view for
`view.go()`. On the site `examples/site/wildlife.js` makes the button «К животным» and the names from them.

New bodies: `python3 tools/blender/herd_kinds.py OUT`, `python3 tools/blender/herd_birds.py OUT --atlas ATLAS` (both need
`beasts.py` beside them), then `python3 examples/herds.py OUT --gltfpack GLTFPACK` packs them into `examples/atlas/fauna/`
(three levels of detail, poses as bone matrices). CTest `planet_fauna` checks the files and the translations.

### Ice: `examples/atlas/ice.js`

The map says where ice lies and how closely it is packed; the layer draws the rest, by seed: floes from 10 km to a metre
with cliffs of 0.1-0.6 m, leads and young grey ice, pressure ridges of slabs, thermal cracks, sastrugi, ponds of meltwater,
icebergs over water deeper than 60 m; on land crevasses across the slope, icefalls and swept blue ice; below 2 kPa of air
polygons of frozen ground; on moons of ice (`ground.kind` is `ice`) double ridges, rafts and blocks. Grains of a
millimetre are drawn per pixel of the screen below about a metre.

The cells are flat: each size is seen along the axis of its lattice nearest to the zenith, nine neighbours instead of 27, and a
wavy border runs where that axis changes. `node tools/bench/orbit_bake.mjs --maps <planet>/globe` prints what a tile costs.

The heights of the ice take several times as long to build as all other heights, so they are programs of their own: `HEIGHT_FS` once
more under `#define ICE` with `ICE_SEA` and `ICE_LAND` (`heightIce`) or `ICE_CRUST` (`heightCrust`, moons of ice). A tile where the map
has ice asks for its program through the hook `form`, stands bare while it is built aside and is made again by the hook `stale`. New
code of the ice belongs under the same guards, or `height` grows again. Loops run to a multiple of `uIceN` (always 1): with a constant
end the compiler unrolls them into copies.

What differs from cell to cell or from border to border has to fade out where cells meet (`iceFork`): otherwise it is a wall.

## Close to the ground: precision and shadows

A float keeps a height of kilometres to a quarter of a millimetre, and a hand's breadth over the ground that shows. So

- the heights of a tile count from its own level `t.base` (`uBase` in the shaders; the height itself is `t.tex[0]` + `t.base`);
- the waves over 100 m are a parabola through nine points of a tile smaller than 3 m;
- the push of the first two octaves (`warp`) comes in doubles for tiles smaller than 100 m: `cell` and `x` of the slot `height.octave` hold it, `uCell[k]` and `uFrac[k]` are the places without it;
- the ray of a pixel is taken through the near plane: at the far one `w` rounds to zero and the picture was black.

A cascade of the shadows is a box 16 times as deep as it is wide. What stands nearer to the sun is pressed onto its lid
(`flat()` around the vertex shader); own models of a layer do the same: `gl_Position.z=max(gl_Position.z,-gl_Position.w)`.
Ground beside the picture casts too (`this.casters`). The light of the sky (`uSkyE`) carries the colour of the star.

`tools/bench/orbit_webkit.swift` walks down to 2 cm in Safari's engine and fails on a black picture.

## The ground in C++ (examples/planet)

The viewer on AIVERSE draws the same planets with a ground worked out on the processor, in worker threads of the page.
`examples/planet/Tile.h` is the contract: a tile of a cube face, what lies at a point, the class `Surface`.
`examples/planet/Ground.h` is the ground itself, on the lattices of `Noise.h`, `Open.cpp` makes it from the files above. No renderer, no disk, no JSON
library: only the standard library, so it builds for wasm as it is.

- The shapes are those of `orbit.js` and `landforms.js`, on the same lattices and with the same seed: a planet keeps its face.
  Two things are better. Waves wider than a pixel of a measured map are no longer added on top of it, so the shores and
  plains of the Earth and the canyons of Mars stand as measured; and no escarpment runs over level ground.
- Beds of rock with their cliffs lie only where there is air (over 100 Pa), in both viewers: without water, wind and air craters
  grind everything to rubble. On the Moon, Ceres and Mercury they looked like contour lines on a map.
- Finer measured heights come through the class `Survey` (`Ground::measure`): they replace the map, and the drawn relief
  begins below their spacing.
- For the Earth that class is `examples/planet/Heights.h`: the data and the rules of `heights.js` (land 30 m, sea floor and
  polar ice 2 km, lakes at their own level, dry land below the sea, surveyed summits). It does no loading: `wants(tile,n)`
  names the files a tile lacks, the page hands them over with `terrain()` and `sheet()` until the list is empty, and only then
  may the tile be filled. A camera must ask for heights with the step of a mesh that is loaded. A tile on measured heights
  takes 30-45 ms of one core, for it gives the slope together with the height (`Place::east`, `north`); a survey that leaves
  them out is asked for four places more at every point.
- Snow ends where the land says: up the heights, in hollows, on slopes turned from the star (from the point under the star
  on a locked planet), in patches from whole countries to a hand; where the map has no ice, only cold makes snow.
- Craters are uneven: sharp rims, terraces, central peaks, chutes and rays, each with an age of its own.
- Edges of a tile and single places (`height()`) are worked out in doubles from the direction alone, so neighbours meet bit
  for bit. Inside, relief many times wider than the tile comes from every eighth sample, the rest in floats from the tile's
  middle.
- Speed on one core with 128-bit vectors: a tile of 131 x 131 points takes 12-24 ms on the Earth, 20-40 ms on Mars.
- `ctest -R planet_ground` checks that tiles meet, that both ways give one ground, that a closer tile only adds detail and
  that the ground has no steps.
- Small bodies are not round: `Rock.h` (`openRock()`) takes the measured mesh `examples/solar/<body>/shape.bin` of 49 asteroids,
  small moons and comets. Between the points of the mesh the ground is the blend of their tangent planes, so no triangle
  shows; craters, roughness and fields of rubble or fine ground go on down to centimetres and stand along the upright of the
  slope. A tile takes 18-46 ms, a mesh opens in 25-100 ms. `ctest -R planet_rock` checks all the shapes: no holes, volume
  within 3 %, tiles meet.
- Thirteen bodies hang over themselves or stand steep: comets 67P, Halley, Borrelly, Wild 2 and Hartley 2, Arrokoth, Itokawa,
  Toutatis, Eros, Ida, Donaldjohanson, Torifune, Selam. One height in a direction
  cannot tell their necks and hollows, so `tools/solar/fold.py` lays their skin out on a ball without a fold, and a tile is a
  piece of that skin (`Surface::folded()`, `lay()`, `spots()`). Whoever asks what lies in a direction or along a look is answered
  by a ray through the loaded tiles (`Ground::cast()`, `nearest()`, `height()` with the place of the asker).

### Ice

`Ice.h` lays ice on the tiles: floes of the sea (seven sizes from 10 km to 2.5 m, each with its own thickness, a ledge under the
water and an underside), glaciers with crevasses and icefalls, double ridges and rafts on icy moons that still break. Snow covers
the calm middle of an ice sheet, clear ice shows at its rims and on slopes. `Cover::ice` is the share of clear ice above the
water, and of floating ice too small for the mesh below it. A tile under ice costs about one and a half to two times a mountain one.

The crust of an icy moon without air has no drifts and no ripples: hummocks, rounded lumps, cracks of the cold, bowls where ice goes to
vapour, fields of frost, clear ice and dark dust, stains along ridges. `CrustKind` holds the shares, `crustOf` in `Open.cpp` those of Europa,
Enceladus, Ganymede, Callisto, Triton and Pluto. The forms follow Galileo's pictures of 9 to 26 m a pixel (PIA01126, PIA01177, PIA01178):
pairs of ridges with slopes of about 20 degrees, one line in each layer of a lattice of the planet, so that they run on for tens of
kilometres; the wide ones lie on the narrow ones; bands, rafts that drifted, lanes of grooves on Ganymede, bright peaks on Callisto.
Where each of them lies is computed. The colour of a tile is that of its four parts, so levels do not show side by side (`planet_ice`
measures it): what a finer mesh adds must have the mean of zero (`kMean`, `tinge()`). The lines are worked out in doubles
on meshes finer than 0.2 m (`Ground::fill`), or a step stands beside the edge two tiles share; CTest `planet_ice` measures it.

`Blades.h` sets fields of ice blades (penitentes) on a planet: rows from east to west, leaning to the noon sun, in three sizes, each in the
hollows of the larger. Old snow lies on the crests, clear blue ice in the hollows, level beds of dust between. A planet has them when
its numbers ask for it, `"blades": [1500, 560]`: metres from row to row and height of the largest. They stand only where the sun of noon is high,
in fields with open ground between, and for now only on planets without a sea. In nature they grow where ice goes to vapour without melting: metres tall in the Andes
([Claudin et al. 2015](https://doi.org/10.1103/PhysRevE.92.033015)), some 500 m on Pluto ([Moores et al. 2017](https://doi.org/10.1038/nature20779)).
The sizes are given, not computed, and the layer does not check that the air of the planet is thin and dry enough. Check: `planet_blades`.

`examples/world/Crystals.h` hangs diamond dust in the air of a cold planet, small crystals of ice in clear frost: `"crystals": [0.08, 600, 0.3]` in the
planet's `air`: the share of the star's light they scatter on the way straight down, the height they thin out in, metres, and the share of them that are
flat plates falling level. Drawn: the ring at 22° from the star with its red inner edge, the faint one at 46°, and with plates the two false suns, the pillar
through a low star and its mirror image under the horizon. The angles follow from the refraction of ice (Warren and Brandt 2008, doi 10.1029/2007JD009744), and the brightness is laid
over rays traced through hexagonal prisms. The ring lies over near ground too, for the crystals hang before it. Not checked: that the air is
cold enough for ice, that is for whoever gives the numbers. Not drawn: single sparkles, and rings round the second and third sun of a system. The crystals are perfect, so the rings are as clear as on the best days on Earth. No planet of the
site has them yet. Check: `world_crystals`; a still: `CRYSTALS=0.08,600,0.3 AIR=1 SUN_AT=0 genesis_stones_check`.

`Vaults.h` makes vaults of rime: ice that settles out of freezing fog and closes over a hollow from both sides. It is a closed body with an underside, so
that a camera can go under it, and round wells and clefts lead through it from the top. Numbers of `VaultNumbers`: span, rise, thickness, length, how many
wells and clefts and how wide. `VaultShape::widest(gravityG)` is the widest span the ice bears: a parabolic vault under its own weight is pressed with ρgL²/8f at the crown,
however thick it is, and at 0.5 MPa that is 278 m at 0.64 g. `hit()` tells a camera how far the ice is along its way. That fog builds such vaults anywhere is our invention.
**The scene does not draw them yet**: there is the body and its mesh, no layer, no places on a planet. Check: `planet_vaults`.

`Iceberg.h` grows icebergs as closed bodies: tabular, blocky, wedge, dome, pinnacle, arch and small bits, 2 to 600 m long, and tables of up to 7 km.
The water line follows from the weight of the ice against that of the sea, and a berg that would roll over is made lower.
`bergAt()` says which berg a cell of the planet holds, `meshPart()` gives a cube of its mesh for a viewer that refines towards the
eye. Which seas have bergs comes from the ice of the map; their places are drawn, they are not today's icebergs.

Check: `planet_ice` (closed meshes, volume against flotation, parts that fit, the same ice in floats and doubles).

## Posed ground

The request may carry `"globe"` beside `"exoplanet"`: what somebody who makes a planet up sets by hand (`GenesisSystem.posed`, [own-system.md](own-system.md)). `rise`
multiplies the relief, `cratering` the number of craters, `volcanoes` the hot spots and shields (1 is the model's own; lava buries craters), and `soil`, `rock`,
`sand` are linear colours in place of those of the minerals. Ice and lava keep their own colour. Without `globe` the maps are the same to the byte.
`"exoplanet":{"cloudCover"}` sets the share of the sky under the clouds of `cloud-layer.jpg`.

## Планета из одних чисел

Каменные планеты каталога не имеют своих файлов: страница строит их карты при выборе. `examples/world/worlds.json` хранит для каждой строку чисел,
посчитанных полной моделью экзопланет: `globe.json` без того, что решают карты, и `make` со входом генератора.

- `examples/planet/Imagine.h`: `imagine(числа, ширина)` вызывает `src/Globe.h` и отдаёт те же данные, что `genesis_globe` пишет в файлы. Те же числа
  дают ту же планету на любой машине; у планет атласа зерно прежнее.
- В `ground.wasm`: `world_imagine`, `world_imagined`, `world_imagined_size`, `world_imagined_drop`. В `world.js`: `imagine(числа)`; работает отдельный
  воркер, который потом закрывается и забирает свою память. Ширина 1024, на телефоне 512.
- `python3 tools/world/worlds.py --bin BUILD` считает файл заново после правки модели или каталога (около 10 минут) и в конце вызывает `tools/world/showers.mjs`: осадки из состава воздуха ([weather.md](weather.md#осадки-из-состава-воздуха)).
- Грунт горячее 700 °C светится сам: доля к свету звезды по закону Планка, у расплава тёмная корка с трещинами. На ночной стороне этого свечения пока нет.
- Проверка `planet_imagine` (CTest): голый камень, лава, суша со льдом и сплошной океан.

Радиус, масса, орбита и звезда измерены или оценены в архиве NASA; воздух, тепло и доля моря посчитаны; где лежат материки, горы и кратеры, никто не
знает, они нарисованы по зерну. Страница обязана это говорить.

### Уникальные места

На планете, которую никто не видел, поверх грунта климата стоят редкие места: `examples/planet/Vistas.h`, слой `Surface` прямо над `Ground`. Готовых
карт и файлов у них нет. Планета делится на клетки около 85 км, в клетке не больше одного места; какое и где, решают зерно и сама земля: уклон,
близость моря, тепло, зелень, сушь.

| Слово | Место | Образец на Земле |
| --- | --- | --- |
| `towers`, `bay` | известняковые башни над равниной и над морем | Гуйлинь, Халонг |
| `buttes` | столовые горы | Долина монументов |
| `canyon`, `loops` | каньон с уступами, петли реки в нём | Большой каньон, Подкова |
| `cone`, `caldera` | одинокий вулкан над озером, озеро в кальдере | Фудзи, Крейтер |
| `valley`, `horn` | долина, вырезанная льдом, и острый пик | Йосемити, Маттерхорн |
| `hoodoos`, `stripes` | каменные столбы, цветные холмы | Брайс, Чжанъе |
| `dunes`, `playa` | море дюн, дно высохшего солёного озера; встают только там, где о них попросили в `vistas` | Руб-эль-Хали, Уюни |
| `braids` | река рукавами по гальке между лесистыми склонами | Аляска |
| `gate` | проём между горами, в котором садится звезда | вечер в горах |

- Каждое место составлено как картина: одна главная форма, меньшие рядом, вода или поляна впереди и точка, с которой это видно целиком.
- Вулкан `cone` извергается, если планета ещё горячая ([как решается](volcanoes.md#действующие-вулканы-суши)). Край кратера рваный, стены обвалены, дно без складок к середине.
- Только для выдуманного рельефа: `Vistas::suits` отказывает Земле, телам с измеренным рельефом или цветом и телам меньше 1000 км в радиусе.
- `"seed"` длиннее 2^53 пишут строкой: браузер округляет такие числа, а с другим номером получается другая планета. `genesis_globe` делает это
  сам, списки проверяет `tests/seeds.py` (`--fix` исправляет их после слияния).
- `"vistas": "canyon,buttes"` рядом с `seed` в числах планеты: названные виды выпадают вчетверо чаще, но земля всё равно должна им подходить.
- У `gate` взгляд идёт на запад или восток, как садится звезда в равноденствие; в списке есть `sun: [широта, долгота]`, куда её поставить, чтобы диск стоял
  целиком над дальним хребтом и лесом на нём (очень широкий — наполовину): `Vistas::skyline` смотрит на 140 км вперёд. Закрывает ли звезду планета-хозяйка или луна, отвечает
  `view.free(id, {lat, lon}, sun)`, от 0 до 1; страница берёт проём, где звезда свободна. На планете, которая всегда повёрнута к звезде одной стороной, такие места лежат у края дня, и звезда там стоит всегда. Размер и
  цвет диска не подбираются: они следуют из звезды и орбиты.
- У места нет своего края. Насколько далеко оно тянется, решает шум четырёх размеров (`shape()`, поле `own`), и сходит оно на нет на разном расстоянии. Краску, породу и
  растения место даёт только рядом со своими формами: каждый вид ставит `Form::tint` по близости к стене, руслу или гребню, дальше остаётся земля как была. Новому виду
  нельзя красить весь круг: сверху будет видно пятно.
- Стены `valley`: контрфорсы и ниши сдвигаются от слоя к слою, поэтому ни одна трещина не идёт от края до подножия (`split` зависит от высоты), кулуары (`gully`) кончаются
  осыпями, полки дают `ledges()`. Зелень на скале ставит `Form::moss`, породу `Form::granite`. Гладкая стена с полосами цвета вдоль склона издали похожа на ткань. Формы
  мельче 60 м (складки, трещины, снег на полках) добавляет шейдер, `cragged()` в `Ground.h`; в высоты их не кладите.
- Места не рассыпаны ровно. Долины, пики и проёмы стоят в горных поясах, вулканы у их краёв, каньоны и столовые горы на старых плато, башни на известняке, и внутри этих
  областей держатся группами. На планетах без моря (`ranged` в `Ground.h`) пояса гор проводит сам грунт: линии длиной в тысячи километров, между ними пустые равнины.
- Реки (`examples/planet/Rivers.h`): см. [ниже](#реки).
- Озёра рисует грунт, как озёра Земли (`Cover::lake`); замёрзшие покрыты льдом. Вода и стены посчитаны в double, плитки сходятся.
- Страница: `await view.vistas(id, count)` отдаёт список `{kind, tall, water, lat, lon, distance, tilt, heading, sun?}`, его можно передать в `view.go`. Сайт
  делает из него карточки мест, по одной на вид.
- Проверка `planet_vistas` (CTest). Снимок без браузера: `examples/world/vistas_check.cpp`.

#### Реки

Река здесь не лента, а рельеф: `Rivers::stream` и `Rivers::arms` дают высоту дна над уровнем воды, вода стоит там, где высота ниже нуля. Поэтому край воды,
острова, косы и заводи получаются сами, и ни одно место не похоже на другое.

- `stream`: одно русло. На повороте вода прижата к внешнему берегу, там глубоко и берег крут; внутри поворота отмель. Между поворотами перекаты: мельче,
  шире, с пеной. `calm` = 0: горная река среди гальки (каньон, долина); 1: медленная река равнины, полная вода, песок внутри излучин, заросшие берега (`towers`).
- `arms`: много рукавов (`braids`): два главных, остальные уже, местами пересыхают; они сходятся и расходятся, между ними косы с протоками.
- На грубой сетке русло не уже 3/4 шага, поэтому издалека река не рвётся и не обрывается на краю плитки.
- Каждая река откуда-то берётся и куда-то приходит. У места (`Vista::Course`) вода выходит из-под каменного уступа, её уровень посчитан вдоль всей линии и только падает,
  в устье озеро; где почти ничего не растёт, оно солёное. Рукава выходят из большого озера.
- В областях (`Regions::river`) уровень задаёт дно долины: на водоразделе начинаются два ручья, в котловине озеро, меньшая река кончается в большей. В мороз
  река идёт подо льдом, а где горная страна кончается, растекается по гальке и просачивается. Дно долины лежит на уровне реки, поэтому насыпей под ней нет.
- Большие валуны редки (около 14 на гектар дна, до 1 м), пена за ними идёт по течению. Россыпь камней другого слоя (`Scree.h`) в воду не кладётся.
- Рисование: `Cover::shoal` (сколько света доходит до дна), `flow` (куда течёт), `froth` (пена). Рабочий кладёт их в листы плитки, а `Ground.h` рисует дно сквозь
  воду, рябь, которая едет по течению, и пену. Телефон рисует то же без ряби.
- Проверка `planet_rivers` (CTest): ширина меняется, вода нигде не прерывается и на грубой сетке, в дне нет ступенек, камней мало. `planet_courses`: у рек мест есть исток и устье, 72 реки областей
  пройдены вниз по течению, ни одна не лезет вверх, не обрывается и не идёт по насыпи.
- Снимок без браузера: `stones_check.cpp`, `VISTA="LAT LON X Y TX TY"` ставит камеру в метрах от середины места.
- Чего нет: разливов по времени года, водопадов на реках, рек Земли по этим правилам.

#### Области вокруг мест

Место не стоит одно посреди равнины: вокруг него на сотни километров тянется земля того же рода (`examples/planet/Regions.h`, вызывается из `Vistas`).

| Область | Вокруг каких мест | Что в ней |
| --- | --- | --- |
| каньоны | `canyon`, `loops` | сеть долин четырёх порядков (около 120, 40, 13 и 5 км между ними), ступени пластов, реки на дне двух старших |
| столовые горы | `buttes` | плато с заливами и мысами, перед ними останцы всё мельче |
| глиняные холмы | `hoodoos`, `stripes` | гребни пяти размеров, полосы пластов |
| каменный лес | `towers`, `bay` | башни трёх размеров рядами, на суше и в море |
| солончаки | `playa` | цепочки белых впадин с рваными берегами, пыль вокруг |
| горы | `valley`, `horn` | троги с отвесными стенами, уступами и расщелинами, реки, боковые долины, гребни |

- Сила области меняется медленно, поэтому считается в узлах сетки в 3 км (12 км для грубых плиток) и сглаживается между ними. Узлы привязаны к сторонам куба, так что
  соседние плитки сходятся бит в бит. Плитки с шагом больше 6 км областей не считают: первая картинка с орбиты стоит столько же, сколько без них.
- Область держится у места до 130 км, у места из `kept` до 420 км, дальше решают провинции: старые плато и известняки лежат там же, где для мест. Границы сдвинуты
  шумом, прямых линий и кругов нет.
- Внутри самого места область молчит: лагеря, кнопки и дно долин остаются на своей высоте. Перед `gate` остаётся свободный проход к звезде.
- Слово `ranges` в `vistas` ставит горные пояса по всей планете с морями (так у Пандоры). Без него они не ставятся: на планетах с животными пояс поднял бы их места на километры.
- `Vistas::country(d)` говорит, сколько области в точке, от 0 до 1. Проверка: `planet_vistas`.
