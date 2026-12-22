# Источники карт, орбит и имён

Сайт публикует этот файл вместе с данными. Как всё собрано: `docs/solar.md`.

| Что | Откуда и кто | Условия |
| --- | --- | --- |
| Меркурий, Луна, Ио, Европа, Ганимед, Каллисто, Мимас, Энцелад, Тефия, Диона, Рея, Титан, Япет, Тритон, Плутон, Харон, Церера: мозаики и высоты | USGS Astrogeology, NASA, JPL, APL, SwRI, DLR | общественное достояние |
| `jupiter/color.jpg` | Askaniy Anpilogov, 2018, по снимкам NASA / JPL-Caltech / SSI / SwRI / MSSS / ASI / INAF / JIRAM / Björn Jónsson (CelestiaContent); усилен контраст, сглажены полюса | CC BY 3.0 |
| `saturn/color.jpg` | Askaniy Anpilogov, 2019, по снимкам NASA / JPL-Caltech / Björn Jónsson (CelestiaContent); усилен контраст, сглажены полюса | CC BY 3.0 |
| `saturn/rings.png` | профили цвета и прозрачности колец, Björn Jónsson, по данным «Вояджеров» и «Кассини»; ослаблен цветной шум | свободно с указанием автора |
| `uranus/color.jpg`, `neptune/color.jpg` | `tools/solar/ice.py`: цвет посчитан по спектрам E. Karkoschka (PDS, gbat_0001, doi:10.17189/2bp8-k793), широты и места облаков из литературы, рисунок облаков свой | числа: общественное достояние; карты наши |
| `uranus/rings.png`, `neptune/rings.png` | `tools/solar/ice.py`: радиусы, ширины, эксцентриситеты и оптические толщины из литературы (docs/ice-giants.md); у Нептуна толщина умножена на 10 | числа |
| `sun/color.jpg` | Ruslan Kabatsayev, 2025, по снимкам SDO / HMI (Stellarium); уменьшена | CC BY-SA 4.0, этот файл тоже |
| Миранда, Ариэль, Умбриэль, Титания, Оберон: карты | ItzImcool, 2024–2026, Paul Schenk, 2020, NASA / JPL / Ted Stryk, у Умбриэля ещё Phil Stooke, 2006 (CelestiaContent); повёрнуты к северу МАС, усилен контраст, неснятая половина продолжена | CC BY-SA 4.0, эти карты (`miranda`, `ariel`, `umbriel`, `titania`, `oberon`: `globe/color.jpg`) тоже |
| Веста: высоты и мозаика | Dawn, NASA / JPL-Caltech / UCLA / MPS / DLR / IDA, USGS Astrogeology | общественное достояние |
| Формы (`shape.bin`) Фобоса и Деймоса | Ernst et al., 2023, <https://doi.org/10.1186/s40623-023-01814-7> | CC BY 4.0 |
| Формы Паллады, Гигеи, Юноны | Vernazza et al., 2021, A&A 654, A56 | CC BY 4.0 |
| Форма Психеи | Michael K. Shepard et al., 2021, Planet. Sci. J. 2, 125 | CC BY 4.0 |
| Формы Никты и Гидры | Simon Porter, 2021 | CC BY 4.0 |
| Форма Итокавы; форма и карта Рюгу | Gaskell et al.; Watanabe et al., 2019; Yokota et al., 2021, Planet. Sci. J. 2, 177; Askaniy Anpilogov, 2026; ISAS / JAXA | CC BY 4.0 |
| Форма и карта кометы Чурюмова — Герасименко | ESA / Rosetta / NAVCAM; карта: ItzImcool, 2026, ESA / Rosetta / MPS for OSIRIS Team MPS / UPD / LAM / IAA / SSO / INTA / UPM / DASP / IDA | форма CC BY-SA 3.0 IGO, карта CC BY-SA 4.0, наши файлы тоже |
| Формы Пана, Дафниса, Атласа, Прометея, Пандоры, Эпиметея, Януса, Елены, Телесто, Калипсо, Гипериона | Thomas, Joseph, Ansty, NASA PDS | CC0 |
| Формы Фивы и Матильды; Иды; Эроса; Бенну; Лютеции; Тутатиса; Дидима; Аррокота | Stooke; Thomas et al.; Gaskell; OSIRIS-REx Altimetry Working Group; Jorda et al.; Hudson, Ostro, Scheeres; Daly et al.; Porter; всё NASA PDS | CC0 |
| Формы Амальтеи, Лариссы, Протея (Stooke) и Фебы (Gaskell) | NASA PDS, таблицы радиусов из @johnmorrisdotca/wakusei-planets (MIT) | общественное достояние |
| Карта Фебы | NASA / JPL / Space Science Institute, «Кассини» ISS; полюса продолжены в @johnmorrisdotca/wakusei-planets (MIT) | общественное достояние |
| Карты Фобоса, Эроса, Матильды, Никты, Гидры | Askaniy Anpilogov, 2019–2022; первые три по картам P. Stooke, NASA PDS | CC BY 3.0 |
| Карта Бенну | Askaniy Anpilogov, 2023, Lunar and Planetary Laboratory, University of Arizona | CC BY 3.0 |
| Карта Аррокота | Roman Tkachenko, Askaniy Anpilogov, 2023 | CC BY 3.0 |
| Карты Деймоса, Итокавы (Stooke) и Дидима (Daly et al.) | NASA PDS | CC0 |
| Карты Амальтеи, Фивы, Иды, Протея и малых спутников Сатурна, Гипериона | ItzImcool, 2024–2026; у спутников Сатурна по снимкам NASA / JPL-Caltech / Space Science Institute, у Протея NASA / JPL | CC BY 4.0 |
| Карта Лютеции | ItzImcool, 2024, ESA 2010 MPS for OSIRIS Team MPS / UPD / LAM / IAA / RSSD / INTA / UPM / DASP / IDA | CC BY-SA 4.0, наш `lutetia/color.jpg` тоже |
| Что изменено в формах и картах неправильных тел | швы сшиты, грубые формы скруглены, частые прорежены в Blender; карты переведены в серый, подкрашены, выровнена яркость | |
| `rocks.bin`: валуны | сделаны в Blender для GENESIS (`tools/solar/rocks.py`) | как SDK |
| `orbits.json`: спутники, карликовые планеты, астероиды, кометы | NASA / JPL SSD, собрано в @johnmorrisdotca/wakusei-planets (MIT) | числа |
| `small/`: все астероиды и кометы | NASA / JPL Small-Body Database, <https://ssd.jpl.nasa.gov/tools/sbdb_query.html>, по наблюдениям, собранным в Центре малых планет МАС; дата снимка в `small/small.json` | с указанием источника |
| `main.bin` | Minor Planet Center, International Astronomical Union, MPCORB от 21.10.2026. Свежая копия: <https://www.minorplanetcenter.org/iau/MPCORB/MPCORB.DAT>. Заголовок каталога: `MPCORB-header.txt` | условия в заголовке |
| `kuiper.bin` | тела за Нептуном: JPL Small-Body Database (проект Cosmos) | числа |
| `iss`, `hubble`, `lro`, `juno-probe`, `webb` | NASA 3D Resources, <https://github.com/nasa/NASA-3D-Resources>, подготовлены в Blender; крылья и нутро трубы «Хаббла» и мелкая фактура обшивки (`skin.webp`) сделаны для GENESIS | свободно, с указанием NASA |
| `examples/craft/models`: Messenger, Cassini, Galileo, Voyager, Pioneer, Ulysses, Dawn, NEAR, OSIRIS-REx, Rosetta, Deep Impact, Deep Space 1, Stardust, Parker, STEREO, SOHO, ACE, Wind, DSCOVR, Kepler, Spitzer, Juno | NASA 3D Resources, <https://github.com/nasa/NASA-3D-Resources>, подготовлены `tools/craft/nasa.mjs` | свободно, с указанием NASA |
| `examples/craft/models`: Perseverance, Curiosity, Spirit и Opportunity, InSight, Ingenuity, Viking, Mars Odyssey, MGS, MAVEN | NASA 3D Resources, <https://github.com/nasa/NASA-3D-Resources>, поверхность дорисована `tools/craft/mars_skin.py` | свободно, с указанием NASA |
| `examples/craft/models`: остальные аппараты | сделаны в Blender для GENESIS (`tools/craft/far.py`) | как SDK |
| `examples/craft/<тело>.json`: траектории `path` | JPL Horizons, <https://ssd.jpl.nasa.gov/horizons>, `tools/craft/paths.py` | с указанием источника |
| `live/` на сайте | CelesTrak и JPL Horizons, <https://ssd.jpl.nasa.gov/horizons>, обновляются раз в сутки | с указанием источника |
| `satellites.bin`, `satellites.txt` | CelesTrak, <https://celestrak.org>, по данным U.S. Space Force через Space-Track.org, снимок 17.10.2026 | с указанием источника |
| `examples/atlas/climate.js`: температура воздуха Земли | ERA5 за 1990–2019, Copernicus Climate Change Service / ECMWF, климатология WeatherBench 2, `tools/reproduce/air_temperature.py`. Contains modified Copernicus Climate Change Service information | CC BY 4.0, с указанием источника |
| `names.json` | переводы имён из Stellarium; недостающие русские имена добавлены | имена |
| Названия деталей поверхности | IAU Gazetteer of Planetary Nomenclature, USGS | общественное достояние |

## Ночное небо

- Млечный Путь (`examples/atlas/milkyway.jpg`): «Milky Way 360 equirectangular rendering with foreground stars removed», Kevin Loch (Kevinmloch, bsrender), по каталогу Gaia EDR3, ESA/Gaia/DPAC. CC BY-SA 4.0, изменён: сглажен в тёмных местах, цвет ослаблен, уменьшен.

## Места катастроф на Земле

- Поиск MH370 (`examples/world/traces.txt`): осмотренное дно, дуга и находки из [mh370-open-search-map](https://github.com/lilani-dk/mh370-open-search-map), CC BY 4.0, внутри данные Geoscience Australia, CC BY 4.0; контуры упрощены.
- «Челленджер» и «Колумбия»: отчёты комиссии Роджерса (1986) и CAIB (2003), общественное достояние США.
- Земля в местах землетрясений (`examples/world/plots`): изменённые данные Copernicus Sentinel-2 (2025–2026), классы [ESA WorldCover 2021](https://esa-worldcover.org) (© ESA WorldCover project, содержит изменённые данные Copernicus Sentinel), CC BY 4.0. Планы построек из Overture Maps (© OpenStreetMap contributors, ODbL).
