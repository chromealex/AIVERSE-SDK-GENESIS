// The history of the Universe: from a point in the dark to the Earth of today, one flight without a cut, as a video: it plays, stops and is wound to any moment; the camera goes its own way.
// Sound: universe-sound.js. The black screen with the first words is put up by explore.js at the press, before this file is there.
//
//   await GenesisUniverse.open(second)   the mode stands over the whole main screen; close() gives the scene back as it was
//   GenesisUniverse.seek(second)         a moment of the film; .s the one shown
//
// Loaded when it is first asked for (explore.js, epochs.js). Numbers and the camera of the film: world/cosmos.js; the picture: view.cosmos() of
// world/world.js (Cosmos.h); what is measured and what is not: docs/cosmos.md.
(() => {
'use strict';
const T = window.GENESIS_FILM_TONGUE || window.T.tongue(), V = window.GENESIS_V || '', C = window.GenesisCosmos, box = document.querySelector('#top'), calm = matchMedia('(prefers-reduced-motion:reduce)').matches;
const sound = window.GenesisUniverseSound, voice = window.GenesisUniverseVoice, clamp = (x, a, b) => Math.max(a, Math.min(b, x)), icon = d => `<svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${d}</svg>`;

// ---- the chapters: [years since the beginning, where the picture comes from, title, text] ------------------------
const YEAR = 3.15576e7, FROM = { measured: () => T('измерено'), model: () => T('рассчитано'), drawn: () => T('условно') };
const CHAPTERS = [
  [0, 'drawn', () => [T('Большой взрыв'), T('Белая дыра здесь образ: чёрная дыра наоборот, из неё всё только вырывается. Было ли так, наука не знает, и места у начала не было: пространство расширялось сразу везде.')]],
  [1e-32 / YEAR, 'drawn', () => [T('Первое мгновение'), T('Плотно и горячо было повсюду, и расширялось само пространство. Самое начало науке пока неизвестно.')]],
  [1e-6 / YEAR, 'model', () => [T('Рождаются частицы'), T('Вселенная остывает, и из раскалённой смеси собираются протоны и нейтроны.')]],
  [120 / YEAR, 'model', () => [T('Первые ядра'), T('За несколько минут четверть вещества стала гелием. Остальное почти целиком осталось водородом.')]],
  [2e4, 'model', () => [T('Светящийся туман'), T('Свет не может пролететь и малой доли пути: его всё время рассеивают свободные электроны.')]],
  [3.8e5, 'measured', () => [T('Туман рассеялся'), T('Появились атомы, и свет вырвался на свободу. Пятна сняты телескопом «Планк»: их контраст усилен, на деле он равен одной стотысячной.')]],
  [4e6, 'model', () => [T('Тёмные века'), T('Свет остыл и ушёл из видимых лучей, звёзд ещё нет. Вещество медленно стягивается туда, где его чуть больше.')]],
  [1.3e8, 'model', () => [T('Первые звёзды'), T('Они загораются в самых плотных местах. Точное время пока неизвестно: примерно от 100 до 200 млн лет.')]],
  [3.5e8, 'model', () => [T('Первые галактики'), T('Самые ранние из них уже видны телескопу «Джеймс Уэбб».')]],
  [C.at(C.GALAXIES + 1), 'measured', () => [T('Какими бывают галактики'), T('Спиральные, как М51, круглые, как М87, и неправильные, как Большое Магелланово Облако. Такими они видны сегодня.')]],
  [C.at(C.GALAXIES + 17.5), 'measured', () => [T('Сотни миллиардов галактик'), T('Почти в каждой крупной галактике есть огромная чёрная дыра. В М87 она тяжелее Солнца в 6,5 млрд раз.')]],
  [1.3e9, 'model', () => [T('Космическая паутина'), T('Тяготение вытянуло вещество в нити, а на их пересечениях собрались галактики.')]],
  [2.6e9, 'drawn', () => [T('Растёт Млечный Путь'), T('Наша Галактика притягивает малых соседок и вплетает их звёзды в себя.')]],
  [4.1e9, 'drawn', () => [T('Большое столкновение'), T('Около 10 млрд лет назад в неё упала крупная галактика. Её звёзды до сих пор летают вокруг нас, их нашёл телескоп «Гайя».')]],
  [6e9, 'drawn', () => [T('Спокойный диск'), T('Газ улёгся в тонкий диск, и в нём закрутились рукава. Рождаются поколения звёзд, а с ними железо, кислород и углерод.')]],
  [C.at(C.STARS + 1), 'measured', () => [T('Какими бывают звёзды'), T('Красный карлик горит триллионы лет, голубой гигант сгорает за несколько миллионов. Такими они видны сегодня.')]],
  [C.at(C.STARS + 14), 'measured', () => [T('Что остаётся от звёзд'), T('Крабовидная туманность появилась после взрыва, который видели на Земле в 1054 году. В её середине осталась нейтронная звезда.')]],
  [9.02e9, 'drawn', () => [T('Внутрь Галактики'), T('Летим туда, где появится Солнце: примерно на полпути от центра Галактики к её краю.')]],
  [9.165e9, 'drawn', () => [T('Облако, из которого вышло Солнце'), T('Холодное облако газа и пыли сжимается под собственной тяжестью.')]],
  [C.BIRTH - 1.8e6, 'drawn', () => [T('Родилось Солнце'), T('Это случилось 4,57 млрд лет назад: середина облака сжалась и раскалилась, и в ней загорелась звезда.')]],
  [C.BIRTH + 1.5e6, 'drawn', () => [T('Диск вокруг Солнца'), T('Остатки облака закрутились в диск из газа и пыли. Из него соберутся планеты. Их размеры и расстояния здесь условны.')]],
  [C.at(C.SUN + 12.2), 'drawn', () => [T('Рождается Юпитер'), T('Он успел первым: собрал большое ядро и стянул на себя газ, пока тот не рассеялся.')]],
  [C.at(C.SUN + 18.2), 'drawn', () => [T('Рождаются спутники Юпитера'), T('Вокруг планеты крутится свой диск из газа и пыли. Комки в нём сталкиваются и растут, а где прошёл спутник, остаётся пустая дорожка.')]],
  [C.at(C.SUN + 26.8), 'drawn', () => [T('Рождается Сатурн'), T('Тоже газовый гигант. Когда появились его кольца, точно не известно.')]],
  [C.at(C.SUN + 32.6), 'drawn', () => [T('Рождается Титан'), T('Спутники Сатурна собрались в таком же диске. Самый большой из них, Титан, окутан плотной атмосферой.')]],
  [C.at(C.RING + 3.2), 'model', () => [T('В облаках Сатурна'), T('Верхние облака здесь из кристаллов замёрзшего аммиака. У экватора ветер несёт их со скоростью до 1800 км/ч. Такими они видны сегодня.')]],
  [C.at(C.RING + C.ROUT + .3), 'model', () => [T('Кольца Сатурна'), T('Они шире двадцати Земель, а толщиной всего около десяти метров.')]],
  [C.at(C.RING + C.ROUT + 9.6), 'model', () => [T('Среди камней в кольцах'), T('Кольца Сатурна почти целиком изо льда. Это глыбы от сантиметров до десяти метров, и каждая летит по своей орбите. Такими они видны сегодня.')]],
  [C.at(C.RING + C.RLONG - .3), 'drawn', () => [T('Рождается Уран'), T('Дальше от Солнца холодно, поэтому в нём много льдов. Газа ему досталось мало.')]],
  [C.at(C.URANUS + 2.5), 'model', () => [T('В облаках Урана'), T('Воздух здесь из водорода, гелия и примерно 2% метана, который поглощает красный свет. Под ним вода, аммиак и метан, горячие и плотные: поэтому Уран называют ледяным гигантом.')]],
  [C.at(C.SUN + C.put(44.5)), 'drawn', () => [T('Рождается Нептун'), T('Последний из гигантов. Возможно, он родился ближе к Солнцу и отошёл позже.')]],
  [C.at(C.NEPTUNE + 2.5), 'model', () => [T('В облаках Нептуна'), T('Состав почти тот же, что у Урана. Ветер разгоняется до 2000 км/ч, хотя Солнце даёт здесь в 900 раз меньше света, чем на Земле.')]],
  [C.at(C.SUN + C.put(49.6)), 'drawn', () => [T('Нептун захватывает Тритон'), T('Тритон обращается навстречу вращению планеты, поэтому он, скорее всего, пришёл со стороны. Возможно, у него была пара, которая улетела.')]],
  [C.at(C.SUN + C.put(57.8)), 'drawn', () => [T('Рождается Марс'), T('Рядом с Солнцем планеты собираются из камня и железа. Марс вырос быстро и остался небольшим.')]],
  [C.at(C.SUN + C.MARS - 1), 'drawn', () => [T('Спутники Марса'), T('Откуда взялись Фобос и Деймос, неизвестно. Здесь в Марс врезается крупное тело, и они собираются из обломков. Но это могут быть и захваченные астероиды.')]],
  [C.at(C.TODAY.mars[0] + .3), 'measured', () => [T('Марс сегодня'), T('Холодная пустыня, в среднем минус 63 градуса. Русла и дельты остались от воды, которая текла здесь больше 3 млрд лет назад.')]],
  [C.at(C.TODAY.mars[0] + 17.5), 'measured', () => [T('Каньон и вулкан'), T('Долины Маринер тянутся на 4000 км и местами уходят вглубь на 7 км. Вулкан Олимп поднимается на 21,9 км. Высоты измерены с орбиты.')]],
  [C.at(C.SUN + C.put(69.2)), 'drawn', () => [T('Рождается Меркурий'), T('Самая маленькая планета, почти вся из железа. Сюда долетали только самые тугоплавкие крупинки.')]],
  [C.at(C.TODAY.mercury[0] + .3), 'measured', () => [T('Жара и холод Меркурия'), T('Днём до 430 °C, ночью до −180 °C. От полудня до полудня проходит 176 земных дней.')]],
  [C.at(C.TODAY.mercury[0] + 14), 'measured', () => [T('Сморщенная планета'), T('Железное ядро занимает около 85% радиуса. Оно остывало и сжималось, и кора пошла уступами. В вечной тени у полюсов радары видят лёд.')]],
  [C.at(C.SUN + C.put(74.8)), 'drawn', () => [T('Рождается Венера'), T('Почти двойник Земли по размеру. Она растёт от удара к удару.')]],
  [C.at(C.TODAY.venus[0] + .3), 'measured', () => [T('Венера под облаками'), T('Облака из капель серной кислоты закрывают её целиком. Почти весь воздух здесь углекислый газ, он не выпускает тепло.')]],
  [C.at(C.TODAY.venus[0] + 14.8), 'model', () => [T('На поверхности Венеры'), T('464 °C и давление в 91 раз больше земного. «Венера-13» села здесь 1 марта 1982 года и работала 127 минут. Камни вокруг неё нарисованы.')]],
  [C.at(C.SUN + C.put(80.2)), 'drawn', () => [T('Рождается Земля'), T('Десятки миллионов лет на неё падают тела размером с Луну и Марс. От ударов она плавится.')]],
  [C.at(C.SUN + C.HIT - 5.5), 'drawn', () => [T('Удар, из которого вышла Луна'), T('В молодую Землю наискось врезалось тело размером с Марс. Оно разрушилось, а расплавленная порода разлетелась дугой.')]],
  [C.at(C.SUN + C.HIT + 6), 'drawn', () => [T('Собирается Луна'), T('Обломки закружились раскалённым диском. Они сталкивались и слипались, пока не сложились в Луну. Расчёты дают на это от нескольких часов до десятков лет.')]],
  [C.at(C.SUN + C.GATHERED + 2), 'drawn', () => [T('Луна остывает'), T('Её тоже покрывал океан лавы. С тех пор Луна отходит от Земли, сейчас на 3,8 см в год.')]],
  [C.BIRTH + 7.4e7, 'drawn', () => [T('Океан лавы'), T('Земля остывает, покрывается корой и закутывается в пар.')]],
  [C.BIRTH + 4e8, 'drawn', () => [T('Первый океан'), T('Пар пролился дождями. Вода на Земле есть уже больше 4 млрд лет: это видно по древним кристаллам циркона.')]],
  [C.BIRTH + 1.1e9, 'drawn', () => [T('Появилась жизнь'), T('Самым старым надёжным следам микробов около 3,5 млрд лет. Суши почти нет.')]],
  [C.BIRTH + 2.15e9, 'drawn', () => [T('Воздух с кислородом'), T('Его выделяют микробы. Небо и море становятся голубыми.')]],
  [C.BIRTH + 3.8e9, 'drawn', () => [T('Земля во льду'), T('Около 700 млн лет назад ледники дошли почти до экватора.')]],
  [C.BIRTH + 4.05e9, 'model', () => [T('Жизнь выходит на сушу'), T('Материки стоят там, где их помещают расчёты по горным породам. Сначала суша голая, потом зеленеет.')]],
  [C.BIRTH + 4.29e9, 'model', () => [T('Время динозавров'), T('Почти вся суша собралась в один материк, Пангею. Потом она раскололась, и открылся Атлантический океан.')]],
  [C.at(C.DIVE + 6), 'drawn', () => [T('Рядом с трицератопсами'), T('67 млн лет назад, запад Северной Америки. До падения астероида ещё около миллиона лет. Окраска и поведение животных условны.')]],
  [C.at(C.EYES - 6), 'drawn', () => [T('Летит астероид'), T('66 млн лет назад к Земле летит каменная глыба шириной около 10 км. Её скорость примерно 20 км в секунду.')]],
  [C.at(C.EYES + C.TREADS - 3), 'drawn', () => [T('Глазами динозавров'), T('Отсюда до места удара 3500 км. Глыба уходит за горизонт, и небо вспыхивает. Дрожит земля, падают раскалённые обломки, последней приходит ударная волна. На деле её ждали бы около трёх часов, а глыба нарисована крупнее.')]],
  [C.at(C.SUN + C.STRIKE - .3), 'drawn', () => [T('Падение астероида'), T('Он упал в мелкое море у нынешней Мексики и пробил кратер шириной около 180 км. Обломки падали обратно по всей Земле и раскаляли небо.')]],
  [C.at(C.EYES + C.EYED + 3.1), 'drawn', () => [T('Небо потемнело'), T('Пыль и сажа на годы закрыли Солнце, стало холодно. Вымерли все динозавры, кроме птиц.')]],
  [C.BIRTH + 4.548e9, 'measured', () => [T('Земля сегодня'), T('От начала прошло 13,8 млрд лет. Материки и облака сняты со спутников.')]],
  [C.at(C.SUN + C.put(211)), 'measured', () => [T('Наш дом'), T('Здесь живут больше 2 млн известных нам видов, около 400 тыс. из них растения. Всего этого могло бы не быть, если бы обстоятельства не сложились именно так.')]],
  [C.at(C.LEAVE), 'drawn', () => [T('Дальше с GENESIS'), T('Увидьте, какой могла бы быть жизнь на других планетах, и долетите до других галактик. Соберите свою звёздную систему и дайте в ней начало жизни.')]] ].map(([y, from, words]) => ({ s: y ? C.second(y) : 0, y, from, words }));
const chapter = s => { let r = CHAPTERS[0]; for (const c of CHAPTERS) if (c.s <= s + 1e-6) r = c; return r; };

// What the last picture is: words on the page only, the teller is silent, so it is no chapter.
const EDGE = { from: 'drawn', words: () => [T('Это всё, что видно с Земли'), T('За краем Вселенная продолжается.')] };

// ---- numbers -------------------------------------------------------------------------------------------------------
const UP = '⁰¹²³⁴⁵⁶⁷⁸⁹', power = e => '10' + String(e).replace('-', '⁻').replace(/\d/g, d => UP[d]), two = x => x >= 100 ? Number(x.toPrecision(2)) : x, num = x => T.num(two(x), x < 10 ? 1 : 0);
function since(y) {
  const s = y * YEAR; if (s < .01) return T('{n} секунды', { n: power(Math.round(Math.log10(s))) }); if (s < 100) return T('{n} с', { n: num(s) }); if (s < 6e3) return T('{n} мин', { n: num(s / 60) }); if (s < 1.7e5) return T('{n} ч', { n: num(s / 3600) }); if (y < 1.5) return T('{n} сут', { n: num(s / 86400) });
  if (y < 1e4) return T('{n} лет', { n: num(y) }); if (y < 1e6) return T('{n} тыс. лет', { n: num(y / 1e3), w: num(y / 1e4) }); if (y < .9995e9) return T('{n} млн лет', { n: num(y / 1e6), w: num(y / 1e4) }); return T('{n} млрд лет', { n: T.num(y / 1e9, y < 9.995e9 ? 2 : 1), e: T.num(y / 1e8, 1) });
}
const heat = k => k >= 1e9 ? T('{n} К', { n: power(Math.round(Math.log10(k))) }) : k >= 1e6 ? T('{n} млн К', { n: num(k / 1e6), w: num(k / 1e4) }) : T('{n} К', { n: k < 1e4 ? num(k) : T.num(Number(k.toPrecision(2))) });
function size(mpc) {      // of a piece of space
  const m = mpc * 3.0857e22, ly = m / 9.4607e15; if (m < 1e-2) return T('{n} м', { n: power(Math.round(Math.log10(m))) }); if (m < 1e3) return T('{n} м', { n: num(m) }); if (m < 1e9) return T('{n} км', { n: T.num(two(m / 1e3)) }); if (m < 1e12) return T('{n} млн км', { n: num(m / 1e9), w: num(m / 1e7) }); if (ly < .1) return T('{n} млрд км', { n: num(m / 1e12), e: num(m / 1e11) });
  if (ly < 1e3) return T('{n} св. лет', { n: num(ly) }); if (ly < 1e6) return T('{n} тыс. св. лет', { n: num(ly / 1e3), w: num(ly / 1e4) }); if (ly < 1e9) return T('{n} млн св. лет', { n: num(ly / 1e6), w: num(ly / 1e4) }); return T('{n} млрд св. лет', { n: num(ly / 1e9), e: num(ly / 1e8) });
}

// ---- the panel -----------------------------------------------------------------------------------------------------
const el = document.createElement('section'); el.className = 'universe'; el.id = 'universe'; el.hidden = true;
el.innerHTML = `<div class="air"></div><div class="sunmark" hidden><i></i><span></span></div><p class="quiet" hidden></p>
<div class="story" aria-live="polite"><h2></h2><p></p><em></em></div>
<button type="button" class="hear glass"><svg viewBox="0 0 24 24" width="22" height="22" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M4 9.5v5h3.5L12 18.500V5.500L7.5 9.500z"/><path class="waves" d="M15 9.200a4 4 0 0 1 0 5.600M17.6 6.600a7.6 7.6 0 0 1 0 10.8"/><path class="cross" d="M16 9.700l4.6 4.600M20.6 9.700L16 14.3"/></svg></button>
<button type="button" class="tell glass" hidden>${icon('<circle cx="9" cy="8" r="3.4"/><path d="M2.8 19.500c.5-3.500 3-5.300 6.200-5.300s5.700 1.800 6.200 5.300"/><path class="waves" d="M16.200 5.700a4 4 0 0 1 0 5M18.900 3.700a7.400 7.400 0 0 1 0 9"/><path class="cross" d="M17 6l4.400 4.400M21.400 6L17 10.400"/>')}</button>
<button type="button" class="shut glass"><span></span>${icon('<path d="M6 6l12 12M18 6 6 18"/>')}</button>
<div class="deck glass"><div class="head"><button type="button" class="glass-round run">${icon('<path class="go-on" d="M8 5.500v13l10.500-6.500z" fill="currentColor"/><path class="halt" d="M8.500 6v12M15.500 6v12"/>')}</button>
<div class="clock"><small></small><b></b></div><dl><div class="hot"><dt></dt><dd></dd></div><div class="wide"><dt></dt><dd></dd></div></dl></div>
<div class="line"><button type="button" class="step" data-step="-1">${icon('<path d="M14.500 6 8.500 12l6 6"/>')}</button><div class="rail"><i class="track"></i><div class="ticks"></div><i class="knob"></i><input type="range" min="0" max="${Math.round(C.END * 100)}" step="1" data-edge="0"></div><button type="button" class="step" data-step="1">${icon('<path d="m9.500 6 6 6-6 6"/>')}</button></div></div>
<div class="finale"><img class="ours" src="genesis-own.svg" alt="GENESIS" width="704" height="136"><div class="ways"><button type="button" class="worlds"></button><button type="button" class="mine"></button></div><p class="engine" lang="en">Powered by <img src="aiverse.svg" alt="AIVERSE" width="734" height="108"></p></div>
<div class="veil"></div>`; { const m = document.createElement('div'); m.className = 'mist'; el.prepend(m); const w = document.createElement('div'); w.className = 'wait'; w.hidden = true; el.append(w); }
const $ = q => el.querySelector(q), input = $('input'); box.append(el);
$('.ticks').innerHTML = CHAPTERS.slice(1).map(c => `<i style="left:${c.s / C.END * 100}%"></i>`).join('');

let view = null, s = 0, playing = false, raf = 0, then = 0, told = null, wrote = 0, opening = 0, back = null, spin = 0;
const set = (e, t) => { if (e.textContent !== t) e.textContent = t; };
// Numbers with powers: the typeface has no raised figures of its own, so they are its plain ones, raised.
const figure = (e, t) => { if (e.told === t) return; e.told = t; e.replaceChildren(...t.split(/([⁰¹²³⁴⁵⁶⁷⁸⁹⁻]+)/).map((x, i) => { if (!(i % 2)) return x; const up = document.createElement('sup'); up.textContent = x.replace('⁻', '−').replace(/[^−]/g, d => UP.indexOf(d)); return up; })); };
function words(all) {
  const m = C.moment(s), c = s >= C.EDGE ? EDGE : chapter(s), q = view.cosmoState;
  if (all) {
    el.lang = T.code; el.style.fontFamily = T.face();
    set($('.shut span'), T('Закрыть')); $('.shut').setAttribute('aria-label', T('Закрыть')); set($('.worlds'), T('Смотреть планеты')); set($('.mine'), T('Собрать свою систему')); set($('.sunmark span'), T('Солнце')); set($('.quiet'), T('Нажмите, чтобы включить звук'));
    input.setAttribute('aria-label', T('Время от начала Вселенной')); el.setAttribute('aria-label', T('История Вселенной')); $('.ticks').querySelectorAll('i').forEach((i, n) => { i.title = CHAPTERS[n + 1].words()[0]; }); told = null;
  }
  if (told !== c) { told = c; const [a, b] = c.words(); set($('h2'), a); set($('.story p'), b); $('.story').classList.remove('fresh'); void $('.story').offsetWidth; $('.story').classList.add('fresh'); }
  const now_ = !!(visit && visit.kind && visit.kind !== 'reel' && visit.seen); if ($('.deck').classList.contains('now') !== now_) $('.deck').classList.toggle('now', now_);      // a visit shows what is there today: the clock of the film says nothing about it
  if (all || fold.of !== c) { fold.of = c; fold(); }
  const ours = s > C.SUN - 6; set($('.story em'), FROM[c.from]() + (c === CHAPTERS[0] && voice.able && voice.on && sound.on ? ' · ' + T('голос синтезирован') : '')); $('.story em').className = c.from;
  const time = ours && m.years > C.BIRTH + 1e4 && m.years < C.BIRTH + 9.9e8 ? since(m.years - C.BIRTH) : since(m.years), home = s > C.HOME, left = Math.max(C.NOW - m.years, s > C.DIVE && s < C.EYES + C.EYED ? 66e6 : 0); set($('.clock small'), now_ ? T('В кадре') : ours && m.years > C.BIRTH + 1e4 && m.years < C.BIRTH + 9.9e8 ? T('После рождения Солнца') : T('От начала прошло')); figure($('.clock b'), now_ ? T('Сегодня') : time); set($('.hot dt'), ours ? T('До наших дней') : T('Температура света')); figure($('.hot dd'), !ours ? heat(m.kelvin) : left < 2e5 ? T('Сегодня') : since(left)); $('.wide').hidden = s > C.PRE + 115 && s < C.LEAVE; set($('.wide dt'), home ? T('В кадре') : T('Этот участок космоса')); figure($('.wide dd'), size(m.wide || (home ? q.across / 1e3 : q.box * m.a)));
  $('.run').setAttribute('aria-pressed', playing); $('.run').setAttribute('aria-label', playing ? T('Остановить') : T('Показать всю историю')); $('.run').title = $('.run').getAttribute('aria-label');
  for (const b of $('.ways').children) b.disabled = s < C.LOGO + .5;
  $('.hear').setAttribute('aria-pressed', sound.on); $('.hear').title = sound.on ? T('Выключить звук') : T('Включить звук'); $('.hear').setAttribute('aria-label', $('.hear').title);
  $('.tell').hidden = !voice.able; $('.tell').setAttribute('aria-pressed', voice.on && sound.on); $('.tell').title = voice.on && sound.on ? T('Выключить рассказчика') : T('Включить рассказчика'); $('.tell').setAttribute('aria-label', $('.tell').title);
  const next = $('[data-step="1"]'), prev = $('[data-step="-1"]'), n = step(1), p = step(-1); next.disabled = !n; prev.disabled = !p; next.title = n ? n.words()[0] : ''; prev.title = p ? p.words()[0] : ''; next.setAttribute('aria-label', T('Следующее событие')); prev.setAttribute('aria-label', T('Предыдущее событие'));
  input.setAttribute('aria-valuetext', time + '. ' + c.words()[0]);
}
// On an upright phone all the words stand over the picture; a touch folds them to two lines and opens them again, and the next chapters keep to what was chosen (universe.css: more, whole). A phone on its side is too low for them: it begins with two lines.
$('.story').classList.toggle('whole', innerHeight > 500);
function fold() { const e = $('.story'), p = $('.story p'); e.classList.toggle('more', p.scrollHeight > 2.5 * parseFloat(getComputedStyle(p).lineHeight)); }
$('.story').addEventListener('click', () => { if (!$('.story').classList.contains('more')) return; $('.story').classList.toggle('whole'); fold(); }); addEventListener('resize', () => { if (!el.hidden) fold(); });
let hushed = -1e9, quiet = 0, pace = 0;
const step = way => way < 0 ? [...CHAPTERS].reverse().find(c => c.s < s - 1.2) : CHAPTERS.find(c => c.s > s + .05);
// The film keeps the time of the clock down to four pictures a second, for the teller does; after a longer stop it goes on from where it was.
function tick(now) {
  raf = requestAnimationFrame(tick); const dt = Math.min(.25, Math.max(0, now - then) / 1000), was = s; then = now; pace = dt;
  if (!hand.on && (hand.turn || hand.tilt || hand.near !== 1)) { const k = Math.exp(-3.2 * dt); hand.turn *= k; hand.tilt *= k; hand.near **= k; if (Math.abs(hand.turn) + Math.abs(hand.tilt) + Math.abs(hand.near - 1) < .01) { hand.turn = hand.tilt = 0; hand.near = 1; } }
  const stands = holds(now, dt), idle = !playing || stands; if (idle !== tick.idle) view.stands(tick.idle = idle); if (playing && !stands) { s = Math.min(C.END, s + dt * eased(dt)); if (s >= C.END) play(false); }
  spin += ((playing ? .022 : .008) * (calm ? 0 : 1) - spin) * Math.min(1, dt * 2); const landed = descend(); view.moment(C.moment(s, !!visit && !!visit.goes), spin); sound.at(s, playing); voice.at(s, playing);
  const x = s / C.END * 100; if (Math.abs(x - tick.x) > .005) { tick.x = x; $('.knob').style.left = $('.track').style.width = x + '%'; if (+input.value !== Math.round(s * 100)) input.value = Math.round(s * 100); }
  if (sound.on && sound.ctx && sound.ctx.state !== 'running') { hushed = now; quiet = quiet || now; } else quiet = 0; const ask = $('.quiet'), dumb = quiet > 0 && now - quiet > 1200; if (ask.hidden === dumb) ask.hidden = !dumb;
  const q = view.cosmoState.sun, mark = $('.sunmark'), lit = !landed && q.strength > .05 && s < C.LEAVE; if (mark.hidden === lit) mark.hidden = !lit; if (lit) { mark.style.transform = `translate(${(q.x * el.clientWidth).toFixed(1)}px,${(q.y * el.clientHeight).toFixed(1)}px)`; mark.style.opacity = Math.min(1, q.strength).toFixed(2); }
  const last = clamp((s - C.LOGO + 1.6) / 1.6, 0, 1), f = $('.finale'); if (f.hidden === last > 0) f.hidden = !(last > 0); if (last > 0) { f.style.opacity = last * last * (3 - 2 * last); f.style.setProperty('--come', clamp((s - C.LOGO + .3) / 1.3, 0, 1)); f.classList.toggle('open', last > .5); } const told_ = String(1 - last); if ($('.story').style.opacity !== told_) $('.story').style.opacity = told_;
  if (now - wrote > 120) { wrote = now; words(); } if (view.lean && now - noted > 1000) { noted = now; note(); }
}
// A phone takes away a page that wants too much of it without a word. So what was going on is written down every second and crossed out when the film ends in order or the page is hidden;
// what still stands there when the page opens is what it fell with (fell() in explore.js).
const NOTE = 'genesis:film-note'; let noted = 0;
function note() {
  try { const q = view.state(), v = visit; localStorage.setItem(NOTE, JSON.stringify({ at: new Date().toISOString(), film: +s.toFixed(1), plays: playing, visit: v ? [v.kind || 'dinosaurs', v.ready ? 'ready' : 'not ready', v.seen ? 'seen' : 'behind'].join(', ') : '', step: v && v.step || '', body: q.body, altitude: Math.round(q.altitude), share: +(q.share || 0).toFixed(2), frames: q.frames, building: view.building, ...view.memory(), size: [innerWidth, innerHeight, devicePixelRatio].join('x'), page: Math.round(performance.now() / 1000), browser: navigator.userAgent })); } catch (e) {}
}
const crossed = () => { try { localStorage.removeItem(NOTE); } catch (e) {} };
document.addEventListener('visibilitychange', () => { if (document.hidden) crossed(); }); addEventListener('pagehide', crossed);
// ---- down to the dinosaurs ---------------------------------------------------------------------------------------------
// For the seconds C.ground() tells of, the common scene is seen: the Earth 67 million years ago at Hell Creek, the same place the button of the triceratops leads to (ancient/). It is made
// ready behind the film (view.aside) from AHEAD seconds before.
// The glade takes nearly all the memory Safari gives a page on an iPhone, and a page that is given up there takes the whole film with it. So a phone writes down that it goes there and strikes it out when it is over, when the page is left or goes out of sight. Where the
// note still stands when the page comes again, Safari gave it up: for a month that phone sees the film without the glade. ?dive=1 goes down all the same, ?dive=0 does not.
const GOES = 'genesis-film-dive', minds = v => { try { v == null ? localStorage.removeItem(GOES) : localStorage.setItem(GOES, v); } catch (e) {} };
const LOST = (() => { try { const v = localStorage.getItem(GOES) || ''; if (v === 'on') { minds(String(Date.now())); return true; } return +v > Date.now() - 30 * 864e5; } catch (e) { return false; } })();
const marks = () => { if (view && view.lean && !LOST) minds(visit && !visit.kind && !document.hidden ? 'on' : null); };
document.addEventListener('visibilitychange', marks); addEventListener('pagehide', () => { if (view && view.lean && !LOST) minds(null); });
const GLADE = { body: 'earth', lat: 53.703037, lon: -66.66825 }, AHEAD = 100, ROUND = 60, DIVES = () => !view.lean || /[?&]dive=1\b/.test(location.search) || !LOST && !/[?&]dive=0\b/.test(location.search); let visit = null; const hand = { on: false, turn: 0, tilt: 0, near: 1, up: 0 };      // what the hand has added while the film stands; up: how far it has looked up into the sky, as a share of the height
async function prepare() {
  const mine = visit = { ready: false, herds: false, was: null }, x = window.GENESIS_EXPLORE, e = window.GenesisEpochs, gone = () => visit !== mine; if (!e || !window.GenesisEra || x.at !== 'earth') return;
  const { body, lat, lon, distance, tilt, heading } = view.state(); mine.was = { body, lat, lon, distance, tilt, heading }; view.aside(1); e.set(window.GenesisEra.NOW - .067);
  while (view.aged !== 'earth' || !view.living) { await wait(100); if (gone()) return; }
  // The field is laid out round one place (Vale.h). Who walks there is told by grazers(): the herds of the page go where they like, and by the time of the film nobody would be in the picture.
  mine.herds = await view.drove('triceratops').catch(() => false); if (gone()) return; const still = async (n, most = 20000) => { const from = performance.now(); for (let k = 0; k < n && performance.now() - from < most;) { await wait(150); if (gone()) return; k = view.state().share >= .97 ? k + 1 : 0; } };
  const stand = t => { graze(mine, t); view.ride(beside(mine, t)); }; view.go({ ...beside(mine, 12), fly: false }); serene(); await still(6, 90000); if (gone()) return; serene();
  // The rest of the place in all its points, where the camera comes to stand and where it is lowest: single grains and what else is seen only from there and only at the full size asks for programs of its own, and
  // each holds a Mac for a second at its first drawing. So it is waited for till the last of them is built and has drawn. Then the way it is come down by, from below upwards, in steps so small that no height is new to the film.
  // After that nothing is drawn behind the film any more: it has the card for itself till the dive.
  const built = async (n, most) => { const from = performance.now(); for (let k = 0; k < n && performance.now() - from < most;) { await wait(150); if (gone()) return; k = view.state().share >= .97 && !view.building ? k + 1 : 0; } };
  // Where the way down is over, or the film has waited in vain and gone on without it, the rest alone is made ready.
  // On a phone the glade, the animal of the step and the sky of the fall do not fit into the page together: the way down comes first, the two others behind the film, once the ground of the glade has been given back.
  const light = view.lean, past = () => s > C.DIVE + C.LONG - 3 || mine.late || mine.anew; view.aside(3); for (const t of light ? [10] : [10, STAY - 2]) { if (past()) break; stand(t); await built(8, 15000); if (gone()) return; }
  // The step before the camera: the ground there, then the animal itself once, further along the trail, so that no print of it lies in the picture before its time.
  // Where most of the time has gone by with the rest it is made ready later: behind the film, between coming up again and the fall.
  const strides = async stop => {
    if (!await view.march({ file: TREAD.file, ready: true }).catch(() => false) || stop()) return; const at = (t, on = 0) => view.ride(tread(mine, t, on)); at(0, 14); await built(light ? 3 : 6, 15000); if (stop()) return; await lead(light ? 1 : 1.5, 14); if (stop()) return;
    for (const from = performance.now(); performance.now() - from < 12000;) { at(TREAD.land, 14); await wait(100); if (stop()) return; const m = view.marching(); if (!m || m.land < (light ? -.3 : -1.2)) break; }
    if (stop !== gone) { mine.steps = true; mine.strides = false; }      // once it has walked it can be shown; behind the film there is no time for more
    await built(3, 6000); if (stop()) return; at(0); await built(8, 15000); if (!stop()) mine.steps = true; };
  if (past() || !light && (!playing || C.DIVE - s > 45)) { await strides(gone); if (gone()) return; }
  if (!past() && !light) { stand(10); await built(8, 15000); if (gone()) return; }
  view.aside(1); for (const t of light ? [9.4, 8.5, 7.3, 5.9, 4.4, 2.6, .6, LEAVES] : [9.8, 9.4, 9, 8.5, 7.9, 7.3, 6.6, 5.9, 5.2, 4.4, 3.6, 2.6, 1.6, .6, -.6, LEAVES]) { if (past()) break; stand(t); await still(3, 6000); if (gone()) return; }
  if (!light || past()) { await overture(mine, built); if (gone()) return; mine.sky = true; } else { omen(1); view.omen(null); }      // its program alone takes no room
  mine.ready = true; if (!mine.seen) view.aside(0); if (mine.steps) return;
  const free = () => !mine.seen && !mine.melts && dives() > BACK + 1.6 && s < C.EYES + C.DROPS - .8; while (!free()) { await wait(200); if (gone()) return; }
  view.aside(3); mine.strides = true; await strides(() => gone() || !free()); mine.strides = false; if (gone()) return; if (!mine.steps && !mine.shot) view.march(null); if (!mine.sky && free()) await overture(mine, built, () => !free()); if (!mine.seen) view.aside(1);
}
/// The same way to the Saturn, Uranus and Neptune of today: one flight each through the clouds, at Saturn on through the rings (cosmos.js, GIANTS). All three are asked for before, the last one first, each where the film comes by: the rings from the height where
/// all sizes of the stones are asked for, the clouds from within. One visit for the three, for there are only seconds between them.
const LINES = { saturn: [29, 24, 21.5, 18.5, 15, 8.5, 5, 2.2], uranus: [17, 8.5, 5, 2.2], neptune: [17, 8.5, 5, 2.2] };
/// A phone paints the bands of a giant piece by piece, and each of these places is painted anew: with all of them Uranus and Neptune alone took the whole minute. It looks at the clouds of these two once, and stays over those of Saturn till they are drawn, as long as there is time: three squares are painted for them before.
const FEWER = { saturn: [24, 15, 5, 2.2], uranus: [5], neptune: [5] }; async function gather() {
  const mine = visit = { kind: 'giants', ready: false, was: null, at: '' }, x = window.GENESIS_EXPLORE, gone = () => visit !== mine; if (x.at !== 'earth') return;
  const { body, lat, lon, distance, tilt, heading } = view.state(); mine.was = { body, lat, lon, distance, tilt, heading }; view.aside(1);
  // What the film is past already is left out, and where it is nearly at Saturn, Uranus and Neptune are not waited for.
  const hurry = () => s > C.RING - 25 && s < C.RING + C.RLONG, lines = view.lean ? FEWER : LINES;
  for (const id of Object.keys(lines).reverse()) {
    if (s > C.GIANTS[id].at + C.GIANTS[id].long || id !== 'saturn' && hurry()) continue;
    if (id === 'saturn') { view.go({ body: 'saturn-rings', lat: 12, lon: 40, distance: 400, tilt: 60, heading: 0, fly: false }); for (let q; !(q = view.placing()) || q[0] !== 2;) { await wait(100); if (gone()) return; } }
    else { view.go({ body: id, lat: -20, lon: -20, distance: 9e7, tilt: 0, heading: 0, fly: false }); while (view.state().body !== id) { await wait(80); if (gone()) return; } }
    for (const t of lines[id]) { if (id !== 'saturn' && hurry()) break; const from = performance.now(); view.rail(C.railed(C.GIANTS[id].at + t)); for (let still = 0; still < 4 && performance.now() - from < (!view.lean ? 9000 : id === 'saturn' && t === 5 && !hurry() ? 40000 : 6000);) { await wait(120); if (gone() || mine.seen) return; still = view.state().share >= .97 && !view.building ? still + 1 : 0; } }
  }
  mine.at = ''; mine.ready = true; if (!mine.seen) view.aside(0);
}
/// How far from straight down the camera of a scene on the ground looks, with what the hand has added. It cannot go under the ground, so where the hand wants higher still, the picture slides down (lowers()): the sky comes into it, and the stone in the sky.
const LOOK = () => 17 - 9 * upright(); function leant(own, most) { hand.tilt = clamp(hand.tilt, -own, most - own + LOOK()); hand.up = Math.tan(Math.max(0, own + hand.tilt - most) * Math.PI / 180) / .6404; return Math.min(own + hand.tilt, most); }
/// The camera of the film at this second, turned by the hand while it stands.
function borne(at) {
  const q = C.railed(at); if (!q || !hand.turn && !hand.tilt) return q; const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], turn = (v, n, deg) => { const c = Math.cos(deg * Math.PI / 180), s = Math.sin(deg * Math.PI / 180), x = cross(n, v), d = (n[0] * v[0] + n[1] * v[1] + n[2] * v[2]) * (1 - c); return v.map((y, i) => y * c + x[i] * s + n[i] * d); };
  const side = (v => v.map(y => y / Math.hypot(...v)))(cross(q.look, q.up)), up = cross(side, q.look); q.look = turn(turn(q.look, side, clamp(hand.tilt, -80, 80)), up, -hand.turn); q.up = turn(up, side, clamp(hand.tilt, -80, 80)); return q;
}
/// From where the film has come to, straight down out of space to the herd, round it, and up a little before the film takes over again. g: 0..1, C.ground(). One even breath down: nothing is hidden on the way, the sky over the place is clear.
/// TREAD, for the seconds from C.TREADS of the fall seen from the glade: a few steps off, low over the bare trail (Vale.h), one of them comes, sets its foot down before the camera and leaves its print.
const STAY = C.CLOUD[1] - C.CLOUD[0], FAIR = 1500, TREAD = { file: 'triceratops-macro', east: 36, north: -8, way: 100, long: 8.2, land: 3.4 };
/// The place on the trail, `on` metres further along it.
function footfall(on = 0) { const a = TREAD.way * Math.PI / 180, R = 6.371e6 * Math.PI / 180; return { lat: GLADE.lat + (TREAD.north + on * Math.cos(a)) / R, lon: GLADE.lon + (TREAD.east + on * Math.sin(a)) / R / Math.cos(GLADE.lat * Math.PI / 180) }; }
function lead(land, on = 0) { return view.march({ file: TREAD.file, ...footfall(on), heading: TREAD.way, foot: 'right', land }).catch(() => false); }
/// t: seconds since the picture of the step has come. It creeps nearer.
function tread(v, t, on = 0) {
  const k = clamp(t / TREAD.long, 0, 1);
  return { body: GLADE.body, ...footfall(on), distance: (2 - .45 * k) * hand.near, tilt: leant(82, 87), heading: 334 - 9 * k + hand.turn };
}
// Metres along the way of the first one and to the left of it, size, what it does: 1 walks, 2 grazes. The first is what the camera goes with; it is at the middle of the place at PASSES.
const PASSES = 11, BOUND = 345, GRAZERS = [[0, 0, 1, 1], [-6.2, 2.2, .52, 1], [-14, 6, .96, 1], [13, 15, 1.03, 2], [1, 27, .97, 2], [-19, 21, 1.05, 2], [27, 30, 1, 1]];
function grazers(t) {
  const a = BOUND * Math.PI / 180, R = 6.371e6 * Math.PI / 180, on = GAIT * (t - PASSES);
  return GRAZERS.map(([x, left, size, act], i) => { const go = act === 1 ? on * (i === 6 ? .9 : 1) : 0, l = x + go; return { lat: GLADE.lat + (l * Math.cos(a) + left * Math.sin(a)) / R, lon: GLADE.lon + (l * Math.sin(a) - left * Math.cos(a)) / R / Math.cos(GLADE.lat * Math.PI / 180), heading: BOUND + (act === 2 ? [140, -70, 35][i % 3] : 3 * Math.sin(i * 2)), size, gone: 60 + i * 1.3 + go, was: act, act, blend: 1 }; });
}
/// The hour of the glade and a clear sky over it. Said again once the place stands: the clouds of that age may not have been there yet when it was said first, and an hour said for a place that the picture has not come to yet is dropped.
let again = 0; function assure() { if (again && performance.now() > again) { serene(); again = 0; } }      // and once more a little after the place has come into view: the clouds may have come between
function serene() { again = performance.now() + 2500; view.sunOver(-10, GLADE.lon + 40, true, GLADE.body); view.fair({ body: GLADE.body, lat: GLADE.lat, lon: GLADE.lon, km: FAIR }); }
function graze(v, t) { if (v.herds) view.drove('triceratops', grazers(clamp(t, 0, STAY))); }
/// The page leaves room for its panels and holds what the camera looks at beside the middle; the film has none. Both have to show a planet in the same place, or it leaps as the one melts into the other.
let held_ = null, low_ = 0; function centre(on) { const a = view.anchor; if (!on) { lower(false); if (held_) view.layout(held_); held_ = null; return; } if (!a || a.x === .5 && a.y === .5) return; held_ = { x: a.x, y: a.y }; view.layout({ x: .5, y: .5 }); }
/// How far over the ground (metres) the scene stands so that a planet is as large in it as in the film, which has another lens and stands `far` radii from the middle.
const level = (R, far) => R * (Math.hypot(1, Math.sqrt(Math.max(far * far - 1, 1e-6)) * .3249 / .3202) - 1), tall = () => Math.max(1, .8 * el.clientHeight / Math.max(el.clientWidth, 1));
const even = (a, b, t) => { const k = clamp((t - a) / (b - a), 0, 1); return k * k * k * (k * (6 * k - 15) + 10); }, round_ = (a, b, k) => a + (((b - a) % 360 + 540) % 360 - 180) * k;
/// On the great circle from one place to the other.
function across(a, b, k) {
  const D = Math.PI / 180, of = p => [Math.cos(p.lat * D) * Math.cos(p.lon * D), Math.cos(p.lat * D) * Math.sin(p.lon * D), Math.sin(p.lat * D)], A = of(a), B = of(b), w = Math.acos(clamp(A[0] * B[0] + A[1] * B[1] + A[2] * B[2], -1, 1)); if (k >= 1 || w < 1e-7) return k < .5 ? a : b;
  const v = [0, 1, 2].map(i => (A[i] * Math.sin((1 - k) * w) + B[i] * Math.sin(k * w)) / Math.sin(w)); return { lat: Math.asin(clamp(v[2], -1, 1)) / D, lon: Math.atan2(v[1], v[0]) / D };
}
/// One flight. LEAVES and BACK: seconds of the visit (0: C.CLOUD[0]) at which the film and the scene show the same whole Earth, from the same place and under the same Sun (C.beheld), and melt into each other; in between the camera never stands and never leaps.
const LEAVES = .15 - C.CLOUD[0], BACK = C.LONG - 1.15 - C.CLOUD[0], MELTS = .9;      // the film stands from before LEAVES till C.LONG: all of the melting has to be over while it does
let ends_ = null; const ends = () => { const wide = tall(); if (!ends_ || ends_.wide !== wide) { ends_ = [LEAVES, BACK].map(q => C.beheld(C.DIVE + C.CLOUD[0] + q, wide)); ends_.forEach(q => { q.high = Math.log(level(6.371e6, q.far)); }); ends_.wide = wide; } return ends_; };
function beside(v, t) {
  t = clamp(t, LEAVES, BACK); const g = clamp(t / STAY, 0, 1), up = even(STAY - 2.4, BACK, t), down = even(LEAVES + .45, 9, t), [first, last] = ends();
  const low = Math.log(30 - 8 * g) + Math.log(Math.max(1, .95 * el.clientHeight / Math.max(el.clientWidth, 1))), far = Math.exp((first.high * (1 - down) + low * down) * (1 - up) + last.high * up);      // on an upright phone it stays further off, so that the whole animal is in the picture
  const beast = v.herds ? grazers(clamp(t, 0, STAY))[0] : GLADE, at = t < STAY / 2 ? across(first, beast, even(LEAVES + .45, 1.6, t)) : across(beast, last, even(STAY + .3, BACK, t)), heading = 236 + 31 * even(0, 9, t) + 9 * g;
  return { body: GLADE.body, lat: at.lat, lon: at.lon, distance: far * hand.near, tilt: leant(86.6 * even(3.4, 9.6, t) * (1 - even(STAY - 2, STAY + .8, t)), 87.5), heading: (t < STAY / 2 ? round_(first.heading, heading, even(LEAVES + .45, 5, t)) : round_(heading, last.heading, even(STAY - 1, BACK, t))) + hand.turn };
}
/// The seconds of the visit, and whether the scene shows it then.
const dives = () => s - C.DIVE - C.CLOUD[0], diving = () => dives() > LEAVES && dives() < BACK;
// ---- the dinosaurs on a phone: a video ----------------------------------------------------------------------------------
// Kept in reserve and not shown by itself: with ?dive=0 a phone shows these seconds as a video, taken from the same scene picture by picture (tools/site/reel.js), if the site has it. The live glade can be turned by hand, the video cannot. The film keeps the clock: the video
// follows it, stands and is wound with it. The picture is laid over all of the screen and cut at its edges: an upright film stands further off the narrower the screen is, so the Earth has the size of the live one there.
/// [the second of the film a part begins, how long it is, where it lies in the video, seconds of the melting]. The first picture and the last are the whole Earth, as in beside().
const PER = 30, REELS = (a => [[C.DIVE + .16, a / PER, 0, 1.4], [C.EYES + C.DROPS, Math.floor((C.EYED - C.DROPS - .05) * PER) / PER, a / PER, .6]])(Math.floor((C.LONG - .43) * PER)), reels = () => view.lean && !DIVES() && !calm && /[?&]dive=0\b/.test(location.search), shape = () => el.clientHeight > el.clientWidth ? 'tall' : 'wide';
const TREADS_ = C.TREADS - C.DROPS + 3.4;
async function project() {
  const f = document.createElement('video'), mine = visit = { kind: 'reel', ready: false, was: {}, film: f, shape: shape(), part: -1, free: 0 }; f.className = 'reel'; f.muted = f.playsInline = true; f.preload = 'auto'; f.disableRemotePlayback = true; for (const n of ['muted', 'playsinline', 'aria-hidden']) f.setAttribute(n, n === 'aria-hidden');
  f.addEventListener('error', () => { mine.never = true; }); f.src = `universe-reel/${mine.shape}.mp4`; el.prepend(f);
  // An iPhone fetches a video only once it plays. Where even a silent one may not (little battery left), it is led from picture to picture.
  await f.play().then(() => { if (!mine.seen) f.pause(); }, () => { mine.led = true; });
}
function reeled() {
  if (visit && (visit.kind !== 'reel' || visit.shape !== shape() && !visit.seen || s < C.DIVE - 45 || s > C.EYES + C.EYED + 7)) part(); if (!visit && s > C.DIVE - 45 && s < C.EYES + C.EYED && settled()) begin(project);
  const v = visit; dusty(v, s - C.EYES); if (!v) return false;
  const f = v.film, now = performance.now(), n = s < REELS[0][0] + REELS[0][1] ? 0 : 1, [from, long, lies, fade] = REELS[n], t = s - from, on = t >= 0 && t < long, moves = on && playing && !tick.idle, want = lies + clamp(t, 0, long - 1.5 / PER), off = f.currentTime - want;
  if (now > v.free) {      // else its last picture still melts away
    if (v.part !== n) { v.part = n; v.goes = v.late = false; v.held = 0; }
    if (moves && v.goes && !v.led) { if (f.paused) f.play().catch(() => { v.led = true; }); if (Math.abs(off) > .6) { if (!f.seeking) f.currentTime = want; } else f.playbackRate = Math.abs(off) < .04 ? 1 : clamp(1 - off * .6, .85, 1.15); }
    else { if (!f.paused && (v.ready || f.readyState > 2)) f.pause(); if (Math.abs(off) > .5 / PER && !f.seeking && f.readyState) f.currentTime = want; }
    v.ready = f.readyState > 1 && (v.goes || !f.seeking && Math.abs(off) < .1); if (v.ready && !v.late && (t < .1 || !playing)) v.goes = true;
  }
  v.starves = moves && !!v.goes && !v.led && (f.readyState < 3 || f.seeking);
  if (t > 0 && n && s < C.EYES + C.CATCHES && playing && lost(v)) { leap(C.EYES + C.CATCHES); return false; }
  if (v.seen && n && playing && v.was_ < TREADS_ && t >= TREADS_ && t < TREADS_ + .5) sound.foot(); v.was_ = t;
  const wants = on && !!v.goes; if (!!v.seen !== wants) { v.seen = wants; v.since = now; f.style.transitionDuration = fade + 's'; f.style.opacity = +wants; el.classList.toggle('ground', wants); if (!wants) { f.pause(); v.free = now + fade * 1000 + 100; } }
  const under = wants && now - v.since > fade * 1000 + 200 && t < long - .4; if (!!v.under !== under) { v.under = under; view.sleep(under); }      // nobody sees the film then: it is not drawn
  return !!v.seen;
}
// ---- the asteroid seen by the dinosaurs --------------------------------------------------------------------------------
// The same field once more (C.EYES, C.EYED seconds). First the step before the camera; from C.TROD the seconds here are counted. A visit without the step goes down to the herd at once. The herd crosses the field, the stone goes down behind the horizon, the sky flares up (C.FLARE), the ground shakes and they run from the fire, past the camera.
// The sky of it is Omen.h. What each animal does is a sum of the second alone, so the film can be wound and stopped here as everywhere.
/// One flight from space to space (beheld()): down from where the film hangs over the glade (C.DROPS) to the trail, up from the print to the herd, and after the blast out of the dust, where the film goes on.
const LEADS = 5, FLARE = C.FLARE - C.TROD, SHAKES = FLARE + 4.2, FIELD = { ...GLADE, distance: 27, tilt: 86.7, heading: 183 }, GAIT = 1.077, HASTE = 6.4;
// Metres to the right of the look and ahead of the place it goes to at first; size; seconds until each has understood.
const HERD = [[6, 8, 1, .35], [-3, 15, .93, .15], [14, 17, 1.05, .5], [21, 9, .97, .25], [15.5, 5, .55, .3], [2, 29, 1.02, .6], [27, 26, .95, .4], [36, 18, 1.04, .3], [11, 41, 1, .7]];
const STEP = .05, gait = HERD.map(([x, z, size, late], i) => {
  // x: to the right, z: ahead, h: degrees from the look, to the right; the camera stands at 0, -27 and nobody runs over it.
  const rows = []; let h = -92 + 5 * Math.sin(i * 2.4), gone = i * 1.7, was = 1, act = 1, since = -9, pace = GAIT * size; const starts = FLARE + late, bolts = SHAKES + late * .8, side = x + (h < 0 ? -1 : 1) * GAIT * FLARE < 0 ? -1 : 1, off = side * (8 + 3.1 * (i % 4));
  x -= Math.sin(h * Math.PI / 180) * pace * C.TROD; z -= Math.cos(h * Math.PI / 180) * pace * C.TROD;
  for (let t = -C.TROD; t <= C.EYED - C.TROD + STEP; t += STEP) {
    const does = t < starts ? 1 : t < bolts ? 8 : 6; if (does !== act) { was = act; act = does; since = t; }
    pace += ((does === 1 ? GAIT * size : does === 8 ? 0 : HASTE * size ** .5 * (.92 + .05 * (i % 4))) - pace) * (1 - Math.exp(-STEP / (does === 6 ? .8 : .22)));
    // They wheel round and run for a gap beside the camera.
    if (does === 6) { const want = z > -24 ? Math.atan2(off - x, -27 - z) * 180 / Math.PI : 180 * side + (side > 0 ? -8 : 8), turn = ((want - h) % 360 + 540) % 360 - 180; h += clamp(turn, -95 * STEP, 95 * STEP); }
    x += Math.sin(h * Math.PI / 180) * pace * STEP; z += Math.cos(h * Math.PI / 180) * pace * STEP; gone += pace * STEP; rows.push([x, z, h, gone, was, act, clamp((t - since) / .45, 0, 1)]);
  }
  return { size, rows };
});
function herd(t) {
  const n = 111320, a = FIELD.heading * Math.PI / 180, k = clamp((t + C.TROD) / STEP, 0, gait[0].rows.length - 2), i = Math.floor(k), f = k - i;
  return gait.map(({ size, rows }) => { const [p, q] = [rows[i], rows[i + 1]], at_ = j => p[j] + (q[j] - p[j]) * f, x = at_(0), z = at_(1);
    return { lat: FIELD.lat + (z * Math.cos(a) - x * Math.sin(a)) / n, lon: FIELD.lon + (z * Math.sin(a) + x * Math.cos(a)) / n / Math.cos(FIELD.lat * Math.PI / 180), heading: FIELD.heading + at_(2), size, gone: at_(3), was: p[4], act: p[5], blend: p[6] }; });
}
/// An upright screen has the words over its upper third and shows little to the sides: there the horizon lies lower, so that the stone goes down under the words, and the camera turns to where the fire will stand.
const upright = () => clamp((el.clientHeight / Math.max(el.clientWidth, 1) - 1) / .5, 0, 1), lower = on => { low_ = +on; if (!on) hand.up = 0; lowers(); };
let lowered = 0; function lowers() { const share = .14 * upright() * low_ + hand.up; if (Math.abs(share - lowered) > 1e-4 || !share && lowered) view.lower(lowered = share); }
/// The camera of it: low over the ferns, drifting with the herd; it trembles with the ground.
function watch(t) {
  const u = t - SHAKES, shake = u > 0 ? Math.min(u / .3, 1) * (.75 * Math.exp(-u / 2.6) + .10) * (calm ? 0 : 1) : 0, b = t - C.BLAST + C.TROD, blow = calm || b < -.1 ? 0 : Math.min((b + .1) / .14, 1) * Math.exp(-Math.max(b, 0) / .75), sway = (a, b, c) => .5 * Math.sin(t * 31 + a) + .32 * Math.sin(t * 47.3 + b) + .26 * Math.sin(t * 13.9 + c), eased = clamp(t / (C.EYED - C.TROD), 0, 1);
  return { ...FIELD, distance: FIELD.distance * (1 - .06 * eased) * hand.near, tilt: leant(FIELD.tilt + .30 * (shake + 2.2 * blow) * sway(0, 1.7, 4) - 1.5 * blow, 87.5), heading: FIELD.heading - 5 + 7 * eased + 4 * upright() * even(2, FLARE + 1, t) + .34 * (shake + 2 * blow) * sway(2.2, .4, 5.1) + hand.turn };
}
/// The whole way at a second of the part.
let hangs_ = null; const mixed = (a, b, k) => k <= 0 ? a : k >= 1 ? b : { body: a.body, ...across(a, b, k), distance: Math.exp(Math.log(a.distance) * (1 - k) + Math.log(b.distance) * k), tilt: a.tilt + (b.tilt - a.tilt) * k, heading: round_(a.heading, b.heading, k) };
function flight(v, t) {
  const wide = tall(), low = v.steps && !v.plain ? tread(v, t - C.TREADS) : watch(t - C.TROD), herd_ = watch(t - C.TROD), D = C.DROPS, b = t - C.BLAST; if (!hangs_ || hangs_.wide !== wide) { const q = C.beheld(C.EYES + D, wide); hangs_ = { ...q, distance: level(6.371e6, q.far), wide }; }
  low_ = even(C.TREADS + 5.4, C.TROD + 1.6, t) * (1 - even(.6, 3, b));
  if (t < C.TREADS + 2.4) { const k = even(D - .3, C.TREADS + 2.2, t); return { body: GLADE.body, ...across(hangs_, low, even(D - .3, D + 4, t)), distance: Math.exp(Math.log(hangs_.distance) * (1 - k) + Math.log(low.distance) * k), tilt: low.tilt * even(D + 3.2, C.TREADS + 2, t), heading: round_(hangs_.heading + hand.turn, low.heading, even(D - .3, C.TREADS + 1, t)) }; }
  const q = mixed(low, herd_, even(C.TREADS + 5.2, C.TROD + 1.6, t)); if (b > .4) { q.distance *= Math.exp(8 * even(.4, 5.4, b)); q.tilt *= 1 - .5 * even(.6, 5, b); } return q;
}
/// The dust the blast brings: it runs down past the camera, closes round the camera as it rises, and thins out over the burning Earth.
function dusty(v, t) { const w = $('.mist'), o = v && v.goes && !v.late && (v.seen || t > C.EYED - .5) ? even(C.BLAST + .5, C.BLAST + 2.5, t) * (1 - even(C.EYED + .8, C.EYED + 3.4, t)) : 0, was = +w.style.opacity || 0; if (o > 0 && !w.classList.contains('dust')) w.classList.add('dust'); if (was !== o) w.style.opacity = o; if (o > 0) { const run = t - C.BLAST, place = (n, high) => Array(n).fill(`0 ${(run * high * el.clientHeight).toFixed(0)}px`).join(','); w.style.backgroundPosition = [place(9, .9), place(9, .55), place(8, 1.5)].join(','); } }
/// The stone: a minute and a half of its way go by in the first nine.
function omen(t) {
  const T = -145 + (145 - 43) * t / FLARE, q = C.sighted(Math.min(T, -1)); return view.omen({ body: 'earth', toward: q.toward, ago: t - FLARE, azimuth: q.azimuth, high: q.high, wide: T < -38 ? 1.5 + 1.2 * clamp(t / FLARE, 0, 1) : 0, clock: t });
}
/// Everything of it that is drawn for the first time, while the place is made ready: the view to the south, the animals in all their points, the sky.
async function overture(v, built, stop = () => false) { if (visit !== v || !await view.drove('triceratops').catch(() => false) || visit !== v) return; view.aside(3); for (const t of [1, FLARE + 6]) { played(v, C.TROD + t); await built(6, 15000); if (visit !== v || v.seen) return; if (stop()) break; } forgo(v); view.aside(1); }
/// t: seconds of the whole part.
function played(v, t) { const u = t - C.TROD, eye = flight(v, t); view.ride(eye); sound.aim(C.sighted(-1).toward - eye.heading); lowers(); if (v.seen) assure(); view.drove('triceratops', herd(u)); omen(u); }
function forgo(v) { v.eyes = v.led = false; sound.aim(null); if (v.stands) view.halt(v.stands = false); lower(false); if (v.shot) view.march(null); v.shot = ''; view.omen(null); view.drove('triceratops', []); }
function beheld(v, t) {
  if (!v.goes) { if (v.ready && !v.late && (t < .1 || !playing)) v.goes = true; else return false; }
  // On a phone the step is made ready behind the asteroid that comes, till the scene takes over. Whether it is shown is settled then, once.
  if (!v.seen && t < C.DROPS - .1) v.plain = null; else v.plain ??= !v.steps; if (v.strides && !v.seen && t < C.DROPS - .7) return false;
  const land = C.TREADS + TREAD.land, wants = t >= C.DROPS, shot = v.steps && !v.plain && t < C.TROD + 1.6 ? 'step' : '', lands = () => Math.max(1, land - (s - C.EYES)), stands = !!v.seen && !!v.shot && !!tick.idle; if (!!v.stands !== stands) view.halt(v.stands = stands);
  const come = () => { v.wound = false; if (v.shot && !shot) view.march(null); v.shot = shot; if (!shot) return; const m = playing && v.led && view.marching(); if (!m || Math.abs(m.land - lands()) > .3) lead(playing ? lands : land - Math.max(t, 0)); v.led = false; };
  if (!v.eyes) { v.eyes = true; if (!v.seen) { view.aside(1); v.shot = shot; } } played(v, Math.max(t, C.DROPS));
  if (!v.seen && !v.led && playing && shot && t > -1) { v.led = true; lead(lands); }      // it walks behind the film already: a second or two may pass until its files are at hand again, and the trail would lie empty
  if (v.seen && v.shot) { const m = view.marching(), down = !!m && m.land <= 0; if (down && !v.trod && playing) sound.foot(); v.trod = down; }
  if (v.wound && v.seen && wants && shot && v.shot === shot && !v.melts && performance.now() - sought > 250) come();      // wound within the step: it goes by its own clock, so it is led anew from there
  if (v.seen && wants && v.shot !== shot) come();      // by then the camera has turned away from it
  if (!!v.seen !== wants) melt(v, () => { v.seen = wants; if (wants) { serene(); come(); } else lower(false); view.aside(wants ? 2 : 1); el.classList.toggle('ground', wants); }, MELTS); return !!v.seen;
}
function part(quiet) { if (!visit) return; const v = visit; visit = null; if (!v.kind) marks(); if (v.kind === 'reel') { if (v.under) view.sleep(false); v.film.pause(); v.film.removeAttribute('src'); v.film.load(); v.film.remove(); el.classList.remove('ground'); return; } if (v.eyes || v.herds) forgo(v); if (!v.was) return; if (!v.kind) view.march(null); view.sunOver(null); view.fair(null); const e = window.GenesisEpochs; if (!v.kind && e && e.t != null && !aged) e.set(null); view.go({ ...v.was, fly: false });
  if (quiet || !view.lean) return void view.aside(0); view.aside(1); setTimeout(() => { if (!visit) view.aside(0); }, 4000); }      // some pictures more, so that the ground of that age is given back
/// Under the words before the film the picture stands dark, and nobody sees it stop: a computer goes through the preparations of both descents there once. What is drawn for the first time holds a Mac for .2 to .4 s
/// a piece, and at the second time, behind the running film, it is no longer the first. Whatever is not done when the words are over is left. Gives what ends it.
/// The Earth keeps the age of the glade from then on till the film is over (aged): the film stands for the maps of another age, and once is enough.
let aged = false;
function rehearse() {
  if (calm || visit) return () => {};
  if (view.lean) { view.titles(true); view.aside(1); return () => { view.titles(false); if (!visit) view.aside(0); }; }      // a phone has no memory to spare: only the near ground of the planets, which is the longest of its shaders (World.cpp, curtain)
  const me = opening; let on = true; view.titles(true); (async () => { for (const f of [prepare, gather]) { begin(f); const v = visit; while (on && visit === v && v && !v.ready && !v.never) await wait(100); if (!on || me !== opening || visit !== v) return; aged = f === prepare && v.ready || aged; part(true); } })();
  return () => { on = false; view.titles(false); if (me === opening) part(true); };
}
/// Over a visit that cannot be: the half second of the story it stands for goes by at the pace of the rest, so the picture does not jump, no words of it are shown, and the teller ends the line he is in.
function leap(to) { s = Math.min(to, Math.max(s, C.full(C.bare(s) + pace))); voice.leap(s); wrote = then; }
/// Whoever leads the slider over the film comes past many places. None of them is made ready before the hand has stood for half a second: each beginning is seconds of work, and it would only be thrown away.
let sought = -1e9; const settled = () => performance.now() - sought > 500, lost = v => v ? !v.goes && (v.late || v.never) : settled();
/// A visit that ends without a place (no such list, no net) is never waited for.
function begin(f) { f().catch(e => console.warn(e)); const v = visit; if (v && !v.was) v.never = true; if (v && !v.kind) marks(); }
/// Each place the film visits, and how long it stays there. If the place is not ready by then, the film waits over it, PATIENCE seconds at most, instead of leaving it out: always just before the visit, or right where somebody has wound to.
/// Before that the flight slows down (eased): NEARS seconds before a place that is not ready it begins to, so it gets some fifteen seconds more and nobody sees it stand.
const PATIENCE = () => view.lean && performance.now() - sought > 60000 ? 8 : 30 /* on a phone the film would rather go on, but whoever has just wound to a place wants to see it */, STAYS = () => [[C.DIVE, C.LONG], [C.EYES, C.CATCHES], ...Object.values(C.GIANTS).map(g => [g.at, g.long]), ...Object.values(TOURS).map(q => [q.at, q.long]), ...Object.values(C.TODAY)];
let speed = 1; const NEARS = 9; function eased(dt) {
  const v = visit, off = !calm && !(v && (v.ready || v.goes || v.never || v.late) && !(v.kind === 'near' && v.goes && !v.seen && v.at && lacks(v, v.at)) && !v.strides) ? [...STAYS(), ...v && v.strides ? [[C.EYES + C.DROPS]] : []].reduce((d, [a]) => a > s && a - s < d ? a - s : d, NEARS) : NEARS; speed += (clamp(off / NEARS, .2, 1) - speed) * Math.min(1, dt * 2.5); return speed;
}
function holds(now, dt) {
  const due = playing && !calm && STAYS().some(([a, long]) => s >= a - .05 - dt && s < a + long - 3), v = visit, wait_ = due && v && !v.goes && !v.ready && !v.never && !v.late, w = $('.wait');
  if (due && !v && !settled()) return true;
  if (wait_ && !v.held) v.held = now; if (wait_ && now - v.held > PATIENCE() * 1000) v.late = true; if (due && v && v.ready && !v.late) v.goes = true;
  const dry = !!v && !!v.starves; if (dry) v.dry ??= now; else if (v) v.dry = null; const told_ = !!wait_ && now - v.held > 600 || dry && now - v.dry > 600; if (w.hidden === told_) { w.hidden = !told_; w.textContent = told_ ? T('Загружаю данные…') : ''; } return !!wait_ && !v.late || dry && now - v.dry < PATIENCE() * 1000;
}
/// The picture that is seen melts into the other one: `change` is made in the moment the old one has been laid over it.
function melt(v, change, seconds) { if (v.melts) return; v.melts = true; view.melt().catch(() => null).then(c => { v.melts = false; if (visit === v) change(); if (c) c.fade(seconds); }); }
function descend() {
  centre(true);
  if (s > C.RING - ROUND && s < C.NEPTUNE + C.PASS) return round(); if (s > C.TODAY.mars[0] - NIGH && s < C.TODAY.venus[0] + C.TODAY.venus[1]) return neighbours(); for (const k in TOURS) if (s > TOURS[k].at - LEAD[k] && s < TOURS[k].at + TOURS[k].long) return tour(k); if (reels()) return reeled(); if (visit && visit.kind) part();
  const near = DIVES() && s > C.DIVE - AHEAD && s < C.EYES + C.EYED, eyes = s - C.EYES; if (near && !visit && !calm && settled()) begin(prepare); else if (visit && (s < C.DIVE - AHEAD || eyes > C.EYED + 7 || !DIVES())) part(); dusty(visit, eyes);      // till the film is on its own way again it has to know that the glade was seen
  // Whether it goes all the way down is settled before, once.
  if (visit && !visit.late && (s < C.DIVE + .1 || visit.ready && !playing && dives() < BACK)) visit.goes = visit.ready;
  if (visit && visit.late && !visit.anew && dives() > BACK) { visit.anew = true; visit.late = visit.held = 0; }      // given up for the way down, not for the fall
  if (eyes > 0 && eyes < C.CATCHES && playing && lost(visit)) { leap(C.EYES + C.CATCHES); return false; }      // no glade: the film goes on beside the stone, and the blow is seen from space
  if (visit && eyes > -LEADS && eyes < C.EYED) return beheld(visit, eyes); if (visit && visit.eyes) forgo(visit);
  const v = visit, wants = !!v && !!v.goes && diving(), stand = () => { graze(v, dives()); view.ride(beside(v, dives())); lowers(); assure(); }; if (v) {
    if (v.seen) stand(); if (!!v.seen !== wants) melt(v, () => { v.seen = wants; if (wants) { serene(); stand(); } else { lower(false); view.drove('triceratops', []); } view.aside(wants ? 2 : 0); el.classList.toggle('ground', wants); }, MELTS); }      // slowly: the Earth of the film is a little brighter
  return !!v && !!v.seen;
}
// ---- the galaxies and stars of today: one flight from body to body of the common scene, without a cut ----------------------------------------------------
// way: for each body rows of [second of the visit, metres (a narrow screen stands further off), degrees up and round from the place where the page shows it first]. hops: from and till which second the camera is between two of
// them (view.between). The rows of both go on through the hop, so the camera never stands. It comes from as far off as the film stands, and goes back there: film and scene melt into each other where both show the same crowd.
const LEAD = { galaxies: 80, stars: 34 }, FARTHEST = 1.6e24, GALAXY = 3.2e21, TOURS = {
  galaxies: { at: C.GALAXIES, long: C.GLONG, way: {
    'galaxy-m51': [[0, FARTHEST, 10, -14], [5, 1.3e21, 25, 0], [11, 7e20, 48, 14]], 'galaxy-m87': [[6, 3e21, 0, 0], [11.5, 1.9e21, 4, 0], [17, 1.4e21, 10, 0]],
    'galaxy-lmc': [[12.5, 4e20, 12, 0], [17.5, 2.6e20, 20, 5], [25, 1.9e20, 30, 12]], m87: [[18.5, 6e14, 8, 0], [26.5, 3e14, 5, 8], [30.5, 1.5e14, 3, 14], [36.4, FARTHEST, 24, 20]] },
    hops: [[6.2, 11, 'galaxy-m51', 'galaxy-m87'], [12.4, 17, 'galaxy-m87', 'galaxy-lmc'], [18.6, 26.5, 'galaxy-lmc', 'm87']] },
  stars: { at: C.STARS, long: C.SLONG, way: {
    'trappist-1': [[0, GALAXY, 0, 0], [5.8, 4.1e8, 0, 0], [12, 2.5e8, 0, 14]], rigel: [[7.4, 3.2e11, 0, 0], [12, 2.2e11, 0, 4], [18, 1.2e11, 0, 10]], 'crab-nebula': [[13.4, 3e17, 0, 0], [18, 2.2e17, 4, 0], [25, 1.2e17, 14, 0]],
    crab: [[19.8, 2.2e5, 0, 0], [24.5, 1.5e5, 0, 8], [31, 7.9e4, 0, 20]], 'cyg-x-1': [[26.4, 4.2e6, 4, 0], [31, 3.2e6, 3, 6], [34.6, 1.8e6, 0, 16], [40.4, GALAXY, 0, 20]] },
    hops: [[7.4, 12, 'trappist-1', 'rigel'], [13.4, 18, 'rigel', 'crab-nebula'], [19.8, 24.5, 'crab-nebula', 'crab'], [26.4, 31, 'crab', 'cyg-x-1']] } };
/// Row n of a way at a second: through all the rows without a corner (Fritsch and Carlson), never past one.
function along(rows, n, t) {
  const y = i => n === 1 ? Math.log(rows[i][1]) : rows[i][n], last = rows.length - 1; t = clamp(t, rows[0][0], rows[last][0]); let i = 0; while (i < last - 1 && t > rows[i + 1][0]) i++;
  const rise = j => (y(j + 1) - y(j)) / (rows[j + 1][0] - rows[j][0]), slope = j => { if (j <= 0 || j >= last) return j <= 0 ? rise(0) * .3 : rise(last - 1) * .3; const a = rise(j - 1), b = rise(j); return a * b > 0 ? 2 * a * b / (a + b) : 0; }, h = rows[i + 1][0] - rows[i][0], k = (t - rows[i][0]) / h;
  return y(i) * (1 + 2 * k) * (1 - k) ** 2 + y(i + 1) * k * k * (3 - 2 * k) + h * (slope(i) * k * (1 - k) ** 2 - slope(i + 1) * k * k * (1 - k));
}
/// Where the camera is by one body of a tour at this second.
function beheldFrom(v, rows, id, t) {
  const base = v.bases[id]; return { body: id, lat: clamp(base.lat + along(rows, 2, t) * (base.lat > 45 ? -1 : 1) + hand.tilt, -89.9, 89.9), lon: base.lon + along(rows, 3, t) + hand.turn, distance: Math.exp(along(rows, 1, t)) * Math.max(1, 1.3 * el.clientHeight / el.clientWidth) * hand.near, tilt: 0, heading: 0 };
}
/// The whole tour as one way.
function toured(v, k, t) {
  const { way, hops } = TOURS[k], hop = hops.find(h => t > h[0] && t < h[1]), at = id => beheldFrom(v, way[id], id, t); if (hop) { v.at = hop[2]; return void view.between(at(hop[2]), at(hop[3]), even(hop[0], hop[1], t)); }
  const past = hops.findLast(h => t >= h[1]), id = past ? past[3] : hops[0][2]; v.at = id; view.ride(at(id));
}
/// Every body is looked at once behind the film, till its programs are built (without them a hole is a black point), so that the page has it by the time of its shot; the place it is shown from is remembered.
async function ripen(k) {
  const mine = visit = { kind: k, ready: false, was: null, at: '', bases: {} }, x = window.GENESIS_EXPLORE, gone = () => visit !== mine; if (x.at !== 'earth') return;
  const { body, lat, lon, distance, tilt, heading } = view.state(); mine.was = { body, lat, lon, distance, tilt, heading }; view.aside(1);
  for (const id of Object.keys(TOURS[k].way)) { await view.show(id, false); if (gone()) return; while (view.state().body !== id) { await wait(80); if (gone()) return; }
    const q = view.state(); mine.bases[id] = { lat: q.lat, lon: q.lon }; const from = performance.now(); for (let still = 0; still < 4 && (performance.now() - from < 5000 || view.state().share < .5 || view.building);) { await wait(120); if (gone()) return; still = view.state().share >= .97 && !view.building ? still + 1 : 0; } }
  // The ends of the way and the middles of the hops, for what is drawn only there.
  if (!view.lean) for (const t of [TOURS[k].long, ...TOURS[k].hops.map(h => (h[0] + h[1]) / 2).reverse(), 0]) { toured(mine, k, t); const from = performance.now(); for (let still = 0; still < 3 && performance.now() - from < 3000;) { await wait(120); if (gone()) return; still = view.state().share >= .97 && !view.building ? still + 1 : 0; } }
  mine.ready = true; if (!mine.seen) view.aside(0);
}
function tour(k) {
  const { at, long } = TOURS[k], t = s - at, w = $('.mist'); if (visit && visit.kind !== k) part(); if (!visit && !calm && settled()) begin(() => ripen(k)); if (w.style.opacity !== '0') w.style.opacity = '0';
  const v = visit; if (v && (t < .1 || v.ready && !playing)) v.goes = v.ready;
  if (t > 0 && playing && lost(v)) { leap(at + long); return false; }
  if (!v) return false; const wants = !!v.goes && t >= .1 && t < long - 1; if (v.seen) toured(v, k, clamp(t, 0, long));
  else if (v.goes && !v.melts && t > -5) { if (!v.wakes) { v.wakes = true; view.aside(1); } toured(v, k, Math.max(t, 0)); }      // it waits at its first place behind the film
  if (!!v.seen !== wants) melt(v, () => { v.seen = wants; v.wakes = false; if (wants) toured(v, k, clamp(s - at, 0, long)); view.aside(wants ? 2 : 0); el.classList.toggle('ground', wants); }, 1.6);
  return !!v.seen;
}
// ---- Mars, Mercury and Venus as they are today ---------------------------------------------------------------------------
// Each is shown right after its birth. The planet of the film melts into the same planet of the common scene, as large and in the same place, the camera flies down to what the teller speaks of and back, and it melts into
// the film again. sun: over which place it stands; way: rows of [second of the visit, latitude, longitude, km (null: as far as the film stands), tilt, heading].
const NIGH = 30, NEAR = {
  mars: { R: 3389.5, sun: [8, -98], way: [[0, 8, -58, null, 0, 0], [5.5, 25, -62, 2600, 20, -30], [11.5, 22, -66, 900, 55, -60], [17.5, -8, -70, 1100, 62, -78], [22.5, -11, -76, 620, 70, -76], [27, 12, -124, 1700, 48, -70], [30.5, 18.6, -133.8, 1250, 55, -62], [34.5, 8, -122, null, 0, 0]] },
  mercury: { R: 2439.7, sun: [0, -70], way: [[0, 10, -28, null, 0, 0], [7, 30, -8, 2900, 35, 10], [14, 56, -2, 1500, 50, 10], [19, 64, 2, 1350, 52, 6], [24.5, 80, 6, 1700, 45, 0], [29.5, 30, -28, null, 0, 0]] },
  venus: { R: 6051.8, sun: [20, 270], way: [[0, 5, 312, null, 0, 0], [6, -4, 306, 5000, 30, 20], [10, -7.5, 303, 220, 66, 60], [13.2, -7.5, 303, 9, 66, 105], [16.8, -7.5, 303, .35, 74, 145], [21, -7.5, 303, .013, 74, 182], [28.5, -7.5, 303, .011, 74, 212], [34.5, -7.5, 303, null, 0, 360]] } };
/// The way between the rows: even, never past a row, logarithms for the distance.
function flown(id, t) {
  const { R, way } = NEAR[id], [at, long] = C.TODAY[id], far = k => level(R * 1e3, C.seems(id, k ? at + long : at, tall())) / 1e3, v = n => i => n === 3 ? Math.log(way[i][3] ?? far(i)) : way[i][n]; t = clamp(t, 0, long);      // the lenses of the film and of the scene differ
  let i = 0; while (i < way.length - 2 && t > way[i + 1][0]) i++; const h = way[i + 1][0] - way[i][0], k = (t - way[i][0]) / h;
  const [lat, lon, far_, tilt, heading] = [1, 2, 3, 4, 5].map(n => { const y = v(n), rise = j => (y(j + 1) - y(j)) / (way[j + 1][0] - way[j][0]), slope = j => { if (j <= 0 || j >= way.length - 1) return 0; const a = rise(j - 1), b = rise(j); return a * b > 0 ? 2 * a * b / (a + b) : 0; };
    return y(i) * (1 + 2 * k) * (1 - k) ** 2 + y(i + 1) * k * k * (3 - 2 * k) + h * (slope(i) * k * (1 - k) ** 2 - slope(i + 1) * k * k * (1 - k)); });
  return { body: id, lat: clamp(lat + (tilt < 5 ? hand.tilt : 0), -89, 89), lon, distance: Math.exp(far_) * 1e3 * hand.near, tilt: clamp(tilt + (tilt < 5 ? 0 : hand.tilt), 0, 88), heading: heading + hand.turn };
}
function over(id, t) { visit.at = id; view.ride(flown(id, t)); view.sunOver(...NEAR[id].sun, true, id); }
/// Every row of the ways is looked at once behind the film. The planet the film comes to first is looked at whole, the others for as long as there is time: the film goes on a few seconds after Neptune and must not stand
/// waiting for Venus while Mars is there. What is left over (rest) is looked at while the film flies from one planet to the next.
async function near() {
  const mine = visit = { kind: 'near', ready: false, was: null, at: '', rest: {}, must: {} }, x = window.GENESIS_EXPLORE, gone = () => visit !== mine; if (x.at !== 'earth') return;
  const { body, lat, lon, distance, tilt, heading } = view.state(); mine.was = { body, lat, lon, distance, tilt, heading }; view.aside(1);
  // What the film is past already is left out, and where it is at one of them already, only that one is waited for: whoever winds to Venus waits for Venus.
  const left = Object.keys(NEAR).filter(id => s < C.TODAY[id][0] + C.TODAY[id][1]), first = left[0], hurry = !!first && s > C.TODAY[first][0] - 8, spare = q => !playing || !first || s < C.TODAY[first][0] - q;
  mine.made = hurry ? [first] : left; for (const id of mine.made) { const way = NEAR[id].way, low = Math.min(...way.map(q => q[3] ?? 1e9)), all = way.map(q => q[0]).reverse(), must = mine.must[id] = way.filter((q, i) => !i || q[3] === low).map(q => q[0]).reverse(); mine.rest[id] = view.lean ? [...must] : [...must, ...all.filter(q => !must.includes(q))]; }      // the first place and the lowest one come first, the rest as long as there is time: it gets finer as the camera comes by
  const to = async id => { if (view.state().body === id) return; await view.show(id, false); while (!gone() && view.state().body !== id) await wait(80); };
  const look = async (id, enough) => { while (mine.rest[id].length && enough()) { const from = performance.now(), t = mine.rest[id][0]; for (let still = 0; still < 2 && performance.now() - from < 5000 && enough();) { if (mine.seen || gone()) return; over(id, t); await wait(120); if (gone()) return; still = there() ? still + 1 : 0; } mine.rest[id].shift(); } };
  for (const id of mine.made) { if (id !== first && !spare(4.5)) break; await to(id); if (gone()) return; await look(id, () => id === first && lacks(mine, id) || spare(NEARS + .5) || id !== first && lacks(mine, id) && spare(4.5)); if (gone() || mine.seen) return; }
  if (first && view.state().body !== first) { await to(first); if (gone()) return; } if (first) over(first, 0);
  mine.ready = true; if (!mine.seen) view.aside(0);
}
const lacks = (v, id) => (v.rest[id] || []).some(q => v.must[id].includes(q));
const now_ = () => performance.now(), there = () => { const q = view.state(); return q.share >= .97 && !view.building; };
function neighbours() {
  const id = Object.keys(NEAR).find(k => s < C.TODAY[k][0] + C.TODAY[k][1]); if (visit && (visit.kind !== 'near' || visit.made && !visit.made.includes(id))) part(); if (!visit && !calm && settled()) begin(near); const v = visit, [at, long] = C.TODAY[id], t = s - at, w = $('.mist'); if (w.style.opacity !== '0') w.style.opacity = '0';
  if (v && v.ready && (t < .1 || !playing)) v.goes = true;
  if (t > 0 && playing && lost(v)) { leap(at + long); return false; }
  const wants = !!v && !!v.goes && t >= .15 && t < long - .75; if (!v) return false;
  const rest = !v.seen && !v.melts && t < -.6 && v.rest[id] || []; if (rest.length && v.at === id && (there() && now_() - v.since > 250 || now_() - v.since > (view.lean ? 4000 : 1200))) { rest.shift(); v.since = now_(); }
  if (v.goes && !v.melts && (v.seen ? t >= 0 : t > -7)) { if (v.at !== id) v.since = now_(); over(id, rest.length ? rest[0] : t); } else if (v.seen && t < 0) { v.seen = false; view.aside(1); el.classList.remove('ground'); }      // the next one waits at its first place behind the film
  if (v.goes && !v.seen && !v.melts) { const k = t > -7 ? 1 : 0; if (v.wakes !== k) { v.wakes = k; view.aside(k); } }
  if (!!v.seen !== wants) melt(v, () => { v.seen = wants; v.wakes = null; if (wants) over(id, s - at); view.aside(wants ? 2 : 0); el.classList.toggle('ground', wants); });
  return !!v.seen;
}
/// Through the giants. The film and the scene stand on the same way (C.railed): the one melts into the other out in space, where both show the same planet from the same place.
function round() {
  const [id, g] = Object.entries(C.GIANTS).find(([, q]) => s < q.at + q.long), t = s - g.at, w = $('.mist'); if (w.style.opacity !== '0') w.style.opacity = '0'; if (visit && visit.kind !== 'giants') part(); if (!visit && !calm && settled()) begin(gather);
  const v = visit, on = !!C.rail(s); if (v && (t < .1 || v.ready && !playing)) v.goes = v.ready;
  // The scene did not come in time: the film leaves these seconds out. The story stands in them, so nothing jumps in the picture.
  if (t > 0 && playing && lost(v)) { leap(g.at + g.long); return false; }
  if (!v) return false; const wants = !!v.goes && on;
  if (v.seen) { const q = borne(clamp(s, g.at + .05, g.at + g.long)); if (q && (wants || q.id === v.at)) { v.at = q.id; view.rail(q); } }
  else if (v.ready && v.at !== id && t > -5) { v.at = id; view.aside(1); view.rail(C.railed(g.at + g.air[0] + .05)); }      // the next planet is made ready while the film flies there
  else if (v.ready && v.at && t <= -5 && !v.melts) { v.at = ''; view.aside(0); }
  if (!!v.seen !== wants) melt(v, () => { v.seen = wants; if (wants) { v.at = id; view.rail(borne(s) || C.railed(g.at + g.air[0] + .05)); } view.aside(wants ? 2 : 1); el.classList.toggle('ground', wants); });
  return !!v.seen;
}
function play(on, told_) { if (on && !told_ && (s >= C.END - .01 || s < .05)) return void preface(); playing = on; wrote = 0; el.classList.toggle('still', !on); if (on) homeward(); }
/// The very beginning is the words on the black screen (explore.js), not the point: they stand again whenever the film is wound back to it, and it goes on after them.
let before = false; async function preface() {
  if (before) return; before = true; const me = opening, c = window.GENESIS_PREFACE && window.GENESIS_PREFACE(); play(false); seek(0);
  try { while (c && !c.read) { await wait(60); if (me !== opening || c.off) return; } if (c) c.hush(); await voice.ready(); await wait(calm ? 0 : 700); if (me !== opening) { if (c) c.drop(); return; } if (c) c.lift(calm ? 0 : 500); play(true, true); $('.run').focus({ preventScroll: true }); } finally { before = false; } }
function seek(to) { sought = performance.now(); s = clamp(to, 0, C.END); if (view.lean && visit && !visit.kind && !visit.steps && s > C.EYES - LEADS && s < C.EYES + C.TROD) part(true); /* the step is not ready on a phone yet: the place is made ready anew, with it */ if (visit) { visit.held = visit.late = 0; visit.wound = true; } wrote = 0; homeward(); }
function homeward() { if (!hand.on) return; hand.on = false; hand.turn = ((hand.turn + 180) % 360 + 360) % 360 - 180; if (view) view.roam(); }

// ---- the hand: that of a video ----------------------------------------------------------------------------------------
// A click stops the film and lets it go on. While it stands a drag turns the picture and the wheel or two fingers bring it nearer; when it goes on, or another moment is chosen, the camera goes back to its way.
const air = $('.air'), down = new Map(); let dragged = false, apart = 0;
const gap = () => { const [a, b] = [...down.values()]; return Math.hypot(a.x - b.x, a.y - b.y); };
function touch(dx, dy, zoom = 1, at) {
  if (playing || !view || visit && visit.kind === 'reel' && visit.seen) return; hand.on = true; if (visit && visit.seen) { hand.turn -= dx * 150; hand.tilt -= dy * 90; hand.near = clamp(hand.near * zoom, .35, 6); } else if (at) { const r = air.getBoundingClientRect(); view.roam(dx, dy, zoom, (at.x - r.left) / r.width, (at.y - r.top) / r.height); } else view.roam(dx, dy, zoom); }
air.addEventListener('pointerdown', e => { if (e.button) return; if (!down.size) dragged = false; down.set(e.pointerId, { x: e.clientX, y: e.clientY, x0: e.clientX, y0: e.clientY }); if (down.size === 2) { dragged = true; apart = gap(); } try { air.setPointerCapture(e.pointerId); } catch (x) {} });
air.addEventListener('pointermove', e => { const p = down.get(e.pointerId); if (!p) return; const dx = e.clientX - p.x, dy = e.clientY - p.y, far = Math.hypot(e.clientX - p.x0, e.clientY - p.y0) > (e.pointerType === 'touch' ? 10 : 4); if (!dragged && !far) return; dragged = true; p.x = e.clientX; p.y = e.clientY; const h = el.clientHeight || 1;
  if (down.size === 2) { const g = gap(); if (g > 8 && apart > 8) { const [a, b] = [...down.values()]; touch(0, 0, clamp(apart / g, .7, 1.4), { x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 }); } apart = g; } else if (down.size === 1) touch(dx / h, dy / h); });
for (const n of ['pointerup', 'pointercancel']) air.addEventListener(n, e => { down.delete(e.pointerId); if (n === 'pointercancel') dragged = true; });
air.addEventListener('wheel', e => { e.preventDefault(); e.stopPropagation(); touch(0, 0, Math.exp(clamp(e.deltaY * (e.deltaMode === 1 ? 16 : 1), -120, 120) * (e.ctrlKey ? .008 : .0022)), { x: e.clientX, y: e.clientY }); }, { passive: false });
air.addEventListener('click', () => { if (dragged) return void (dragged = false); if (playing && performance.now() - hushed < 700) return void (hushed = -1e9); play(!playing); });
new ResizeObserver(() => el.style.setProperty('--deck', el.clientHeight - $('.deck').offsetTop + 'px')).observe($('.deck'));      // the words «Powered by» stand right above it
// As in any video: the film stands while the slider is led, and goes on from there if it was running.
let ran = null; const go_on = () => { const was = ran; ran = null; if (was === null) return; if (s < 2.5) preface(); else if (was && s < C.END - .01) play(true, true); };
input.addEventListener('input', () => { ran ??= playing; play(false); seek(input.value / 100); });
for (const n of ['change', 'pointerup', 'pointercancel']) input.addEventListener(n, go_on);
el.addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return;
  if (b.classList.contains('run')) play(!playing); else if (b.classList.contains('shut')) close(); else if (b.classList.contains('worlds')) onward(); else if (b.classList.contains('mine')) close().then(() => { const tab = document.querySelector('#sets [data-set=mine]'); if (tab) tab.click(); }); else if (b.classList.contains('hear')) { const dumb = sound.on && performance.now() - hushed < 700; hushed = -1e9; sound.set(dumb || !sound.on); wrote = 0; }      // silent though it is on: the press brings the sound, it does not switch it off
  else if (b.classList.contains('tell')) { if (sound.on) voice.set(!voice.on); else { sound.set(true); voice.set(true); } wrote = 0; }
  else if (b.dataset.step) { const c = step(+b.dataset.step); if (c === CHAPTERS[0]) preface(); else if (c) seek(c.s + .01); } });
// The keys belong to the film while it stands: the engine under it hears the whole window.
for (const n of ['keydown', 'keyup']) addEventListener(n, e => {
  if (document.querySelector('.cosmos-curtain')) return;      // the words before the film have keys of their own
  if (el.hidden || e.metaKey || e.ctrlKey || e.altKey || e.key === 'Tab') return; e.stopImmediatePropagation(); if (n === 'keyup') return; const b = e.target.closest && e.target.closest('#universe button'), done = () => { delete e.preventDefault; e.preventDefault(); };
  if (e.key === 'Escape') { done(); close(); } else if (b && (e.key === 'Enter' || e.key === ' ')) { done(); b.click(); } else if (e.key === ' ') { done(); play(!playing); }
  else if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') { done(); const w = e.key === 'ArrowLeft' ? -1 : 1; if (e.shiftKey) { const c = step(w); if (c) { play(false); seek(c.s + .01); } } else { play(false); seek(s + w * .5); } }
}, true);

// ---- in and out --------------------------------------------------------------------------------------------------------
const wait = ms => new Promise(ok => setTimeout(ok, ms)), veil = async on => { el.classList.toggle('dark', on); await wait(calm ? 0 : on ? 450 : 60); };
async function scene() { for (let i = 0; i < 600; i++) { const x = window.GENESIS_EXPLORE, v = x && x.flight && x.flight.view; if (v && v.cosmos) return v; await wait(100); } throw new Error('no scene'); }
// What the film visits (Saturn, the galaxies, the dinosaurs) sets out from the Earth of the common scene. Opened over another world, the film would leave all of it out: so the page goes to the Earth
// first, under the words, and back to that world when the film is shut.
let from = null;
async function home(v) {
  const x = window.GENESIS_EXPLORE, was = x.at; if (was === 'earth') return; await Promise.race([x.go('earth'), wait(15000)]); if (x.at !== 'earth') return; from = was;
  const d = new Date(), noon = (12 - d.getUTCHours() - d.getUTCMinutes() / 60) * 15; v.go({ body: 'earth', lat: 18, lon: (noon % 360 + 540) % 360 - 180, distance: 2.74e7, tilt: 0, heading: 0, fly: false });
}
async function open(at = 0, curtain = null) {
  const me = ++opening; if (!el.hidden && view) { if (curtain) curtain.drop(); seek(at); return true; } back = document.activeElement; const e = window.GenesisEpochs; if (e && e.t != null) e.set(null);
  el.hidden = false; el.classList.add('dark'); box.classList.add('cosmos'); dispatchEvent(new Event('genesis:universe')); sound.open(curtain && curtain.sound); voice.open(CHAPTERS.map(c => c.s));
  try { view = await scene(); if (me !== opening) return false; from = null; await home(view); if (me !== opening) return false; await view.cosmos(true); if (me !== opening) { if (el.hidden) (part(), (centre(false), view.cosmos(false))); return false; } } catch (x) { if (me === opening) leave(); throw x; }
  view.roam(); s = 0; tick.x = -1; seek(at); view.moment(C.moment(s), 0);
  if (at < 1) { await voice.ready(); if (me !== opening) return false; }      // the teller begins with the picture
  if (curtain && curtain.said) { const over = rehearse(); while (!curtain.read) { await wait(60); if (me !== opening) return false; } over(); curtain.hush(); if (at < 1) await voice.ready(); if (me !== opening) return false; await wait(calm ? 0 : 900); if (me !== opening) return false; }
  then = performance.now(); cancelAnimationFrame(raf); raf = requestAnimationFrame(tick); play(at < C.END - 1 && (!calm || !!curtain), true); words(true); el.classList.remove('dark'); if (curtain) curtain.lift(calm ? 0 : 500); $('.run').focus({ preventScroll: true }); return true;
}
/// The Earth of today is given back.
function today() { const e = window.GenesisEpochs; if (!aged) return; aged = false; if ((!visit || visit.kind) && e && e.t != null) e.set(null); }
function leave() { opening++; visit = null; today(); crossed(); voice.close(); sound.close(); cancelAnimationFrame(raf); raf = 0; playing = false; el.hidden = true; el.classList.remove('dark'); box.classList.remove('cosmos'); if (back && back.isConnected) back.focus({ preventScroll: true }); back = null; dispatchEvent(new Event('genesis:universe')); }
/// No picture of the film after part(): beside a visit it would begin the next one, and the Earth would keep the age of the glade.
async function close() { if (el.hidden) return; const me = opening; await veil(true); if (me !== opening) return; cancelAnimationFrame(raf); if (view) (today(), part(), (centre(false), view.cosmos(false))); await wait(120); if (me !== opening) return; const back_ = from; from = null; leave(); if (back_) window.GENESIS_EXPLORE.go(back_); }
// To the Earth of the common scene: the last picture of the film stays over it until the scene stands, and fades.
async function onward() {
  if (el.hidden || el.classList.contains('dark')) return; const me = opening, x = window.GENESIS_EXPLORE; play(false); cancelAnimationFrame(raf); const still = await photo(); if (me !== opening) return; if (still) box.append(still); else await veil(true);
  (today(), part(), (centre(false), view.cosmos(false))); leave(); try { if (x.at !== 'earth') await Promise.race([x.go('earth'), wait(9000)]); const d = new Date(), noon = (12 - d.getUTCHours() - d.getUTCMinutes() / 60) * 15, off = ((38 - noon) % 360 + 540) % 360 - 180;      // over the place of the film, or as near to it as there is daylight
    view.go({ body: 'earth', lat: 18, lon: noon + clamp(off, -50, 50), distance: 2.74e7, tilt: 0, heading: 0, fly: false }); } catch (e) { console.warn(e); }
  if (still) { await wait(700); still.style.opacity = 0; await wait(1300); still.remove(); }
}
// The canvas as it is, while its picture still stands: only between the drawing of a frame and its end.
const photo = () => new Promise(ok => { const c = document.querySelector('#top .sky canvas'), g = document.createElement('canvas'); let left = 6; if (!c) return ok(null); g.className = 'universe-still'; g.width = c.width; g.height = c.height; const p = g.getContext('2d', { willReadFrequently: true });
  const take = () => { p.drawImage(c, 0, 0); const d = p.getImageData(g.width >> 1, g.height >> 1, 8, 8).data; if (d.some((v, i) => i % 4 < 3 && v > 8)) return ok(g); if (--left) requestAnimationFrame(take); else ok(null); }; requestAnimationFrame(take); });
T.onchange(() => { if (!el.hidden && view) words(true); });
window.GenesisUniverse = { open, close, quit() { if (el.hidden) return; if (view) (today(), part(), (centre(false), view.cosmos(false))); leave(); }, seek(q) { play(false); seek(q); }, onward, get s() { return s; }, get on() { return !el.hidden; }, get playing() { return playing; }, get visit() { return visit; }, chapters: CHAPTERS };
})();
