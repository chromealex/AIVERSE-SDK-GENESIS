# Планета целиком: `genesis_globe` и `examples/atlas/orbit.js`

Генератор рисует планету по числам модели, просмотрщик показывает её с орбиты и непрерывно спускается к
грунту, до сантиметров. Детали привязаны к месту на планете: при спуске они только добавляются.

```sh
genesis_globe '{"planet":"toi-700d"}' OUT                                         # 2–3 МБ, 3–8 с
genesis_globe '{"planet":"earth"}' OUT --relief examples/planets/earth-relief.bin  # материки по измерениям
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

Наблюдать поверхность экзопланет нельзя: подпись `view.caption` каждый раз говорит, что условно. У Земли
рельеф измерен (NASA, 8 бит, шаг 24,8 м; береговая линия по маске суши, глубины по палитре ETOPO1), климат,
леса и облака посчитаны моделью.

| Планета | По измерениям | Источник (USGS Astrogeology, общественное достояние) |
|---|---|---|
| Марс | рельеф | MGS MOLA DEM, 463 м; в карте шаг 10 км, высоты через 8 м |
| Марс | цвет поверхности, полярные шапки | Viking Global Color Mosaic, 925 м; в карте шаг 5 км |
| Венера | рельеф | Magellan Global Topography, 4641 м; 8 % пробелов закрыты соседними высотами |

Мозаика Viking сдвинута в синий, поэтому тон восстановлен по красному каналу: светлые и тёмные области
измерены, оттенок подобран. Поверхность Венеры из космоса не видна: с орбиты показаны облака, их рисунок
условный (тёмные рукава от экватора, полосы, светлые полярные воротники), контраст ближе к ультрафиолетовым
снимкам, чем к глазу. Всё мельче шага карт нарисовано.

## Карты

| Файл | Содержимое |
|---|---|
| `globe.json` | числа планеты: радиус, воздух, звезда, доли моря, льда, облаков, цвета грунта и листьев |
| `height.bin` | высоты 2048 × 1024, `int16`: метры / 2 над морем, метры / 8 под ним; разности по строке, zlib |
| `life.jpg` | деревья, травы, лёд |
| `ground.jpg` | рыхлый песок, тёплый месяц, тон грунта |
| `clouds.jpg` | плотные облака, перистые |
| `color.jpg` | измеренный цвет поверхности, корень из отражения; только с `--color` |

Проекция равнопромежуточная: первая строка у северного полюса, слева 180° з. д. У приливно захваченной
планеты звезда стоит над 0° с. ш., 0° в. д.

`src/Globe.h`: плиты и пояса гор на столкновениях, реки размывают рельеф (stream power, Braun & Willett 2013);
у малых сухих миров вместо плит щиты, рифт и кратеры. Дождь приходит от моря, облака вытянуты ветром ячеек и
циклонов. Это только картинка: в симуляцию ничего не возвращается, результат не зависит от числа потоков.

## Просмотрщик

На живых планетах у земли стоят деревья и трава: место, размер и цвет берутся из карт и плана растений модели.
Сами растения построены в Blender (`tools/blender/foliage.py`, `plants.py`): лиственные, хвойные, пальмы и кусты в
трёх степенях подробности, листья сняты в бесцветный атлас, цвет даёт план планеты. Файлы лежат в папке `plants/`
рядом с `orbit.js` (2,6 МБ) и загружаются только при спуске ниже 90 км; другое место задаёт `plants` в настройках.

```sh
python3 tools/blender/plants.py WORK --web examples/atlas/plants   # нужен пакет bpy; около 3 минут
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
Облака с высоты больше 130 км — один слой с восемью октавами деталей, ниже — объёмные.

Плавность на настоящей видеокарте меряет `node tools/bench/orbit_descent.mjs --maps earth/globe`: он сам открывает
Chrome, спускается колесом до травы и печатает время кадра на каждой высоте.

Картинка обработана, как снимок: баланс белого частично убирает цвет звезды и воздуха, вид из космоса
очищен от части дымки, издалека рельеф подчёркнут тенью.

## Ограничения

- Карта грубее 20 км: заливы, острова и долины меньше этого нарисованы, даже на Земле.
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
