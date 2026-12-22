# Сайт GENESIS

Адрес: <https://chromealex.github.io/AIVERSE-SDK-GENESIS/genesis/>. Главная, [атлас планет](atlas.md) (`genesis/atlas/`)
и страница TOI-715 b ([showcase.md](showcase.md), `genesis/toi-715b/`). Корень адреса занимает
[лунная демка](lunar-web/README.md), её файлы сайт не трогает.

## Собрать и опубликовать

```sh
npm i three@0.160.0 gltfpack gsap                      # в папке вне репозитория, ниже она NODE
python3 examples/atlas.py --bin "$BUILD_ROOT/genesis" --out atlas --three NODE/node_modules/three examples/planets/atlas.json
python3 examples/site.py --atlas atlas --out site --three NODE/node_modules/three \
  --gltfpack NODE/node_modules/gltfpack/cli.js --gsap NODE/node_modules/gsap --showcase page
python3 -m http.server                            # посмотреть: http://127.0.0.1:8000/site/
python3 examples/site.py --out site --publish     # в ветку gh-pages, только папка genesis/
```

Список планет сайта: `examples/planets/atlas.json` (id каталога или запрос со своим `slug`, он же адрес
страницы). Атлас из 11 планет с 1024 прогонами считается 6–7 минут на 4 ядрах, сборка сайта — 10 секунд.
После правок модели заново запускайте все шаги: главная берёт числа и картинки из атласа.

`gltfpack` сжимает 196 моделей с 212 до 46 МБ, имена костей остаются: по ним страница красит части тела.
Three.js лежит на самом сайте, без CDN. `--publish` не переписывает историю ветки и останавливается, если
меняется что-то вне `genesis/`.

## Главная

`examples/site/`: `index.html`, `home.css`, `home.js` и 3D-прогулка `diorama.js`. Страница идёт как один день на планете: ночь
на орбите, рассвет, полдень, снова ночь. Всё, что можно посчитать, берётся из атласа через `site.js`:

- толщина заголовка следует за тяжестью планеты: 0,25 g — самый тонкий шрифт, 4 g — самый жирный;
- «Тяжесть лепит тело»: масса и строение одного земного травоядного из `sliders` атласа, картинки тел из атласа, размер
  картинки по кубическому корню из массы. Вид задан в `SLIDER` (`examples/site.py`); если модель его больше не выводит, сборка
  остановится и попросит выбрать другой;
- прогулка: самые крупные травоядное, хищник и летун каждой планеты с животными, их походка и скорость, человек 1,78 м.
  Небо, почва и расстановка условные, о чём сказано на странице. Без WebGL вместо сцены картинки;
- листья: `leafColor` и `pigments.peakNm` самого распространённого широколистного растения;
- зона обитаемости: те же полиномы Kopparapu 2014, что в `src/Exoplanet.h`.

Движение: GSAP и ScrollTrigger (бесплатная лицензия GreenSock), лежат на сайте в `lib/`, в репозиторий не входят. Без `--gsap`
страница та же, только неподвижна. `prefers-reduced-motion` выключает анимацию и останавливает прогулку.

Страницу TOI-715 b `site.py` берёт готовой и меняет ей стиль, шрифт и анимацию на нынешние из `examples/showcase/index.html`; числа
остаются из её сборки.

## Планета с орбиты в шапке

`examples/atlas/space.js` рисует фон шапки атласа, главной и карточек. Если в папке планеты есть
`globe/orbit.jpg`, `atlas.py` ставит ей `globe: true` в `planets.js`: сначала видна эта картинка (планета целиком по
центру, 16:9; `disc` — радиус планеты в долях высоты кадра, по умолчанию 0,4), затем живой вид из `orbit.js`:

```js
const view = await GenesisOrbit.mount(canvas, {maps: "mars/globe/", anchor: {x, y, radius}});  // доли холста, радиус — от высоты
await view.show("earth/globe/"); view.layout(anchor); view.caption; view.dispose();
```

На странице планета только медленно вращается, прокрутка остаётся странице (`interactive: false`). Кнопка «Спуститься к планете»
(`dive` в `GenesisSpace.mount`) открывает планету на всё окно и отдаёт управление через `view.interact(true)`; Escape или
«Вернуться» закрывает. Карты для готового атласа: `python3 examples/atlas.py --bin ... --out atlas --globe-only`
([globe.md](globe.md)).

Пока этих файлов нет, видна только кайма атмосферы. Её толщина и цвет — упрощённая схема по давлению, тяжести,
сухости и температуре звезды из модели, не расчёт рассеяния; поверхность не показана.
