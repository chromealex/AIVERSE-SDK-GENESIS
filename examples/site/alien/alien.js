// «Неземная жизнь»: the tab with fifteen invented systems: thirteen with life made for one trait of its planet; Orthros, where nobody could live in the open; and Eola with a city in the clouds, docs/eola.md (docs/alien-systems.md).
//   const alien = await GenesisAlien({wanted, dive});
//   alien.worlds            // for the wheel of explore.js: a star with its planets, `system()` says it to the scene
//   alien.paper(el, world)  // its page for the tab «Атлас»: who lives there and why it looks so
//   alien.speak()           // the words in another language
// systems.json holds the numbers (tools/world/alien.py), world/fauna.json who stands where, pictures/ frames of the same scene.
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])), V = window.GENESIS_V || '';

// What each planet asks of a body, and what answers it. file: as in fauna.json; metres: the side one would name.
const LIFE = {
  'life-aera': { name: 'Аэра', line: 'Густая атмосфера и слабая тяжесть: здесь живут на плаву', beasts: [
    ['aera.drifter', 'Плавун', 6.5, 'Пузырь с водородом не даёт ему упасть. На землю он не садится никогда, а ест щупальцами на лету.'],
    ['aera.ribbon', 'Лента', 2.8, 'Плывёт в густой атмосфере волной, как угорь в воде. Крыльев у неё нет.'],
    ['aera.kite', 'Привязной сад', 18, 'Вместо ствола верёвка: листья держат на свету шары с газом.']] },
  'life-nox': { name: 'Нокс', line: 'Красная звезда всегда стоит на одном месте неба', beasts: [
    ['nox.dish', 'Чёрная чаша', 4.9, 'Звезда не движется, поэтому все чаши смотрят в одну сторону. Чёрные они, чтобы не терять слабый красный свет.'],
    ['nox.tripod', 'Тренога', 2.2, 'Ни переда, ни зада: три ноги и кольцо ямок, которые видят тепло.'],
    ['nox.rotor', 'Вертун', 1.9, 'Ветер с дневной стороны не стихает, и он вертится в нём, как семя клёна.']] },
  'life-grava': { name: 'Грава', line: 'Тяжесть в 2,7 раза больше земной: всё прижато к земле', beasts: [
    ['grava.disc', 'Панцирник', 1.7, 'Упасть здесь значит разбиться. Двенадцать коротких ног не поднимают брюхо выше ладони.'],
    ['grava.rug', 'Ползучий ковёр', 2.4, 'Без ног и без рта: течёт волнами и переваривает то, на чём лежит.'],
    ['grava.dome', 'Витой купол', 3.3, 'Дерево здесь сломалось бы. Купол завит, как раковина, а зелень спрятана в ямках.']] },
  'life-lethe': { name: 'Лета', line: 'Треть земной тяжести: можно расти вверх почти даром', beasts: [
    ['lethe.strider', 'Ходульник', 9.4, 'Пять тонких ног держат тело длиной почти в четыре метра. Хобот достаёт до земли с высоты третьего этажа.'],
    ['lethe.comb', 'Гребенник', 3.1, 'Семь пар узких крыльев машут по очереди: волна бежит вдоль тела и несёт его.'],
    ['lethe.helix', 'Винтовая башня', 26, 'Высота девятиэтажного дома почти из ничего: три нити и один лист, закрученный винтом.']] },
  'life-vihor': { name: 'Вихор', line: 'Пустыня, где вместо мышц работает ветер', beasts: [
    ['vihor.wheel', 'Катун', 1.25, 'Шар из упругих рёбер. Его катит ветер, а живое тело висит внутри.'],
    ['vihor.net', 'Туманная сеть', 5.2, 'Стоит поперёк ветра и ловит туман: капли стекают по нитям к корню.'],
    ['vihor.salt', 'Соляной дом', 2, 'Строит из соли светлые клинки. Они затеняют живую середину.']] },
  'life-verna': { name: 'Верна', line: 'Почти земная планета, и народ на ней пошёл земной дорогой', beasts: [
    ['gen:life-verna:0', 'Громада', 3.9, 'Самый крупный зверь там, где больше всего корма.'],
    ['gen:life-verna:14', 'Башнешей', 11, 'Похож на длинношеих динозавров: достаёт листву, до которой другим не дотянуться. Высоту головы ограничивает тяжесть: сердцу надо поднять туда кровь.'],
    ['gen:life-verna:2', 'Венценосец', 1.6, 'Живёт на сухих землях. Корма мало, поэтому стадо всё время в пути.']],
    tale: ['Тяжесть, тепло, дожди и кислород здесь почти земные, рядом лес и глина. Поэтому народ Верны складывает дома из кусков, жжёт уголь, ездит на колёсах и говорит по проводам. Так решила модель, а не мы.',
      'От стоянок у костра до первой ракеты у них прошло больше семи тысяч лет. Ещё через 940 лет города срослись в один на всю сушу, с башнями выше двух километров.',
      'Планету, народ и город придумали мы. Планеты размером с Землю у других звёзд известны, но живёт ли там кто-нибудь, не знает никто.'] },
  'life-quartz': { name: 'Кварц', line: 'Белая звезда жжёт: здесь живут под зеркалами', beasts: [
    ['quartz.mirror', 'Зеркальник', 3.2, 'Колония под общей крышей: пластины отражают жгучий свет, а живые спрятаны под ними.'],
    ['quartz.organ', 'Стеклянный орган', 5.4, 'Стенки пропускают свет и задерживают ультрафиолет. Зелень живёт внутри труб.'],
    ['quartz.halo', 'Кольцекрыл', 2.2, 'Крыло без концов: замкнутое кольцо, серебряное сверху.']] },
  'life-moros': { name: 'Морось', line: 'Спутник газового гиганта, весь в тёплых мокрых джунглях', beasts: [
    ['gen:life-moros:0', 'Шелохи', 2.2, 'Лесной народ. Верхними руками лазают, нижними работают, а по длинной шерсти стекает дождь.'],
    ['gen:life-moros:1', 'Тяжелоступ', 4.9, 'Тяжесть здесь мала, а еды много, поэтому он вырос таким большим.']] },
  'life-krona': { name: 'Крона', line: 'Половина земной тяжести: деревья-великаны и посёлки в их кронах', beasts: [
    ['gen:life-krona:0', 'Верховники', 2.3, 'Лесной народ. Верхними руками лазают, нижними работают, а по длинной шерсти стекает дождь.'],
    ['gen:life-krona:1', 'Дом-дерево', 55, 'Дерево-великан: в кроне настилы, плетёные хижины и лестницы лесного народа. Тяжесть мала, поэтому ствол вырос таким высоким.']] },
  'life-tish': { name: 'Тишь', line: 'Тихий лес с золотистой листвой, где дома висят на ветвях', beasts: [
    ['gen:life-tish:0', 'Листвяки', 1.0, 'Маленький лесной народ с ушами, похожими на листья. В сумерках они ходят с фонариками.'],
    ['gen:life-tish:4', 'Дерево-гнездовье', 19, 'Дом листвяков: под ветвями раскидистого дерева на толстых верёвках висят плетёные гнёзда. На ветру они качаются, но не ломаются, а хищнику до них не достать.']] },
  'life-zyb': { name: 'Зыбь', line: 'Море песка под слабой тяжестью: здешний великан плавает в дюнах', beasts: [
    ['ridger', 'Гребнеход', 110, 'Голова лопатой раздвигает песок, ласты гребут, а ряд парусов режет дюны. Дважды за круг он выныривает, и песок сыплется с его спины.']],
    tale: ['Почти три четверти Зыби лежат под одним морем песка, из которого торчат острова скал. Гребнеход ходит под дюнами кругами в километр с лишним со скоростью 54 километра в час: сначала над песком бежит вал, потом из него поднимается спина.', 'Тяжесть здесь почти втрое меньше земной, и великану длиной 110 метров легче подняться над песком. Но в природе такого зверя быть не может: сухой песок слишком плотный, чтобы в нём плыть, а еды в пустыне не хватило бы. Его придумали мы.'] },
  'life-iven': { name: 'Ивень', line: 'Снежный мир: жизнь здесь прячется внутри льда', beasts: [
    ['gen:life-iven:0', 'Рыхлун', 1.6, 'Шестиногий копатель. Передними лапами взламывает наст, а широкой мордой достаёт водоросли, которые растут внутри льда.'],
    ['gen:life-iven:1', 'Наледник', .4, 'Мелкий, на шести лапах. Идёт следом за рыхлуном и подбирает то, что тот поднял из-под снега.'],
    ['gen:life-iven:2', 'Белокрыл', 2.9, 'Две пары крыльев и пара лап. Парит над ледопадом, где ветер бьёт в стену льда и уходит вверх.']],
    ice: ['station', 'halls'],
    tale: ['На Ивени минус сорок пять градусов. Долину заполняет ледник: на уступе он рвётся на голубые башни, а под ним вода и ветер вымыли залы. Стены там светятся, потому что лёд толщиной в десятки метров пропускает только синий свет.', 'Снегопады, озеро, станцию и зверей придумали мы. Озеро не замерзает, потому что вода в нём очень солёная, как рассолы под ледниками Антарктиды. В небе стоит кольцо изо льда.'] },
  // No creatures here but a city: its places stand in the same list, `town.` and the name the scene knows them by (TOWN in world.js); no size is told.
  'life-eola': { name: 'Эола', line: 'Газовая планета с тёплым слоем, где можно дышать, и с городом среди облаков', show: 4, beasts: [
    ['town.out', 'Вереница', 0, 'Семь подъёмных корпусов висят дугой длиной 2,4 километра. Их держит гелий, а под каждым ступенями уходят вниз террасы с домами.'],
    ['town.terrace', 'Верхняя терраса', 0, 'Улица под главным корпусом: дома стоят спиной к середине, а за перилами только облака. Здесь можно ходить пешком.'],
    ['town.market', 'Рынок', 0, 'Два ряда прилавков на второй террасе. Всё, что здесь продают, выросло в кадках и на крышах города.'],
    ['town.hall', 'Круглый зал', 0, 'Самое низкое место главного корпуса: колонны держат галерею, а над головой висят кольца ламп и уходит вверх весь колодец террас.'],
    ['town.workshop', 'Мастерская', 0, 'Здесь строят воздушные лодки: рулоны ткани под верстаком, чертежи на столе и модель под потолком. Дверь открыта, можно войти.'],
    ['town.bridge', 'Висячий мост', 0, 'Корпуса связаны мостами длиной около 130 метров. Они провисают, чтобы не порваться, когда корпуса качает ветер.'],
    ['town.moorings', 'Причалы', 0, 'На концах Вереницы веером расходятся длинные мостки. К ним подходят воздушные лодки.'],
    ['town.under', 'Под городом', 0, 'Снизу видны все террасы сразу и треугольные паруса: они поворачивают Вереницу вдоль ветра.']],
    note: 'Планету и город придумали мы. Давление, тепло и подъёмную силу посчитали, но слоя, где можно дышать, у настоящих газовых планет нет.',
    tale: ['На высоте города давление 1,3 земного и около 15 градусов тепла, а тяжесть почти как на Земле. Твёрдой земли внизу нет: чем глубже, тем плотнее и жарче. Поэтому всё здесь висит, и дома, и сады, и причалы.', 'Ветер на этой высоте дует со скоростью около 250 метров в секунду, но город летит вместе с ним, поэтому на террасах тихо. За земные сутки Вереница уносится на 20 тысяч километров.', 'Чтобы держать город, корпусам нужен гелий: он поднимает около 58 тысяч тонн. Похожие жилища над облаками инженеры предлагали для Венеры, где на высоте 50 километров давление и тепло тоже почти земные.', 'В природе такой планеты быть не может. Азот и кислород тяжелее водорода, они утонули бы в глубине, а у настоящих газовых гигантов наверху только водород и гелий.'] },
  'life-okalina': { name: 'Окалина', line: 'Приливы газового гиганта плавят её изнутри: по чёрным равнинам текут реки лавы', beasts: [
    ['okalina.scaler', 'Окалинник', 4.3, 'Бродит по тёплым берегам и соскребает серу роговым скребком. Спина в пластах, как застывшая лава: они приоткрываются и выпускают жар.'],
    ['okalina.ashwing', 'Зольник', 7.4, 'Никогда не садится: висит в горячем ветре над лавой и процеживает дым бахромой.']],
    sights: [
      ['Порог', [-42.2829, -128.4898, 985, 83, 220], 'Река лавы шириной 380 метров срывается с уступа высотой 54 метра, рядом падает второй поток.'],
      ['Завеса', [21.7532, 69.58, 2600, 80, 250], 'Лава срывается с края равнины стеной шириной почти в два километра.'],
      ['Плавильня', [-42.29075, -128.4816, 260, 78, 215], 'Станция на берегу черпает лаву ковшом и льёт из неё блоки. Её придумали мы.'],
      ['Кузнец', [-22.245, 69.074, 5200, 86, 20, 18.2], 'Вулкан с озером лавы в кратере. Пепел в его дыму трётся, заряжается, и в столбе бьют молнии.']],
    tale: ['Гигант и соседние спутники мнут Окалину приливами, поэтому тепла из недр выходит столько же, сколько на Ио, спутнике Юпитера: около 2,5 ватта с квадратного метра. На Земле в среднем в тридцать раз меньше.', 'Образцами были настоящие места: реки Килауэа на Гавайях, озеро Эртале в Эфиопии, трещины Исландии и вулканы Ио. Таких рек по всей планете в природе не нашли, это наше допущение. Воды на Окалине нет, и модель жизни здесь не допускает: обоих жителей придумали мы.'] },
  'life-orthros': { name: 'Ортрос', line: 'Планета чёрных хребтов, где рассвет приходит стеной огня', sight: true, beasts: [
    ['dawn', 'Рассвет', 3200, 'Впереди солнца идёт стена пепла и огня. Она появится на горизонте сама и накроет это место. Время до неё показано ниже.'],
    ['refuge', 'Убежище', 21, 'Ворота в лавовую трубу. Часы над ними идут по времени планеты и показывают, сколько осталось до рассвета. За десять минут до него загорается тревога, и ворота закрываются.'],
    ['hall', 'Внутри', 92, 'Зал под застывшей лавой. Здесь пережидают огонь: койки, вода, воздух и такие же часы в глубине.']],
    tale: ['Солнце здесь вчетверо шире нашего и греет в восемь раз сильнее. За ночь камень остывает, а с первым светом раскаляется: на экваторе пепельный грунт за сутки проходит путь от −50 до +380 градусов.', 'Рассвет обходит планету за 52 часа и никогда не останавливается. На экваторе он движется со скоростью почти 700 километров в час, на 80-й широте 120. Уйти от него пешком можно только у самого полюса, поэтому здесь прячутся под землёй.', 'Стену огня придумали мы: в природе такой нет. Но рассвет, который обходит планету, есть и на Меркурии, а пыльные стены высотой до двух с половиной километров бывают на Земле.'] },
  'life-orthea': { name: 'Ортея', line: 'Суши здесь нет: живой океан сам строит фигуры и сам их разбирает', sight: true, beasts: [
    ['tide:station', 'Камертон', 330, 'Станция над океаном, похожая на камертон. Между её опорами на тросе висит колокол, в нём спускаются к самой плёнке.'],
    ['tide:eddy', 'Омут', 210, 'Воронка глубиной в семьдесят этажей. Складки плёнки сходятся к середине и уходят вниз.'],
    ['tide:crown', 'Корона', 360, 'Кольцо острых шипов. Так же встаёт магнитная жидкость, если поднести к ней магнит, только здесь шипы выше небоскрёбов.'],
    ['tide:loops', 'Петли', 666, 'Семнадцать скрученных арок. Похожие петли из плазмы стоят над пятнами на Солнце.'],
    ['tide:columns', 'Столпы', 1290, 'Вырастают почти за минуту, стоят две минуты и уходят обратно. Внутри плывут капли, как в лавовой лампе.']],
    tale: ['Под тонкой металлической плёнкой лежит тёмная жидкость, и вся она ведёт себя как одно живое существо. Океан закручивает воронки, вытягивает шипы, строит столпы и арки. Зачем, никто не знает.',
      'Планета ходит вокруг янтарной звезды, а в двенадцать раз дальше стоит вторая, белая. Поэтому дней здесь два, янтарный и белый. Когда зашли обе звезды, океан светится сам.',
      'Океан, станцию и всю планету придумали мы, в природе такое неизвестно. Формы взяты с настоящих образцов: магнитной жидкости, петель на Солнце, водоворотов и лавовой лампы.'] } };
// The ocean of Orthea (docs/living-ocean.md): its figures are places to fly to, and the day over them is chosen.
const LIGHTS = [['amber', 'Янтарный день'], ['white', 'Белый день'], ['night', 'Ночь']], tidal = f => /^tide:/.test(f || '');
/// Places of the city, which have pictures and no bodies.
const place_ = f => f.startsWith('town.');
/// The station and the halls of the snow world, which the scene leads to (`ice` of LIFE): [name, what is said there].
const ICE = { station: ['Станция «Полынья»', 'Дома стоят на опорах, чтобы их не заносило: ветер проносит снег под ними.'], halls: ['Под ледник', 'Дневной свет проходит сквозь лёд, поэтому залы синие.'],
  hall: ['Большой зал', 'Через колодец в своде падает свет, под ним солёное озеро.'], lake: ['Над озером', 'Вода солёная и почти неподвижная.'], blue: ['Голубой зал', 'Здесь лёд над головой тоньше, поэтому светлее.'], out: ['Наружу', ''] };
/// A kind made by the generator has a colon in its name, a picture has none.
const shot = f => `alien/pictures/${f.replace(/:/g, '-')}.webp${V}`;
const GAS = 'Газовая планета, твёрдой земли нет', BARE = 'Жизни здесь нет';
/// What a planet without creatures of LIFE is, in a line: its people is known only when the page has worked it out (works.js). By far the hottest gas planets have no clouds one could live in.
const WILD = { ice: ['Ледяной мир: на поверхности пусто, подо льдом может быть жизнь', 'Ледяной мир: подо льдом живёт целый народ'], sky: ['Газовая планета: твёрдой земли нет, жизнь возможна только в облаках', 'Газовая планета: в её облаках живёт целый народ'] };
const wild = w => { const it = window.GenesisWorks && window.GenesisWorks.people(w.id), no = it && it.no; if (w.gassy) return no || w.teqK > 400 ? GAS : WILD.sky[+!!w.nation]; return !no && w.stage === 'subsurface' && w.meanC < -5 ? WILD.ice[+!!w.nation] : w.stage === 'plants' ? 'Условия допускают растения' : BARE; };

const svg = s => 'data:image/svg+xml,' + encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96">' + s + '</svg>');
const ball = (c, bands) => svg(`<defs><radialGradient id="a" cx=".33" cy=".3" r=".8"><stop offset="0" stop-color="${c}"/><stop offset=".45" stop-color="${c}" stop-opacity=".75"/><stop offset="1" stop-color="#05060a"/></radialGradient><clipPath id="c"><circle cx="48" cy="48" r="43"/></clipPath></defs><circle cx="48" cy="48" r="43" fill="#0a0a0c"/><circle cx="48" cy="48" r="43" fill="url(#a)"/>${bands ? '<g clip-path="url(#c)" fill="#fff" opacity=".13"><path d="M0 22h96v7H0zM0 40h96v4H0zM0 55h96v10H0zM0 74h96v4H0z"/></g>' : ''}`);

window.GENESIS_LIFE = LIFE;      // why its beasts are so, for why.js
window.GenesisAlien = async o => {
  const got = await fetch('alien/systems.json' + V); if (!got.ok) throw new Error('alien/systems.json: ' + got.status); const { systems } = await got.json();
  const place = ([lat, lon, distance, tilt]) => ({ lat, lon, distance, tilt }), homes = await fetch('alien/places.json' + V).then(r => r.json()).catch(() => ({})); for (const f in homes) homes[f] = homes[f].map(place);
  /// The giant in the sand has no herd to look for: its rings stand in the numbers of its planet, and the scene says from which side it comes out next.
  for (const p of systems.flatMap(q => q.planets)) if (p.skytown) homes['town.out'] = [place([p.skytown.lat, p.skytown.lon, 5000, 82])]; else if (p.ridger) homes.ridger = p.ridger.places.map(([lat, lon]) => place([lat, lon, 440, 81])); else if (p.dawn) homes.dawn = homes.refuge = homes.hall = [];
  // The stars and the gas planets of the list, painted as the scene does it (faces.js).
  const suns = [...new Set(systems.flatMap(q => [q.star, ...q.star.companions || []]).map(s => s.kelvin))], clouds = systems.flatMap(q => q.planets.filter(p => p.gas && !LIFE[p.id]).map(p => ({ gas: p, star: q.star }))), painted = await window.GenesisFaces([...suns.map(kelvin => ({ kelvin })), ...clouds]);
  const sun = k => painted[suns.indexOf(k)], cloudy = p => painted[suns.length + clouds.findIndex(c => c.gas === p)];
  const worlds = [], star = window.GenesisStar;
  systems.forEach((q, n) => {
    const s = q.star, light = { starK: s.kelvin, starL: s.radiusSun ** 2 * (s.kelvin / 5772) ** 4, starM: s.massSun }, main = q.planets.flatMap(p => [p, ...p.moons || []]).find(p => LIFE[p.id]), cls = star.klass(s.kelvin, s.radiusSun);
    const sunny = { id: s.id, set: 'life', invented: true, kind: 'star', parent: null, order: n, ...light, main: main.id, system: () => q, thumb: sun(s.kelvin), cls, badge: cls.letter, radiusKm: s.radiusSun * 695700, meanC: s.kelvin - 273, moons: q.planets.length, span: Math.max(...q.planets.map(p => p.au)), gravity: 28 * s.massSun / s.radiusSun ** 2, notes: {} };
    sunny.kids = q.planets.map(p => {
      const m = p.numbers, air = m && m.pressurePa > 100 ? m.make.env : null, own = LIFE[p.id], o2 = air ? air[2] / 1e3 : 0, co2 = air ? air[8] / 1e6 : 0;
      return { id: p.id, set: 'life', invented: true, calculated: true, caption: own && own.note || LIFE[main.id].sight ? own && own.note || 'Таких миров никто не видел. Климат посчитала модель GENESIS, остальное придумали мы.' : 'Таких миров никто не видел. Климат посчитала модель GENESIS, а существ придумали и нарисовали под этот климат.', living: own ? own.beasts.map(b => b[0]) : null, kind: 'planet', parent: s.id, flies: true, order: p.au, ...light, thumb: own ? `alien/pictures/${p.id}.webp${V}` : p.gas && cloudy(p) || ball(p.color, !!p.gas), kids: null, cls: null,
        radiusKm: p.radiusEarth * 6371, gravity: m ? m.gravityG : p.gas.gravityG, meanC: Math.round(m ? m.surfaceC : (p.gas.breath ? p.gas.breath.kelvin : p.gas.teqK) - 273), minC: null, maxC: null, pressurePa: m ? m.pressurePa : p.gas.breath ? p.gas.breath.bar * 1e5 : null, gassy: !m, stage: m && m.stage, teqK: p.gas && p.gas.teqK,
        gases: air ? [['N₂', Math.max(0, 1 - o2 - co2)], ['O₂', o2], ['CO₂', co2]].filter(g => g[1] > 1e-4) : p.gas && p.gas.breath ? [['N₂', .78], ['O₂', .21]] : [], au: p.au, periodDays: p.days, dayHours: m && !m.locked ? m.dayHours : m ? null : p.gas.hours, locked: m ? m.locked : p.gas.locked, ecc: 0, M0: p.phase * 2 * Math.PI, notes: {} };
    }).flatMap((w, i) => { const l = (q.planets[i].moons || []).map(m => Object.assign(window.GenesisInvented.world(m, w, 'life'), { invented: true }, LIFE[m.id] && { moonlet: undefined, vortex: m.vortex, living: LIFE[m.id].beasts.map(b => b[0]), thumb: `alien/pictures/${m.id}.webp${V}` })); w.moons = l.length || undefined; return [w, ...l]; });      // each planet with its moons behind it
    // Another star of the same planets, a page of its own in the wheel.
    const mates = (s.companions || []).map(m => { const c = star.klass(m.kelvin, m.radiusSun); return { id: m.id, set: 'life', invented: true, kind: 'star', mate: main.id, parent: s.id, order: m.au, starK: m.kelvin, starL: m.radiusSun ** 2 * (m.kelvin / 5772) ** 4, starM: m.massSun, system: () => q, thumb: sun(m.kelvin), cls: c, badge: c.letter, kids: [], radiusKm: m.radiusSun * 695700, meanC: m.kelvin - 273, moons: 0, span: m.au, au: m.au, ecc: m.e, periodDays: m.days, phase0: m.phase * 180 / Math.PI, gravity: 28 * m.massSun / m.radiusSun ** 2, notes: {} }; });
    if (mates.length) { sunny.kids.push(...mates); sunny.span = Math.max(sunny.span, ...mates.map(m => m.au)); }
    worlds.push(sunny, ...sunny.kids);
  });
  const find = id => worlds.find(w => w.id === id);
  function speak() {
    for (const w of worlds) {
      if (w.moonlet) { window.GenesisInvented.words(w); continue; }
      if (w.mate) { Object.assign(w, { title: T('Белая звезда Ортеи'), sub: '', line: T('Вторая звезда: светит издали и приносит планете белый день'), type: T(w.cls.name), caption: T('Система смоделирована.'), notes: { heat: '', size: '', mass: '', light: '' } }); continue; }
      const own = LIFE[w.id], home = LIFE[w.main || (find(w.parent) || {}).main], calc = T('расчёт GENESIS');
      if (w.kids) Object.assign(w, { title: T('Система «{n}»', { n: T(home.name) }), sub: '', line: T(home.line), type: T(w.cls.name), caption: T('Система смоделирована.'), notes: { heat: '', size: '', mass: '', light: '' } });
      else Object.assign(w, { title: own ? T(own.name) : T(home.name) + ' ' + w.id.slice(-1), sub: own ? T(w.kind === 'moon' ? 'Смоделированный спутник' : 'Смоделированный мир') : T.num(w.meanC) + ' °C', line: T(own ? own.line : wild(w)), notes: { heat: calc, mass: '' }, caption: T(own && own.note ? own.note : own ? 'Мир смоделирован. Климат посчитан моделью, существа нарисованы под него.' : 'Мир смоделирован, климат посчитан моделью.') });
    }
  }
  speak(); if (T.onchange) T.onchange(speak); addEventListener('genesis:nation', e => { const w = e.detail && e.detail.world; if (w && w.set === 'life' && !LIFE[w.id]) speak(); });

  // ---- on the picture: a button for everybody who lives here
  /// Who lives on a world: the three of LIFE, then those the scene itself makes from the numbers of the planet (`made` in its list): there are hundreds, so the few telling ones (`main`).
  /// Those LIFE already names are not said twice.
  const folk = w => [...(LIFE[w.id] ? LIFE[w.id].beasts : []), ...(at && at.world === w && at.view.fauna ? at.view.fauna.kinds.filter((k, i, l) => k.made && (k.main || k.at || !l.some(q => q.made && q.main))).map(k => { if (k.at) homes[k.file] = k.at.map(place); return [k.file, k.name, Math.max(k.tall, k.length), k.line]; }).filter(k => !(LIFE[w.id] && LIFE[w.id].beasts.some(b => b[0] === k[0]))) : [])];
  let at = null, run = 0, chosen = null, open = false, sunk = false; const spots = () => at && at.spots.querySelector('div:not(.clock)');
  /// The row over the picture names the creatures of LIFE; a dozen and a half more would hide the planet, so they wait behind one button and stand in the panel.
  function buttons() {
    if (!at || !at.world.living) return; let row = spots(); if (!row) { row = document.createElement('div'); at.spots.prepend(row); }
    const all = folk(at.world), own = LIFE[at.world.id].show || LIFE[at.world.id].beasts.length, list = all.filter((b, i) => open || i < own);
    for (const b of row.querySelectorAll('[data-beast], [data-more], [data-vortex], [data-sight], [data-ice], [data-sky]')) b.remove();      // the places of the ground (wonders() of explore.js) stand in the same row, behind them
    const ice = LIFE[at.world.id].ice;
    row.insertAdjacentHTML('afterbegin', (ice ? (sunk ? ['hall', 'lake', 'blue', 'out'] : ice).map(k => `<button type="button" data-ice="${k}">${esc(T(ICE[k][0]))}</button>`).join('') : '') + (sunk ? [] : list).map(([f, n]) => `<button type="button" data-beast="${f}" aria-pressed="${f === chosen}">${esc(T(n))}</button>`).join('') + (all.length > own ? `<button type="button" data-more aria-expanded="${open}">${esc(open ? T('Свернуть') : T('Ещё {n}', { n: all.length - own }))}</button>` : '') + (at.world.vortex ? `<button type="button" data-vortex aria-pressed="${chosen === 'vortex'}">${esc(T('Водоворот'))}</button>` : '')
      + (at.world.living.some(tidal) ? LIGHTS.map(([k, n]) => `<button type="button" data-beast="light:${k}" aria-pressed="${k === day}">${esc(T(n))}</button>`).join('') : '') + (LIFE[at.world.id].sights || []).map(([n], i) => `<button type="button" data-sight="${i}" aria-pressed="false">${esc(T(n))}</button>`).join('') + skies().map(k => `<button type="button" data-sky="${k}" aria-pressed="false">${esc(T(SKY[k]))}</button>`).join('')); at.spots.hidden = false;
  }
  // Where each of them stands is known ahead (places.json), so the camera leaves at once; the scene then says where the herd is now, and only if that is
  // elsewhere the flight is led there. Pressed again beside one of them, it goes on to the next place.
  let late = null, last = null, day = null;
  const mark = file => { chosen = file; for (const b of document.querySelectorAll('#spots [data-sight], #spots [data-sky]')) b.setAttribute('aria-pressed', 'false'); if (file) for (const b of document.querySelectorAll('#spots [data-i]')) b.setAttribute('aria-pressed', 'false'); for (const b of document.querySelectorAll('#spots [data-beast], .dwellers [data-beast]')) b.setAttribute('aria-pressed', b.dataset.beast === file); for (const b of document.querySelectorAll('#spots [data-vortex]')) b.setAttribute('aria-pressed', file === 'vortex'); };
  const apart = (a, b) => { const R = Math.PI / 180; return Math.acos(Math.min(1, Math.sin(a.lat * R) * Math.sin(b.lat * R) + Math.cos(a.lat * R) * Math.cos(b.lat * R) * Math.cos((a.lon - b.lon) * R))); };      // radians
  /// The camera goes to stand beside the body at `to`, with the light from behind one shoulder.
  function lead(mine, d, to) {
    const view = mine.view, sun = view.state().sun, locked = mine.world.locked, flies = ((view.fauna && view.fauna.kinds || []).find(k => k.file === d[0]) || {}).fly;
    const R = Math.PI / 180, up = sun ? sun.lat * R : 0, turn = (locked && sun ? sun.lon - to.lon : 45) * R, la = to.lat * R, az = Math.atan2(Math.sin(turn) * Math.cos(up), Math.cos(la) * Math.sin(up) - Math.sin(la) * Math.cos(up) * Math.cos(turn)) / R;
    view.go({ lat: to.lat, lon: to.lon, distance: flies ? Math.max(16, d[2] * 4.5) : Math.max(to.distance, 6), tilt: flies ? 88 : to.tilt, heading: az + 140, ...(locked ? {} : { hour: 9 }) });
  }
  /// From beside its ring both of its leaps lie across the picture. It comes out when the camera has just arrived; the star is low on the right.
  function rise(mine, d) {
    const view = mine.view, world = view.view || view, p = mine.spots.querySelector('p'), q = world.ridger && world.ridger(mine.world.id, 13), to = q || homes.ridger[0]; if (p) p.textContent = T(d[3]);
    last = { file: d[0], mine, to }; view.go({ lat: to.lat, lon: to.lon, heading: q ? q.heading : 0, distance: innerWidth < innerHeight ? 640 : 440, tilt: 81, sun: [0, (to.lon + 64 + 540) % 360 - 180] }); return true;
  }
  /// A place of the snow world: its station, or the halls under its icefall (view.halls of the scene); inside, the row names the halls.
  async function iced(k) {
    const mine = at, me = ++run, view = mine.view, world = view.view || view, q = systems.flatMap(s => s.planets).find(p => p.id === mine.world.id), p = mine.spots.querySelector('p'); mark(null); if (p) p.textContent = ICE[k][1] ? T(ICE[k][1]) : '';
    if (k === 'station') { const s = q.station; if (view.sunOver) view.sunOver(s.lat + 22, s.lon + 62); view.go({ lat: s.lat, lon: s.lon, distance: innerWidth < innerHeight ? 150 : 95, tilt: 82, heading: 150 }); return; }
    if (!world.halls || !world.halls(k === 'halls' ? 'hall' : k, mine.world.id)) return; if (sunk) return; sunk = true; buttons();
    // Out again by a button, by hand or by another flight: the row is as before.
    for (let i = 0, was = false; at === mine && (world.beneath || !was && i < 240); i++) { was = was || !!world.beneath; await new Promise(r => setTimeout(r, 250)); }
    sunk = false; if (at === mine) buttons();
  }
  /// To a place of the city: the scene leads the camera there by itself, from wherever it is. The star stands low in the west, so the clouds have shade.
  function moor(mine, d) {
    const view = mine.view, world = view.view || view, p = mine.spots.querySelector('p'), home = homes['town.out'][0]; if (p) p.textContent = T(d[3]);
    last = { file: d[0], mine, to: home }; if (world.sunOver && !world.town) world.sunOver(-14, (home.lon - 52 + 540) % 360 - 180); return !!(world.skytown && world.skytown(d[0].slice(5), true, mine.world.id));
  }
  /// The great whirlpool of a world of water: no body, a place on the sea, seen from above with the whole of its throat in the picture.
  function whirl() {
    const w = at && at.world.vortex, p = w && at.spots.querySelector('p'); if (!w) return; run++; last = null; mark('vortex');
    if (p) p.textContent = T('Воронка шириной в полтора километра над самой глубокой впадиной моря. Она придумана, а глубину посчитали по скорости воды.');
    at.view.go({ lat: w.lat, lon: w.lon, distance: innerWidth < innerHeight ? 7600 : 5200, tilt: 62, heading: w.heading || 0, hour: 9 });
  }
  /// To a figure of the living ocean, or another day over the one at hand.
  function sail(file) {
    const v = at.view.view || at.view, [what, to] = file.split(':'), now = v.tiding, p = at.spots.querySelector('p'); if (!v.tide) return false; run++;
    if (what === 'light') { day = to; if (!v.tide(now && now.stop || (tidal(chosen) ? chosen.slice(5) : 'columns'), to)) return false; if (!tidal(chosen)) chosen = 'tide:' + (now && now.stop || 'columns'); }
    else { const fresh = !now || !day; if (fresh) day = day || 'amber'; if (!v.tide(to, fresh ? day : undefined)) return false; chosen = file; }
    const d = LIFE[at.world.id].beasts.find(b => b[0] === chosen); if (p && d) p.textContent = T(d[3]); mark(chosen); for (const [k] of LIGHTS) for (const b of document.querySelectorAll(`#spots [data-beast="light:${k}"]`)) b.setAttribute('aria-pressed', k === day); return true;
  }
  /// A place of the planet that has a name of its own (sights of LIFE), by day unless it says an hour.
  function sight(i) {
    const q = at && at.world.living && (LIFE[at.world.id].sights || [])[i]; if (!q) return; run++; mark(null); const [n, [lat, lon, distance, tilt, heading, hour = 9], why] = q, p = at.spots.querySelector('p'); if (p) p.textContent = T(why);
    for (const b of document.querySelectorAll('#spots [data-sight]')) b.setAttribute('aria-pressed', +b.dataset.sight === i); at.view.go({ lat, lon, distance, tilt, heading, hour });
  }
  /// How a people goes to space (docs/spaceflight.md): the start seen from the ground, then the camera flies along; its station; its ship to other planets.
  const SKY = { launch: 'Старт в космос', along: 'Лететь следом', station: 'Станция на орбите', ferry: 'Паром', first: 'Первый спутник', yard: 'Сборка корабля', satellite: 'Спутник связи', ship: 'Корабль к планетам', mine: 'Металл с астероида', great: 'Большой корабль', far: 'Корабль к звёздам', stars: 'К другим звёздам' };
  const WAYS = { thread: 'С земли до орбиты натянута нить. Кабина поднимается по ней несколько дней и ничего не сжигает.', river: 'В двух трубах по кругу бежит железо и само держит их над воздухом. Корабль цепляется за него магнитами и разгоняется.', beam: 'Пузырь поднимает корабль выше облаков. Дальше луч с земли греет в нём воду, и пар толкает его на орбиту.', rocket: 'Ракета сжигает топливо и бросает пустые ступени.', spirit: 'Ракета сжигает спирт с кислородом и бросает пустые ступени.', wings: 'Крылатая машина поднимает ракету на {km} км за {min} мин и отпускает. Кнопка «Лететь следом» показывает сам пуск.', tube: 'На склоне горы пар в двух трубах разгоняет сани с ракетой до {v} м/с. Дальше ракета летит сама, а сани тормозят.' };
  const pad = () => { const p = at && systems.flatMap(s => s.planets).find(p => p.id === at.world.id); return p && p.spaceport; };
  function skies() { const p = pad(), v = at && (at.view.view || at.view); return !p || !v.launch ? [] : ['launch', 'along', ...(p.station ? ['station'] : []), ...(p.station && p.ferry ? ['ferry'] : []), ...(p.station && p.flights ? ['yard'] : []), ...(p.one && p.satellites > 0 ? ['first'] : []), ...(p.relay && p.satellites > 1 ? ['satellite'] : []), ...(p.planets ? ['ship'] : []), ...(p.mine && p.mine.from <= 0 ? ['mine'] : []), ...(p.station && p.great && v.farship ? ['great'] : []), ...(p.station && v.farship && window.GenesisWave && GenesisWave.ship(at.world.id) ? ['far'] : []), ...(window.GenesisWave && GenesisWave.has(at.world.id) ? ['stars'] : [])]; }
  /// Its first ship that goes to another planet, not to a moon.
  function abroad(v) { const far = new Set(systems.flatMap(s => s.planets).map(p => p.id)); for (let i = 0, q; i < 24 && (q = v.ship(i)); i++) if (far.has(q.to) && q.to !== at.world.id) return i; return 0; }
  function rise_(k) {
    if (k === 'stars') { GenesisWave.open(at.world.id, T(at.world.name)); return; }
    const v = at && (at.view.view || at.view); if (!v || !v.escort) return; run++; last = null; mark(null); const port = pad(), now = v.rocket, flying = now && now.seconds > -30 && !now.orbit, p = at.spots.querySelector('p');
    const which = k === 'ship' ? abroad(v) : k === 'satellite' ? 1 : 0;      // the first satellite of a people is another, small one
    const far = k === 'far' && GenesisWave.ship(at.world.id); if (far) v.farship(far.form); if (k === 'great') v.farship(port.great);      // both hang beside the station of today
    // By day, or there is nothing to see: the clock goes on to the light.
    if (k === 'station' || k === 'yard' || k === 'satellite' || k === 'ship' || k === 'mine' || k === 'far' || k === 'great' || k === 'ferry' || k === 'first') v.time(v.sunlit(k === 'first' ? 'satellite' : k === 'great' ? 'far' : k, which)); else if (now && (k === 'launch' || !flying)) v.time(v.daylight(at.world.id, now.lat, now.lon));
    if (k === 'launch' || k === 'along') { const way = now && now.way, lead = now && now.lead || 0; if (k === 'launch' || !flying) v.launch(way === 'wings' ? k === 'launch' ? lead + 6 : 25 : lead + (k === 'launch' ? 12 : 4)); v.escort('rocket', { ground: k === 'launch' }); } else v.escort(k === 'first' ? 'satellite' : k === 'great' ? 'far' : k, { which });
    if (p) p.textContent = k === 'far' ? T('Таким он уйдёт к другой звезде. На борту {n} спящих. На старте он весит {t} тыс. тонн, из них {p} % топлива. В пути он проведёт {y} лет, а тела спящих постареют на {a}. Сейчас его ещё нет.', { n: T.num(far.heads), t: T.num(far.tonnes / 1000), p: Math.round(far.fuel * 100), y: T.num(far.years), a: far.aged }) : k === 'great' ? T('Больше этого корабля строить невыгодно. На борту {n} пассажиров, путь длится {d} дней. Круглые листья сбрасывают лишнее тепло.', { n: T.num(port.liner.heads), d: port.liner.days }) + ' ' + (port.liner.guard === 2 ? T('Петли провода держат магнитное поле, оно отводит лучи.') + ' ' : '') + T('Такой появится через {y} лет.', { y: T.num(port.liner.year) }) : k === 'station' ? T('Она вращается, чтобы у пола был вес.') + (port && port.house ? ' ' + T('Жителей здесь {n}, каждый остаётся на {d} дней.', { n: port.house.folk, d: port.house.stay }) : '') : k === 'ferry' ? T('Паром возит жителей станции домой и обратно. Мест в нём {n}, а паромов {k}: столько нужно, чтобы все могли улететь сразу.', { n: port.ferry[0], k: port.ferry[1] }) + ' ' + (port.ferry[15] === 1 ? T('Перед спуском он раскрывает широкий щит и тормозит высоко, где воздух редкий и греет слабее.') + ' ' : '') + T(port.ferry[9] === 2 ? 'Щит потеет, как кожа: вода уносит жар.' : port.ferry[9] === 1 ? 'Тупой конец обгорает о воздух, и после каждого полёта его кладут заново.' : 'Щит раскаляется и сам отдаёт это тепло светом.') : k === 'first' ? T('С него всё началось. Он весит {m} кг и только подаёт сигнал. Длину стержней, {l} см, задала волна, на которой он звучит.', { m: T.num(port.one[5], 1), l: Math.round(port.one[1] * 100) }) : k === 'satellite' ? T('Ширину тарелки выбрал расчёт: чем она шире, тем меньше тока уходит на связь, но тем она тяжелее.') : k === 'yard' ? T('Корабль к спутнику собирают по частям. Пришло {n} грузов из {all}, в каждом до {t} т.', { n: now ? now.come : 0, all: port.flights, t: T.num(port.tonnes, 1) }) : k === 'ship' ? T('Корабль собрала модель: перебрала двигатели, корпуса и крылья и оставила самое дешёвое для этого народа.') + (port && port.engine && window.GenesisWave ? ' ' + GenesisWave.engine(port.engine, port.ship[7] / 1000) : '') : k === 'mine' ? T(pad().mine.skin ? 'Осколок железного ядра, {n} м. Он в оболочке, зеркало за ним плавит металл светом звезды.' : 'Осколок железного ядра, {n} м. Витки с током держат его и греют, пока металл не потечёт. Всё это питает свет звезды.', { n: pad().mine.wide }) : T(WAYS[now && now.way !== 'rocket' && now.way || (port && port.road && port.road.gives === 2 ? 'spirit' : 'rocket')], port && port.road ? { km: Math.round(port.road.high / 1000), min: Math.round((now && now.lead || 0) / 60), v: Math.round(port.road.speed) } : {});
    for (const b of document.querySelectorAll('#spots [data-sky]')) b.setAttribute('aria-pressed', b.dataset.sky === k);
  }
  /// Before the wall of the dawn: it is always somewhere, so the camera goes to a place of the high north where it comes in a few minutes. The clock stays as it is.
  const DAWN = { lat: 80, soon: 150, distance: 5000, tilt: 87, heading: 95 }; let ticking = 0;
  const dawnAt = to => { const w = at && at.view.view || at && at.view; return w && w.dawn ? w.dawn(at.world.id, to, at.world.dayHours) : null; };
  function dawn(mine, d) {
    const p = mine.spots.querySelector('p'); let lon = 0, q = null; for (let i = 0; i < 4; i++) { q = dawnAt({ lat: DAWN.lat, lon }); if (!q) break; lon += (q.seconds - DAWN.soon) / (mine.world.dayHours * 3600) * 360; } if (p) p.textContent = T(d[3]);
    lon = ((lon + 540) % 360 + 360) % 360 - 180; if (!q) return false; last = { file: d[0], mine, to: { lat: DAWN.lat, lon } }; mine.view.go({ lat: DAWN.lat, lon, heading: DAWN.heading, distance: DAWN.distance, tilt: DAWN.tilt }); return true;
  }
  /// Where one hides from it (examples/world/Refuge.h): before the gate, or in the hall behind it, on whose axis the camera looks in. The clock stays as it is here too.
  function shelter(mine, d) {
    const q = systems.flatMap(k => k.planets).find(k => k.id === mine.world.id).refuge, p = mine.spots.querySelector('p'), inside = d[0] === 'hall', R = Math.PI / 180, on = inside ? 45 : 0, m = mine.world.radiusKm * 1000 * R; if (p) p.textContent = T(d[3]);
    const to = { lat: q.lat + on * Math.cos(q.turn * R) / m, lon: q.lon + on * Math.sin(q.turn * R) / m / Math.cos(q.lat * R) }; last = { file: d[0], mine, to };
    mine.view.go({ ...to, heading: q.turn - (inside ? 0 : 15), distance: inside ? 26 : innerWidth < innerHeight ? 80 : 52, tilt: inside ? 84 : 86 }); return true;
  }
  /// How long until it is over the place under the eye, on the planet's own clock.
  function countdown() {
    let e = document.getElementById('dawn'); const s = at && LIFE[at.world.id] && LIFE[at.world.id].sight && at.view.state(), q = s && isFinite(s.lat) ? dawnAt(s) : null;
    if (!q) { if (e) e.remove(); return; } if (!e) { e = document.createElement('p'); e.id = 'dawn'; e.className = 'clock'; } if (e.parentNode !== at.spots) at.spots.append(e);
    const t = q.seconds, m = Math.round(Math.abs(t) / 60), long = m < 1 ? T('меньше минуты') : m < 120 ? T('{n} мин', { n: m }) : T('{n} ч', { n: T.num(Math.round(m / 60)) });
    const say = t > 1e9 ? T('Здесь рассвета не бывает') : t > 0 ? T('До рассвета здесь {t}', { t: long }) : T('Рассвет прошёл здесь {t} назад', { t: long }); if (e.textContent !== say) e.textContent = say; at.spots.hidden = false;
  }
  async function visit(file, there) {
    if (at && at.world.living && at.world.living.some(tidal) && /^(tide|light):/.test(file)) return sail(file);
    mark(file); const mine = at, me = ++run, d = mine && mine.world.living && folk(mine.world).find(b => b[0] === file); if (!d) { late = file; return false; }      // asked for on the way there: it waits for the landing
    if (file === 'ridger') return rise(mine, d); if (place_(file)) return moor(mine, d);
    if (file === 'dawn') return dawn(mine, d); if (file === 'refuge' || file === 'hall') return shelter(mine, d);
    const view = mine.view, p = mine.spots.querySelector('p'), s = view.state(), list = homes[file] && homes[file].length ? homes[file] : folk(mine.world).flatMap(b => homes[b[0]] || []);      // nobody has written down where: down to the ground where others live, and the search leads on from there
    if (p) p.textContent = T(d[3]);
    const to = there || (last && last.file === file && last.mine === mine ? list[(list.indexOf(last.to) + 1) % list.length] : list.reduce((a, q) => !a || apart(s, q) < apart(s, a) ? q : a, null));
    if (to) { last = { file, mine, to }; lead(mine, d, to); } if (!view.fauna) return !!to;
    const sun = s.sun, here = await view.fauna.find(file, to || (sun && mine.world.locked ? { lat: sun.lat + 4, lon: sun.lon - 42 } : null)).catch(() => null);
    if (at !== mine || me !== run) return false; const H = window.GENESIS_HERDS; if (H && H.join && (here || to)) H.join({ file, spot: { distance: Math.max(60, d[2] * 4.5), ...(here || to) } }); if (!here) return !!to;
    if (!to || apart(to, here) * mine.world.radiusKm * 1000 > 60) lead(mine, d, here); return true;
  }
  addEventListener('genesis:land', e => { at = e.detail; buttons(); clearInterval(ticking); ticking = 0; if (LIFE[at.world.id] && LIFE[at.world.id].sight) { countdown(); ticking = setInterval(countdown, 1000); } const f = o.wanted && o.wanted() || late; late = null; if (at.world.living) later(at.world); if (f && at.world.living && at.world.living.includes(f)) visit(f); });
  addEventListener('genesis:leave', () => { at = null; clearInterval(ticking); countdown(); run++; last = chosen = day = null; open = sunk = false; });
  document.addEventListener('click', e => { if (e.target.closest && e.target.closest('[data-more]')) { open = !open; buttons(); return; } if (e.target.closest && e.target.closest('[data-vortex]')) { whirl(); return; } const i = e.target.closest && e.target.closest('[data-ice]'); if (i && at) { iced(i.dataset.ice); return; } const g = e.target.closest && e.target.closest('[data-sight]'); if (g) { sight(+g.dataset.sight); return; } const y = e.target.closest && e.target.closest('[data-sky]'); if (y) { rise_(y.dataset.sky); return; } const b = e.target.closest && e.target.closest('[data-beast]'); if (!b) { if (e.target.closest && e.target.closest('#spots [data-i]')) mark(null); return; } if (b.closest('.alien')) o.dive(b.dataset.beast); else visit(b.dataset.beast); });
  if (T.onchange) T.onchange(() => { buttons(); if (at && at.world.living) later(at.world); });

  // ---- beside the planet: portraits of those who live there, drawn from the very models of the scene by the engine of the cards (docs/stage.md)
  const size = m => !m ? '' : T('{x} м', { x: T.num(m, m < 10 && m % 1 ? 1 : 0) });
  const faces = { ridger: shot('ridger'), dawn: shot('dawn'), refuge: shot('refuge'), hall: shot('hall'), ...Object.fromEntries(LIFE['life-eola'].beasts.map(b => [b[0], shot(b[0])])), ...Object.fromEntries(LIFE['life-orthea'].beasts.map(b => [b[0], shot(b[0])])) }, card = w => w.living && LIFE[w.id] ? `<h2>${esc(T(place_(LIFE[w.id].beasts[0][0]) ? 'Где здесь побывать' : LIFE[w.id].sight ? 'Что здесь увидеть' : 'Кто здесь живёт'))}</h2><div class="dwellers">${folk(w).map(([f, n, m]) => `<button type="button" data-beast="${f}" aria-pressed="false"><span data-face="${f}">${faces[f] ? `<img src="${faces[f]}" alt="">` : ''}</span><b>${esc(T(n))}</b><i>${esc(size(m))}</i></button>`).join('')}</div>` : '';
  const face = (f, src) => { faces[f] = src; for (const e of document.querySelectorAll(`[data-face="${f}"]`)) if (!e.firstChild) { const i = new Image(); i.alt = ''; i.src = src; e.append(i); } };
  const unzip = b => { const u = new Uint8Array(b); return u[0] === 31 && u[1] === 139 ? new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer() : b; };
  /// The model as the cards read it: the near body alone, its three pictures put back into the file.
  async function whole(f) {
    const made = at && at.view.fauna && at.view.fauna.kinds.some(k => k.file === f && k.made) && await at.view.fauna.bodyOf(f), got = async e => { const r = await fetch('world/animals/' + f + e); if (!r.ok) throw new Error(f + e + ': ' + r.status); return r.arrayBuffer(); }, [glb, ...pics] = made ? [made.glb, ...made.pictures] : await Promise.all([got('.glb.gz').then(unzip), got('.webp'), got('.n.webp'), got('.m.webp')]);
    const v = new DataView(glb), n = v.getUint32(12, true), d = JSON.parse(new TextDecoder().decode(new Uint8Array(glb, 20, n))), bin = new Uint8Array(glb, 28 + n, v.getUint32(20 + n, true)), parts = [bin]; let end = bin.length;
    const pad = k => { if (k % 4) { parts.push(new Uint8Array(4 - k % 4)); return 4 - k % 4; } return 0; }; end += pad(end);
    d.images = []; d.textures = []; pics.forEach((p, i) => { d.images.push({ mimeType: 'image/webp', bufferView: d.bufferViews.length }); d.textures.push({ extensions: { EXT_texture_webp: { source: i } } }); d.bufferViews.push({ buffer: 0, byteOffset: end, byteLength: p.byteLength }); parts.push(new Uint8Array(p)); end += p.byteLength + pad(p.byteLength); });
    d.buffers[0].byteLength = end; for (const o of d.nodes) if (o.mesh != null && d.meshes[o.mesh].name !== 'near') delete o.mesh;
    for (const m of d.materials) if (m.name === 'skin') { m.pbrMetallicRoughness = { ...m.pbrMetallicRoughness, baseColorTexture: { index: 0 }, metallicRoughnessTexture: { index: 2 } }; m.normalTexture = { index: 1 }; }
    let text = new TextEncoder().encode(JSON.stringify(d)); if (text.length % 4) { const t = new Uint8Array(text.length + 4 - text.length % 4).fill(32); t.set(text); text = t; }
    return new Blob([new Uint32Array([0x46546C67, 2, 28 + text.length + end, text.length, 0x4E4F534A]), text, new Uint32Array([end, 0x004E4942]), ...parts]);
  }
  const engine = () => window.GenesisStage || new Promise((ok, no) => { const e = document.createElement('script'); e.src = 'stage/stage.js' + V; e.onload = () => ok(window.GenesisStage); e.onerror = () => no(new Error('stage.js')); document.head.append(e); });
  let drawing = false, wait = 0, eye = null;
  /// Once the planet stands in the picture, the cards are in sight (a phone keeps them folded away) and the page has a quiet moment.
  function later(w) {
    clearTimeout(wait); if (eye) eye.disconnect(); eye = null; if (folk(w).every(b => faces[b[0]])) return;
    wait = setTimeout(() => { const box = document.querySelector('.dwellers'); if (!box || !at || at.world !== w) return;
      eye = new IntersectionObserver(e => { if (!e[e.length - 1].isIntersecting) return; eye.disconnect(); (window.requestIdleCallback ? f => requestIdleCallback(f, { timeout: 2500 }) : setTimeout)(() => shoot(w)); }); eye.observe(box); if (!box.onscroll) box.onscroll = () => at && later(at.world); }, 1200);
  }
  /// Only the cards of the strip that are in sight, and the next one: the rest are drawn when somebody turns to them.
  const shown = f => { const e = document.querySelector(`.dwellers [data-face="${f}"]`), box = e && e.closest('.dwellers'); if (!box) return false; const a = e.getBoundingClientRect(), b = box.getBoundingClientRect(); return a.right > b.left && a.left < b.right + a.width; };
  /// The engine of the cards lives for these few pictures. A computer keeps it for three minutes more: on Windows its programs take half a minute to build, and the next planet needs the same ones.
  let painter = null, leaving = 0;
  const dismiss = () => { const p = painter; painter = null; if (!p) return; const gl = p.canvas.getContext('webgl2'); try { p.close(); } catch (e) { console.warn(e); } if (gl && !gl.isContextLost()) (gl.getExtension('WEBGL_lose_context') || { loseContext() {} }).loseContext(); };
  async function painting() {
    clearTimeout(leaving); if (painter && painter.canvas.getContext('webgl2').isContextLost()) dismiss(); if (painter) return painter;
    const canvas = document.createElement('canvas'); canvas.width = canvas.height = 320; return painter = { canvas, ...await (await engine()).portraits(canvas) };
  }
  async function shoot(w) {
    const list = folk(w).map(b => b[0]).filter(f => !faces[f] && shown(f)); if (!list.length || drawing) return;
    drawing = true; let p = null;
    try {
      p = await painting();
      for (const f of list) { if (!at || at.world !== w) break; const url = URL.createObjectURL(await whole(f)); try { face(f, await p.shoot(url)); } finally { URL.revokeObjectURL(url); } await new Promise(r => setTimeout(r, 60)); }
    } catch (e) { console.warn(e); p = null; for (const f of list) if (!faces[f]) if (LIFE[w.id].beasts.some(b => b[0] === f)) face(f, shot(f)); }      // no engine: a frame of the scene, taken before
    if (!p || matchMedia('(pointer:coarse)').matches) dismiss(); else leaving = setTimeout(dismiss, 180000); drawing = false; if (at && at.world.living && (at.world !== w || folk(w).some(b => !faces[b[0]] && shown(b[0]) && !list.includes(b[0])))) later(at.world);
  }
  /// Marks on the ball, apart from one another: from any side somebody is in sight.
  const pins = w => (LIFE[w.id] ? LIFE[w.id].beasts : []).flatMap(([f, n], i) => (homes[f] || []).filter((q, k, all) => all.length < 6 ? k === i : k >> 1 === i).map(q => ({ ...q, title: n, beast: f })));

  addEventListener('genesis:kinds', () => { if (!at || !at.world.living) return; buttons(); const box = document.querySelector('.gauge.life'); if (box) box.innerHTML = card(at.world); later(at.world); });      // the scene has made more of them

  // ---- the page
  function paper(el, w) {
    const id = w.main || w.id, own = LIFE[id], up = find(w.parent), s = up && !up.kids && find(up.parent) || up || w;
    if (!own) { el.innerHTML = `<section class="far-paper alien"><p class="kind">${esc(T('Смоделированная система'))}</p><h2>${esc(w.title)}</h2><p>${esc(w.line)}</p><p><a href="#atlas/${esc(s.main)}">${esc(T(LIFE[s.main].sight || LIFE[s.main].note ? 'Что здесь увидеть: {n}' : 'Где здесь живут: {n}', { n: T(LIFE[s.main].name) }))}</a></p></section>`; el.scrollTop = 0; return; }
    el.innerHTML = `<section class="far-paper alien"><p class="kind">${esc(T('Смоделированная система'))}</p><h2>${esc(T(own.name))}</h2><p>${esc(T(own.line))}</p>
      <ul>${own.beasts.map(([f, n, m, why]) => `<li><button type="button" data-beast="${f}"><img src="${shot(f)}" alt="" loading="lazy" width="720" height="440"><b>${esc(T(n))}</b><i>${esc(size(m))}</i><span>${esc(T(why))}</span></button></li>`).join('')}</ul>${(own.tale || []).map(t => `<p>${esc(T(t))}</p>`).join('')}
      <p class="fine">${esc(T(own.note ? own.note : own.sight ? 'Таких миров никто не видел. Климат посчитала модель GENESIS, остальное придумали мы.' : 'Таких миров никто не видел. Климат посчитала модель GENESIS, а существ придумали и нарисовали под этот климат.'))}</p>
      <nav>${worlds.filter(x => x.main && x !== s).map(x => `<a href="#atlas/${x.main}"><img src="alien/pictures/${x.main}.webp${V}" alt="" width="64" height="64">${esc(T(LIFE[x.main].name))}</a>`).join('')}</nav></section>`; el.scrollTop = 0;
  }
  return { worlds, find, paper, speak, visit, card, pins, buttons, lead: worlds[0].main };
};
window.GenesisAlien.LIFE = LIFE;
})();
