// Why an animal is the way it is: short reasons from what is known of it. One source for the panel beside the camera (follow.js) and for whoever else tells of animals.
//
//   GenesisWhy.of(file or kind, kinds)   // a row of fauna.json, bygone.json or Made.h, or its file and the rows to look it up in (without them: those of the world on the screen)
//     -> {file, name, latin, facts: [[name, value]], why: [{topic, text, from}]} in the language of the page, null: nobody of that name
//   GenesisWhy.label(from)               // the words for `from`
//
// Only what is so gets a reason. Of a real species it is known from watching it; of an invented one the reason is the rule of the model that made the body
// (src/Bestiary.h, `body` in the table of Made.h), and what the dice of the model chose is called that. A new rule there wants its line here, and none is written here without one there.
(() => {
'use strict';
const T = window.T, K = s => s;      // K: a key of atlas/lang that is translated later
const LABEL = { known: 'известно из наблюдений', found: 'известно по находкам', guess: 'предположение', model: 'выведено моделью', made: 'смоделировано', film: 'из фильма' };
const REAL = {
  zebra: [['Полосы', 'Слепни реже садятся на полосатую шкуру: это показали опыты.'], ['Еда', 'Зебра срывает жёсткие верхушки травы. То, что помягче и ниже, доедают гну и газели.']],
  elephant: [['Уши', 'В больших ушах много сосудов: слон машет ими в жару и остужает кровь.'], ['Хобот', 'Шея у слона короткая, а голова тяжёлая. До земли и до веток он достаёт хоботом, им же дышит и набирает воду.']],
  giraffe: [['Шея', 'Длинная шея достаёт листву, до которой другим не дотянуться, и помогает самцам драться. Что было важнее, учёные ещё спорят.'], ['Сердце', 'Кровь надо поднять к голове на два метра, поэтому давление у жирафа вдвое выше нашего.']],
  wildebeest: [['Стадо', 'Стада идут вслед за дождями, туда, где выросла свежая трава.'], ['Телята', 'Почти все телята рождаются за две-три недели: стольких сразу хищникам не съесть.']],
  gazelle: [['Прыжки', 'Высокие прыжки на прямых ногах показывают хищнику, что газель сильна и гнаться за ней незачем.'], ['Ноги', 'Тело лёгкое, ноги длинные и тонкие, поэтому газель бегает быстрее большинства хищников.']],
  lion: [['Стая', 'Вместе львам легче взять крупную добычу и защитить детёнышей.'], ['Грива', 'Тёмная густая грива бывает у сильных и сытых самцов, хотя в ней жарче.']],
  ostrich: [['Бег', 'Страус слишком тяжёл, чтобы летать, зато бегает до 70 км/ч.'], ['Ноги', 'На ноге всего два пальца, а длинные упругие сухожилия возвращают часть силы каждого шага.']],
  bison: [['Горб', 'Горб состоит из мышц, которые держат тяжёлую голову. Ею бизон разгребает снег, чтобы достать траву.'], ['Шерсть', 'Зимняя шерсть так хорошо держит тепло, что снег на спине не тает.']],
  horse: [['Зима', 'Зимой эта лошадь меньше двигается, а её тело тратит меньше энергии: так хватает скудного корма.'], ['Копыта', 'На каждой ноге остался один палец с копытом: такая лёгкая нога удобна для бега по твёрдой степи.']],
  reindeer: [['Глаза', 'Зимой отражающий слой в глазах из золотого становится синим, и олень лучше видит в полярной темноте.'], ['Копыта', 'Широкие копыта держат его на снегу и болоте. Ими же он откапывает лишайник.']],
  deer: [['Рога', 'Самцы отращивают рога заново каждый год: ими они меряются силой осенью.'], ['Голос', 'По рёву самцы судят о силе соперника и поэтому дерутся реже.']],
  dromedary: [['Горб', 'В горбе не вода, а жир, запас еды. Он собран в одном месте, и остальному телу легче остывать.'], ['Вода', 'Днём верблюд понемногу нагревается, а остывает ночью. Он почти не потеет и бережёт воду.']],
  guanaco: [['Кровь', 'Его кровь крепко захватывает кислород, поэтому гуанако живёт и высоко в горах.'], ['Шерсть', 'Густая шерсть спасает от холода и ветра, а там, где её мало, тело отдаёт лишнее тепло.']],
  jaguar: [['Укус', 'Челюсти у ягуара короткие и очень сильные: он прокусывает даже панцирь черепахи.'], ['Пятна', 'Пятна прячут его среди теней и бликов под листвой.']],
  tapir: [['Хобот', 'Короткий хобот вырос из носа и верхней губы: им тапир подтягивает к себе листья.'], ['Детёныш', 'Телёнок рождается полосатым: полосы прячут его среди пятен света в лесу.']],
  capybara: [['Голова', 'Глаза, уши и ноздри сидят высоко на голове: капибара прячется в воде и при этом всё видит.'], ['Зубы', 'Зубы растут всю жизнь, потому что жёсткая трава их всё время стирает.']],
  kite: [['Хвост', 'Хвост с вырезом служит рулём: коршун поворачивает, почти не двигая крыльями.'], ['Крылья', 'Широкие крылья ловят поток тёплого воздуха, и он кружит без взмахов.']],
  macaw: [['Клюв', 'Крепкий клюв раскалывает орехи, которые не по силам другим птицам.'], ['Пара', 'Ара держатся парами много лет, поэтому и в стае видно, кто с кем летит.']],
  vulture: [['Голова', 'Голую голову легче держать в чистоте, когда ешь падаль.'], ['Нюх', 'Он находит падаль по запаху. Среди птиц это редкость.']],
};
const num = (x, d = 1) => T.num(x, d), mass = kg => kg >= 1000 ? T('{x} т', { x: num(kg / 1000) }) : T('{x} кг', { x: num(kg, kg < 10 ? 1 : 0) }), metres = m => m < 1 ? T('{x} см', { x: num(Math.round(m * 100), 0) }) : T('{x} м', { x: num(m) });
const round = x => { const k = Math.pow(10, Math.floor(Math.log10(Math.max(x, 1e-3))) - 1); return Math.round(x / k) * k; };      // two figures: no model of an ear knows more
const percent = x => num(Math.round(Math.abs(x) * 100), 0);

// The rules of Bestiary.h, each only where it has changed this body by so much that one can see it.
function rules(k) {
  const b = k.body, G = b.g || 1, out = [], put = (key, topic, text, from = 'model') => out.push({ key, topic: T(topic), text, from }), walks = b.plan === 'walker' && !b.kin, legged = walks || b.plan === 'radial', legs = Math.pow(G, -.42) - 1, thick = Math.pow(G, .25) - 1;
  if (b.plan === 'flyer') put('wings', K('Крылья'), T('Весит {m}. При здешней тяжести {g} g и плотности атмосферы {a} кг/м³ такому телу нужен размах {s}.', { m: mass(k.massKg), g: num(G, 2), a: num(b.air || 0, 2), s: metres(b.span) }));
  if (b.plan === 'floater') put('wings', K('Полёт'), T('Кубометр здешней атмосферы весит {a} кг. Мешок с лёгким газом такого размера поднимает {m}.', { a: num(b.air || 0, 1), m: mass(k.massKg) }));
  if (legged && Math.abs(legs) > .06) put('weight', K('Ноги'), T(legs < 0 ? 'Тяжесть здесь {g} g, поэтому ноги на {a} % короче и на {b} % толще, чем были бы при земной.' : 'Тяжесть здесь {g} g, поэтому ноги на {a} % длиннее и на {b} % тоньше, чем были бы при земной.', { g: num(G, 2), a: percent(legs), b: percent(thick) }));
  if (legged && G > 1.7) put('low', K('Тело'), T('При такой большой тяжести тело шире и ниже: так его легче держать.'));
  if (walks && G > 1.8 && b.legs > 2) put('legs', K('Опора'), T('При тяжести больше 1,8 g модель даёт зверям не меньше трёх пар ног. У этого их {n}.', { n: num(b.legs, 0) }));
  if (b.cold && walks) put('cold', K('Холод'), T('Он живёт в холодных землях: тело плотнее, а шея и хвост короче, и тепло уходит медленнее.'));
  if (b.hot && b.ears && walks) put('hot', K('Уши'), T('Он живёт в жарких землях, поэтому уши больше: через них уходит лишнее тепло.'));
  // What it notices the world with (src/Senses.h).
  if (b.echo) put('echo', K('Эхо'), T('Он кричит и слушает эхо. Так он находит мелкую добычу за {d} даже в полной темноте.', { d: metres(b.echo) }));
  if (b.trunk && walks) put('trunk', K('Хобот'), T('Голова тяжёлая, и держать её на длинной шее слишком дорого. До земли он достаёт хоботом.'));
  if (b.sees >= 1 && b.sharp >= .1) put('eyes', K('Глаза'), T('Днём он различает врага или корм за {d}, в темноте за {n}. Глаз крупнее стоил бы больше сил, чем приносил бы пользы.', { d: metres(round(b.sees)), n: metres(round(b.sharp)) }));
  if (b.hears >= 1 && !(b.hot && b.ears && walks)) put('ears', K('Уши'), T('Такие уши собирают слабый звук: чужие шаги он слышит за {d}.', { d: metres(round(b.hears)) }));
  if (b.sees && walks && b.eyes > 2) put('more', K('Глаза'), T('Лишние глаза следят за небом и за спиной, и пока они окупаются. Сколько их было у предков, решил жребий.'));
  const HOW = [K('Воздух заставляет дрожать складки в горле. Чем тяжелее тело, тем они длиннее и тем ниже голос.'), K('Горло раздваивается у груди, и складки есть в обеих ветвях: он может петь двумя голосами сразу.'), K('Он водит зубчиками по краю панциря, и тонкая пластина звенит. Чем она больше, тем ниже звук.'), K('Складок в горле у него нет. Он шипит: воздух выходит через узкую щель.'), K('Мышцы бьют по мешку с газом, и он гудит, как барабан.')], how = HOW[b.how - 1] ? ' ' + T(HOW[b.how - 1]) : '';      // src/Call.h, in the order of How
  if (b.called >= 1) put('voice', K('Голос'), T(b.call < 20 ? 'Голос около {h} Гц, ниже того, что слышит человек. Он уходит за {d}.' : 'Голос около {h} Гц. Его слышно за {d}: этого хватает, чтобы дозваться своих.', { h: num(round(b.call), 0), d: metres(round(b.called)) }) + how);
  if (b.star > 6200) put('star', K('Свет'), T('Звезда горячее Солнца, {t} К, и свет её жёстче. Поэтому шкура светлая.', { t: num(b.star, 0) }));
  if (b.star < 3900) put('star', K('Свет'), T('Звезда красная, {t} К, и света от неё мало. Поэтому шкура тёмная.', { t: num(b.star, 0) }));
  if (b.cover === 'chitin' && b.small && b.o2) put('breath', K('Дыхание'), T('Костей у него нет, тело держит панцирь. Величину таких зверей в модели задаёт кислород, здесь его {o} бар.', { o: num(b.o2, 2) }));
  if (k.massKg && b.plan !== 'floater') put('food', K('Вес'), T(b.kin ? 'Весит {m}. Модель посчитала вес по тому, сколько здесь растёт корма, и по тяжести.' : 'Весит {m}. Модель посчитала вес по тому, сколько корма растёт в его краях.', { m: mass(k.massKg) }));
  put('colour', K('Цвет'), T('Цвет взят от почвы, песка и листвы его краёв, поэтому зверь на них похож.'));
  const free = [b.marks && T('узор'), b.horns && T('рога и гребни'), walks && b.eyes > 2 && !b.sees && T('число глаз'), walks && G <= 1.8 && b.legs !== 2 && T('число ног')].filter(Boolean); if (free.length) put('luck', K('Случай'), T('Не из чисел планеты, а по жребию: {list}.', { list: free.join(', ') }), 'made');
  return out;
}
// A line of Made.h that says in general what one of the rules says with numbers gives way to it.
const SAID = [[/^Тяжесть (велика|мала), поэтому (тело|ноги)/, 'weight'], [/^Светлая спина/, 'star'], [/^(Размах крыльев|Летает стаей)/, 'wings'], [/^Атмосфера здесь такая/, 'wings']];
const life = file => { for (const w of Object.values(window.GENESIS_LIFE || {})) for (const b of w.beasts || []) if (b[0] === file && b[3]) return b[3]; return null; };
// The model tells it with the numbers in place: they are taken out, so that one line of atlas/lang serves for every planet, and written the way of the language.
// What has no line as a whole is told sentence by sentence, and there a span of time, a weight and a place are taken out too (src/Lives.h). tests/PeopleWords.cpp takes them out the same way.
const UNIT = Object.fromEntries(`день дня дней,месяц месяца месяцев,год года лет,раз раза раз,кг,г,т,км`.split(',').flatMap(u => { const all = u.split(' '); return all.map(w => [w, [all[0], all[all.length - 1]]]); }));      // one, many
const FIGURE = /(\u2212?\d+(?:,\d+)?)/g, MEASURE = /(\u2212?\d+(?:,\d+)?)(?: (день|дня|дней|месяцев|месяца|месяц|года|год|лет|раза|раз|кг|км|г|т)(?![а-яё]))?|(?:в толще воды|на дне|в земле|в воздухе|на суше)(?![а-яё])/g;
const taken = (s, what) => { const v = {}; let n = 0; const key = s.replace(what, (all, figure, unit) => { const name = String.fromCharCode(97 + n++), x = figure && +figure.replace('\u2212', '-').replace(',', '.'), u = UNIT[unit]; v[name] = !figure ? T(all) : !u ? T.num(x, 2) : T('{x} ' + u[x === 1 ? 0 : 1], { x: T.num(x, 2) }); return '{' + name + '}'; }); return [key, v]; };
const spoken = s => { const [key, v] = taken(s, FIGURE); if (T.code === 'ru' || T(key) !== key) return T(key, v); return s.split('. ').map(q => T(...taken(q, MEASURE))).join(/^(ja|zh)/.test(T.code) ? '。' : '. '); };
const thought = ([part, text]) => ({ topic: spoken(part), text: spoken(text).replace(/^./, c => c.toUpperCase()).replace(/([^.!?。])$/, '$1' + (/^(ja|zh)/.test(T.code) ? '。' : '.')), from: 'model' });
/// What one of a people wears and why (src/Attire.h): the reasons the model gave its clothes.
const clothes = k => (k && k.mind || []).filter(q => q[2]).map(thought);
function reasons(k) {
  const own = life(k.file), one = (topic, text, from) => ({ topic: T(topic), text: T(text), from });
  if (k.known) return [one('Что нашли', k.known, 'found'), ...k.guess ? [one('Чего не знаем', k.guess, 'guess')] : []].map(q => ({ ...q, text: q.text.replace(/^./, c => c.toUpperCase()).replace(/([^.!?。])$/, '$1' + (/[\u3040-\u30ff\u4e00-\u9fff]$/.test(q.text) ? '。' : '.')) }));
  if (REAL[k.file.split('.')[0]] && k.latin) return REAL[k.file.split('.')[0]].map(([a, b]) => one(a, b, 'known'));
  if (own) return [one('Главное', own, 'made'), ...k.body ? rules(k).slice(0, 4) : []];
  if (k.mind) return [...k.line ? [one('Главное', k.line, 'model')] : [], ...k.mind.map(thought)];      // of a people: what the model says of every part of its body (src/Upright.h, src/Minds.h)
  if (k.film) return [...k.line ? [one('Главное', k.line, 'film')] : [], one('Откуда он', 'Вид придуман для фильма. Тело, кожу и походку сделали мы.', 'film')];
  if (k.body) {
    const all = rules(k), said = k.line && (SAID.find(([re]) => re.test(k.line)) || [])[1], first = said && all.find(r => r.key === said), rest = all.filter(r => r !== first && !(r.key === 'cold' && /^(Живёт в холоде)/.test(k.line || '')));
    const luck = rest.find(r => r.key === 'luck'), some = rest.filter(r => r !== luck).slice(0, 4); return [first || (k.line && one('Главное', k.line, 'model')), ...some, luck].filter(Boolean).map(({ topic, text, from }) => ({ topic, text, from }));
  }
  return [one('Главное', k.line || 'Таких животных никто не видел. Их тело рассчитала модель по тяжести, климату и корму этой планеты.', k.folk ? 'made' : 'model')];
}
// Of those of the water the scene gives one line with the kind (SeaMade.h, World::swimmers): why it is so, or whose it is. Of a fish of the Earth nothing is written here yet, so nothing is said.
const swims = k => k.line ? [{ topic: T('Главное'), text: T(k.line).replace(/([^.!?。])$/, '$1' + (/^(ja|zh)/.test(T.code) ? '。' : '.')), from: k.film ? 'film' : k.file === 'floater' ? 'made' : 'model' }] : [];
window.GenesisWhy = {
  of(file, kinds) {
    const all = Array.isArray(kinds) ? kinds : kinds && kinds.kinds || (window.GENESIS_HERDS && window.GENESIS_HERDS.herds || { kinds: [] }).kinds, k = file && typeof file === 'object' ? file : all.find(q => (q.id || q.file) === file || q.file === file); if (!k) return null; if (k.sea) return { file: k.file, name: T(k.name), latin: k.latin || null, facts: k.long ? [[T('Размер'), metres(k.long)]] : [], why: swims(k) };
    const long = k.length > k.tall * 1.15, facts = [[T(long ? 'Длина' : 'Рост'), metres(long ? k.length : k.tall)], ...k.massKg ? [[T('Вес'), mass(k.massKg)]] : []];
    return { file: k.id || k.file, name: T(k.name), latin: k.latin || null, facts, why: reasons(k) };
  },
  body: k => (k.mind || []).filter(q => !q[2]).map(thought), clothes, thought,
  label: from => T(LABEL[from] || ''), LABEL, REAL,
};
})();
