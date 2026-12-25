// «Планеты из фильмов»: the tab with places that films have made up, built anew from what the film says of them (docs/film-planets.md).
//   const films = await GenesisFilms({dive});
//   films.worlds            // for the wheel of explore.js: the middle of a system with its planets, `system()` says it to the scene
//   films.cells(world, cell)   // its panel: what the film says, what is ours
//   films.paper(el, world)  // its page for the tab «Атлас»
// systems.json holds the numbers (tools/world/films.py), pictures/ frames of the same scene.
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])), V = window.GENESIS_V || '';
const FILM = { 'film-gargantua': { name: 'Интерстеллар', year: 2014 }, 'film-yavin-star': { name: 'Звёздные войны', year: 1977 }, 'film-tatoo-1': { name: 'Звёздные войны', year: 1977 }, 'film-m6-117-star': { name: 'Чёрная дыра (Pitch Black)', year: 2000 }, 'film-pandora-star': { name: 'Аватар', year: 2009 }, 'film-canopus': { name: 'Дюна', year: 2021 } };

// told: what the film says. ours: what is different here and why. why: more parts of its page, [heading, words]. facts: cells of the panel. go: buttons on the picture.
/// A place whose id stands here is not on the site at all: neither in the scene nor in the lists. The one line to change when the owner of a film asks to take
/// something away, for instance ['film-death-star'].
const AWAY = [];

const PLACES = {
  'film-gargantua': { name: 'Гаргантюа', sub: 'чёрная дыра', line: 'Чёрная дыра, вокруг которой ходят все планеты фильма',
    told: 'Дыра в сто миллионов раз тяжелее Солнца. По сюжету она вращается почти с предельной скоростью, а газ вокруг неё светит, как обычная звезда.',
    ours: 'Свет вокруг дыры изгибается по расчёту. Вращения в расчёте нет, поэтому тень круглая, а планеты стоят дальше, чем в фильме. Разница яркости двух сторон диска ослаблена, как в фильме.' },
  'film-miller': { name: 'Миллер', sub: 'волны 1200 м', line: 'Океан без берегов, по которому ходят волны выше километра',
    told: 'Воды там по колено, суши нет, раз в час проходит волна высотой 1200 метров. Час на этой планете длится семь лет на Земле: так сильно дыра замедляет время.',
    ours: 'Высота волн и час между ними взяты из фильма. Идея научная: дыра стягивает воду в два горба, планета покачивается, и горбы ходят по ней. Остальное с наукой не сходится. Обычная волна не бывает выше 0,8 глубины под ней, а вал в 1200 метров по воде до колена шёл бы 4 километра в секунду. Здесь он идёт 440 километров в час, это выбрали мы. Дно у нас неровное: отмели по колено и ямы до 30 метров, а перед волной море отступает. Планета нарисована дальше от дыры, чем в фильме, и время на таком расстоянии почти не замедлено. Часы рядом с картинкой считают его для орбиты из фильма.',
    life: 'Горячие источники с цветными плёнками микробов на дне придумали мы, в фильме их нет. Своей жизни здесь не хватило бы времени: пока снаружи проходит 10 миллиардов лет, на планете из фильма проходит около 160 тысяч, а на Земле первым микробам понадобились сотни миллионов. К тому же дыра усиливает падающий к ней свет. По расчёту физиков, даже слабое фоновое излучение космоса нагрело бы такую планету почти до 900 градусов.',
    facts: [['Волны', 'до 1200 м', 'В фильме одна в час. Внизу ожидание сокращено: следующая подходит за несколько минут'], ['Волны из космоса', 'до 600 раз быстрее', 'И шире, чем на самом деле, иначе их не разглядеть. Внизу скорость настоящая'], ['Час здесь, в фильме', '7 лет на Земле', 'У нас орбита дальше, и время почти не отстаёт']], go: [['wave', 'К волне'], ['springs', 'Горячие источники'], ['sky', 'Гаргантюа в небе']] },
  'film-mann': { name: 'Манн', sub: 'лёд и аммиак', line: 'Ледяной мир с атмосферой, которой нельзя дышать',
    told: 'Сутки длятся 67 холодных часов и ещё 67 холодных ночных, тяжесть 80 % земной. В атмосфере аммиак, облака замёрзли насквозь, а твёрдую поверхность доктор Манн выдумал.',
    ours: 'Сутки, тяжесть и холод взяты из фильма. Облака здесь замёрзли и лежат на горах, потому что висеть в небе лёд не может. Подо льдом пустота глубже километра, а на её дне рассол, который густеет от холода.',
    facts: [['Дышать', 'нельзя', 'В фильме в атмосфере аммиак'], ['До рассола', 'больше километра', 'Сквозь провал во льду']],
    go: [['glacier', 'Над ледником'], ['clouds', 'Замёрзшие облака'], ['hollow', 'В провал'], ['brine', 'К рассолу'], ['deep', 'В рассол'], ['out', 'Наружу'], ['sky', 'Гаргантюа в небе']] },
  'film-edmunds': { name: 'Эдмундс', sub: 'можно дышать', line: 'Сухая каменистая планета, где люди начинают заново',
    told: 'Последняя из трёх планет и единственная, где можно снять шлем. Её видно лишь в конце фильма: камни, песок и лагерь.',
    ours: 'Фильм почти ничего о ней не говорит. Атмосфера, климат и рельеф посчитаны так, чтобы человек там выжил. Лагерь придуман нами, на лагерь из фильма он не похож: стоит на дне каньона, в 120 метрах от реки. Ползунок лет показывает, как от него расходится земная жизнь. Скорости взяты с Земли: трава с острова Сюртсей, почвенные корки и лишайники из пустыни на юге Испании. Что земная жизнь здесь приживётся, это наше допущение. Животных здесь нет: своих растений на планете нет, и кормиться им было бы нечем.',
    facts: [['Дышать', 'можно', 'Так показано в конце фильма'], ['Дождей за год', '124 мм', 'Как в полупустыне: трава держится только у реки'], ['Трава', '8 метров в год', 'Так быстро она шла по острову Сюртсей'], ['Каньон', '1200 м глубиной', 'Река течёт по его дну']], go: [['camp', 'Лагерь'], ['shore', 'Берег реки'], ['canyon', 'Каньон'], ['sky', 'Гаргантюа в небе']], years: true },
  'film-yavin-star': { name: 'Звезда Явина', sub: 'система Явина', line: 'Звезда, у которой повстанцы взорвали «Звезду смерти»',
    told: 'Вокруг неё ходит красный гигант Явин. На его четвёртой луне прячется база повстанцев, и боевая станция империи летит туда, чтобы уничтожить луну одним выстрелом.',
    ours: 'О самой звезде фильм ничего не говорит. Её размер, яркость и расстояния до планеты выбраны нами.' },
  'film-death-star': { name: 'Звезда смерти', sub: 'поперечник 160 км', line: 'Боевая станция величиной с небольшую луну',
    rights: 'Неофициальная работа поклонников, не связана с Lucasfilm и Disney.',
    told: 'Луч из чаши на её боку раскалывает планету. Слабое место одно: узкая траншея, а в её конце шахта, ведущая прямо к реактору.',
    ours: 'Модель сделана нами с нуля: поперечник станции взят из справочников по фильму, чаша измерена по кадру, размеры траншей и надстроек выбраны на глаз. Где стоят прожекторы луча притяжения и жилые районы, фильм не говорит: места выбрали мы. Ангары, тюрьма, колонна луча и другие помещения построены по мотивам фильма, а их размеры и расположение придуманы нами.',
    facts: [['Поперечник', '160 км', 'Как у небольшого астероида'], ['Большая траншея', '1,4 км шириной', 'Идёт по всему экватору'], ['Узкая траншея', '75 м шириной', 'По такой летели истребители'], ['Чаша излучателя', '47 км', 'Отсюда бьёт луч'], ['Тяжесть внутри', 'как на Земле', 'Так в фильме. Сама станция притягивала бы к своей середине в 400 раз слабее']], go: [['hangar', 'В ангар', 'Сюда луч притяжения посадил корабль героев.'], ['dock', 'Большой ангар', 'Истребители висят рядами в несколько ярусов, на палубе стоит челнок.'], ['bay', 'Малый ангар', 'Один истребитель на стойке, его готовят к вылету.'],
      ['port', 'Шахта порта', 'Два метра у входа, дальше шире, и так до самого реактора.'], ['duel', 'Зал дуэли', 'За воротами ангара сошлись на мечах старый учитель и его бывший ученик.'], ['booth', 'Пост управления', 'Отсюда следят за ангаром. Здесь прятались герои.'],
      ['reactor', 'Реактор', 'Сердце станции. Взорвётся он, и не станет её всей.'], ['prison', 'Тюрьма', 'Здесь держали принцессу: ряды камер и пост охраны.'], ['rubbish', 'Мусоросборник', 'Сюда ведёт жёлоб из тюрьмы, а стены сходятся.'], ['chasm', 'Выдвижной мост', 'Мост убрали, и герои перелетели пропасть на тросе.'], ['lifts', 'Башни лифтов', 'Лифты идут сквозь всю станцию, от палубы к палубе.'],
      ['beam', 'Луч притяжения', 'Здесь отключили луч, и корабль смог улететь.'], ['council', 'Зал совещаний', 'Здесь командование решало судьбу планет.'], ['bridge', 'Мостик', 'Отсюда управляют станцией и ждут, когда цель выйдет из-за планеты.'], ['gunnery', 'Пост стрельбы', 'Здесь готовят выстрел главного орудия.'], ['barrel', 'Ствол луча', 'По такой трубе луч уходит к чаше.'], ['blades', 'Зал стеклянного киля', 'Зал правителя станции. Он придуман нами целиком: такого места в фильме нет.'], ['passage', 'Коридоры', 'Соединяют помещения одного уровня: развилки, обходы, двери. Фильм показывает их мельком, план придуман нами.'], ['cargo', 'Грузовой тоннель', 'По нему возят грузы от одного ангара к другому.'], ['post', 'Пост охраны', 'Отсюда следят за развилкой у ангара 327.'], ['pipes', 'Трубный зал', 'Узкий мостик идёт между трубами в два этажа высотой.'], ['old', 'Заброшенный коридор', 'Половина ламп не горит, один конец ведёт в тупик.'], ['feed', 'Тоннель питания', 'По толстому проводнику под потолком энергия идёт к главному орудию.'], ['service', 'Служебная шахта', 'Проходит через все семь уровней: по ней можно спуститься без лифта.'],
      ['lift', 'Лифт', 'Выберите уровень на панели: нажмите кнопку, и лифт поедет.'], ['out', 'Наружу']],
    inner: ['lift', 'duel', 'booth', 'reactor', 'prison', 'rubbish', 'chasm', 'lifts', 'beam', 'council', 'bridge', 'gunnery', 'barrel', 'blades', 'passage', 'service', 'out'], quiet: ['cargo', 'post', 'pipes', 'old', 'feed'],      // buttons of these stand only while one is inside; the quiet ones have marks at the forks and no button
    // Places on the station itself: marks in the picture and buttons, as on the planets.
    sights: [
      { title: 'Чаша излучателя', text: 'Восемь лучей сходятся над чашей в один, и он раскалывает планету.', lat: 24.5, lon: 0, go: { lat: 16, lon: -14, heading: 55, distance: 60000, tilt: 40 } },
      { title: 'Большая траншея', text: 'Идёт по всему экватору. На её дне ворота ангаров, сюда станция затянула корабль героев.', lat: 0, lon: 50, go: { lat: 0, lon: 50, heading: 90, distance: 1900, tilt: 80 } },
      { title: 'Узкая траншея', text: 'По такой истребители летели к порту, а пушки били по ним с краёв.', lat: 60, lon: 90, go: { lat: 71.75, lon: 90, heading: 0, distance: 170, tilt: 80 } },
      { title: 'Выхлопной порт', text: 'Отверстие в два метра под большим главным портом, там, где траншея кончается стеной. Сюда попала торпеда, и шахта привела её к реактору.', lat: 72, lon: 90, go: { lat: 72, lon: 90, heading: 0, distance: 26, tilt: 38 } },
      { title: 'Ангары', text: 'Ворота в дне большой траншеи. Отсюда можно пройти до самого реактора.', lat: 0, lon: 22, go: { lat: 0, lon: 22, heading: 90, distance: 900, tilt: 70 } }] },
  'film-yavin': { name: 'Явин', sub: 'красный гигант', line: 'Газовая планета, вокруг которой ходит «Звезда смерти»',
    told: 'Огромная красная планета без твёрдой поверхности. Боевая станция обходит её, чтобы увидеть четвёртую луну и выстрелить.',
    ours: 'Размер взят из справочников по фильму. Облака и ветры посчитаны, красный цвет задан по фильму.' },
  'film-yavin-4': { name: 'Явин-4', sub: 'спутник Явина', line: 'Четвёртый спутник газового гиганта Явин, весь в джунглях',
    told: 'Луну покрывают джунгли, из которых торчат древние каменные храмы. В одном из них база, откуда взлетают истребители.',
    ours: 'Климат, моря и рельеф посчитаны для луны такого размера, только дождей задано вдвое больше: иначе джунгли не выросли бы. Животные взяты из книг и игр по фильму, модели и походку сделали мы. Храмов и базы здесь нет.',
    facts: [['Дышать', 'можно', 'В фильме люди ходят там без масок']] },
  'film-pandora-star': { name: 'Альфа Центавра A', sub: 'звезда рядом с нами', line: 'Настоящая звезда в 4,3 светового года, у неё фильм поселил Пандору',
    told: 'Люди летят сюда почти шесть лет. Вокруг звезды ходит газовый гигант Полифем, а вокруг него луна Пандора.',
    ours: 'Звезда и её соседка, Альфа Центавра B, настоящие: размеры, яркость и орбита измерены. В 2025 году телескоп Уэбба увидел у звезды точку, похожую на газовый гигант. Она пока не подтверждена и дальше от звезды, чем нужно для тёплой луны, поэтому Полифем здесь стоит ближе: на 1,35 расстояния от Земли до Солнца.',
    facts: [['Второе солнце', 'Альфа Центавра B', 'Подходит на 11 расстояний от Земли до Солнца раз в 80 лет']] },
  'film-pandora-b': { name: 'Альфа Центавра B', sub: 'второе солнце Пандоры', line: 'Настоящая звезда, соседка той, вокруг которой ходит Полифем',
    told: 'Люди летят сюда почти шесть лет. Вокруг звезды ходит газовый гигант Полифем, а вокруг него луна Пандора.',
    ours: 'Звезда настоящая: размеры, яркость и орбита измерены. Со светом Альфы Центавра A она делит небо Пандоры: ночью она ярче полной Луны.' },
  'film-polyphemus': { name: 'Полифем', sub: 'голубой гигант', line: 'Газовая планета, которая висит над Пандорой в 35 раз шире нашей Луны',
    told: 'Гигант чуть меньше Сатурна, с огромным вихрем на боку. Его видно с Пандоры днём и ночью.',
    ours: 'Поперечник взят из справочника по фильму, масса подобрана, облака и ветры посчитаны. Голубой цвет задан по фильму.' },
  'film-pandora': { name: 'Пандора', sub: 'луна, которая светится', line: 'Лесная луна газового гиганта, где ночью светится всё живое',
    told: 'Луна в джунглях, где тяжесть меньше земной, а без маски человек теряет сознание. Днём над лесом висит гигант, ночью светятся деревья, трава и земля.',
    ours: 'Климат, моря и горы посчитаны, дождей задано больше, чем вышло, иначе джунгли не выросли бы. Светящиеся растения придуманы нами, цвет их света взят у земных грибов и морской живности. Животные взяты из фильма: при таком количестве углекислого газа расчёт остановился на растениях. Край летающих гор, каменных столбов и арок шириной около 170 км выдуман: формы наши, а держать скалу в тёплом воздухе нечему.',
    facts: [['Дышать', 'нельзя', 'Углекислого газа 18 %, человек теряет сознание за минуты'], ['Гигант в небе', 'в 35 раз шире Луны', 'Он всегда висит на одном месте'], ['Затмение', 'каждый полдень, 2,3 часа', 'Гигант закрывает звезду'], ['Второе солнце', 'ночью светло, как в сумерки', 'Альфа Центавра B даёт 250 люкс, в 400 раз меньше дневного света. С орбиты её свет усилен в 70 раз: рядом с днём глаз его не увидел бы'], ['Приливы', 'до 25 м', 'Гигант тянет море, расчёт для открытой воды'], ['Свет леса', 'как от тусклого экрана телефона', 'На него растения тратят 1–3 % своей энергии, оценка наша. С орбиты он усилен: рядом с днём глаз его не увидел бы'], ['Летающие острова', 'выдумка', 'В фильме их держит сверхпроводник в магнитном поле. Известные сверхпроводники работают только на сильном холоде, а поле нужно в десятки тысяч раз сильнее земного']], go: [['glow', 'Светящийся лес'], ['grove', 'Поляна фонарников'], ['seeds', 'Светящиеся семена'], ['isles', 'Летающие острова'], ['drift', 'Среди парящих гор'], ['arches', 'Каменные арки'], ['noon', 'Затмение в полдень'], ['giant', 'Полифем в небе']] },
  'film-tatoo-1': { name: 'Тату I', sub: 'первое солнце Татуина', line: 'Два солнца, вокруг которых ходит пустынная планета',
    told: 'Над Татуином висят два солнца, желтоватое и красноватое, и вечером они садятся одно за другим. Справочники по фильму зовут их Тату I и Тату II.',
    ours: 'Массы, яркость и расстояние между солнцами выбраны нами. Друг друга они обходят за 11 суток, а планета ходит вокруг обоих. Ближе 0,31 а. е. её орбита не удержалась бы, но Татуин втрое дальше. Настоящие планеты у двух солнц известны, первой нашли Kepler-16 b.',
    facts: [['Второе солнце', '4700 °C', 'Холоднее и краснее первого'], ['Между солнцами', '18 млн км', 'Втрое меньше, чем от Меркурия до Солнца']] },
  'film-tatoo-2': { name: 'Тату II', sub: 'второе солнце Татуина', line: 'Меньшее и более красное из двух солнц',
    told: 'Над Татуином висят два солнца, желтоватое и красноватое, и вечером они садятся одно за другим. Справочники по фильму зовут их Тату I и Тату II.',
    ours: 'Массы, яркость и расстояние между солнцами выбраны нами. Друг друга они обходят за 11 суток, а планета ходит вокруг обоих. Ближе 0,31 а. е. её орбита не удержалась бы, но Татуин втрое дальше. Настоящие планеты у двух солнц известны, первой нашли Kepler-16 b.',
    facts: [['Между солнцами', '18 млн км', 'Втрое меньше, чем от Меркурия до Солнца']] },
  'film-tatooine': { name: 'Татуин', sub: 'два солнца', line: 'Пустынная планета, над которой заходят два солнца',
    told: 'Сухой мир из песка, камня и солончаков на краю галактики. Вечером здесь садятся сразу два солнца. По справочникам сутки длятся 23 часа, а год 304 дня.',
    ours: 'Сутки и год взяты из справочников. У каждого солнца здесь свой свет, свои тени и свой закат. Климат посчитал GENESIS: в среднем около 15 °C, открытой воды нет. Дюны, каньоны и солончаки построены генератором. Животные взяты из фильма и книг по нему, модели и походку сделали мы. Посёлков и машин здесь нет.',
    facts: [['Солнца в небе', 'два', 'Тени от камней и скал тоже двойные'], ['Дышать', 'можно', 'В фильме люди ходят там без масок']], go: [['dusk', 'Двойной закат'], ['dunes', 'Море дюн'], ['canyon', 'Каньон'], ['buttes', 'Столовые горы'], ['salt', 'Солончак'], ['dust', 'Пыльная буря']] },
  'film-m6-117-star': { name: 'Карлик', sub: 'красное солнце', line: 'Ближнее из трёх солнц, вокруг него ходит планета',
    told: 'Планету освещают три солнца: красное и жёлтое стоят рядом, голубое с другой стороны неба. Поэтому там всегда день.',
    ours: 'Устойчивая расстановка похожа на матрёшку: планета ходит вокруг красного карлика, а он сам за 22 года обходит два больших солнца, жёлтого гиганта и голубую звезду. До них в 13 раз дальше, чем от Земли до Солнца. Размеры, яркость и расстояния выбраны нами.',
    facts: [['Похожая настоящая система', 'LTT 1445', 'Там планета ходит вокруг одного из трёх красных карликов']] },
  'film-m6-117-b': { name: 'Жёлтый гигант', sub: 'солнце M6-117', line: 'Самое большое из трёх солнц, вокруг него ходит голубая звезда',
    told: 'Планету освещают три солнца: красное и жёлтое стоят рядом, голубое с другой стороны неба. Поэтому там всегда день.',
    ours: 'Устойчивая расстановка похожа на матрёшку: планета ходит вокруг красного карлика, а он сам за 22 года обходит два больших солнца, жёлтого гиганта и голубую звезду. До них в 13 раз дальше, чем от Земли до Солнца. Размеры, яркость и расстояния выбраны нами.' },
  'film-m6-117-c': { name: 'Голубая звезда', sub: 'солнце M6-117', line: 'Самое горячее из трёх солнц, ходит вокруг жёлтого гиганта',
    told: 'Планету освещают три солнца: красное и жёлтое стоят рядом, голубое с другой стороны неба. Поэтому там всегда день.',
    ours: 'Устойчивая расстановка похожа на матрёшку: планета ходит вокруг красного карлика, а он сам за 22 года обходит два больших солнца, жёлтого гиганта и голубую звезду. До них в 13 раз дальше, чем от Земли до Солнца. Размеры, яркость и расстояния выбраны нами.' },
  'film-m6-117': { name: 'M6-117', sub: 'три солнца', line: 'Пустыня, где темнеет только в затмение',
    told: 'Планета стоит между своими солнцами, и ночи на ней нет. Раз в 22 года соседняя планета с кольцами закрывает свет, и наступает тьма.',
    ours: 'Между солнцами планета не удержалась бы: такое место неустойчиво. У нас она ходит близко к красному карлику, а два других солнца стоят далеко. Когда они оказываются с разных сторон, ночи нет нигде на планете, это около четырёх суток за год в 58 суток. В остальное время ночь бывает. Поэтому страница открывает её в эти дни, 3 января 2027 года. Столб, который бросает три тени, поставили мы. По расчёту моря при таком свете давно испарились. Звери, которых обжигает свет, взяты из фильма, модели наши. Они выходят, только когда в этом месте не светит ни одно солнце. Полые башни из земли, где живёт их стая, в фильме тоже есть, но форму мы придумали сами.',
    facts: [['День без ночи', '4 суток из 58', 'Когда солнца стоят с разных сторон'], ['Большое затмение', 'раз в 11 лет', 'Наш расчёт, в фильме раз в 22 года'], ['Темнота', 'меньше часа', 'Ещё три часа света меньше половины. В фильме она длится намного дольше'], ['Затмение вблизи', 'увеличено в 6 раз', 'Кнопка приближает солнце, как телеобъектив. На небе диск соседа чуть шире градуса, вдвое больше Луны у нас']], go: [['suns', 'Три солнца'], ['shades', 'Три тени'], ['dark', 'Затмение'], ['spires', 'Башни'], ['caves', 'Пещеры'], ['out', 'Наружу'], ['white', 'День без ночи']] },
  'film-m6-117-giant': { name: 'Сосед', sub: 'гигант с кольцами', line: 'Планета с кольцами, которая закрывает красное солнце',
    told: 'Огромная планета с кольцами проходит перед солнцами, и на соседней планете становится темно.',
    ours: 'Гигант рыхлый: он почти с Юпитер, но в четыре раза легче. Ближе он сбил бы соседа с орбиты, меньше не закрыл бы солнце целиком. Кольца из камней: лёд так близко к звезде испарился бы. Чтобы темнело на недели, кольца нужны огромные: у звезды V1400 Центавра что-то подобное закрывало свет 56 дней. Цвет у него тёмный, и выбрали его мы: светлый гигант в затмение был бы светлее неба, потому что его освещают два других солнца.' },
  'film-canopus': { name: 'Канопус', sub: 'звезда Арракиса', line: 'Настоящая звезда, у которой роман поместил Арракис',
    told: 'Фильм звезду не называет. В романе Фрэнка Герберта Арракис ходит вокруг Канопуса, второй по яркости звезды земного неба.',
    ours: 'Размер, температура и место звезды измерены: она в 73 раза шире Солнца и светит примерно как 16 000 Солнц. Поэтому планета стоит в 115 раз дальше от неё, чем Земля от Солнца. Планет у Канопуса никто не находил.' },
  'film-arrakis': { name: 'Арракис', sub: 'море песка', line: 'Планета почти без воды, где песок лежит вместо моря',
    told: 'Пустыня от полюса до полюса, вода дороже всего, люди живут на скалах среди песка. Бури там сдирают обшивку с кораблей, а в небе стоят две луны.',
    ours: 'Из фильма взяты только имя и общая идея. Песок у нас покрывает три четверти планеты, скалы торчат из него островами. Климат посчитал GENESIS, форма суши, луны и бури наши. Мелкие звери из романа живут у скал, модели их наши. Песчаный червь тоже из романа, но модель наша. Город Затишье среди скал и крепость Раковина придуманы нами: дома, крепость и план свои.',
    why: [['Откуда кислород', 'На Земле его дают растения и водоросли, а им нужна вода. На сухой планете пополнять запас некому, и породы за миллионы лет его свяжут. В романе кислород выделяют песчаные черви, это вымысел. Правдоподобнее, что запас остался от высохшего моря: его делала жизнь или сам свет звезды, который разбивал пар, а водород улетал. На такой запас хватило бы слоя воды около трёх метров. Мы кислород задали, а не посчитали.'],
      ['Какой высоты бывают дюны', 'Песок осыпается, если склон круче 30–34 градусов, при любой тяжести. Самые большие дюны растут всё медленнее, и решают запас песка и время. На Земле рекорд около 460 метров, в пустыне Бадын-Джаран. У нас гряды стоят через 5 километров и поднимаются на 350–470 метров. Песчаных гор выше километра нет ни на Земле, ни на Марсе.'],
      ['Бури и шапки', 'В романе ветер бури доходит до 700 километров в час. У нас около 100, как в сильных пыльных бурях Земли, а пыль поднимается на 5 километров. Лёд на полюсах держится потому, что ось планеты наклонена всего на 3 градуса: при большом наклоне он таял бы каждое лето.'],
      ['Кто плавает в песке', 'Песчаный червь взят из романа: тело из тяжёлых колец и круглая пасть с зубами-кристаллами. В романе самые большие длиннее 400 метров, наш 250. Он идёт под песком со скоростью 86 километров в час, дважды за круг выныривает, и песок сыплется с его спины. Модель и движение наши. В природе такой великан невозможен: сухой песок слишком плотный, чтобы в нём плыть, а еды в пустыне не хватило бы.'],
      ['Слабое место', 'Канопусу лишь десятки миллионов лет. За это время не накопились бы ни кислород, ни столько песка, поэтому климат посчитан для планеты постарше.']],
    facts: [['Дюны', 'до 470 м', 'Как самые высокие на Земле'], ['Песчаный червь', '250 м в длину', 'Из романа, модель наша'], ['Дышать', 'можно', 'Кислород задан по фильму, а не посчитан'], ['Год', '394 земных года', 'Звезда так ярка, что планета стоит далеко']], go: [['dunes', 'Море песка'], ['sandworm', 'К песчаному червю'], ['town', 'Город Затишье'], ['sandstorm', 'Песчаная буря'], ['icecap', 'Полярная шапка'], ['moons', 'Луны в небе']] },
  'film-arrakis-moon-1': { name: 'Луна-1', sub: 'первая луна', line: 'Большая из двух лун Арракиса',
    told: 'Над Арракисом две луны. Роман рассказывает о рисунках на их дисках.',
    ours: 'Размер и расстояние выбраны нами: с планеты эта луна видна чуть больше земной. Рисунков из романа на ней нет, только кратеры.' },
  'film-arrakis-moon-2': { name: 'Луна-2', sub: 'вторая луна', line: 'Малая и тёмная луна Арракиса',
    told: 'Над Арракисом две луны. Роман рассказывает о рисунках на их дисках.',
    ours: 'Размер и расстояние выбраны нами: в небе она заметно меньше первой и обходит планету вдвое быстрее.' } };
// The sky of a planet with several suns (view.suns): how high each stands over a place, on which side, and the place some metres back from another one.
const RAD = Math.PI / 180, turn = a => ((a + 540) % 360) - 180, way = p => [Math.cos(p.lat * RAD) * Math.cos(p.lon * RAD), Math.cos(p.lat * RAD) * Math.sin(p.lon * RAD), Math.sin(p.lat * RAD)];
function sky(p, s) { const [x, y, z] = way(s), a = p.lat * RAD, o = p.lon * RAD, east = -Math.sin(o) * x + Math.cos(o) * y, far = Math.cos(o) * x + Math.sin(o) * y; return { high: Math.asin(Math.cos(a) * far + Math.sin(a) * z) / RAD, side: Math.atan2(east, Math.cos(a) * z - Math.sin(a) * far) / RAD }; }
function back(p, heading, metres, radius) { const s = metres / radius, b = (heading + 180) * RAD, a = p.lat * RAD, lat = Math.asin(Math.sin(a) * Math.cos(s) + Math.cos(a) * Math.sin(s) * Math.cos(b)); return { lat: lat / RAD, lon: turn(p.lon + Math.atan2(Math.sin(b) * Math.sin(s) * Math.cos(a), Math.cos(s) - Math.sin(a) * Math.sin(lat)) / RAD) }; }
// CALM: days after the eclipse when the suns stand 176 degrees apart.
// What the buttons of three suns look for: days round the middle of the eclipse, heights of the near sun and of the far pair, how far from the line of sight. Hours of the eclipse to each side of its middle.
const LOOK = { suns: { days: [-27, -19], near: [7, 14], pair: [7, 15], side: 0, only: /buttes|horn|cone/ } }, CALM = 2.4;
// at: latitude, longitude, distance, tilt, heading. sun: the place the first sun stands over.
const SPOTS = {
  dust: { at: [-1.3822, -47.1415, 400, 94, 152], sun: [13, -111] },
  dusk: { at: [34.6211, -131.5004, 845, 87.5, -54], sun: [11.9, 135.2] },
  dunes: { at: [5.75, 5.2, 7000, 81, 20], sun: [11.9, 86] },
  canyon: { at: [8.35, -1.35, 9000, 84, 250], sun: [11.9, -62] },
  buttes: { at: [-1.3822, -47.1415, 2096, 88.9, 132.9], sun: [4, -120] },
  salt: { at: [-0.5696, 128.6974, 218, 88.9, 129.3], sun: [3.8, 51] } };
// On the site the page is given its own dress of the scene, with the scene itself in `view`: what the first does not know is asked of the second.
const whole = v => !v.view ? v : new Proxy(v, { get(t, k) { const o = k in t ? t : t.view, f = o[k]; return typeof f === 'function' ? f.bind(o) : f; }, has: (t, k) => k in t || k in t.view });
let trip = 0, shone = null;      // shone: the view whose suns and sky a button has set

window.GenesisFilms = async o => {
  const got = await fetch('films/systems.json' + V); if (!got.ok) throw new Error('films/systems.json: ' + got.status); const systems = (await got.json()).systems.map(q => ({ ...q, planets: q.planets.filter(p => !AWAY.includes(p.id)).map(p => ({ ...p, moons: p.moons && p.moons.filter(m => !AWAY.includes(m.id)) })) }));
  const worlds = [], picture = id => `films/pictures/${id}.webp${V}`;
  // On the wheel and in the cells a body is a square: its own small picture, a star is painted from its temperature.
  const face = id => `films/pictures/${id}-face.webp${V}`, sun = k => { const c = document.createElement('canvas'); c.width = c.height = 192; window.GenesisStar.paint(c.getContext('2d'), 96, 96, 82, k, .25); return c.toDataURL('image/webp', .9); };
  systems.forEach((q, n) => {
    const s = q.star, light = { starK: s.kelvin, starL: s.radiusSun ? [s, ...s.around ? [] : s.companions || []].reduce((a, m) => a + m.radiusSun ** 2 * (m.kelvin / 5772) ** 4, 0) : null, starM: s.massSun }, common = { set: 'films', invented: true, film: s.id, calculated: true };
    const middle = { id: s.id, ...common, kind: 'star', parent: null, order: n, ...light, starR: s.radiusSun, main: q.planets[0].id, system: () => q, thumb: s.radiusSun ? sun(s.kelvin) : face(s.id), cls: null, radiusKm: s.radiusSun ? s.radiusSun * 695700 : 2.95325 * s.massSun, massSun: s.massSun, hole: !s.radiusSun, meanC: s.radiusSun ? s.kelvin - 273 : null, moons: q.planets.length + q.planets.flatMap(p => p.moons || []).length, span: Math.max(...q.planets.map(p => p.au)), notes: {} };
    // A planet, then its moons: on the wheel all of them stand beside the star.
    middle.kids = q.planets.flatMap(p => [p, ...(p.moons || []).map(m => ({ ...m, au: p.au, around: p.id, orbitKm: m.km, radiusEarth: m.radiusKm / 6371 }))]).map(p => {
      const plain = { id: p.id, ...common, kind: p.orbitKm ? 'moon' : 'planet', parent: s.id, around: p.around, flies: true, camp: p.camp, order: p.au + (p.orbitKm || 0) / 1e9, ...light, thumb: face(p.id), kids: null, cls: null, radiusKm: p.radiusEarth * 6371, meanC: null, minC: null, maxC: null, gases: [], au: p.orbitKm ? null : p.au, orbitKm: p.orbitKm, periodDays: p.days, dayHours: p.dayHours || null, locked: !!p.station, ecc: p.e, M0: p.phase, notes: {} };
      if (!p.numbers) return Object.assign(plain, p.gas ? { gravity: p.gas.gravityG } : {});
      const m = p.numbers, air = m.make.env, o2 = air[2] / 1e3, co2 = air[8] / 1e6;
      // The buttons of Tatooine lead to all kinds of its places already; on Edmunds the slider of years needs the room.
      return { ...plain, wonders: ['film-tatooine', 'film-edmunds'].includes(p.id), gravity: m.gravityG, meanC: Math.round(m.surfaceC), minC: null, maxC: null, pressurePa: m.pressurePa,
        gases: [['N₂', Math.max(0, 1 - o2 - co2)], ['O₂', o2], ['CO₂', co2]].filter(g => g[1] > 1e-4), dayHours: m.locked ? null : m.dayHours, locked: m.locked };
    });
    // The other suns are worlds as well: whoever sees one can fly to it. nest.js draws the map of their orbits from au, ecc, periodDays and phase0.
    const suns = (s.companions || []).map(m => ({ id: m.id, ...common, kind: 'star', parent: m.host || s.id, order: m.au, starK: m.kelvin, starM: m.massSun, starR: m.radiusSun, massSun: m.massSun, system: () => q, thumb: sun(m.kelvin), kids: [], cls: null, radiusKm: m.radiusSun * 695700, meanC: m.kelvin - 273, moons: 0, span: middle.span, au: m.au, ecc: m.e, periodDays: m.days, phase0: m.phase * 180 / Math.PI, notes: {} }));
    for (const m of suns) (m.parent === s.id ? middle : suns.find(o => o.id === m.parent)).kids.push(m); worlds.push(middle, ...middle.kids, ...suns.filter(m => m.parent !== s.id));
  });
  const find = id => worlds.find(w => w.id === id), film = w => FILM[w.film], title = w => T('Фильм «{n}», {y}', { n: T(film(w).name), y: film(w).year });
  function speak() {
    for (const w of worlds) { const p = PLACES[w.id]; Object.assign(w, p.sights ? { highlights: p.sights } : {}, { title: T(p.name), sub: T(p.sub), line: T(p.line), type: T('Вымышленная система'), made: title(w), caption: `${title(w)}. ${T(p.rights || 'Место вымышлено, облик условный.')}`, notes: { heat: T('расчёт GENESIS'), size: '', mass: '', light: '' } }); }
  }
  speak(); if (T.onchange) T.onchange(speak);

  const near = x => (+x.toPrecision(2)).toLocaleString(T.locale), big = x => x.toLocaleString(T.locale, { notation: 'compact', maximumSignificantDigits: 2 });
  function cells(w, cell) {
    if (w.kids && w.hole) {
      cell('mass', T('Масса дыры'), T('{n} масс Солнца', { n: big(w.massSun) }), T('Столько назвал научный консультант фильма Кип Торн'), true);
      cell('edge', T('Поперечник горизонта'), big(2 * w.radiusKm) + ' ' + T('км'), T('Из-под этой границы не выходит даже свет'), true);
      cell('kids', T('Планеты'), T.num(w.moons), T('Все из фильма'));
    }
    if (w.kind === 'star' && !w.hole) {
      cell('heat', T('На поверхности'), T.num(Math.round(w.meanC / 100) * 100) + ' °C', '');
      cell('size', T('Размер рядом с Солнцем'), T('×{x} Солнца', { x: near(w.starR) }), T('Поперечник {d} км', { d: big(2 * w.radiusKm) }));
    }
    (PLACES[w.id].facts || []).forEach(([name, text, note], i) => cell('film' + i, T(name), T(text), T(note)));
    cell('tale', T('Из фильма'), T(film(w).name), T(PLACES[w.id].rights || 'Место вымышлено, облик условный.'));
  }

  // ---- on the picture: where to look
  let at = null; const row = () => at && at.spots.querySelector('div:not(.clock)');
  // Edmunds: how far the life brought by people has come, by the years since they landed (planet/Verdure.h).
  const STAGES = [[1, 'Голая пустыня, растений ещё нет'], [8, 'Первые грядки у лагеря'], [22, 'Вокруг лагеря темнеет корка из бактерий и лишайников'], [45, 'Трава дошла до реки и идёт по берегу'], [101, 'Вдоль реки зелёная полоса, дальше ей не хватает воды']];
  let years = 0, asked = 0;
  function calendar(e) {
    const box = document.createElement('label'); box.className = 'film-years'; box.innerHTML = '<b></b><input type="range" min="0" max="100" step="1" data-edge="11"><small></small>'; const knob = box.querySelector('input'); knob.value = years;
    const tell = () => { const text = T('Лет после высадки: {n}', { n: years }), stage = T(STAGES.find(s => years < s[0])[1]); box.querySelector('b').textContent = text; box.querySelector('small').textContent = stage; knob.setAttribute('aria-valuetext', text + '. ' + stage); };
    knob.setAttribute('aria-label', T('Годы после высадки')); knob.addEventListener('input', () => { years = +knob.value; tell(); clearTimeout(asked); asked = setTimeout(grow, 120); if (at && at.view.state().altitude > 4000) visit('camp'); }); tell(); e.append(box);
  }
  const green = () => at && PLACES[at.world.id]?.years && [at.view, at.view.view].find(v => v && v.verdure);      // the page hands over its own view, the scene's lies inside
  const grow = () => { const v = green(); if (v) v.verdure(at.world.id, years).catch(e => console.warn(e)); };
  // What is on the levels of the Death Star, from the top, in the order of kButtons in Deck.h. The detention block is on the fifth, as the film says; the other numbers are ours.
  const LEVELS = [['Мостик', 'Зал совещаний', 'Зал стеклянного киля'], ['Большой ангар', 'Малый ангар', 'Грузовой тоннель'], ['Ангар 327', 'Зал дуэли', 'Пост управления', 'Пост охраны'], ['Башни лифтов', 'Выдвижной мост', 'Луч притяжения', 'Трубный зал'], ['Тюрьма', 'Мусоросборник', 'Заброшенный коридор'], ['Пост стрельбы', 'Ствол луча', 'Тоннель питания'], ['Реактор']];
  let cabin = null;      // the names on the buttons of the lift, its keys and sounds (lift.js)
  function buttons(w) {      // w: the world the page fills its places for; on the way to it `at` is still the one before
    if (w && w.id && (!at || w !== at.world)) return;
    const go = at && at.world.film && PLACES[at.world.id].go; if (!go) return; const inner = at.view.view || at.view; if (inner && inner.deck) inner.rooms = (k, lift) => { const g = go.find(q => q[0] === k), n = k === 'hangar' ? T('Ангар') : g ? T(g[1]) : ''; return lift && k !== 'lift' ? T('Лифт: {n}', { n }) : n; };      // marks inside the station
    if (inner && inner.deck && !cabin) cabin = window.GENESIS_LOAD('films/lift.js', 'GenesisLift').then(() => cabin && window.GenesisLift({ view: inner, name: (k, i) => T('Уровень {n}', { n: i + 1 }), note: (k, i) => LEVELS[i].map(n => T(n)).join(', ') })).catch(e => { cabin = null; console.warn(e); });
    let e = row(); if (!e) { e = document.createElement('div'); at.spots.prepend(e); }
    for (const b of e.querySelectorAll('[data-film], .film-years')) b.remove();      // wonders of the ground may stand there already, or come later: these go first
    e.insertAdjacentHTML('afterbegin', go.filter(q => !(PLACES[at.world.id].quiet || []).includes(q[0])).map(([k, n]) => `<button type="button"${(PLACES[at.world.id].inner || []).includes(k) ? ' class="inner"' : ''} data-film="${k}" aria-pressed="false">${esc(T(n))}</button>`).join('')); at.spots.hidden = false; if (green()) calendar(e);
  }
  // Pandora: its giant stands over longitude 0 for ever. Places: a glade in a wood on the other side, the shore from where the giant is seen a third of the way up.
  const GLOW = { lat: 23.999661, lon: -140.001054 }, GIANT = { lat: 12, lon: -55, distance: 900, tilt: 118, heading: 95 }, ISLES = [14.7888, -40.1904];
  // In the land of floating rocks round that gorge (examples/planet/IsleLand.h), the star high in front, so that the haze shines, under broken clouds: rings of rock one after another; from the ground up into a crowd of mountains.
  const LAND = { arches: { lat: 14.7553, lon: -40.6545, distance: 2549, tilt: 85, heading: 47 }, drift: { lat: 15.1192, lon: -40.4674, distance: 14943, tilt: 85, heading: 68 } };
  // To the next noon of longitude 0, when the giant covers the star, a day there is 1.911 of ours: it grows dark over the wood, and the wood begins to shine. The real moment comes back when one leaves.
  function noon(v) {
    v.sunOver(null); requestAnimationFrame(() => requestAnimationFrame(() => {
      const s = v.state().sun; if (!s || !v.jd) return; was = was || [v, v.jd]; const start = v.jd + (((s.lon - 11) % 360 + 360) % 360) / 360 * 1.9114; v.time(start); v.go({ ...GIANT, lat: 4, lon: -40, tilt: 84 }); roll(v, ++run, start, 7 / 360 * 1.9114, 4e4);
    }));
  }
  // A wish for weather holds for the place under the camera: made on the way there, it would be forgotten. So it is made there, and made again until it has held for two seconds.
  async function hold(v, q, id, [lat, lon], kind) {
    if (v.sky) for (let i = 0, held = 0; i < 400 && held < 4; i++) {
      await new Promise(r => setTimeout(r, 500)); if (q !== trip || !at || at.world.id !== id) return; const s = v.state(), w = v.weather;
      if (s.flying || s.altitude > 5000 || Math.hypot(s.lat - lat, turn(s.lon - lon)) > .5 || !w || !w.choices.includes(kind === 'broken' ? 'cloudy' : kind)) held = 0; else if (w.chosen === kind) held++; else { held = 0; v.sky(kind); }
    }
  }
  function visit(k) {
    // `v` is the view of the page, `world` the scene behind it.
    if (!at || !at.world.film) return; const v = whole(at.view), world = at.view.view || at.view, e = row(); if (e) for (const b of e.querySelectorAll('[data-film]')) b.setAttribute('aria-pressed', b.dataset.film === k);
    run++; if (k === 'white' || k === 'shades' || k === 'spires' || k === 'dark' || LOOK[k]) return three(k, v);
    // Down the highest tower into the caves the flock lives in (world/Caves.h), and back.
    if (k === 'caves' || k === 'out' && at.world.id === 'film-m6-117') { const id = at.world.id, mine = run; if (!world.caves || !world.caves(k === 'out' ? 'out' : undefined, id) || k !== 'out') return;
      // Over the mouth one sees only the plain: step back and look at the towers.
      return void (async () => { for (let i = 0; i < 480 && world.hollow; i++) await new Promise(r => setTimeout(r, 250)); if (mine === run && at && at.world.id === id && !world.hollow) three('back', v); })();
    }
    if (find(at.world.id).camp && (k === 'camp' || k === 'shore' || k === 'canyon')) camp(k, v);
    // The way there takes some ten seconds; the wave is then so far that one sees all of it and of the sea that draws back, and comes in a minute.
    if (k === 'wave') { const q = world.surge && world.surge(at.world.id, 9500, 10); if (q) v.go({ lat: q.lat, lon: q.lon, heading: q.heading, distance: 70, tilt: 88 }); }
    // To the bed of a hollow, seven metres from the first of the springs of examples/planet/Shoals.h.
    if (k === 'springs') v.dive({ body: at.world.id, lat: 16.4 - 7 / 122300, lon: -9.2, depth: 27, heading: 0, look: -18 });
    // Over the clouds, and from far north: there the disc lies along the horizon, at the equator it would stand upright.
    // Into the station and through it (world/Deck.h): one movement of the camera each.
    // Over the glacier of Mann, down through its ice and to the brine (world/Rime.h).
    if (['glacier', 'clouds', 'hollow', 'brine', 'deep'].includes(k) || k === 'out' && at.world.id === 'film-mann') { if (world.glacier) world.glacier(k, at.world.id); return; }
    if (['hangar', 'duel', 'booth', 'reactor', 'out', 'dock', 'bay', 'prison', 'rubbish', 'chasm', 'lifts', 'beam', 'council', 'bridge', 'gunnery', 'barrel', 'port', 'blades', 'lift'].includes(k)) {
      if (world.deck) world.deck(k, at.world.id); const place = PLACES[at.world.id].go.find(g => g[0] === k); for (const b of at.spots.querySelectorAll('[data-i]')) b.setAttribute('aria-pressed', 'false'); if (o.say) o.say(place && place[2] ? T(place[2]) : ''); return; }
    // Pandora keeps one side to its giant. There the nights are lit by it, so the wood shines on the other side; and at every noon under the giant, when it covers the star.
    if (k === 'glow' || k === 'grove' || k === 'seeds' || k === 'giant' || k === 'isles' || LAND[k]) shone = v;
    if (k === 'glow' || k === 'grove') { v.sunOver(0, 25); if (k === 'glow') v.go({ ...GLOW, distance: 15.4, tilt: 84 }); else if (v.fauna) v.fauna.find('pandora.lantern', GLOW).then(h => { if (h && at && at.world.id === 'film-pandora') v.go({ lat: h.lat, lon: h.lon, distance: Math.max(h.distance, 11), tilt: h.tilt }); }); }
    // Its seeds that drift in the dark, near the same glade; the file is the tenth of src/Pandora.h.
    if (k === 'seeds') { v.sunOver(0, 25); v.go({ ...GLOW, distance: 15.4, tilt: 84 }); if (v.fauna) v.fauna.find('gen:film-pandora:10', GLOW).then(h => { if (h && at && at.world.id === 'film-pandora' ) v.go({ lat: h.lat, lon: h.lon, distance: 6, tilt: 88 }); }); }
    if (k === 'giant') { v.sunOver(6, GIANT.lon - 87); v.go(GIANT); }
    // Along the gorge of the islands (`isles` in its numbers), 1250 m over its floor, over the back of the largest, the star behind. The day there is cloudy, and a grey sky takes their shape away.
    if (k === 'isles') { v.sunOver(10, -95); v.go({ lat: ISLES[0], lon: ISLES[1], distance: 12000, tilt: 84, heading: 95 }); hold(v, ++trip, at.world.id, ISLES, 'clear'); }
    if (LAND[k] && at.world.id === 'film-pandora') { v.sunOver(8, -8); v.go(LAND[k]); hold(v, ++trip, at.world.id, [LAND[k].lat, LAND[k].lon], 'broken'); }
    if (k === 'noon') noon(v);
    // Tatooine: places of examples/planet/Vistas.h with the suns where the picture is best; a storm goes when another place is chosen.
    const spot = SPOTS[k];
    if (spot && at.world.id === 'film-tatooine') {
      const id = at.world.id, [lat, lon, distance, tilt, heading] = spot.at, q = ++trip; shone = v; if (v.sky) v.sky(null); if (v.sunOver) v.sunOver(...spot.sun); v.go({ lat, lon, distance, tilt, heading });
      if (k === 'dust') hold(v, q, id, spot.at, 'dust');
    }
    // Arrakis: the light is put low, for dunes without shadows are flat.
    if (at.world.id === 'film-arrakis' && k !== 'sandstorm') { ++trip; if (v.sky && v.weather && v.weather.chosen === 'dust') v.sky(null); }      // the dunes lie on the way of the storm
    if (k === 'dunes' && at.world.id === 'film-arrakis') v.go({ lat: 10, lon: -120, heading: 200, distance: 5000, tilt: 83, sun: [0, 166] });
    // Low over the sand, the sun behind: the wall of dust rises in front and comes nearer.
    if (k === 'sandstorm') { const id = at.world.id, lat = 10, lon = -121.19; shone = v; if (v.sky) v.sky(null); v.go({ lat, lon, heading: 90, distance: 120, tilt: 97, sun: [24, -178] }); hold(v, ++trip, id, [lat, lon], 'dust'); }
    // The worm: half from ahead, so that its mouth is seen. It comes out when the camera has just arrived; the star is low, before it and on the near flank.
    if (k === 'sandworm') { const q = world.sandworm && world.sandworm(at.world.id, 13); if (q) v.go({ lat: q.lat, lon: q.lon, heading: q.heading, distance: innerWidth < innerHeight ? 350 : 240, tilt: 84, sun: [-30, turn(q.lon + 58)] }); }
    // Our town in the bowl among rocks (examples/world/ShellTown.h), over the street to the stronghold; the star is low, so that the rocks throw long shadows.
    if (k === 'town') v.go({ lat: 4.40065, lon: 35.794943, heading: -89.4, distance: innerWidth < innerHeight ? 260 : 172, tilt: 86.3, sun: [38, 101] });
    if (k === 'icecap') { const s = v.state().sun; if (s) v.go({ lat: 74, lon: s.lon, heading: 0, distance: 2.6e6, tilt: 30 }); }
    if (k === 'moons') { const q = moonrise(v); if (q) v.go(q); }
    const s = k === 'sky' && v.state().sun; if (s) v.go({ lat: 78, lon: s.lon, heading: 180, distance: 15000, tilt: 98 });
  }
  // The camp lies on the floor of a canyon: two hours before or after noon the star stands over its walls.
  function camp(k, v) {
    const { lat, lon } = find(at.world.id).camp, s = v.state(), turn = lon - 32; if (v.sunOver) shone = v, v.sunOver(s.sun && s.sun.lat != null ? s.sun.lat : -9, turn);
    v.go({ body: at.world.id, lat, lon, ...{ camp: { heading: 110, distance: 95, tilt: 80 }, shore: { lat: lat - .0008, lon: lon + .00115, heading: 330, distance: 60, tilt: 82 }, canyon: { heading: 200, distance: 1500, tilt: 80 } }[k] });
  }
  // The planet of three suns. They stand together, or its neighbour before the near one, only on certain days: the date goes there, and back when one leaves.
  // Of the finest places of the planet and the hours of those days the best is taken: rocks before the camera and the suns where they should be.
  let was = null, run = 0; const home = () => { run++; if (was) was[0].time(was[1]); was = null; };
  // The eclipse as it is shown: seconds of the show, hours from its middle. Slow while the flock leaves in the last light and while it goes home.
  const DARK = [[0, -1.6], [10, -.56], [30, -.27], [40, .2], [46, .42], [54, .98], [86, 1.75]];
  // Days go by in so many milliseconds once the camera stands; `days` may be a function of the share of the show.
  /// The clock starts once the camera has come down: on the page the flight begins a little after go(), and an eclipse was over before the landing. Who flies away stops it.
  function roll(v, mine, start, days, ms, on) {
    // A short way may begin with a hop: the clock stands while the eye is high, and only who stays away for ten seconds has left for good.
    let since = null, last = null, away = 0; const step = clock => { if (mine !== run) return; const s = v.state(), gone = clock - (last ?? clock); last = clock; if (s.altitude > 300 || since === null && s.flying) { if (since !== null) { since += gone; away += gone; } if (away < 1e4) requestAnimationFrame(step); return; } away = 0; since ??= clock; const x = Math.min(1, (clock - since) / ms); v.time(start + (typeof days === 'function' ? days(x) : x * days)); if (on) on(x); if (x < 1) requestAnimationFrame(step); }; requestAnimationFrame(step);
  }
  /// The hand of a sundial for three suns: a thin pillar on level ground (Pillar.h) and the hour when its three shadows lie apart and are all dark enough. The two far suns
  /// are never more than 12 degrees from each other, so their shadows part only behind a thin thing; the near sun is the brightest and has to stand low, and aside of them.
  function dial(v, id, jd, n) {
    const apart = (a, b) => Math.abs(turn(a - b)); let best = null;
    for (let t = -29; t <= 29; t += 1 / 24) {
      v.time(jd + t); const suns = v.suns(id); if (suns.length < 3) return null; const s = suns.map(q => sky(n, q)); if (Math.min(...s.map(q => q.high)) < 4) continue;
      // How much of the light on level ground each takes away with its shadow: the lower a sun, the less, and red ground throws back little of the blue one. The rest comes from the sky.
      const give = s.map((q, i) => suns[i].gives * suns[i].open * [1.5, 1.05, .8][i] * Math.sin(q.high * RAD) * Math.exp(-.13 / Math.sin(q.high * RAD))), least = Math.min(...give) / (1.35 * give.reduce((a, b) => a + b));
      // Ends of the shadows in heights of the pillar, and how far the nearest of them lies from another shadow.
      const tip = s.map(q => { const l = Math.min(4, 1 / Math.tan(q.high * RAD)), a = (q.side + 180) * RAD; return [l * Math.sin(a), l * Math.cos(a), l]; });
      let gap = 9; for (const a of tip) for (const b of tip) if (a !== b) { const k = Math.max(0, Math.min(1, (a[0] * b[0] + a[1] * b[1]) / b[2] ** 2)); gap = Math.min(gap, Math.hypot(a[0] - k * b[0], a[1] - k * b[1])); }
      const worth = Math.min(gap, .55) * Math.min(least, .3) ** 1.3 * Math.min(apart(s[0].side, s[1].side), apart(s[0].side, s[2].side), 60);
      if (!best || worth > best.worth) { const a = s[0].side + 180, b = s[1].side + turn(s[2].side - s[1].side) / 2 + 180; best = { worth, t, s, heading: b + turn(a - b) / 2 }; }
    }
    return best;
  }
  async function three(k, v) {
    const world = at.world, id = world.id, { jd } = systems.find(q => q.planets.some(p => p.id === id)), mine = ++run, now = v.jd; if (v.suns(id).length < 3) return; was = was || [v, now]; if (v.sunOver) v.sunOver(null);      // an hour chosen on the slider holds the suns fast
    if (k === 'white') { v.time(jd + 1.5); const [a, b] = v.suns(id); if (!b) return; const s = [way(a), way(b)], m = [s[0][1] * s[1][2] - s[0][2] * s[1][1], s[0][2] * s[1][0] - s[0][0] * s[1][2], s[0][0] * s[1][1] - s[0][1] * s[1][0]], l = Math.hypot(...m) * (m[2] < 0 ? -1 : 1); return void v.go({ lat: Math.asin(m[2] / l) / RAD, lon: Math.atan2(m[1] / l, m[0] / l) / RAD, distance: 2.4e7, tilt: 0, heading: 0 }); }
    if (k === 'shades') {
      const n = systems.flatMap(q => q.planets).find(p => p.id === id).pillar, best = dial(v, id, jd, n); v.time(best ? jd + best.t : now); if (!best) return;
      return void v.go({ lat: n.lat, lon: n.lon, heading: best.heading, distance: 6 * n.tallM, tilt: 52 });
    }
    if (k === 'back') { const n = systems.flatMap(q => q.planets).find(p => p.id === id).spires; return void v.go({ lat: n.lat, lon: n.lon, heading: (sky(n, v.suns(id)[0]).side + 478) % 360, distance: 125, tilt: 87 }); }
    // The towers of earth (Spires.h): by day the near sun stands aside of them, half high. In the eclipse they stand before it: the flock comes out when the last sickle goes, and goes home
    // when the sun is back, as many seconds as it needs for that. Whoever is in the caves under them stays there and sees it leave from below.
    if (k === 'spires' || k === 'dark') {
      const n = systems.flatMap(q => q.planets).find(p => p.id === id).spires, hollow = v.view && v.view.hollow, below = hollow && !hollow.coming; let best = null;
      if (k === 'dark') { v.time(jd); best = { t: DARK[0][1] / 24, heading: sky(n, v.suns(id)[0]).side }; }
      else for (let t = CALM - 1.1; t <= CALM + 1.1; t += 1 / 48) { v.time(jd + t); const s = v.suns(id).map(q => sky(n, q)), cost = Math.abs(s[0].high - 24) + Math.max(0, 10 - Math.max(s[1].high, s[2].high)) / 2; if (!best || cost < best.cost) best = { cost, t, heading: s[0].side + 118 }; }
      v.time(jd + best.t); if (k === 'spires' || !below) v.go({ lat: n.lat, lon: n.lon, heading: (best.heading + 360) % 360, distance: 125, tilt: k === 'dark' ? 109 : 87 });
      if (k === 'spires') return;
      // Such a sun is a small disc in a wide picture: while it is dark, and nobody could see the flock, a long lens draws it near.
      const end = DARK[DARK.length - 1][0], hour = s => { const i = Math.max(1, DARK.findIndex(q => q[0] >= s)), [a, x] = DARK[i - 1], [b, y] = DARK[i]; return x + (y - x) * (s - a) / (b - a); }, sun = v.suns(id)[0].id; let step = 0;
      return roll(v, mine, jd, x => hour(x * end) / 24, end * 1e3, x => { const s = x * end; if (below || !v.tele) return; if (step < 1 && s > 27) { step = 1; v.tele(sun, 6, 5); } else if (step < 2 && s > 39) { step = 2; v.tele(null); } });
    }
    let places = await v.vistas(id, 60); if (mine !== run || !at || at.world.id !== id) return;
    if (!places.length) places = Array.from({ length: 60 }, (_, n) => ({ lat: 50 * Math.sin(n * 2.4), lon: n * 6 - 180, distance: 0, tilt: 90, heading: n * 137 }));
    const { days: [from, to], near, pair, side, only } = LOOK[k], fit = places.filter(p => !p.kind || only.test(p.kind)), out = (x, [a, b]) => Math.max(a - x, x - b, 0); let best = null;
    for (let t = from; t <= to; t += 1 / 48) {
      v.time(jd + t); const suns = v.suns(id); if (suns.length < 3) break;
      for (const p of fit) {
        const seen = suns.map(s => sky(p, s)); let cost = .3 * Math.max(0, 12 - Math.atan2(p.tall || 0, p.distance || 1) / RAD) + out(seen[0].high, near) + out(seen[1].high, pair) + out(seen[2].high, pair), heading = seen[0].side;
        if (side !== null) { heading = p.heading; cost += .4 * seen.reduce((c, s) => c + Math.max(0, Math.abs(turn(s.side - side - heading)) - 24), 0); }
        if (!best || cost < best.cost) best = { cost, t, p, heading };
      }
    }
    v.time(now); if (!best) return;
    const { p, heading } = best; v.time(jd + best.t);
    v.go({ ...(side === null ? { lat: p.lat, lon: p.lon } : back(p, p.heading, p.distance * Math.sin(p.tilt * RAD), world.radiusKm * 1000)), heading, distance: 3, tilt: 93 });
  }
  // Where a moon of Arrakis stands low in a dark sky, in the middle of the picture, clear of the panels, the fuller of the two first. The light is the true one: moving the star would leave the moons their old phase.
  function moonrise(v) {
    const raw = v.view, sun = raw && raw.facing && raw.facing('film-arrakis', 'film-canopus'); if (!sun) return null;
    const R = Math.PI / 180, lat = 10, high = (q, lon) => Math.asin(Math.sin(lat * R) * Math.sin(q.lat * R) + Math.cos(lat * R) * Math.cos(q.lat * R) * Math.cos((q.lon - lon) * R)) / R; let best = null;
    for (const m of ['film-arrakis-moon-1', 'film-arrakis-moon-2']) {
      const q = raw.facing('film-arrakis', m); if (!q) continue; const full = (1 - Math.cos((q.lon - sun.lon) * R)) / 2;
      for (let lon = -180; lon < 180; lon += 2) {
        const h = high(q, lon), low = high(sun, lon); if (h < 8 || low > -4) continue; const cost = Math.abs(h - 18) + Math.abs(low + 9) / 2 - 60 * full - (m.endsWith('1') ? 10 : 0);
        if (!best || cost < best.cost) best = { cost, lon, h, heading: (Math.atan2(Math.sin((q.lon - lon) * R) * Math.cos(q.lat * R), Math.cos(lat * R) * Math.sin(q.lat * R) - Math.sin(lat * R) * Math.cos(q.lat * R) * Math.cos((q.lon - lon) * R)) / R + 360) % 360 };
      }
    }
    return best && { lat, lon: best.lon, heading: best.heading, distance: 1500, tilt: 90 + best.h * .75 };
  }
  /// The planet of three suns is shown in the days when they stand on opposite sides of it: then no hour of the slider brings a night, a sun that sets leaves two others up.
  /// On other days there is a night, and the page says so. The true date comes back when the visitor leaves.
  function bright() {
    if (!at || at.world.id !== 'film-m6-117') return; const v = whole(at.view), q = systems.find(s => s.star.id === 'film-m6-117-star'); if (!v.jd || !v.time) return; was = was || [v, v.jd]; run++; v.time(q.jd + CALM);
  }
  let late = null;
  /// For beasts that shun every sun (site/wildlife.js): to the middle of the eclipse, and the place under the near sun, which is covered then, with the far pair below the horizon.
  function darken() {
    const id = at.world.id, v = whole(at.view), q = systems.find(s => s.planets.some(p => p.id === id)); run++; if (!v.suns || !q.jd) return null; was = was || [v, v.jd]; if (v.sunOver) v.sunOver(null); v.time(q.jd); const s = v.suns(id)[0]; return s && { lat: s.lat, lon: s.lon };
  }
  addEventListener('genesis:land', e => { at = e.detail; if (at.world.id === 'film-m6-117') at.darken = darken; bright(); buttons(); if (years) grow(); if (late && late.id === at.world.id) { const k = late.k; late = null; visit(k); } });
  addEventListener('genesis:leave', () => { if (cabin) { cabin.then(c => c && c.stop()); cabin = null; } home(); trip++; if (shone) { if (shone.sky) shone.sky(null); if (shone.sunOver) shone.sunOver(null); } shone = null; at = null; });
  document.addEventListener('click', e => { const b = e.target.closest && e.target.closest('[data-film]'); if (!b) return; if (b.closest('.films')) { late = { id: b.dataset.world, k: b.dataset.film }; o.dive(b.dataset.world, () => { if (!at || at.world.id !== b.dataset.world) return; late = null; visit(b.dataset.film); }); } else visit(b.dataset.film); });
  if (T.onchange) T.onchange(buttons);

  // ---- the page
  function paper(el, w) {
    const p = PLACES[w.id], all = worlds.filter(x => x.film === w.film && x !== w);
    el.innerHTML = `<section class="far-paper films"><p class="kind">${esc(title(w))}</p><h2>${esc(T(p.name))}</h2><p>${esc(T(p.line))}</p><img class="view" src="${picture(w.id)}" alt="" width="720" height="440">
      <h3>${esc(T('В фильме'))}</h3><p>${esc(T(p.told))}</p><h3>${esc(T('Здесь'))}</h3><p>${esc(T(p.ours))}</p>${p.life ? `<h3>${esc(T('Жизнь'))}</h3><p>${esc(T(p.life))}</p>` : ''}${(p.why || []).map(([h, t]) => `<h3>${esc(T(h))}</h3><p>${esc(T(t))}</p>`).join('')}
      ${(p.go || []).map(([k, n]) => `<button type="button" data-film="${k}" data-world="${w.id}">${esc(T(n))}</button>`).join('')}
      <nav>${all.map(x => `<a href="#atlas/${x.id}"><img src="${x.thumb}" alt="" width="64" height="64">${esc(T(PLACES[x.id].name))}</a>`).join('')}</nav>
      <p class="fine">${esc(T('Это работа поклонников, а не создателей фильма. Все места построены заново по описаниям: кадров, музыки и моделей из фильма здесь нет. Права на фильм принадлежат его владельцам.'))}${p.rights ? ' ' + esc(T(p.rights)) : ''}</p></section>`; el.scrollTop = 0;
  }
  return { worlds, find, paper, cells, speak, visit, buttons, lead: worlds[0].id };
};
window.GenesisFilms.PLACES = PLACES;
})();
