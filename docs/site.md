# Сайт GENESIS

Адрес: <https://chromealex.github.io/AIVERSE-SDK-GENESIS/genesis/>. Главная, [атлас планет](atlas.md) (`genesis/atlas/`)
и страница TOI-715 b ([showcase.md](showcase.md), `genesis/toi-715b/`). Корень адреса занимает
[лунная демка](lunar-web/README.md), её файлы сайт не трогает.

## Собрать и опубликовать

```sh
npm i three@0.160.0 gltfpack                      # в папке вне репозитория, ниже она NODE
python3 examples/atlas.py --bin "$BUILD_ROOT/genesis" --out atlas --three NODE/node_modules/three examples/planets/atlas.json
python3 examples/site.py --atlas atlas --out site --three NODE/node_modules/three \
  --gltfpack NODE/node_modules/gltfpack/cli.js --showcase page
python3 -m http.server                            # посмотреть: http://127.0.0.1:8000/site/
python3 examples/site.py --out site --publish     # в ветку gh-pages, только папка genesis/
```

Список планет сайта: `examples/planets/atlas.json` (id каталога или запрос со своим `slug`, он же адрес
страницы). Атлас из 11 планет с 1024 прогонами считается 6–7 минут на 4 ядрах, сборка сайта — 10 секунд.
После правок модели заново запускайте все шаги: главная берёт числа и картинки из атласа.

`gltfpack` сжимает 196 моделей с 212 до 46 МБ, имена костей остаются: по ним страница красит части тела.
Three.js лежит на самом сайте, без CDN. `--publish` не переписывает историю ветки и останавливается, если
меняется что-то вне `genesis/`.

## Планета с орбиты в шапке

`examples/atlas/space.js` рисует фон шапки атласа, главной и карточек. Если в папке планеты есть
`globe/orbit.jpg`, `atlas.py` ставит ей `globe: true` в `planets.js`: сначала видна эта картинка (планета целиком по
центру, 16:9; `disc` — радиус планеты в долях высоты кадра, по умолчанию 0,4), затем живой вид из `orbit.js`:

```js
const view = await GenesisOrbit.mount(canvas, {maps: "mars/globe/", anchor: {x, y, radius}});  // доли холста, радиус — от высоты
await view.show("earth/globe/"); view.layout(anchor); view.caption; view.dispose();
```

Пока этих файлов нет, видна только кайма атмосферы. Её толщина и цвет — упрощённая схема по давлению, тяжести,
сухости и температуре звезды из модели, не расчёт рассеяния; поверхность не показана.
