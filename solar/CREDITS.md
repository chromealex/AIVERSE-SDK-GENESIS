# Источники карт, орбит и имён

Наша собственная работа на сайте: код под PolyForm Noncommercial 1.0.0, модели, картинки и тексты под CC BY-NC 4.0. Продавать их нельзя, за коммерческим разрешением обращайтесь через [GitHub](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues). Граница по папкам: [LICENSE](https://github.com/chromealex/AIVERSE-SDK-GENESIS/blob/main/LICENSE). Чужие работы ниже остаются на своих условиях.

Сайт публикует этот файл вместе с данными. Как всё собрано: `docs/solar.md`. Полный список для SDK: [NOTICE](../../NOTICE).

Файлы с пометкой CC BY-SA и ODbL
и после наших правок остаются под той же лицензией. Названия и логотипы GENESIS и AIVERSE лицензией не отдаются.

## Солнечная система

| Что | Откуда и кто | Условия |
| --- | --- | --- |
| Меркурий, Луна, Ио, Европа, Ганимед, Каллисто, Мимас, Энцелад, Тефия, Диона, Рея, Титан, Япет, Тритон, Плутон, Харон, Церера: мозаики и высоты | USGS Astrogeology, NASA, JPL, APL, SwRI, DLR | общественное достояние |
| Цвет Плутона | «Новые горизонты», MVIC, снимок [в естественных цветах](https://planetary.s3.amazonaws.com/web/assets/pictures/20200113_933_BIG_P_COLOR_2_TRUE_COLOR1_1980.jpg): NASA / JHUAPL / SwRI / Alex Parker | снимки NASA, с указанием авторов |
| `jupiter/color.jpg` | Askaniy Anpilogov, 2018, по снимкам NASA / JPL-Caltech / SSI / SwRI / MSSS / ASI / INAF / JIRAM / Björn Jónsson (CelestiaContent); усилен контраст, сглажены полюса | CC BY 3.0 |
| `saturn/color.jpg` | Askaniy Anpilogov, 2019, по снимкам NASA / JPL-Caltech и карте Björn Jónsson (CelestiaContent); усилен контраст, сглажены полюса | CC BY 3.0 |
| `saturn/rings.png` | прозрачность: покрытие Беты Центавра кольцами 18.08.2008, Cassini UVIS, NASA PDS, Ring-Moon Systems Node, [COUVIS_8001](https://pds-rings.seti.org/cassini/uvis/) (Colwell et al., 2010, Astron. J. 140, 1569); оттенок: мозаика [PIA08389](https://science.nasa.gov/photojournal/expanse-of-ice/), NASA / JPL / Space Science Institute, ослаблен; яркость задана нами по плотности кольца | свободно, с указанием источника |
| `uranus/color.jpg`, `neptune/color.jpg` | `tools/solar/ice.py`: цвет посчитан по спектрам E. Karkoschka (PDS, gbat_0001, doi:10.17189/2bp8-k793), широты и места облаков из литературы, рисунок облаков свой | числа: общественное достояние; карты наши |
| `uranus/rings.png`, `neptune/rings.png` | `tools/solar/ice.py`: радиусы, ширины, эксцентриситеты и оптические толщины из литературы (docs/ice-giants.md); у Нептуна толщина умножена на 10 | числа |
| `haumea/rings.png`, `quaoar/rings.png`, `chariklo/rings.png` | `tools/solar/small_rings.py`: радиусы, ширины и плотности по покрытиям звёзд, Ortiz et al., 2017; Pereira et al., 2023; Morgado et al., 2021; слабые части колец Квавара умножены на 10 | числа |
| Облако Оорта | расстояния: Vokrouhlický et al., 2019, [arXiv 1909.10366](https://arxiv.org/abs/1909.10366); точки расставлены расчётом | числа |
| Зодиакальный свет | Leinert et al., 1998, [A&AS 127, 1](https://doi.org/10.1051/aas:1998105); рассеяние Hong, 1985; граница пыли по «Пионеру-10», Hanner et al., 1974 | числа |
| `sun/color.jpg` | Ruslan Kabatsayev, 2025, по снимкам SDO / HMI (Stellarium); уменьшена | CC BY-SA 4.0, этот файл тоже |
| Миранда, Ариэль, Умбриэль, Титания, Оберон: карты | ItzImcool, 2024–2026, Paul Schenk, 2020, NASA / JPL / Ted Stryk, у Умбриэля ещё Phil Stooke, 2006 (CelestiaContent); повёрнуты к северу МАС, усилен контраст, неснятая половина продолжена | CC BY-SA 4.0, эти карты (`miranda`, `ariel`, `umbriel`, `titania`, `oberon`: `globe/color.jpg`) тоже |
| Веста: высоты и мозаика | Dawn, NASA / JPL-Caltech / UCLA / MPS / DLR / IDA, USGS Astrogeology | общественное достояние |
| Формы (`shape.bin`) Фобоса и Деймоса | Ernst et al., 2023, <https://doi.org/10.1186/s40623-023-01814-7> | CC BY 4.0 |
| Формы Паллады, Гигеи, Юноны | Vernazza et al., 2021, A&A 654, A56 | CC BY 4.0 |
| Форма Психеи | Michael K. Shepard et al., 2021, Planet. Sci. J. 2, 125 | CC BY 4.0 |
| Формы Никты и Гидры | Simon Porter, 2021 | CC BY 4.0 |
| `moons.json`: размеры, оси, цвета и вращение малых спутников | Grav et al., 2015 (NEOWISE); Denk & Mottola, 2019 (Cassini ISS); Graykowski & Jewitt, 2018; Hedman et al., 2020; Karkoschka, 2001 и 2003; остальное JPL и Minor Planet Center, часть чисел по таблицам Википедии; весь список в начале `tools/solar/moons.py` | факты; форма, грунт и значки `moons/` рассчитаны нами |
| Межзвёздные гости: орбиты, размеры, периоды | NASA / JPL Small-Body Database; Mashchenko, 2019; Jewitt & Seligman, 2022; Jewitt et al., 2020; снимки ядра 3I/ATLAS «Хабблом» (arXiv 2601.21569) | числовые факты |
| Хвосты комет: длина у Галлея, Борелли, Чурюмова — Герасименко | ESO, 1986 (eso8607); arXiv astro-ph/0201067; Snodgrass et al., 2017 (arXiv 1705.10539). У Темпеля 1, Вильда 2 и Хартли 2 оценка GENESIS | числовые факты |
| `moons.json`: Орк, Хаумеа, Квавар, Макемаке, Гун-гун, Эрида, Седна, их спутники, орбиты Диморфа и Селама, Дактиль | Brown & Schaller, 2007; Holler et al., 2021; Proudfoot et al., 2024; Ortiz et al., 2017; Braga-Ribas et al., 2025; Brown & Butler, 2018 и 2023; Kiss et al., 2019; Parker et al., 2016; Pál et al., 2012; Daly et al., 2023; Richardson et al., 2024; Belton et al., 1996. Числа взяты по статьям Википедии о каждом теле | факты; форма, грунт и значки `moons/` рассчитаны нами |
| `moons.json`: Орк, Хаумеа, Квавар, Макемаке, Гун-гун, Эрида, Седна, Харикло, Хирон, Салация, Варуна, Варда, Иксион, Мани, их спутники, орбиты Диморфа и Селама, Дактиль | Brown & Schaller, 2007; Holler et al., 2021; Proudfoot et al., 2024; Ortiz et al., 2017; Braga-Ribas et al., 2025; Brown & Butler, 2018 и 2023; Kiss et al., 2019; Parker et al., 2016; Pál et al., 2012; Daly et al., 2023; Richardson et al., 2024; Morgado et al., 2021; Ortiz et al., 2023; Lellouch et al., 2013; Souami et al., 2020; Levine et al., 2021; Rommel et al., 2023; часть чисел по страницам Википедии; Belton et al., 1996. Числа взяты по статьям Википедии о каждом теле | факты; форма, грунт и значки `moons/` рассчитаны нами |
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
| Формы кометы Галлея и Гаспры | Phil Stooke, по снимкам «Джотто», «Вег» и «Галилео», NASA PDS | общественное достояние |
| Формы комет Темпеля 1 и Хартли 2 | T. Farnham, P. Thomas, NASA PDS Small Bodies Node, по снимкам Deep Impact, Stardust-NExT и EPOXI | общественное достояние |
| Форма кометы Вильда 2 (снятая сторона) | NASA PDS Small Bodies Node, модель по снимкам навигационной камеры Stardust, версия 2.1; неснятая сторона сделана для GENESIS | общественное достояние |
| `borrelly/shape.bin` | сделана для GENESIS (`tools/solar/rocks.py`) по размерам и изгибу со снимков Deep Space 1, NASA / JPL | CC BY-NC 4.0 |
| Форма Штейнса; форма и карта Диморфа до удара | Jorda et al.; Daly et al., 2023; NASA PDS. Кратер Диморфа сделан для GENESIS по первым снимкам «Геры» | CC0 |
| Карта Штейнса | ItzImcool, ESA / Rosetta / MPS for OSIRIS Team MPS / UPD / LAM / IAA / RSSD / INTA / UPM / DASP / IDA | CC BY-SA 4.0, наш `steins/color.jpg` тоже |
| Карта Гаспры | ItzImcool, по снимкам «Галилео», NASA / JPL | CC BY 4.0 |
| Формы и карты Динкинеша и Селама | ItzImcool, domi9, по снимкам «Люси», NASA / Goddard / SwRI / Johns Hopkins APL | CC BY 4.0 |
| Форма Дональдджохансона; его карта | DLR; ItzImcool, по снимкам «Люси», NASA / Goddard / SwRI / Johns Hopkins APL | форма CC0, карта CC BY 4.0 |
| Формы и карты Торифунэ и Камоалевы | ItzImcool, по снимкам ISAS / JAXA и опубликованному снимку «Тяньвэнь-2», CNSA; карта Камоалевы нарисована | CC BY 4.0 |
| Что изменено в формах и картах неправильных тел | швы сшиты, грубые формы скруглены, частые прорежены в Blender; карты переведены в серый, подкрашены, выровнена яркость | |
| `rocks.bin`: валуны | сделаны в Blender для GENESIS (`tools/solar/rocks.py`) | CC BY-NC 4.0 |
| `orbits.json`: спутники, карликовые планеты, астероиды, кометы | NASA / JPL SSD, собрано в @johnmorrisdotca/wakusei-planets (MIT) | числа |
| `small/`: все астероиды и кометы | NASA / JPL Small-Body Database, <https://ssd.jpl.nasa.gov/tools/sbdb_query.html>, по наблюдениям, собранным в Центре малых планет МАС; дата снимка в `small/small.json` | с указанием источника |
| `main.bin` | Minor Planet Center, International Astronomical Union, MPCORB от 21.10.2026. Свежая копия: <https://www.minorplanetcenter.org/iau/MPCORB/MPCORB.DAT>. Заголовок каталога: `MPCORB-header.txt` | условия в заголовке |
| `kuiper.bin` | тела за Нептуном: JPL Small-Body Database (проект Cosmos) | числа |
| `iss`, `hubble`, `lro`, `juno-probe`, `webb` | NASA 3D Resources, <https://github.com/nasa/NASA-3D-Resources>, подготовлены в Blender; крылья и нутро трубы «Хаббла» и мелкая фактура обшивки (`skin.webp`) сделаны для GENESIS | свободно, с указанием NASA |
| `examples/craft/models`: Messenger, Cassini, Galileo, Voyager, Pioneer, Ulysses, Dawn, NEAR, OSIRIS-REx, Rosetta, Deep Impact, Deep Space 1, Stardust, Parker, STEREO, SOHO, ACE, Wind, DSCOVR, Kepler, Spitzer, Juno | NASA 3D Resources, <https://github.com/nasa/NASA-3D-Resources>, подготовлены `tools/craft/nasa.mjs` | свободно, с указанием NASA |
| `examples/craft/models`: Perseverance, Curiosity, Spirit и Opportunity, InSight, Ingenuity, Viking, Mars Odyssey, MGS, MAVEN | NASA 3D Resources, <https://github.com/nasa/NASA-3D-Resources>, поверхность дорисована `tools/craft/mars_skin.py` | свободно, с указанием NASA |
| `examples/craft/models`: остальные аппараты | сделаны в Blender для GENESIS (`tools/craft/far.py`) | CC BY-NC 4.0 |
| `examples/craft/<тело>.json`: траектории `path` | JPL Horizons, <https://ssd.jpl.nasa.gov/horizons>, `tools/craft/paths.py` | с указанием источника |
| `live/` на сайте | CelesTrak и JPL Horizons, <https://ssd.jpl.nasa.gov/horizons>, обновляются раз в сутки | с указанием источника |
| `satellites.bin`, `satellites.txt` | CelesTrak, <https://celestrak.org>, по данным U.S. Space Force через Space-Track.org, снимок 17.10.2026 | с указанием источника |
| `examples/atlas/climate.js`: температура воздуха Земли и водяной пар над ней | ERA5 за 1990–2019, Copernicus Climate Change Service / ECMWF, климатология WeatherBench 2, `tools/reproduce/air_temperature.py`. Contains modified Copernicus Climate Change Service information | CC BY 4.0, с указанием источника |
| `examples/atlas/gases.js` и `air` в `bodies.json`: состав атмосфер, только числа | Планетные справки NASA (nssdc.gsfc.nasa.gov/planetary/factsheet); воздух Земли выше 86 км: U.S. Standard Atmosphere 1976; Марс: Trainer et al. 2019 (Curiosity); Титан: Niemann et al. 2010 («Гюйгенс»); Юпитер: Niemann et al. 1998 (зонд «Галилео»), <https://public.websites.umich.edu/~atreya/Articles/1998_Chemical_Comp_Measurements.pdf>; разброс гелия Сатурна: <https://arxiv.org/abs/2304.09215> и работы, на которые она ссылается | факты, с указанием источника |
| `examples/world/seasons/earth.bin`: снег, лёд моря, влага почвы и тепло Земли по месяцам | ERA5 за 2016–2025, Copernicus Climate Change Service / ECMWF, копия ARCO-ERA5, `tools/seasons/pack.py`. Contains modified Copernicus Climate Change Service information 2026; ни Европейская комиссия, ни ECMWF за это использование не отвечают | CC BY 4.0, с указанием источника |
| `examples/world/silt/earth.bin`: цвет воды у берегов и в озёрах Земли | © ESA WorldCover project 2021 / Contains modified Copernicus Sentinel data (2021) processed by ESA WorldCover consortium; снимок RGBNIR, вычтены блики и дымка, `tools/silt/pack.py` | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| Положения материков Земли в прошлом (`examples/planets/earth-plates.*`) | Cao et al. 2024, Geoscience Frontiers 15, 101922, [Zenodo](https://doi.org/10.5281/zenodo.13628813), изменены: мелкие плиты присоединены к соседним | CC BY 4.0 |
| Средняя температура Земли за 480 млн лет (`HEAT` в `examples/atlas/time.js`) | Judd et al. 2024, Science 385, eadk3705, [PhanDA](https://github.com/EJJudd/PhanDA), взяты медианы по ярусам | CC BY 4.0 |
| Рельеф Земли в прошлом (`examples/planets/earth-past.png`) | Scotese & Wright 2018, PaleoDEM, [Zenodo](https://doi.org/10.5281/zenodo.5460860), изменён: уменьшен и перенесён на сегодняшние места | CC BY 4.0 |
| `names.json` | названия из [Wikidata](https://www.wikidata.org/wiki/Wikidata:Licensing) (`tools/solar/names.txt`); большая часть русских имён задана нами | CC0 1.0 |
| Возраст лунных морей (шкала возраста) | счёт кратеров: Hiesinger et al. 2000, 2003, 2010, 2011 | числа из научных статей |
| Названия деталей поверхности | IAU Gazetteer of Planetary Nomenclature, USGS | общественное достояние |

## Ночное небо

- Млечный Путь (`examples/atlas/milkyway.jpg`): «Milky Way 360 equirectangular rendering with foreground stars removed», Kevin Loch (Kevinmloch, bsrender), по каталогу Gaia EDR3, ESA/Gaia/DPAC. CC BY-SA 4.0, изменён: сглажен в тёмных местах, цвет ослаблен, уменьшен.

## Места катастроф на Земле

- Поиск MH370 (`examples/world/traces.txt`): осмотренное дно, дуга и находки из [mh370-open-search-map](https://github.com/lilani-dk/mh370-open-search-map), CC BY 4.0, внутри данные Geoscience Australia, CC BY 4.0; контуры упрощены.
- «Челленджер» и «Колумбия»: отчёты комиссии Роджерса (1986) и CAIB (2003), общественное достояние США.
- Земля в местах землетрясений (`examples/world/plots`): изменённые данные Copernicus Sentinel-2 (2025–2026), классы [ESA WorldCover 2021](https://esa-worldcover.org) (© ESA WorldCover project, содержит изменённые данные Copernicus Sentinel), CC BY 4.0. Планы построек из Overture Maps (© OpenStreetMap contributors, ODbL).
- Звёзды общей сцены (`examples/world/data/stars.bin`): каталог [HYG 4.1](https://github.com/astronexus/HYG-Database), David Nash. CC BY-SA 4.0, наш файл тоже.
- Другие галактики (`examples/world/galaxies/galaxies.bin`): обзор 2MRS (Huchra и др., 2012) и каталог близких галактик (Караченцев и др., 2013) через NASA HEASARC, позиционные углы из [OpenNGC](https://github.com/mattiaverga/OpenNGC) (Mattia Verga). CC BY-SA 4.0, наш файл тоже. Дальше края каталога галактики нарисованы.
- Звёздные скопления (`examples/world/clusters.json`, `examples/world/clusters/`): звёзды и движения из [Gaia DR3](https://www.cosmos.esa.int/gaia), ESA/Gaia/DPAC; массы, размеры и плотность шаровых скоплений из [базы Хольгера Баумгардта](https://people.smp.uq.edu.au/HolgerBaumgardt/globular/) (Baumgardt, Hilker 2018; Baumgardt, Vasiliev 2021); доля металлов из [каталога Уильяма Харриса](https://physics.mcmaster.ca/~harris/mwgc.dat) (Harris 1996, издание 2010 года); яркие звёзды из HYG 4.1. CC BY-SA 4.0, наши файлы тоже.
- Туманности (`examples/world/nebulae/`): снимки ESA/Hubble, NOIRLab и ESO, CC BY 4.0, изменены: звёзды убраны, свет разложен по объёму, глубина нарисована по форме из [исследований](https://github.com/chromealex/AIVERSE-SDK-GENESIS/blob/main/docs/nebulae.md). [Туманность Ориона](https://esahubble.org/images/heic0601a/): NASA, ESA, M. Robberto (STScI/ESA) and the Hubble Space Telescope Orion Treasury Project Team; [Столпы Творения](https://esahubble.org/images/heic1501a/): NASA, ESA/Hubble and the Hubble Heritage Team; [Туманность Розетка](https://noirlab.edu/public/images/noirlab2424a/): CTIO/NOIRLab/DOE/NSF/AURA. Image processing: T.A. Rector (University of Alaska Anchorage/NSF NOIRLab), D. de Martin & M. Zamani (NSF NOIRLab); [Туманность Тарантул](https://esahubble.org/images/heic1206a/): NASA, ESA, ESO, D. Lennon and E. Sabbi (ESA/STScI), J. Anderson, S. E. de Mink, R. van der Marel, T. Sohn, and N. Walborn (STScI), N. Bastian (Excellence Cluster, Munich), L. Bedin (INAF, Padua), E. Bressert (ESO), P. Crowther (Sheffield), A. de Koter (Amsterdam), C. Evans (UKATC/STFC, Edinburgh), A. Herrero (IAC, Tenerife), N. Langer (AifA, Bonn), I. Platais (JHU) and H. Sana (Amsterdam); [Туманность Меропы](https://noirlab.edu/public/images/noao-m45/): NOIRLab/NSF/AURA/T.A. Rector (University of Alaska Anchorage), R. Cool (University of Arizona) and WIYN; [Туманность Кольцо](https://esahubble.org/images/heic1310a/): NASA, ESA, and C. Robert O’Dell (Vanderbilt University); [Туманность Кошачий Глаз](https://esahubble.org/images/heic0414a/): ESA, NASA, HEIC and The Hubble Heritage Team (STScI/AURA); [Туманность Бабочка](https://esahubble.org/images/heic0910h/): NASA, ESA and the Hubble SM4 ERO Team; [Крабовидная туманность](https://esahubble.org/images/heic0515a/): NASA, ESA and Allison Loll/Jeff Hester (Arizona State University). Acknowledgement: Davide De Martin (ESA/Hubble); [Остаток взрыва Кассиопея A](https://esahubble.org/images/heic0609a/): NASA, ESA, and the Hubble Heritage (STScI/AURA)-ESA/Hubble Collaboration. Acknowledgement: Robert A. Fesen (Dartmouth College, USA) and James Long (ESA/Hubble); [Туманность Вуаль](https://noirlab.edu/public/images/noao1209a/): T.A. Rector (University of Alaska Anchorage) and WIYN/NOIRLab/NSF/AURA; [Туманность Улитка](https://www.eso.org/public/images/eso0907a/): ESO; [Туманность Конская Голова](https://www.eso.org/public/images/eso0202a/): ESO; [Туманность Киля](https://www.eso.org/public/images/eso0905a/): ESO/IDA/Danish 1.5 m/R.Gendler, J-E. Ovaldsen, C. Thone, and C. Feron; [Трёхраздельная туманность](https://www.eso.org/public/images/eso0930a/): ESO.
- Рисунки дисков галактик (`examples/world/galaxies/galaxies.webp`): снимки 16 галактик [Sloan Digital Sky Survey](https://www.sdss.org), CC BY 4.0, изменены: убраны звёзды переднего плана, диски повёрнуты плашмя, уменьшены.
- Реликтовый свет (`examples/world/cosmos/relic.webp`): карта температуры Planck 2018 SMICA, © ESA and the Planck Collaboration, получена из NASA/IPAC IRSA, места за Млечным Путём заполнены авторами карты; изменена: убраны среднее и диполь, сглажена до 12 угловых минут, контраст усилен.
- Планеты в истории Вселенной (`examples/world/cosmos/worlds.webp`): уменьшенные карты этих же планет и спутников, источники у каждой выше; древние материки (`past.webp`): Cao и др., 2024, и Scotese, Wright, 2018, CC BY 4.0, сведены в `examples/drift.py`.
- Космическая паутина (`examples/world/cosmos/web.bin`): наш расчёт с числами Planck 2018 (Planck Collaboration VI, 2020).
- Диски 41 знаменитых галактик (`examples/world/galaxies/own/`): снимки с Wikimedia Commons, изменены: убраны звёзды переднего плана, диск повёрнут плашмя, недостающие края дополнены с другой стороны, уменьшены. Каждый рисунок под лицензией своего снимка. M31: Lviatour, CC BY-SA 2.5; M33: NASA/JPL-Caltech, общественное достояние; M51: NASA and European Space Agency, общественное достояние; M81: Ken Crawford, CC BY-SA 4.0; M83: NASA, ESA, and the Hubble Heritage Team (STScI/AURA), общественное достояние; M100, NGC 2442: ESO/IDA/Danish 1.5 m/R. Gendler, J.-E. Ovaldsen, C. C. Thöne and C. Féron, CC BY 4.0; NGC 4258: NASA, ESA, the Hubble Heritage Team (STScI/AURA), and R. Gendler, общественное достояние; NGC 6946: Renseb (Wikipedia), общественное достояние; IC 342: NOIRLab/NSF/AURA/T.A. Rector & H. Schweiker, CC BY 4.0; Малое Магелланово Облако: CTIO/NOIRLab/NSF/AURA/SMASH/D. Nidever, CC BY 4.0; NGC 4826: NASA and The Hubble Heritage Team (AURA/STScI), общественное достояние; NGC 7479: NASA Hubble, CC BY 2.0; NGC 1300: NASA, ESA, and The Hubble Heritage Team (STScI/AURA), общественное достояние; NGC 4579, NGC 5055, NGC 4501, NGC 4548, NGC 4254, NGC 4725: Adam Block/Mount Lemmon SkyCenter/University of Arizona, CC BY-SA 3.0 US; NGC 3627, NGC 2403: Ngc1535 (Commons), Adam Block/Mount Lemmon SkyCenter, CC BY-SA 4.0; NGC 1068: NASA, ESA & A. van der Hoeven, общественное достояние; NGC 3368: ESO/Oleg Maliy, CC BY 3.0; NGC 1097, NGC 1365, NGC 300, NGC 7424, NGC 1398, NGC 1637: ESO, CC BY 4.0; NGC 1566, NGC 1672: Dark Energy Survey/DOE/FNAL/DECam/CTIO/NOIRLab/NSF/AURA, CC BY 4.0; NGC 7331: NASA/JPL-Caltech/M. Regan (STScI) et al., общественное достояние; NGC 628: ESO/PESSTO/S. Smartt, CC BY 4.0; NGC 1313: ESO, Henri Boffin, CC BY 4.0; NGC 1232: ESO/IDA/Danish 1.5 m/R.Gendler and A. Hornstrup, CC BY 4.0; NGC 3351, NGC 1187, NGC 6744: ESO, CC BY 3.0; Колесо Телеги: ESA/Hubble & NASA, общественное достояние; Объект Хога: NASA and The Hubble Heritage Team (STScI/AURA), общественное достояние.
- Снимки галактик в карточках (`examples/world/galaxies/photos/`): 196 снимков с [Wikimedia Commons](https://commons.wikimedia.org), уменьшены. Автор и лицензия стоят под каждым снимком, страница снимка открывается из карточки, весь список лежит в [photos.json](https://github.com/chromealex/aiverse-sdk-genesis/blob/main/examples/world/galaxies/photos.json).
- Числа в карточках галактик (`examples/world/galaxies/facts/`): кроме каталогов выше, Third Reference Catalogue (de Vaucouleurs и др., 1991), каталог сверхновых обсерватории Азиаго (Barbon и др., до 2015 года) и каталог систем шаровых скоплений (Harris и др., 2013) через [NASA HEASARC](https://heasarc.gsfc.nasa.gov); открыватели и годы из [Wikidata](https://www.wikidata.org), CC0; чёрные дыры в середине из Harris и др. (2013) и из списка чёрных дыр сцены. CC BY-SA 4.0, наши файлы тоже.
- Млечный Путь общей сцены (`examples/world/data/milkyway.jpg`): тот же автор, источник и лицензия, что выше.

## Земля

| Что | Откуда и кто | Условия |
| --- | --- | --- |
| Леса, травы, льды, цвет суши (`earth-cover.jpg`, `earth-color.jpg`, `earth-photo.jpg`, `earth-photo-half.jpg`) | © ESA WorldCover project 2021 / Contains modified Copernicus Sentinel data (2021) processed by ESA WorldCover consortium; усреднено и перекрашено | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| Высоты суши и дна | [Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) (Mapzen, AWS): 3DEP, SRTM, GMTED2010 (USGS), ETOPO1 (NOAA), ArcticDEM, EU-DEM, Kartverket, Geoscience Australia, LINZ, offene Daten Österreichs, Environment Agency, Канада, INEGI | с указанием источников, полностью в [NOTICE](../../NOTICE) |
| Высоты ледников | produced using Copernicus WorldDEM-90 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved | с этой подписью и условиями из [NOTICE](../../NOTICE) |
| Берега | Natural Earth | общественное достояние |
| Температура моря | NOAA OISST v2.1 | общественное достояние |
| Города, дороги, рельсы, планы знаменитых зданий | © OpenStreetMap contributors, Overture Maps Foundation; дома также Microsoft, Google, Esri Community Maps contributors | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), готовые клетки на сайте тоже |
| Огни городов | Black Marble, NASA Earth Observatory | общественное достояние |
| Самолёты | [adsb.lol](https://adsb.lol) | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), файл `aircraft.bin` тоже |
| Прогулка в Амбосели | рельеф и Килиманджаро: SRTM через Terrain Tiles, как выше; слоны, жирафы и зебры: свои модели, Blender | как у GENESIS |
| Тела людей на улицах | основа [MakeHuman](https://github.com/makehumancommunity/makehuman) | CC0 1.0 |

## Луна, Марс и Венера

| Что | Откуда и кто | Условия |
| --- | --- | --- |
| Цвет и рельеф Луны | [CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/): NASA's Scientific Visualization Studio, Ernie Wright (USRA), Noah Petro (NASA/GSFC), LROC WAC, LOLA; SLDEM2015: NASA/GSFC/MIT, JAXA/SELENE; LOLA 118 м: USGS Astrogeology | с указанием источника |
| Места аппаратов и пути астронавтов | NASA/GSFC/Arizona State University (LROC) | с указанием источника |
| Пути луноходов | числа из публикаций, список в `docs/lunar-sites.md`; для «Юйту» и «Юйту-2» прочитаны по картам Phil Stooke, сами карты не копировались | числа |
| Астронавт и посадочная ступень | NASA 3D Resources, астронавт: DigitalSpace Corporation | свободно, с указанием NASA |
| Рельеф Олимпа и каньонов Марса в `mars/heights` | HRSC and MOLA Blended DEM 200 m v2: Fergason, Hare, Laura, 2018, USGS Astrogeology; камера HRSC аппарата Mars Express, ESA/DLR/FU Berlin; пересчитан на свою сетку, дыры закрыты высотами MOLA | CC BY-SA 3.0 IGO, `heights.bin`, `canyons.bin` и `heights.json` тоже; промоины стен каньонов вычислены нами по светотени снимков THEMIS |
| Светлота Марса в `mars/heights` | мозаика Viking 925 м, NASA/JPL/USGS Astrogeology; у Олимпа и в каньонах дневная тепловая съёмка THEMIS аппарата Mars Odyssey, 100 м, NASA/JPL/ASU | общественное достояние |
| Рельеф и цвет Марса, рельеф Венеры | MGS MOLA, Viking, Magellan: NASA, JPL, USGS Astrogeology | общественное достояние |
| Пути марсоходов и вертолёта | NASA/JPL-Caltech | с указанием источника |

## Планеты из фильмов

Это работа поклонников, а не создателей фильмов. Все места построены заново по описаниям, в них нет кадров, музыки, логотипов и моделей из фильмов. Права на фильмы принадлежат их владельцам.

- «Интерстеллар» (2014, Paramount Pictures и Warner Bros.). Числа: сам фильм; масса дыры и обстоятельства планет из книги Кипа Торна «Интерстеллар. Наука за кадром» (2014); вид диска по статье O. James, E. von Tunzelmann, P. Franklin, K. S. Thorne, 2015, [Classical and Quantum Gravity 32, 065001](https://arxiv.org/abs/1502.03808). Что изменено и почему: [film-planets.md](../../docs/film-planets.md).
- «Звёздные войны. Новая надежда» (1977). Права на фильм и на образ «Звезды смерти» принадлежат Lucasfilm и The Walt Disney Company, к этому проекту они отношения не имеют. Модель станции сделана нами с нуля из чисел, поперечник 160 км взят из справочников по фильму.

## Звуки, каталог, программы

- Звуки: [свой список](../site/sound/CREDITS.md).
- Каталог экзопланет: [NASA Exoplanet Archive](https://exoplanetarchive.ipac.caltech.edu/), Caltech, по договору с NASA.
- Программы на сайте: [three.js](https://threejs.org) (MIT), [GSAP](https://gsap.com/standard-license) (© GreenSock, бесплатная лицензия, не открытый код), meshoptimizer (MIT, Arseny Kapoulkine), движок AIVERSE (MIT).
- Шрифт: Geologica (SIL Open Font License 1.1), с Google Fonts.

NASA, ESA и другие авторы этот проект не одобряли и за него не отвечают.
