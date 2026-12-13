# GENESIS · Земля как контрольный опыт

Цель исследования — проверить, какие наблюдаемые переходы в истории Земли можно воспроизвести по физическим условиям, запасам элементов и взаимодействиям популяций. **Пока модель не воспроизводит земную хронологию и не предсказывает возникновение разумной жизни.** Сценарии для других планет остаются проверками гипотез.

| Проверка | Наблюдение или контроль | Результат |
| --- | --- | --- |
| [Вертикальная структура атмосферы](atmosphere-audit.md) | [12 широтных зон](../research/atmospheric-physics/results/metrics.csv), [разделение потоков](../research/atmospheric-physics/results/toa.csv), опыт с площадью | В отдельном сезонном расчёте поверхность холоднее NCEP на 8,73 K. Ошибки отражения и уходящего теплового излучения частично компенсируются. |
| [Химия холодного океана](cold-ocean.md) | [12 сценариев](cold-ocean.csv), [32 расчёта когорт](cold-cohorts.csv) и две эталонные пробы | Без ледовой связи регион 47 впервые даёт нуль на шаге 297. В отдельной модели до шага 512 сохраняется живая масса. |
| [Межпланетная проверка](../research/planetary-validation/README.md) | 14 тел Солнечной системы и 19 экзопланет | При увеличении площади и запасов газа в десять раз с теми же давлением и концентрацией температура меняется на 7,395 K. |
| [Солёность и доступная энергия](coupled-ocean.md) | [24 варианта](coupled-ocean.csv) и шесть повторов схемы 21 в каждом режиме | Без обратной связи льда в регионе 47 вода остаётся жидкой. Расчёт химии выходит за границу применимости на шаге 101, целая численность обнуляется на шаге 106. |
| [Отражение света и исчезновение популяций](radiation-population.md) | [Шесть пар сценариев](radiation-population.csv), [четыре масштаба численности](../research/population-resolution/summary.csv) | Даже без ледовой связи разница температур превышает 22 K. Без газообмена целая численность обнуляется за три шага до потери воды. |
| [Атмосфера, сезонность и pH](earth-season.md) | [1 565 проб A16N](a16n-errors.csv), [32 широтные полосы](seasonal-comparison.csv) | На отдельном рейсе MAE pH снизилась с 0,15303 до 0,00888. Для сезонного эксперимента проверены парциальные давления, орбитальный поток и доступность жидкой воды. |
| [Независимая проверка](independent-benchmarks.md) | [391 проба](ps94-errors.csv), [288 опытов](paired-sites.csv), два реанализа температуры | Среднее смещение pH +0,1326. На шаге 512 схема 20 теплее современной Земли примерно на 13,5 K, схема 21 холоднее на 20 K. |
| [Океан и независимые очаги](earth-ocean.md) | [161 запуск](earth-ocean.csv), [газообмен и заселение](earth-ocean.svg), [препятствия для многоклеточности](multicell-limits.md) | В 12 из 64 районов возникла популяция. В шести опытах с несколькими очагами два из них дали независимые популяции. До конца ни одна не сохранилась. |
| [Региональная химия и время процессов](earth-processes.md) | [143 прогона](earth-processes.csv), [64 источника](process-regions.svg), [баланс углерода и работы](processes.svg) | На одной планете в 24 из 64 опытов появилась популяция. В 18 она сохранилась до конца. |
| [От первой копии до заселения океана](prebiotic.md) | [107 историй](prebiotic.csv) с отключением сборки, отбором и передачей углерода. [Проверка 96 параметров](prebiotic-gaps.md) | В 16 базовых историях все группы вымерли. При вдвое меньшей подвижности коры выжили во всех 16 случаях, изменился и район заселения. |
| [Первичная продукция без света](origins-cycle.md) | [52 прогона](origins-cycle.csv) и [графики](origins.svg) с гидротермальным водородом, циклами N и S, мембранами и кислородом океана | В 16 парах без фотосинтеза биомасса появилась только при высвобождении H₂. При ограниченном запасе она может исчезнуть. |
| [Ранние экосистемы](early-ecosystems.md) | [15 вариантов и четыре контроля](early-ecosystems.csv) по возрасту присутствия жизни, связанному азоту и O₂ | Все 15 вариантов прошли проверку по возрасту Дрессера. Ни один не воспроизвёл современный O₂. |
| [Углерод, дыхание и вулканические газы](carbon.md) | [60 прогонов](carbon.csv) и [графики](carbon.svg) с раздельным учётом шести живых групп, детрита и захоронения | В 16 парах новый поток снижает конечный O₂. При одном из значений seed после двух извержений O₂ дважды падает до нуля. Базовый подъём происходит слишком поздно. |
| [От наследования к пищевой сети](complexity.md) | [40 прогонов](complexity.csv) и [графики](complexity.svg) для восьми профилей, пяти клеточных ролей и шести групп | При включённой пищевой сети первичные потребители появились во всех 16 парных опытах, хищники в пяти. Во всех парах снизился итоговый O₂. |
| [Древняя Земля](ancient-earth.md) | [60 комбинаций](ancient-earth.csv) и восемь проверок с другими начальными условиями | Подбор дал один подъём O₂ около 2,32 млрд лет назад. Спады и современная доля кислорода не воспроизведены. |
| [Эволюционные переходы](transitions.md) | [Хронология кислорода](oxygenation.csv), местные запасы P, [частоты маркера и доли стратегий](transitions.svg) | В базовом опыте свободный O₂ устойчиво превышает порог примерно на 1,09 млрд лет позже земного ориентира. Разделение труда достигает 20 %, до потребителей модель не доходит. |
| [Циркуляция и расселение](circulation.md) | 48 опытов с миграцией, ростом коры, [ветром, осадками и океаническим теплообменом](circulation-atlas.svg) | На последнем шаге с миграцией занято 59 из 64 районов, без миграции 56. Поток тепла 51,755 ТВт превышает современный земной ориентир. |
| [Недра, атмосфера и климат](earth-system.md) | 64 прогона, раздельный нагрев коры и мантии, три газовых источника и [карты температур и воды](climate-atlas.svg) | При базовом переносе тепла весь произведённый O₂ поглощён железом и водородом. При более сильном переносе часть O₂ остаётся свободной. |
| [Калибровка и история Земли](earth-reconstruction.md) | 12 321 тепловая пара, 1001 настройка атмосферной утечки, [карты материков](continent-atlas.svg) и отдельный шаг для коротких событий | Тепловой поток 46,449 ТВт. Все 34 допустимые тепловые модели завышают температуру архейской мантии и пропускают криогенные оледенения. |
| [Геологическая эволюция](planet-history.md) | 53 опыта с эволюцией звезды, недр, атмосферы и льда | Базовый опыт даёт 29,016 ТВт теплового потока, чрезмерно долгое оледенение и нулевой остаток O₂. |
| [Удары и извержения](pulses.md) | 18 опытов с раздельным изменением света, нагрева, P, CO₂ и H₂ | При одинаковом количестве H₂ конечный O₂ зависел от времени поступления. Различие исчезало с отключением окисления H₂. |
| [Геохимия Земли](earth-geochemistry.md) | 5 контролей и 100 вариантов с разным запасом железа и мощностью фотосинтеза | В 45 вариантах свободный O₂ отсутствовал до шага 208 включительно. Ни один из них не воспроизвёл поздний максимум выше 25 %. |
| [Исходная шкала без геологических поглотителей](earth-time.md) | Настройка по современному O₂, проверка на архее | 210 074 ppm сейчас при цели 209 500. В архее свыше 70 000 ppm при оценке менее 0,21 ppm. Равномерная шкала отвергается. |
| [Земные биомы](earth-biomes.md) | 363 полевые оценки на 278 площадках. Страна прогноза исключается из настройки | Ошибка 707,6 г/м² в год. У климатической модели Miami 569,2. Требуется улучшение. |
| [Передача опыта](intelligence.md) | Сохраняется ли улучшение решения при смене поколений | На шаге 256 критерий выполнен. Без передачи он не выполняется. Действия и планировщик заданы заранее. |
| [Химические балансы](redox.md) | Сохраняются ли атомы и сходится ли расчёт свободной энергии | [Контроли](intelligence-controls.csv) проверяют 19 сценариев в двух режимах. Сходимость баланса проверяет реализацию, точность модели требует внешних наблюдений. |

### Состав и реакции

[Справочник](element-properties.md) охватывает все 118 элементов. [Таблица покрытия](element-coverage.csv) показывает, какие данные реально доступны. В столбце `earthModel` единица означает, что элемент имеет специальные правила в исходном опыте `intelligence`. Это 11 элементов. В опыте `geochemistry` для всех 118 предусмотрен [учёт переноса](element-cycle.md), для фосфора действует отдельный цикл. Коэффициенты переноса задают допущения опыта.

- `elements` показывает атомные запасы, доступность, [связанные минералами атомы](minerals.md) и остаток после начального распределения. Доля доступного вещества задаётся независимо от его общего количества.
- `chemistry` предоставляет две независимые диагностики. В [водном каталоге](speciation.md) 946 уравнений для 67 элементов. Можно оценить [отклонение от равновесия](equilibrium.md) при известных активностях. Для [ионизации свободных атомов](ionization.md) есть 98 основных значений, 10 оценочных и 10 пробелов. Активности и скорости реакций автоматически из инвентаря не следуют.
- `intelligence` использует [три растворителя](solvents.md), [конечный химический резервуар](redox.md), [ограничения Mg и Fe](cofactors.md) и [четыре условные стратегии](biochemistry.md). Сценарий начинается без популяций. Полный каталог равновесий не используется как кинетическая сеть. Биомасса и наследуемые признаки не входят в атомный баланс резервуара.

### Воспроизведение

```sh
"$BUILD_ROOT/native/specimens0" '{}' --elements
"$BUILD_ROOT/native/specimens0" '{"symbol":"C"}' --chemistry
"$BUILD_ROOT/native/specimens0" '{"interval":1}' --intelligence
"$BUILD_ROOT/native/specimens0" '{"interval":1}' --geochemistry
"$BUILD_ROOT/native/specimens0" '{"interval":1}' --planet-history
"$BUILD_ROOT/native/specimens0" '{"mapInterval":128}' --earth-history
"$BUILD_ROOT/native/specimens0" '{"sourceRegion":47,"sourceRegion2":53,"chemicalCapacity":80,"interval":1}' --earth-ocean
python3 examples/earth_ocean.py "$BUILD_ROOT/native/specimens0"
python3 tests/check_earth_ocean.py "$BUILD_ROOT/native"
"$BUILD_ROOT/native/specimens0" '{"sourceRegion":47,"interval":1}' --earth-processes
python3 examples/earth_processes.py "$BUILD_ROOT/native/specimens0"
python3 tests/check_earth_processes.py "$BUILD_ROOT/native"
"$BUILD_ROOT/native/specimens0" '{"interval":1}' --earth-prebiotic
python3 examples/prebiotic.py "$BUILD_ROOT/native/specimens0"
python3 examples/prebiotic_chart.py "$BUILD_ROOT/native/specimens0"
python3 examples/prebiotic_inputs.py "$BUILD_ROOT/native/specimens0"
python3 tests/check_prebiotic.py "$BUILD_ROOT/native"
"$BUILD_ROOT/native/specimens0" '{"lightPermille":0,"interval":1}' --earth-origins
python3 examples/origins_cycle.py "$BUILD_ROOT/native/specimens0"
python3 examples/early_ecosystems.py "$BUILD_ROOT/native/specimens0"
python3 tests/check_origins_cycle.py "$BUILD_ROOT/native"
"$BUILD_ROOT/native/specimens0" '{"seed":8,"interval":1}' --earth-carbon
python3 examples/carbon.py "$BUILD_ROOT/native/specimens0"
python3 tests/check_carbon.py "$BUILD_ROOT/native"
"$BUILD_ROOT/native/specimens0" '{"mapInterval":256}' --earth-complexity
python3 examples/complexity.py "$BUILD_ROOT/native/specimens0"
python3 examples/ancient_earth.py "$BUILD_ROOT/native/specimens0"
"$BUILD_ROOT/native/specimens0" '{"mapInterval":256}' --earth-transitions
python3 examples/transitions.py "$BUILD_ROOT/native/specimens0"
"$BUILD_ROOT/native/specimens0" '{"mapInterval":256}' --earth-circulation
python3 examples/circulation.py "$BUILD_ROOT/native/specimens0"
"$BUILD_ROOT/native/specimens0" '{"mapInterval":256}' --earth-system
python3 examples/earth_system.py "$BUILD_ROOT/native/specimens0"
python3 examples/earth_calibration.py "$BUILD_ROOT/native/specimens0"
python3 examples/planet_trials.py "$BUILD_ROOT/native/specimens0"
python3 examples/oxygen_trials.py "$BUILD_ROOT/native/specimens0"
python3 tests/check_intelligence.py "$BUILD_ROOT/native"
python3 tests/check_chemistry.py "$BUILD_ROOT/native"
python3 examples/earth_time.py "$BUILD_ROOT/native/specimens0" --check
python3 examples/earth_biomes.py "$BUILD_ROOT/native/specimens0"
```

Дальше нужно сопоставить приток восстановителей, первичную продукцию и захоронение углерода с независимыми данными для разных сред. Для исследования когнитивной эволюции потребуется проверка на новых задачах без готового алгоритма планирования. [Сопоставление с ExoGaia, COPSE, Avida и другими проектами](related-research.md).

[Исследования пути от неживой материи до разума](full-chain-research.md).
