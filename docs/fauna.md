# Контрольный опыт с общим предком

Как меняются пропорции одного травоядного при смене среды? Во всех шести опытах задан план тела оленя. Из внешней 3D-модели ничего не загружается. Скелет, сетка, окраска и петля шага строятся по числам. Четыре ноги и форма черепа — исходные допущения. Этот опыт не проверяет, возникли бы копытные на другой планете.

![Слева направо, сверху вниз — Земля, суперземля, океан, красная звезда, синхронное вращение и другая атмосфера](fauna/worlds.png)

Сценарии в таблице расположены в порядке кадров. У каждого кадра своё приближение. В отчётах указаны размеры в метрах и признаки в миллиметрах. ZIP содержит GLB с 27 костями и клипом Walk, PNG 2048 × 2048 из Renderbench, сцену, студийный фон и JSON.

| Мир | Поколение образца | Особей | Нога, мм | Шея, мм | Высота GLB, м | Скачать |
|---|---:|---:|---:|---:|---:|---|
| [Земля](fauna/earth.json) | 192 | 328 | 811 | 561 | 1,459 | [ZIP](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/fauna/earth.zip) |
| [Суперземля](fauna/superEarth.json) | 192 | 339 | 597 | 437 | 1,290 | [ZIP](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/fauna/superEarth.zip) |
| [Океан](fauna/ocean.json) | 192 | 329 | 471 | 382 | 0,810 | [ZIP](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/fauna/ocean.zip) |
| [Красная звезда](fauna/redStar.json) | 192 | 497 | 810 | 542 | 1,513 | [ZIP](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/fauna/redStar.zip) |
| [Синхронное вращение](fauna/locked.json) | 139 | 1 | 531 | 313 | 1,036 | [ZIP](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/fauna/locked.zip) |
| [Другая атмосфера](fauna/alteredAir.json) | 192 | 331 | 999 | 893 | 2,045 | [ZIP](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/codex/genesis-samples/fauna/alteredAir.zip) |

Строка «Синхронное вращение» и её снимок сделаны до модели обитаемого кольца, когда участок стоял у терминатора при 1 °C ([habitat.md](habitat.md)). Сейчас `locked` даёт 192 поколения, 582 особи, ногу 729 мм и шею 471 мм.

**В нижнем ряду по центру изображена последняя особь.** На шаге 140 популяция исчезает. Метод `fauna` версии 5 возвращает `status=last-survivor`, `generation=139` и `extinctAt=140`. История продолжается до запрошенного поколения 192. Экспорт такого образца требует явного флага.

## Как повторить

Соберите [нативный пример](model.md). Для построения GLB нужны Python и NumPy. Для PNG дополнительно нужны ffmpeg и AIVERSE Renderbench. Выберите новые пути вывода.

```sh
"$BUILD_ROOT/native/specimens0" '{"preset":"ocean"}' --fauna
python3 examples/fauna.py "$BUILD_ROOT/native/specimens0" "$BUILD_ROOT/coastal.glb" --planet '{"preset":"ocean","generations":96}'
python3 examples/fauna.py "$BUILD_ROOT/native/specimens0" "$BUILD_ROOT/fauna" --all --last-survivor --seed 17 --bench "$AIVERSE_BENCH"
python3 tests/fauna_legs.py
python3 tests/check_fauna.py "$BUILD_ROOT/native" "$BUILD_ROOT/fauna"
```

Плагин сообщает `experiment=shared-ancestor` и `bodyPlan=deer`. Параметр `seed` задаёт рисунок покрова. Схема пятен, окраска и связь части размеров с климатом заданы художественными правилами. Шерсть имитируется картами цвета и рельефа. На стыках поверхностей заметны переходы, фотореализм пока не достигнут. Цикл шага проигрывается на месте. Геометрия не влияет обратно на численность.

[Опыт с изменяемым планом тела](origins.md) · [Биосфера](biosphere.md) · [Наследование](fauna-anatomy.md) · [Органы чувств](fauna-head.md) · [Конечности и шаг](fauna-legs.md)

GPU-TWIN: exempt — обработка одной популяции фиксированной размерности по запросу и разовый офлайн-экспорт.
