// GENESIS planet panel for AIVERSE Studio (trusted UI module of the `genesis` Studio plugin).
//
// Window "planet": sliders for the planet's numbers. Every change runs genesis_world
// (about 10 ms, cached by request in the native module) and redraws the five animal
// body plans and four plant layers at once, with what changed since the last run.
// A selected animal gets a draft 3D mesh from genesis_form_mesh: the C++ mesher runs
// on a background worker (2-9 s) and its results are cached by plan vector, so only
// niches whose plan changed are meshed again. "Populate map" calls genesis_populate
// and writes genesis/<name>.population.json into the project. "Wildlife" lists the generated
// animals (genesis_wildlife, about two seconds in the background, so only while it is open),
// draws a draft of the picked one and saves its .glb into genesis/animals.
//
// Uses only Studio's React and UI library (no bundled React) and studio.invoke.

const OPS = { world: 'genesis_world', mesh: 'genesis_form_mesh', populate: 'genesis_populate', catalog: 'genesis_catalog', share: 'genesis_share', describe: 'genesis_describe',
  exoplanet: 'genesis_exoplanet', atlas: 'genesis_atlas', wildlife: 'genesis_wildlife', wildflora: 'genesis_wildflora' };

// Planet sliders: key, min, max, step, unit, group. Values not in the world reply
// (CO2, day, tilt) are sent only once the designer moves them.
// Units in the window's language (numbers keep their dot); set with the language of the window.
let LANG = 'en';
const UNITS_RU = [[/ Gyr$/, ' млрд лет'], [/ AU$/, ' а. е.'], [/ bar$/, ' бар'], [/ kPa$/, ' кПа'], [/ mm$/, ' мм'], [/ cm$/, ' см'], [/ m$/, ' м'],
  [/ h$/, ' ч'], [/ kg$/, ' кг'], [/ mg$/, ' мг'], [/ gram$/, ' г'], [/ nm$/, ' нм']];
function unit(text) {
  let s = String(text);
  if (LANG === 'ru') for (const [a, b] of UNITS_RU) s = s.replace(a, b);
  return s.replace(/ gram$/, ' g');
}
const KEYS = [
  ['gravityMilliG', 250, 3000, 10, 'g', 'planet', v => (v / 1000).toFixed(2) + ' g'],
  ['temperatureC', -10, 40, 1, '°C', 'planet', v => v + ' °C'],
  ['pressurePa', 65000, 150000, 500, 'kPa', 'planet', v => (v / 1000).toFixed(1) + ' kPa'],
  ['oxygenPermille', 120, 300, 1, '%', 'planet', v => (v / 10).toFixed(1) + ' %'],
  ['carbonDioxidePpm', 1, 10000, 10, 'ppm', 'planet', v => v + ' ppm', 420],
  ['lightPermille', 400, 1600, 10, '%', 'star', v => (v / 10).toFixed(0) + ' %'],
  ['redPermille', 0, 1000, 10, '%', 'star', v => (v / 10).toFixed(0) + ' %'],
  ['radiationPermille', 0, 5000, 50, '×', 'star', v => (v / 1000).toFixed(2) + '×'],
  ['magneticPermille', 0, 5000, 50, '×', 'star', v => (v / 1000).toFixed(2) + '×'],
  ['dayHours', 4, 240, 1, 'h', 'star', v => v + ' h', 24],
  ['tiltTenths', 0, 900, 5, '°', 'star', v => (v / 10).toFixed(1) + '°', 234],
  ['oceanPermille', 0, 1000, 10, '%', 'water', v => (v / 10).toFixed(0) + ' %'],
  ['rainMm', 0, 6000, 25, 'mm', 'water', v => v + ' mm'],
];
for (const k of KEYS) { const f = k[6]; k[6] = v => unit(f(v)); }
const NICHES = ['grazer', 'predator', 'flyer', 'crawler', 'swimmer'];
const CHANGES = ['legs+', 'legs-', 'wings', 'thermo', 'skeleton', 'cover'];
const COVERS = ['fur', 'feathers', 'scales', 'skin', 'chitin', 'shell', 'plates'];
const EPOCHS = 1024, FRAMES = 64;
const PRESETS = ['earth', 'superEarth', 'ocean', 'redStar', 'locked', 'alteredAir'];
const STYLES = ['natural', 'cute', 'majestic', 'alien'];

const TEXT = {
  en: {
    title: 'Planet', subtitle: 'GENESIS: set the planet, watch its life change',
    preset: 'Preset', seed: 'Seed', style: 'Style', generations: 'Generations', newWorld: 'New world', reset: 'Reset',
    planet: 'Planet', star: 'Star and orbit', water: 'Water', locked: 'Tidally locked',
    gravityMilliG: 'Gravity', temperatureC: 'Temperature', pressurePa: 'Pressure', oxygenPermille: 'Oxygen',
    carbonDioxidePpm: 'CO₂', lightPermille: 'Starlight', redPermille: 'Red light', radiationPermille: 'Radiation',
    magneticPermille: 'Magnetic shield', dayHours: 'Day length', tiltTenths: 'Axial tilt', oceanPermille: 'Ocean',
    rainMm: 'Rain per year',
    living: 'living', 'plants-only': 'plants only', barren: 'barren',
    fauna: 'Animals', flora: 'Plants', changes: 'What changed', noChanges: 'Nothing changed in the plans.',
    community: 'Community', producers: 'producers', grazers: 'grazers', predators: 'predators', recyclers: 'recyclers',
    cached: 'from cache', ms: 'ms', notViable: 'does not live here', mesh: '3D draft', meshPending: 'Meshing…',
    meshQueued: 'queued', meshFailed: 'Mesh failed', pickAnimal: 'Pick an animal to see its 3D draft.',
    populate: 'Populate map', area: 'Area side', agents: 'animals', plants: 'plants', saved: 'Saved',
    populating: 'Populating…', extinct: 'Animals died out in the simulation; these are the plans this planet would favour.', warnings: 'Warnings', legs: 'legs', wings: 'wings', fins: 'fins', length: 'length',
    mass: 'mass', height: 'height', crown: 'crown', cover: 'cover', error: 'Error',
    niche: { grazer: 'Grazer', predator: 'Predator', flyer: 'Flyer', crawler: 'Crawler', swimmer: 'Swimmer' },
    layer: { canopy: 'Trees', shrub: 'Shrubs', ground: 'Ground cover', aquatic: 'Water plants' },
    history: 'Evolution history', epoch: 'Epoch', now: 'Now', play: 'Play', pause: 'Pause', rewound: 'Body plans as of epoch',
    empty: 'empty', interventions: 'Interventions', noInterventions: 'None yet: pick an animal and act on its line.',
    pin: 'Pin species', mutate: 'Mutate', move: 'Move to', add: 'Add', remove: 'Remove', at: 'at epoch', pinned: 'pinned',
    change: { 'legs+': 'one more leg pair', 'legs-': 'one leg pair less', wings: 'wings on/off', thermo: 'warm/cold blood',
      skeleton: 'other skeleton', cover: 'new cover' },
    cover: { fur: 'fur', feathers: 'feathers', scales: 'scales', skin: 'skin', chitin: 'chitin', shell: 'shell', plates: 'plates' },
    describe: 'Describe the world', describePlaceholder: 'A cold swampy planet with a dim red sun; predators that are not scary, up to 1.5 m…',
    draft: 'Draft', askAgent: 'Ask the agent', agentWorking: 'The Studio agent is building the world…', agentDone: 'The agent saved',
    agentNoSave: 'The agent finished without saving a world', understood: 'Understood',
    catalog: 'Planet catalog', savedWorlds: 'Saved in this project', noSaved: 'No saved worlds yet.', noProject: 'Open a project to save worlds.',
    open: 'Open', delete: 'Delete', save: 'Save world', name: 'Name', note: 'Note', code: 'World code', copy: 'Copy',
    copied: 'Copied', openCode: 'Open code', pasteCode: 'Paste a G1-… code',
    wild: 'Generated animals', wildShow: 'Show', wildHide: 'Hide', wildAbout: 'Up to thirty kinds from the numbers of the planet, with a painted, animated body each.',
    wildPending: 'Working out who lives here…', wildFailed: 'No animals', wildSave: 'Save .glb', wildSaving: 'Saving…', wildPick: 'Pick an animal to see it and to save it.', herdOf: 'in groups of',
    way: { giant: 'Giant grazer', herd: 'Herd grazer', small: 'Small grazer', hunter: 'Hunter', stalker: 'Stalker', soarer: 'Soaring flyer', flock: 'Flyer of flocks', drifter: 'Gas-filled drifter',
      people: 'Forest dweller', fish: 'Fish', eel: 'Eel', whale: 'Sea giant', ray: 'Ray', jelly: 'Jelly', squid: 'Squid-like swimmer', paddler: 'Long-necked swimmer' },
    likeWord: 'like a', like: {},
    greens: 'Generated plants', greensAbout: 'Trees, shrubs, herbs and plants of the shore from the numbers of the planet.', greensPending: 'Working out what grows here…', greensFailed: 'No plants',
    greensPick: 'Pick a plant to see it and to save it.', plantOf: { canopy: 'Tree', shrub: 'Shrub', ground: 'Herb', shore: 'Plant of the shore' },
    result: { applied: 'applied', lethal: 'not viable', 'no-species': 'niche empty', later: 'after the rewind point', 'past-end': 'past the end', past: 'too early' },
    fate: { leads: 'took over the niche', alive: 'survives', extinct: 'died out at epoch ' },
  },
  ru: {
    title: 'Планета', subtitle: 'GENESIS: меняй планету и смотри, как меняется жизнь',
    preset: 'Пресет', seed: 'Сид', style: 'Стиль',
    presetNames: { earth: 'Земля', superEarth: 'Суперземля', ocean: 'Мир-океан', redStar: 'У красного карлика', locked: 'Приливный захват', alteredAir: 'Другой воздух' },
    styleNames: { natural: 'природный', cute: 'милый', majestic: 'величественный', alien: 'чужой' }, generations: 'Поколений', newWorld: 'Новый мир', reset: 'Сброс',
    planet: 'Планета', star: 'Звезда и орбита', water: 'Вода', locked: 'Приливный захват',
    gravityMilliG: 'Тяжесть', temperatureC: 'Температура', pressurePa: 'Давление', oxygenPermille: 'Кислород',
    carbonDioxidePpm: 'CO₂', lightPermille: 'Свет звезды', redPermille: 'Доля красного', radiationPermille: 'Радиация',
    magneticPermille: 'Магнитный щит', dayHours: 'Длина суток', tiltTenths: 'Наклон оси', oceanPermille: 'Океан',
    rainMm: 'Осадки за год',
    living: 'живая', 'plants-only': 'только растения', barren: 'безжизненная',
    fauna: 'Животные', flora: 'Растения', changes: 'Что изменилось', noChanges: 'Планы не изменились.',
    community: 'Сообщество', producers: 'продуценты', grazers: 'травоядные', predators: 'хищники', recyclers: 'редуценты',
    cached: 'из кэша', ms: 'мс', notViable: 'здесь не живёт', mesh: '3D-черновик', meshPending: 'Строю меш…',
    meshQueued: 'в очереди', meshFailed: 'Меш не построился', pickAnimal: 'Выбери животное, чтобы увидеть 3D-черновик.',
    populate: 'Заселить карту', area: 'Сторона карты', agents: 'животных', plants: 'растений', saved: 'Сохранено',
    populating: 'Заселяю…', extinct: 'Животные вымерли в симуляции; показаны планы, которые выбрала бы эта планета.', warnings: 'Предупреждения', legs: 'ног', legForms: ['нога', 'ноги', 'ног'], wings: 'крыльев', wingForms: ['крыло', 'крыла', 'крыльев'], fins: 'плавников', finForms: ['плавник', 'плавника', 'плавников'], length: 'длина',
    mass: 'масса', height: 'высота', crown: 'крона', cover: 'покрытие', error: 'Ошибка',
    niche: { grazer: 'Травоядное', predator: 'Хищник', flyer: 'Летун', crawler: 'Ползун', swimmer: 'Пловец' },
    layer: { canopy: 'Деревья', shrub: 'Кустарник', ground: 'Почвенный ярус', aquatic: 'Водоросли' },
    history: 'История эволюции', epoch: 'Эпоха', now: 'Сейчас', play: 'Пуск', pause: 'Пауза', rewound: 'Планы тела на эпоху',
    empty: 'пусто', interventions: 'Вмешательства', noInterventions: 'Пока нет: выбери животное и вмешайся в его линию.',
    pin: 'Зафиксировать вид', mutate: 'Мутация', move: 'Переселить в', add: 'Добавить', remove: 'Убрать', at: 'на эпохе', pinned: 'зафиксирован',
    change: { 'legs+': 'ещё пара ног', 'legs-': 'на пару ног меньше', wings: 'крылья вкл./выкл.', thermo: 'тепло-/холоднокровность',
      skeleton: 'другой скелет', cover: 'новый покров' },
    cover: { fur: 'мех', feathers: 'перья', scales: 'чешуя', skin: 'кожа', chitin: 'хитин', shell: 'панцирь', plates: 'пластины' },
    describe: 'Опиши мир', describePlaceholder: 'Холодная болотистая планета у тусклого красного солнца; хищники не страшные, до 1,5 м…',
    draft: 'Черновик', askAgent: 'Спросить агента', agentWorking: 'Агент Studio собирает мир…', agentDone: 'Агент сохранил',
    agentNoSave: 'Агент закончил, но мир не сохранил', understood: 'Понято',
    catalog: 'Каталог планет', savedWorlds: 'Сохранено в проекте', noSaved: 'Сохранённых миров пока нет.', noProject: 'Открой проект, чтобы сохранять миры.',
    open: 'Открыть', delete: 'Удалить', save: 'Сохранить мир', name: 'Имя', note: 'Заметка', code: 'Код мира', copy: 'Копировать',
    copied: 'Скопировано', openCode: 'Открыть код', pasteCode: 'Вставь код G1-…',
    wild: 'Животные из генератора', wildShow: 'Показать', wildHide: 'Скрыть', wildAbout: 'До тридцати видов по числам планеты, у каждого раскрашенное тело с движениями.',
    wildPending: 'Считаю, кто здесь живёт…', wildFailed: 'Животных нет', wildSave: 'Сохранить .glb', wildSaving: 'Сохраняю…', wildPick: 'Выбери животное, чтобы увидеть и сохранить его.', herdOf: 'группами по',
    way: { giant: 'Травоядный гигант', herd: 'Стадное травоядное', small: 'Мелкое травоядное', hunter: 'Охотник', stalker: 'Охотник из засады', soarer: 'Парящий летун', flock: 'Стайный летун', drifter: 'Летающий пузырь',
      people: 'Лесной житель', fish: 'Рыба', eel: 'Угорь', whale: 'Морской гигант', ray: 'Скат', jelly: 'Медуза', squid: 'Пловец вроде кальмара', paddler: 'Длинношеий пловец' },
    likeWord: 'похож на', like: { tyrannosaur: 'тираннозавра', sauropod: 'зауропода', 'horned dinosaur': 'рогатого динозавра', ankylosaur: 'анкилозавра', pterosaur: 'птерозавра' },
    greens: 'Растения из генератора', greensAbout: 'Деревья, кустарники, травы и растения берега по числам планеты.', greensPending: 'Считаю, что здесь растёт…', greensFailed: 'Растений нет',
    greensPick: 'Выбери растение, чтобы увидеть и сохранить его.', plantOf: { canopy: 'Дерево', shrub: 'Куст', ground: 'Трава', shore: 'Растение берега' },
    result: { applied: 'применено', lethal: 'нежизнеспособно', 'no-species': 'ниша пуста', later: 'после точки перемотки', 'past-end': 'после конца', past: 'слишком рано' },
    fate: { leads: 'занял нишу', alive: 'выжил', extinct: 'вымер в эпоху ' },
  },
};

// Plan colours are linear RGB (src/PlantPlan.h, Pigment.h): encode to sRGB for the screen.
// Russian plural (1 нога, 2 ноги, 5 ног); other languages keep the word as given.
const count = (n, word, forms) => {
  if (!forms) return n + ' ' + word;
  const m = n % 10, c = n % 100;
  return n + ' ' + (m === 1 && c !== 11 ? forms[0] : m >= 2 && m <= 4 && (c < 12 || c > 14) ? forms[1] : forms[2]);
};
// The model answers in English; in Russian its sentences, plans and names go through the same
// patterns as the atlas page (examples/atlas/words.js, packaged in front of this file as GENESIS_WORDS).
const SAME = x => (x === undefined || x === null ? '' : String(x));
const WORDS_EN = { why: SAME, ru: SAME, plan: SAME, planet: SAME, biome: SAME, liquid: SAME, where: SAME, topic: SAME, trait: SAME,
  value: r => SAME(r.value), drawn: SAME, colour: SAME, title: sp => (sp.group || '') + ' · ' + (sp.description || sp.id),
  node: n => n.label || n.id, variant: (sp, v) => v.description || v.topology };
function words(lang) {
  const R = lang === 'ru' && typeof globalThis !== 'undefined' ? globalThis.GENESIS_WORDS : null;
  if (!R) return WORDS_EN;
  const low = x => SAME(x).toLowerCase();
  return {
    why: R.why, ru: R.ru, plan: R.plan, planet: x => R.NAME(SAME(x)), biome: x => R.BIOME[x] || SAME(x), liquid: x => R.LIQ[x] || SAME(x),
    where: x => low(R.WHERE[x] || x), topic: x => R.TOPIC[x] || SAME(x), trait: x => R.TRAIT[x] || SAME(x), value: r => R.traitValue(r),
    drawn: x => R.DRAWN[x] || SAME(x), colour: x => R.colw(SAME(x)), title: sp => R.title(sp) + ' · ' + R.describe(sp),
    node: (n, sp, observed) => R.treeLabel(n, sp, observed), variant: (sp, v) => R.bodyWords(sp, v.topology),
  };
}
let W = WORDS_EN;
const rgb = c => 'rgb(' + c.map(x => Math.round(Math.pow(Math.max(0, Math.min(1, x)), 1 / 2.2) * 255)).join(',') + ')';
const metresEn = mm => (mm >= 1000 ? (mm / 1000).toFixed(mm >= 10000 ? 0 : 1) + ' m' : mm >= 10 ? Math.round(mm / 10) + ' cm' : mm + ' mm');
const metres = mm => unit(metresEn(mm));
const mass = mg => unit(mg >= 1e6 ? (mg / 1e6).toFixed(mg >= 1e7 ? 0 : 1) + ' kg' : mg >= 1000 ? Math.round(mg / 1000) + ' gram' : mg + ' mg');

// Studio checks every plugin operation against the open project (expectedProject); the window
// gets the project's path in its render props.
let projectPath = '';
async function op(studio, name, params) {
  const reply = await studio.invoke('studio.op', projectPath ? { op: name, params, expectedProject: projectPath } : { op: name, params });
  const result = reply && typeof reply === 'object' && 'result' in reply ? reply.result : reply;
  return typeof result === 'string' ? JSON.parse(result) : result;
}

// Fields whose change the panel calls out, per animal and plant plan.
const ANIMAL_FIELDS = ['viable', 'description', 'legPairs', 'wingPairs', 'finPairs', 'lengthMm', 'massMg'];
const PLANT_FIELDS = ['viable', 'description', 'heightMm', 'crownMm', 'leafColor'];

export function diffPlans(before, after) {
  if (!before || !after) return [];
  const out = [];
  const pairs = [['bodyPlans', 'niche', ANIMAL_FIELDS], ['plantPlans', 'layer', PLANT_FIELDS]];
  for (const [list, id, fields] of pairs) {
    for (const plan of after[list] || []) {
      const old = (before[list] || []).find(p => p[id] === plan[id]);
      if (!old) continue;
      for (const f of fields) {
        const a = old[f], b = plan[f];
        if (JSON.stringify(a) === JSON.stringify(b)) continue;
        if ((f === 'lengthMm' || f === 'heightMm' || f === 'crownMm' || f === 'massMg') && a && b && Math.abs(b - a) / a < 0.1) continue;
        out.push({ kind: list === 'bodyPlans' ? 'niche' : 'layer', id: plan[id], field: f, from: a, to: b });
      }
    }
  }
  if (before.status !== after.status) out.unshift({ kind: 'world', id: 'status', field: 'status', from: before.status, to: after.status });
  return out;
}

function changedFields(changes, kind, id) {
  return new Set(changes.filter(c => c.kind === kind && c.id === id).map(c => c.field));
}

// ---- schematic drawings (instant, from plan numbers) -------------------------------------------
function AnimalSketch({ h, plan }) {
  const L = Math.max(plan.lengthMm, 1), D = Math.max(plan.depthMm, 1), leg = plan.legMm || 0;
  const head = plan.headMm || L * 0.2, neck = plan.neckMm || 0, tail = plan.tailMm || 0, wing = plan.wingMm || 0;
  const W = 180, H = 110;
  const total = Math.max(L + head + tail * 0.7, (wing ? wing * 0.9 : 0), 1);
  const s = Math.min((W - 20) / total, (H - 24) / Math.max(D + leg + neck * 0.7 + head + (wing ? wing * 0.35 : 0), 1));
  const ground = H - 10, by = ground - (leg + D / 2) * s, bx = W / 2 - (head - tail * 0.7) * s / 2;
  const fill = rgb(plan.color || [0.5, 0.5, 0.5]), accent = rgb(plan.accent || [0.7, 0.7, 0.7]);
  const parts = [];
  const legs = (plan.legPairs || 0);
  for (let i = 0; i < legs; i++) {
    const x = bx - L * s * 0.38 + (legs > 1 ? (i / (legs - 1)) * L * s * 0.76 : L * s * 0.38);
    const spread = plan.sprawl ? 0.35 : 0;
    parts.push(h('line', { key: 'l' + i, x1: x, y1: by, x2: x + spread * leg * s, y2: ground, stroke: fill, strokeWidth: Math.max(2, (plan.legWidthMm || 6) * s), strokeLinecap: 'round' }));
  }
  if (tail) parts.push(h('line', { key: 't', x1: bx - L * s / 2, y1: by, x2: bx - L * s / 2 - tail * s * 0.7, y2: by + (plan.niche === 'swimmer' ? 0 : tail * s * 0.4), stroke: fill, strokeWidth: Math.max(2, D * s * 0.18), strokeLinecap: 'round' }));
  if (plan.niche === 'swimmer') parts.push(h('path', { key: 'f', d: `M${bx - L * s / 2 - tail * s * 0.7},${by} l${-D * s * 0.4},${-D * s * 0.5} l0,${D * s} z`, fill: accent }));
  parts.push(h('ellipse', { key: 'b', cx: bx, cy: by, rx: L * s / 2, ry: D * s / 2, fill }));
  for (let i = 0; i < (plan.wingPairs || 0); i++) {
    const x = bx + (i - ((plan.wingPairs || 1) - 1) / 2) * L * s * 0.35;
    parts.push(h('path', { key: 'w' + i, d: `M${x - L * s * 0.12},${by - D * s * 0.3} L${x - wing * s * 0.35},${by - D * s / 2 - wing * s * 0.35} L${x + L * s * 0.15},${by - D * s * 0.3} z`, fill: accent, opacity: 0.85 }));
  }
  for (let i = 0; i < (plan.finPairs || 0); i++) parts.push(h('path', { key: 'p' + i, d: `M${bx + L * s * (0.15 - i * 0.3)},${by + D * s * 0.3} l${-D * s * 0.5},${D * s * 0.45} l${D * s * 0.3},0 z`, fill: accent }));
  const hx = bx + L * s / 2 + neck * s * 0.5 + head * s * 0.4, hy = by - neck * s * 0.7;
  if (neck) parts.push(h('line', { key: 'n', x1: bx + L * s * 0.4, y1: by - D * s * 0.2, x2: hx, y2: hy, stroke: fill, strokeWidth: Math.max(2, D * s * 0.35), strokeLinecap: 'round' }));
  parts.push(h('ellipse', { key: 'h', cx: hx, cy: hy, rx: head * s * 0.55, ry: head * s * 0.4, fill }));
  if (plan.beak) parts.push(h('path', { key: 'k', d: `M${hx + head * s * 0.5},${hy - head * s * 0.1} l${head * s * 0.5},${head * s * 0.15} l${-head * s * 0.5},${head * s * 0.12} z`, fill: '#c9a24a' }));
  if (plan.hornMm) parts.push(h('line', { key: 'a', x1: hx, y1: hy - head * s * 0.3, x2: hx - plan.hornMm * s * 0.3, y2: hy - head * s * 0.3 - plan.hornMm * s * 0.8, stroke: accent, strokeWidth: 2, strokeLinecap: 'round' }));
  if (plan.antennae) parts.push(h('path', { key: 'q', d: `M${hx},${hy - head * s * 0.3} q${(plan.antennaMm || head) * s * 0.4},${-(plan.antennaMm || head) * s} ${(plan.antennaMm || head) * s},${-(plan.antennaMm || head) * s * 0.6}`, stroke: fill, fill: 'none', strokeWidth: 1.5 }));
  if (plan.eyes) parts.push(h('circle', { key: 'e', cx: hx + head * s * 0.2, cy: hy - head * s * 0.08, r: Math.max(1.5, head * s * 0.09 * (plan.eyePermille || 1000) / 1000), fill: '#111' }));
  // Scale bar: the size the bar stands for, so tiny and huge animals read right.
  const bar = [1, 10, 100, 1000, 10000].map(mm => mm).reverse().find(mm => mm * s <= W * 0.4) || 1;
  parts.push(h('line', { key: 'g', x1: 4, y1: ground + 4, x2: W - 4, y2: ground + 4, stroke: 'var(--aiverse-border, #555)', strokeWidth: 1 }));
  parts.push(h('line', { key: 'sb', x1: 6, y1: H - 2, x2: 6 + bar * s, y2: H - 2, stroke: 'var(--aiverse-muted, #888)', strokeWidth: 2 }));
  parts.push(h('text', { key: 'st', x: 10 + bar * s, y: H - 1, fontSize: 8, fill: 'var(--aiverse-muted, #888)' }, metres(bar)));
  return h('svg', { className: 'genesis-sketch', viewBox: `0 0 ${W} ${H}`, width: W, height: H, role: 'img', 'aria-label': plan.description }, parts);
}

function PlantSketch({ h, plan }) {
  const W = 120, H = 110, ground = H - 12;
  const height = Math.max(plan.heightMm, 1), crown = Math.max(plan.crownMm, 1);
  const s = Math.min((H - 24) / height, (W - 16) / crown);
  const leaf = rgb(plan.leafColor || [0.2, 0.5, 0.2]), stem = rgb(plan.stemColor || [0.4, 0.3, 0.2]);
  const parts = [];
  const cx = W / 2, top = ground - height * s;
  const stems = Math.min(plan.stems || 1, 7);
  const aquatic = plan.layer === 'aquatic';
  if (aquatic) parts.push(h('rect', { key: 'w', x: 0, y: top - 6, width: W, height: ground - top + 6, fill: 'rgba(60,120,200,0.18)' }));
  for (let i = 0; i < stems; i++) {
    const dx = stems > 1 ? (i / (stems - 1) - 0.5) * crown * s * 0.6 : 0;
    parts.push(h('line', { key: 's' + i, x1: cx + dx * 0.3, y1: ground, x2: cx + dx, y2: top + (plan.habit === 'branched' ? height * s * 0.35 : 0), stroke: stem, strokeWidth: Math.max(1.5, (plan.stemMm || 20) * s), strokeLinecap: 'round' }));
  }
  if (plan.habit === 'branched' || plan.habit === 'canopy') parts.push(h('ellipse', { key: 'c', cx, cy: top + height * s * 0.25, rx: crown * s / 2, ry: height * s * 0.28, fill: leaf }));
  else if (plan.habit === 'column') parts.push(h('rect', { key: 'c', x: cx - crown * s / 4, y: top, width: crown * s / 2, height: height * s, rx: crown * s / 4, fill: leaf }));
  else if (plan.habit === 'rosette' || plan.habit === 'cushion') parts.push(h('ellipse', { key: 'c', cx, cy: ground - height * s / 2, rx: crown * s / 2, ry: height * s / 2, fill: leaf }));
  else {
    const blades = Math.min(Math.max(plan.leaves || 5, 3), 9);
    for (let i = 0; i < blades; i++) {
      const a = (i / (blades - 1) - 0.5) * 1.2;
      parts.push(h('path', { key: 'b' + i, d: `M${cx},${ground} q${Math.sin(a) * crown * s * 0.3},${-height * s * 0.5} ${Math.sin(a) * crown * s * 0.5},${-height * s * Math.cos(a)}`, stroke: leaf, fill: 'none', strokeWidth: Math.max(1.5, (plan.leafWidthMm || 5) * s * 3), strokeLinecap: 'round' }));
    }
  }
  if (plan.floats) parts.push(h('circle', { key: 'f', cx: cx + 3, cy: top + 4, r: 3, fill: rgb(plan.accent || [0.6, 0.6, 0.2]) }));
  parts.push(h('line', { key: 'g', x1: 4, y1: ground, x2: W - 4, y2: ground, stroke: 'var(--aiverse-border, #555)', strokeWidth: 1 }));
  parts.push(h('text', { key: 't', x: 4, y: H - 1, fontSize: 8, fill: 'var(--aiverse-muted, #888)' }, metres(plan.heightMm)));
  return h('svg', { className: 'genesis-sketch', viewBox: `0 0 ${W} ${H}`, width: W, height: H, role: 'img', 'aria-label': plan.description }, parts);
}

// ---- draft 3D mesh view (canvas, flat-shaded painter's algorithm) ------------------------------
export function prepareMesh(mesh) {
  const s = mesh.scale || 10000, p = mesh.positions, f = mesh.faces;
  const pos = new Float32Array(p.length);
  for (let i = 0; i < p.length; i++) pos[i] = p[i] / s;
  let lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity];
  for (let i = 0; i < pos.length; i += 3) for (let k = 0; k < 3; k++) { lo[k] = Math.min(lo[k], pos[i + k]); hi[k] = Math.max(hi[k], pos[i + k]); }
  const centre = lo.map((v, k) => (v + hi[k]) / 2);
  const radius = Math.max(...hi.map((v, k) => v - lo[k])) / 2 || 1;
  const colors = mesh.parts.map(part => part.colorPermille.map(c => c / 1000));
  return { pos, faces: Uint32Array.from(f), owners: Uint16Array.from(mesh.faceParts), colors, centre, radius, triangles: f.length / 3 };
}

export function drawMesh(ctx, m, yaw, pitch, width, height) {
  ctx.clearRect(0, 0, width, height);
  const cy = Math.cos(yaw), sy = Math.sin(yaw), cp = Math.cos(pitch), sp = Math.sin(pitch);
  const scale = Math.min(width, height) * 0.45 / m.radius;
  const n = m.triangles, depth = new Float32Array(n), order = new Uint32Array(n), shade = new Float32Array(n);
  const sx = new Float32Array(m.pos.length / 3), syy = new Float32Array(m.pos.length / 3), sz = new Float32Array(m.pos.length / 3);
  for (let i = 0, v = 0; i < m.pos.length; i += 3, v++) {
    // Morphospace frame: +Z forward, +Y up, +X left. Yaw about Y, then pitch about X.
    const x = m.pos[i] - m.centre[0], y = m.pos[i + 1] - m.centre[1], z = m.pos[i + 2] - m.centre[2];
    const x1 = cy * x + sy * z, z1 = -sy * x + cy * z;
    const y2 = cp * y - sp * z1, z2 = sp * y + cp * z1;
    sx[v] = width / 2 + x1 * scale; syy[v] = height / 2 - y2 * scale; sz[v] = z2;
  }
  const light = [0.35, 0.8, 0.5];
  for (let t = 0; t < n; t++) {
    const a = m.faces[3 * t], b = m.faces[3 * t + 1], c = m.faces[3 * t + 2];
    const ux = sx[b] - sx[a], uy = syy[b] - syy[a], vx = sx[c] - sx[a], vy = syy[c] - syy[a];
    depth[t] = sz[a] + sz[b] + sz[c];
    order[t] = t;
    // Screen-space facing (cull back faces) and a lambert term from the 3D normal.
    const area = ux * vy - uy * vx;
    if (area > 0) { shade[t] = -1; continue; }
    const ax = m.pos[3 * a], ay = m.pos[3 * a + 1], az = m.pos[3 * a + 2];
    const e1 = [m.pos[3 * b] - ax, m.pos[3 * b + 1] - ay, m.pos[3 * b + 2] - az];
    const e2 = [m.pos[3 * c] - ax, m.pos[3 * c + 1] - ay, m.pos[3 * c + 2] - az];
    let nx = e1[1] * e2[2] - e1[2] * e2[1], ny = e1[2] * e2[0] - e1[0] * e2[2], nz = e1[0] * e2[1] - e1[1] * e2[0];
    const len = Math.hypot(nx, ny, nz) || 1;
    nx /= len; ny /= len; nz /= len;
    const rx = cy * nx + sy * nz, rz = -sy * nx + cy * nz, ry = cp * ny - sp * rz, rz2 = sp * ny + cp * rz;
    shade[t] = 0.35 + 0.65 * Math.max(0, rx * light[0] + ry * light[1] + rz2 * light[2]);
  }
  order.sort((p, q) => depth[q] - depth[p]);
  for (const t of order) {
    if (shade[t] < 0) continue;
    const a = m.faces[3 * t], b = m.faces[3 * t + 1], c = m.faces[3 * t + 2];
    const col = m.colors[m.owners[t]] || [0.6, 0.6, 0.6];
    const k = shade[t];
    ctx.fillStyle = `rgb(${Math.round(col[0] * k * 255)},${Math.round(col[1] * k * 255)},${Math.round(col[2] * k * 255)})`;
    ctx.beginPath(); ctx.moveTo(sx[a], syy[a]); ctx.lineTo(sx[b], syy[b]); ctx.lineTo(sx[c], syy[c]); ctx.closePath();
    ctx.fill();
    ctx.strokeStyle = ctx.fillStyle; ctx.lineWidth = 0.5; ctx.stroke();
  }
}

function MeshView({ h, React, studio, t, plan }) {
  const canvas = React.useRef(null);
  const [state, setState] = React.useState({ status: 'idle' });
  const view = React.useRef({ yaw: 0.9, pitch: 0.25, drag: null, mesh: null });
  // A plan of the world has a vector to mesh; a generated animal brings its own request (plan.wild).
  const vector = plan && (plan.vector || plan.wild);
  const vectorText = vector ? (plan.op || '') + JSON.stringify(vector) : '';
  React.useEffect(() => {
    if (!vector) return undefined;
    let live = true, timer = 0;
    const started = Date.now();
    setState({ status: 'pending' });
    const poll = async () => {
      try {
        let r = await op(studio, plan.wild ? plan.op : OPS.mesh, plan.wild || { vector });
        if (!live) return;
        if (r.reply) r = { ...r.reply.mesh, status: r.status, ms: r.ms };
        if (r.status === 'ready') {
          view.current.mesh = prepareMesh(r);
          setState({ status: 'ready', triangles: r.triangles, ms: r.ms, waited: Date.now() - started });
        } else if (r.status === 'failed') setState({ status: 'failed', error: r.error });
        else { setState({ status: 'pending', queued: r.queued }); timer = setTimeout(poll, 400); }
      } catch (e) { if (live) setState({ status: 'failed', error: String(e && e.message || e) }); }
    };
    poll();
    return () => { live = false; clearTimeout(timer); };
  }, [vectorText]);
  React.useEffect(() => {
    const c = canvas.current;
    if (!c || state.status !== 'ready') return undefined;
    let frame = 0, live = true;
    const ctx = c.getContext('2d');
    const loop = () => {
      if (!live) return;
      if (!view.current.drag) view.current.yaw += 0.008;
      if (view.current.mesh) drawMesh(ctx, view.current.mesh, view.current.yaw, view.current.pitch, c.width, c.height);
      frame = requestAnimationFrame(loop);
    };
    loop();
    return () => { live = false; cancelAnimationFrame(frame); };
  }, [state.status, vectorText]);
  const down = e => { view.current.drag = { x: e.clientX, y: e.clientY, yaw: view.current.yaw, pitch: view.current.pitch }; };
  const move = e => {
    const d = view.current.drag;
    if (!d) return;
    view.current.yaw = d.yaw + (e.clientX - d.x) * 0.01;
    view.current.pitch = Math.max(-1.2, Math.min(1.2, d.pitch + (e.clientY - d.y) * 0.01));
  };
  const up = () => { view.current.drag = null; };
  if (!plan) return h('div', { className: 'genesis-mesh genesis-muted' }, t.pickAnimal);
  const label = state.status === 'ready'
    ? `${plan.title || t.niche[plan.niche]} · ${state.triangles} △ · ${state.waited < 300 ? t.cached : state.ms + ' ' + t.ms}`
    : state.status === 'failed' ? t.meshFailed + ': ' + state.error
    : t.meshPending + (state.queued ? ' (' + state.queued + ' ' + t.meshQueued + ')' : '');
  return h('div', { className: 'genesis-mesh' },
    h('canvas', { ref: canvas, width: 360, height: 240, onPointerDown: down, onPointerMove: move, onPointerUp: up, onPointerLeave: up,
      style: { opacity: state.status === 'ready' ? 1 : 0.25 } }),
    h('div', { className: 'genesis-mesh-label', 'data-status': state.status }, label));
}

// ---- evolution history: timeline strip, rewind, interventions ----------------------------------
const lineHue = id => (id * 137.508) % 360;

// What became of the line an intervention made, by the end of the shown history.
function fateText(t, o) {
  if (!o) return '';
  const cost = o.costDelta === undefined ? '' : ` (Δ ${o.costDelta > 0 ? '+' : ''}${o.costDelta})`;
  return ' · ' + t.fate[o.fate] + (o.fate === 'extinct' ? o.died : '') + cost;
}

// Interventions in epoch order (stable), the order the runtime reports their events in.
export function sortActs(acts) {
  return acts.map((a, i) => [a, i]).sort((x, y) => (x[0].epoch - y[0].epoch) || (x[1] - y[1])).map(x => x[0]);
}

// Five lanes (one per niche) of frames coloured by the line that held the niche.
function Timeline({ h, t, timeline, lines, atEpoch, events, onSeek }) {
  const W = 640, lane = 16, top = 14, H = top + lane * NICHES.length + 18;
  const byId = new Map((lines || []).map(l => [l.id, l]));
  const x = e => 70 + (e / EPOCHS) * (W - 80);
  const parts = [];
  NICHES.forEach((n, row) => {
    const y = top + row * lane;
    parts.push(h('text', { key: 'n' + n, x: 0, y: y + 11, fontSize: 10, fill: 'var(--aiverse-muted, #888)' }, t.niche[n]));
    for (let k = 0; k < timeline.length; k++) {
      const f = timeline[k], next = timeline[k + 1];
      const id = f.species[n], end = next ? next.epoch : f.epoch + EPOCHS / FRAMES;
      if (id < 0 || end <= f.epoch) continue;
      const line = byId.get(id);
      const a = Math.max(0.25, (f.abundance[n] || 0) / 65536);
      parts.push(h('rect', { key: n + k, x: x(f.epoch), y: y + 1, width: Math.max(1, x(Math.min(end, EPOCHS)) - x(f.epoch)), height: lane - 3,
        fill: `hsl(${lineHue(id)},55%,${35 + 20 * a}%)`, 'data-line': id },
        h('title', null, `${t.niche[n]} · ${t.epoch} ${f.epoch} · #${id}${line ? ' ' + line.topology : ''}`)));
    }
  });
  for (const e of events || []) {
    if (e.result !== 'applied') continue;
    const row = NICHES.indexOf(e.act === 'move' ? e.to : e.niche);
    parts.push(h('text', { key: 'e' + e.epoch + e.act + e.niche, x: x(e.epoch) - 4, y: top + row * lane + 11, fontSize: 10, fill: '#fff' },
      e.act === 'pin' ? '📌' : e.act === 'mutate' ? '✱' : '➜'));
  }
  const cursor = atEpoch ?? EPOCHS;
  parts.push(h('line', { key: 'c', x1: x(cursor), x2: x(cursor), y1: 2, y2: H - 14, stroke: 'var(--aiverse-accent, #6aa7ff)', strokeWidth: 2 }));
  for (const e of [0, 256, 512, 768, 1024])
    parts.push(h('text', { key: 'a' + e, x: x(e), y: H - 2, fontSize: 9, textAnchor: e === EPOCHS ? 'end' : e === 0 ? 'start' : 'middle', fill: 'var(--aiverse-muted, #888)' }, String(e)));
  const click = ev => {
    const r = ev.currentTarget.getBoundingClientRect();
    const e = Math.round(((ev.clientX - r.left) * W / r.width - 70) / (W - 80) * EPOCHS);
    if (e >= 0 && e <= EPOCHS) onSeek(e >= EPOCHS ? null : e);
  };
  return h('svg', { className: 'genesis-timeline', viewBox: `0 0 ${W} ${H}`, width: '100%', height: H, onClick: click, role: 'img' }, parts);
}

function HistoryView({ h, React, t, world, request, setRequest, selected, ui }) {
  const Button = ui.StudioButton || 'button', Select = ui.StudioSelect || 'select';
  const evo = world && world.evolution;
  const atEpoch = request.atEpoch ?? null;
  const acts = request.interventions || [];
  const [playing, setPlaying] = React.useState(false);
  const [change, setChange] = React.useState('legs+');
  const [cover, setCover] = React.useState('scales');
  const [target, setTarget] = React.useState('crawler');
  const seek = e => setRequest(r => { const n = { ...r }; if (e === null || e >= EPOCHS) delete n.atEpoch; else n.atEpoch = e; return n; });
  React.useEffect(() => {
    if (!playing) return undefined;
    const timer = setInterval(() => setRequest(r => {
      const next = (r.atEpoch ?? 0) + 32;
      const n = { ...r };
      if (next >= EPOCHS) { delete n.atEpoch; setPlaying(false); } else n.atEpoch = next;
      return n;
    }), 180);
    return () => clearInterval(timer);
  }, [playing]);
  const actEpoch = Math.max(1, atEpoch ?? 512);
  const add = act => setRequest(r => {
    const a = { epoch: actEpoch, act, niche: selected };
    if (act === 'mutate') { a.change = change; if (change === 'cover') a.cover = cover; }
    if (act === 'move') a.to = target === selected ? NICHES.find(n => n !== selected) : target;
    return { ...r, interventions: sortActs([...(r.interventions || []), a]).slice(0, 32) };
  });
  const drop = i => setRequest(r => {
    const list = (r.interventions || []).filter((_, k) => k !== i);
    const n = { ...r, interventions: list };
    if (!list.length) delete n.interventions;
    return n;
  });
  const events = (evo && evo.events) || [];
  const describe = a => (a.act === 'pin' ? t.pin : a.act === 'mutate' ? t.mutate + ': ' + t.change[a.change] + (a.cover ? ' (' + t.cover[a.cover] + ')' : '')
    : t.move + ' ' + t.niche[a.to]);
  return h('section', { className: 'genesis-history' },
    h('h3', null, t.history),
    h('div', { className: 'genesis-toolbar' },
      h(Button, { 'data-action': 'play', onClick: () => { if (!playing && atEpoch === null) seek(0); setPlaying(!playing); } }, playing ? t.pause : t.play),
      h('label', null, t.epoch, ' ', h('input', { type: 'range', min: 0, max: EPOCHS, step: 16, value: atEpoch ?? EPOCHS, 'data-key': 'atEpoch',
        onChange: e => seek(Number(e.target.value)) })),
      h('span', { className: 'genesis-value', 'data-epoch': atEpoch ?? EPOCHS }, atEpoch === null ? t.now + ' (' + EPOCHS + ')' : t.rewound + ' ' + atEpoch),
      h(Button, { disabled: atEpoch === null, onClick: () => { setPlaying(false); seek(null); } }, t.now)),
    evo && evo.timeline ? h(Timeline, { h, t, timeline: evo.timeline, lines: evo.timelineLines, atEpoch, events, onSeek: e => { setPlaying(false); seek(e); } }) : null,
    h('div', { className: 'genesis-acts' },
      h('b', null, t.niche[selected] + ' · ' + t.at + ' ' + actEpoch),
      h(Button, { 'data-action': 'pin', onClick: () => add('pin') }, '📌 ' + t.pin),
      h('span', { className: 'genesis-act' },
        h(Select, { value: change, 'data-key': 'change', onChange: e => setChange(e.target.value) }, CHANGES.map(c => h('option', { key: c, value: c }, t.change[c]))),
        change === 'cover' ? h(Select, { value: cover, onChange: e => setCover(e.target.value) }, COVERS.map(c => h('option', { key: c, value: c }, t.cover[c]))) : null,
        h(Button, { 'data-action': 'mutate', onClick: () => add('mutate') }, '✱ ' + t.mutate)),
      h('span', { className: 'genesis-act' },
        h(Select, { value: target, 'data-key': 'to', onChange: e => setTarget(e.target.value) }, NICHES.filter(n => n !== selected).map(n => h('option', { key: n, value: n }, t.niche[n]))),
        h(Button, { 'data-action': 'move', onClick: () => add('move') }, '➜ ' + t.move))),
    h('h4', null, t.interventions),
    acts.length ? h('ol', { className: 'genesis-act-list' }, acts.map((a, i) => {
      const ev = events[i];
      return h('li', { key: i, 'data-result': ev ? ev.result : '' },
        `${t.epoch} ${a.epoch} · ${t.niche[a.niche]}: ${describe(a)}`,
        ev ? h('span', { className: 'genesis-muted' }, ' — ' + (t.result[ev.result] || ev.result) + (ev.topology ? ' · ' + W.variant({ kingdom: 'animal' }, { topology: ev.topology }) : '') + fateText(t, ev.outcome)) : null,
        h('button', { className: 'genesis-reset', title: t.remove, onClick: () => drop(i) }, '×'));
    })) : h('p', { className: 'genesis-muted' }, t.noInterventions));
}

// ---- describe a world: keyword draft now, the Studio agent for the rest -------------------------
export function agentPrompt(text, name, ru) {
  const save = `genesis_catalog {"action":"save","name":"${name}","note":<${ru ? 'описание' : 'the description'}>,"request":<${ru ? 'запрос' : 'the request'}>}`;
  return ru
    ? `Создай мир GENESIS по описанию дизайнера и сохрани его.\nОписание: «${text}»\n` +
      `1. Вызови genesis_describe с этим текстом: это черновик запроса.\n` +
      `2. Уточни запрос по описанию: диапазоны в genesis_world_options, проверка через genesis_world с summary:true (status, bodyPlans, plantPlans, design.requests и unmet). Меняй ключи планеты, style, creatures и seed, пока ответ не совпадёт с описанием.\n` +
      `3. Сохрани итог: ${save}. Окно «Планета» откроет его само.\n` +
      `4. Коротко ответь, что получилось и что выполнить не удалось (unmet, warnings).`
    : `Build a GENESIS world from the designer's description and save it.\nDescription: "${text}"\n` +
      `1. Call genesis_describe with this text: it gives a draft request.\n` +
      `2. Refine it: ranges in genesis_world_options, check with genesis_world summary:true (status, bodyPlans, plantPlans, design.requests and unmet). Change planet keys, style, creatures and seed until the reply matches the description.\n` +
      `3. Save the result: ${save}. The Planet window opens it by itself.\n` +
      `4. Answer briefly what worked and what could not be met (unmet, warnings).`;
}

function DescribeView({ h, React, studio, t, setRequest, ui, setError }) {
  const Button = ui.StudioButton || 'button';
  const ru = studio.locale() === 'ru';
  const [text, setText] = React.useState(() => studio.storage.get('description') || '');
  const [understood, setUnderstood] = React.useState(null);
  const [agent, setAgent] = React.useState(null);  // {name, state: working|done|nosave, note}
  const open = r => setRequest({ generations: 192, style: 'natural', ...r });
  const draft = async () => {
    try {
      const r = await op(studio, OPS.describe, { text });
      setUnderstood(r.understood);
      open(r.request);
      setError('');
    } catch (e) { setError(String(e && e.message || e)); }
  };
  const ask = async () => {
    const name = 'agent-' + Date.now().toString(36);
    try {
      await studio.invoke('studio.agentStart', { prompt: agentPrompt(text.replace(/[«»"]/g, "'"), name, ru) });
      setAgent({ name, state: 'working', started: Date.now() });
      setError('');
    } catch (e) { setError(String(e && e.message || e)); }
  };
  React.useEffect(() => {
    if (!agent || agent.state !== 'working') return undefined;
    let live = true, timer = 0;
    const poll = async () => {
      try {
        const list = await op(studio, OPS.catalog, { action: 'list' });
        const found = list.saved.find(w => w.name === agent.name);
        if (!live) return;
        if (found) { open(found.request); setAgent({ ...agent, state: 'done' }); return; }
        const info = await studio.invoke('studio.agentInfo', {});
        if (!live) return;
        if (info && info.running === false && Date.now() - agent.started > 4000) {
          setAgent({ ...agent, state: 'nosave', note: info.result || '' });
          return;
        }
      } catch (e) { if (live) setError(String(e && e.message || e)); }
      if (live && Date.now() - agent.started < 15 * 60000) timer = setTimeout(poll, 2000);
    };
    timer = setTimeout(poll, 1000);
    return () => { live = false; clearTimeout(timer); };
  }, [agent && agent.name, agent && agent.state]);
  return h('section', { className: 'genesis-describe' },
    h('h3', null, t.describe),
    h('textarea', { value: text, rows: 2, maxLength: 3000, placeholder: t.describePlaceholder, 'data-key': 'description',
      onChange: e => { setText(e.target.value); studio.storage.set('description', e.target.value); } }),
    h('div', { className: 'genesis-toolbar' },
      h(Button, { 'data-action': 'draft', disabled: !text.trim(), onClick: draft }, t.draft),
      h(Button, { variant: 'primary', 'data-action': 'ask-agent', disabled: !text.trim() || (agent && agent.state === 'working'), onClick: ask }, t.askAgent),
      agent ? h('span', { className: 'genesis-agent', 'data-state': agent.state },
        agent.state === 'working' ? t.agentWorking : agent.state === 'done' ? t.agentDone + ' genesis/worlds/' + agent.name + '.world.json'
          : t.agentNoSave + (agent.note ? ': ' + agent.note : '')) : null),
    understood && understood.length ? h('div', { className: 'genesis-understood' }, t.understood + ': ',
      understood.map((u, i) => h('span', { key: i, className: 'genesis-chip', title: JSON.stringify(u.sets) }, u.phrase))) : null);
}

// ---- catalog, saved worlds and world codes -------------------------------------------------------
function CatalogView({ h, React, studio, t, request, setRequest, ui, setError }) {
  const Button = ui.StudioButton || 'button';
  const ru = studio.locale() === 'ru';
  const [catalog, setCatalog] = React.useState(null);
  const [code, setCode] = React.useState('');
  const [paste, setPaste] = React.useState('');
  const [name, setName] = React.useState('world');
  const [note, setNote] = React.useState('');
  const [copied, setCopied] = React.useState(false);
  const refresh = React.useCallback(async () => {
    try { setCatalog(await op(studio, OPS.catalog, { action: 'list' })); } catch (e) { setError(String(e && e.message || e)); }
  }, []);
  React.useEffect(() => { refresh(); }, []);
  const key = JSON.stringify(request);
  React.useEffect(() => {
    let live = true;
    op(studio, OPS.share, { request }).then(r => { if (live) { setCode(r.code); setCopied(false); } }).catch(() => live && setCode(''));
    return () => { live = false; };
  }, [key]);
  const openRequest = r => setRequest({ generations: 192, style: 'natural', ...r });
  const guard = f => async (...a) => { try { await f(...a); setError(''); } catch (e) { setError(String(e && e.message || e)); } };
  const save = guard(async () => { await op(studio, OPS.catalog, { action: 'save', name, note, request }); await refresh(); });
  const load = guard(async n => { const r = await op(studio, OPS.catalog, { action: 'load', name: n }); openRequest(r.request); });
  const drop = guard(async n => { await op(studio, OPS.catalog, { action: 'delete', name: n }); await refresh(); });
  const openCode = guard(async () => { const r = await op(studio, OPS.share, { code: paste }); openRequest(r.request); setPaste(''); });
  const copy = async () => { try { await navigator.clipboard.writeText(code); setCopied(true); } catch { setCopied(false); } };
  return h('section', { className: 'genesis-catalog' },
    h('h3', null, t.catalog),
    h('div', { className: 'genesis-catalog-grid' }, (catalog ? catalog.builtin : []).map(p =>
      h('button', { key: p.id, className: 'genesis-planet-chip', 'data-planet': p.id, title: p.code, onClick: () => openRequest(p.request) },
        h('b', null, ru ? p.titleRu : p.title), h('span', null, ru ? p.aboutRu : p.about)))),
    h('div', { className: 'genesis-toolbar genesis-code' },
      h('label', null, t.code, ' ', h('input', { readOnly: true, value: code, className: 'genesis-code-text', 'data-key': 'code', onFocus: e => e.target.select() })),
      h(Button, { onClick: copy, disabled: !code }, copied ? t.copied : t.copy),
      h('input', { value: paste, placeholder: t.pasteCode, className: 'genesis-code-text', 'data-key': 'paste', onChange: e => setPaste(e.target.value) }),
      h(Button, { 'data-action': 'open-code', disabled: !paste.trim(), onClick: openCode }, t.openCode)),
    h('h4', null, t.savedWorlds),
    catalog && !catalog.projectOpen ? h('p', { className: 'genesis-muted' }, t.noProject) : h('div', null,
      h('div', { className: 'genesis-toolbar' },
        h('label', null, t.name, ' ', h('input', { value: name, className: 'genesis-number', 'data-key': 'name',
          onChange: e => setName(e.target.value.toLowerCase().replace(/[^a-z0-9-]/g, '-').slice(0, 48)) })),
        h('label', null, t.note, ' ', h('input', { value: note, maxLength: 500, 'data-key': 'note', onChange: e => setNote(e.target.value) })),
        h(Button, { 'data-action': 'save-world', disabled: !/^[a-z0-9][a-z0-9-]*$/.test(name), onClick: save }, t.save)),
      catalog && catalog.saved.length ? h('ul', { className: 'genesis-saved' }, catalog.saved.map(w =>
        h('li', { key: w.name, 'data-world': w.name },
          h('b', null, w.name), w.note ? ' — ' + w.note : '',
          w.summary ? h('span', { className: 'genesis-muted' }, ' · ' + (t[w.summary.status] || w.summary.status)) : null,
          ' ', h(Button, { onClick: () => load(w.name) }, t.open), ' ', h(Button, { onClick: () => drop(w.name) }, t.delete))))
        : h('p', { className: 'genesis-muted' }, t.noSaved)));
}

// ---- the window ----------------------------------------------------------------------------------
function PlanetWindow({ studio }) {
  W = words(studio.locale() === 'ru' ? 'ru' : 'en');
  LANG = studio.locale() === 'ru' ? 'ru' : 'en';
  const React = studio.React, h = React.createElement, ui = studio.ui || {};
  const t = TEXT[studio.locale() === 'ru' ? 'ru' : 'en'];
  const saved = (() => { try { return JSON.parse(studio.storage.get('request') || 'null'); } catch { return null; } })();
  const [request, setRequest] = React.useState(saved || { preset: 'earth', generations: 192, style: 'natural' });
  const [world, setWorld] = React.useState(null);
  const [changes, setChanges] = React.useState([]);
  const [timing, setTiming] = React.useState(null);
  const [error, setError] = React.useState('');
  const [selected, setSelected] = React.useState('grazer');
  const [population, setPopulation] = React.useState(null);
  const [areaM, setAreaM] = React.useState(500);
  const [busy, setBusy] = React.useState(false);
  const flight = React.useRef({ running: false, next: null, last: null, seen: new Set() });

  // One call in flight; while it runs only the newest request waits. Each slider step is a run.
  const run = React.useCallback(params => {
    const f = flight.current;
    f.next = params;
    if (f.running) return;
    const go = async () => {
      f.running = true;
      while (f.next) {
        const p = f.next;
        f.next = null;
        const key = JSON.stringify(p);
        const t0 = performance.now();
        try {
          const w = await op(studio, OPS.world, { ...p, timeline: FRAMES, summary: true });
          if (p.atEpoch !== undefined) {
            // A rewound run stops at atEpoch; the strip shows the whole history (cached natively).
            const full = { ...p, timeline: FRAMES, summary: true };
            delete full.atEpoch;
            const whole = await op(studio, OPS.world, full);
            w.evolution.timeline = whole.evolution.timeline;
            w.evolution.timelineLines = whole.evolution.timelineLines;
          }
          const ms = Math.round(performance.now() - t0);
          setTiming({ ms, cached: f.seen.has(key) });
          f.seen.add(key);
          setChanges(diffPlans(f.last, w));
          f.last = w;
          setWorld(w);
          setError('');
        } catch (e) { setError(String(e && e.message || e)); }
      }
      f.running = false;
    };
    go();
  }, []);

  React.useEffect(() => { run(request); studio.storage.set('request', JSON.stringify(request)); }, [JSON.stringify(request)]);

  const set = (key, value) => setRequest(r => ({ ...r, [key]: value }));
  const unset = key => setRequest(r => { const n = { ...r }; delete n[key]; return n; });
  const valueOf = (key, fallback) => request[key] !== undefined ? request[key]
    : world && world.planet && world.planet[key] !== undefined ? world.planet[key] : fallback;

  const slider = ([key, min, max, step, , , format, fallback]) => {
    const v = valueOf(key, fallback !== undefined ? fallback : min);
    const pinned = request[key] !== undefined;
    return h('div', { key, className: 'genesis-slider' + (pinned ? ' is-pinned' : '') },
      h('label', { htmlFor: 'genesis-' + key }, t[key]),
      h('input', { id: 'genesis-' + key, type: 'range', min, max, step, value: v, 'data-key': key,
        onChange: e => set(key, Math.round(Number(e.target.value))) }),
      h('span', { className: 'genesis-value' }, format(v)),
      h('button', { className: 'genesis-reset', title: t.reset, disabled: !pinned, onClick: () => unset(key) }, '↺'));
  };
  const group = name => h('section', { key: name, className: 'genesis-group' },
    h('h3', null, t[name]),
    KEYS.filter(k => k[5] === name).map(slider),
    name === 'star' ? h('label', { className: 'genesis-check' },
      h('input', { type: 'checkbox', checked: Number(valueOf('locked', 0)) === 1, onChange: e => set('locked', e.target.checked ? 1 : 0) }),
      t.locked) : null);

  const Select = ui.StudioSelect || 'select';
  const Button = ui.StudioButton || 'button';
  const header = h('div', { className: 'genesis-toolbar' },
    h('label', null, t.preset, ' ', h(Select, { value: request.preset || 'earth', 'data-key': 'preset',
      onChange: e => setRequest(r => ({ preset: e.target.value, generations: r.generations, style: r.style, seed: r.seed })) },
      PRESETS.map(p => h('option', { key: p, value: p }, (t.presetNames && t.presetNames[p]) || p)))),
    h('label', null, t.style, ' ', h(Select, { value: request.style || 'natural', onChange: e => set('style', e.target.value) },
      STYLES.map(p => h('option', { key: p, value: p }, (t.styleNames && t.styleNames[p]) || p)))),
    h('label', null, t.generations, ' ', h('input', { type: 'number', min: 0, max: 512, step: 16, value: request.generations ?? 192,
      className: 'genesis-number', onChange: e => set('generations', Math.max(0, Math.min(512, Math.round(Number(e.target.value) || 0)))) })),
    h('label', null, t.seed, ' ', h('input', { type: 'number', min: 0, value: request.seed ?? '', className: 'genesis-number', 'data-key': 'seed',
      onChange: e => e.target.value === '' ? unset('seed') : set('seed', Math.max(0, Math.round(Number(e.target.value)))) })),
    h(Button, { onClick: () => set('seed', Math.floor(Math.random() * 4294967295)) }, t.newWorld));

  const status = world ? h('div', { className: 'genesis-status' },
    h('span', { className: 'genesis-badge', 'data-status': world.status }, t[world.status] || world.status),
    ['producers', 'grazers', 'predators', 'recyclers'].map(k => h('span', { key: k, className: 'genesis-bar', title: t[k] },
      h('i', { style: { width: Math.round((world.community[k + 'Milli'] || 0) / 10) + '%' } }), t[k])),
    timing ? h('span', { className: 'genesis-timing' }, timing.ms + ' ' + t.ms + (timing.cached ? ' · ' + t.cached : '')) : null) : null;

  const changeList = world ? h('section', { className: 'genesis-changes' },
    h('h3', null, t.changes),
    changes.length ? h('ul', null, changes.map((c, i) => h('li', { key: i },
      h('b', null, c.kind === 'niche' ? t.niche[c.id] : c.kind === 'layer' ? t.layer[c.id] : t.title), ': ',
      describeChange(h, t, c)))) : h('p', { className: 'genesis-muted' }, t.noChanges)) : null;

  const animals = world ? h('section', { className: 'genesis-cards' },
    h('h3', null, t.fauna),
    world.status !== 'living' ? h('p', { className: 'genesis-warning' }, t.extinct) : null,
    h('div', { className: 'genesis-grid' }, world.bodyPlans.map(p => {
      const changed = changedFields(changes, 'niche', p.niche);
      return h('button', { key: p.niche, className: 'genesis-card' + (p.viable ? '' : ' is-off') + (changed.size ? ' is-changed' : '') + (selected === p.niche ? ' is-selected' : ''),
        'data-niche': p.niche, onClick: () => setSelected(p.niche) },
        h('div', { className: 'genesis-card-title' }, t.niche[p.niche],
          world.evolution && (world.evolution.pinned || []).includes(p.line) ? h('span', { className: 'genesis-pin', title: t.pinned }, ' 📌') : null),
        h(AnimalSketch, { h, plan: p }),
        h('div', { className: 'genesis-card-text' + (changed.has('description') ? ' is-changed' : '') }, p.viable ? W.plan(p.description) : t.notViable),
        h('div', { className: 'genesis-card-facts' },
          fact(h, changed.has('legPairs'), count(2 * p.legPairs, t.legs, t.legForms)),
          p.wingPairs ? fact(h, changed.has('wingPairs'), count(2 * p.wingPairs, t.wings, t.wingForms)) : null,
          p.finPairs ? fact(h, changed.has('finPairs'), count(2 * p.finPairs, t.fins, t.finForms)) : null,
          fact(h, changed.has('lengthMm'), metres(p.lengthMm)),
          fact(h, changed.has('massMg'), mass(p.massMg))));
    }))) : null;

  const plants = world ? h('section', { className: 'genesis-cards' },
    h('h3', null, t.flora),
    h('div', { className: 'genesis-grid' }, world.plantPlans.map(p => {
      const changed = changedFields(changes, 'layer', p.layer);
      return h('div', { key: p.layer, className: 'genesis-card' + (p.viable ? '' : ' is-off') + (changed.size ? ' is-changed' : ''), 'data-layer': p.layer },
        h('div', { className: 'genesis-card-title' }, t.layer[p.layer]),
        h(PlantSketch, { h, plan: p }),
        h('div', { className: 'genesis-card-text' + (changed.has('description') ? ' is-changed' : '') }, p.viable ? W.plan(p.description) : t.notViable),
        h('div', { className: 'genesis-card-facts' },
          fact(h, changed.has('heightMm'), t.height + ' ' + metres(p.heightMm)),
          fact(h, changed.has('crownMm'), t.crown + ' ' + metres(p.crownMm)),
          h('span', { className: 'genesis-swatch' + (changed.has('leafColor') ? ' is-changed' : ''), style: { background: rgb(p.leafColor) } })));
    }))) : null;

  const plan = world && world.bodyPlans.find(p => p.niche === selected && p.viable);
  const populate = async () => {
    setBusy(true);
    try {
      const r = await op(studio, OPS.populate, { ...request, areaM, save: true });
      setPopulation(r);
      setError('');
    } catch (e) { setError(String(e && e.message || e)); }
    setBusy(false);
  };
  const populationView = h('section', { className: 'genesis-populate' },
    h('div', { className: 'genesis-toolbar' },
      h('label', null, t.area, ' ', h('input', { type: 'number', min: 50, max: 10000, step: 50, value: areaM, className: 'genesis-number',
        onChange: e => setAreaM(Math.max(50, Math.min(10000, Math.round(Number(e.target.value) || 500)))) }), unit(' m')),
      h(Button, { variant: 'primary', disabled: busy, onClick: populate, 'data-action': 'populate' }, busy ? t.populating : t.populate)),
    population ? h('div', { className: 'genesis-population' },
      h('p', null, population.spawn.agents + ' ' + t.agents + ', ' + population.spawn.plants + ' ' + t.plants +
        (population.saved ? ' · ' + t.saved + ' ' + population.saved : '')),
      h('ul', null, population.animals.filter(a => a.present).map(a => h('li', { key: a.niche }, t.niche[a.niche] + ': ' + a.spawn + ' / ~' + a.count)),
        population.plants.filter(a => a.present).map(a => h('li', { key: a.layer }, t.layer[a.layer] + ': ' + a.spawn + ' / ~' + a.count)))) : null);

  const warnings = world && world.design && world.design.warnings && world.design.warnings.length
    ? h('div', { className: 'genesis-warning' }, t.warnings + ': ' + world.design.warnings.join('; ')) : null;

  return h('div', { className: 'genesis-planet' },
    h('header', null, h('h2', null, t.title), h('p', { className: 'genesis-muted' }, t.subtitle)),
    header,
    h(DescribeView, { h, React, studio, t, setRequest, ui, setError }),
    h('div', { className: 'genesis-columns' },
      h('div', { className: 'genesis-controls' }, ['planet', 'star', 'water'].map(group)),
      h('div', { className: 'genesis-results' },
        error ? h('div', { className: 'genesis-error' }, t.error + ': ' + error) : null,
        status, warnings,
        h('div', { className: 'genesis-top' }, h(MeshView, { h, React, studio, t, plan }), changeList),
        h(HistoryView, { h, React, t, world, request, setRequest, selected, ui }),
        h(CatalogView, { h, React, studio, t, request, setRequest, ui, setError }),
        animals, h(WildView, { h, React, studio, t, request, ui, setError }),
        plants, h(WildView, { h, React, studio, t, request, ui, setError, plants: true }), populationView)));
}

// ---- generated animals -------------------------------------------------------------------------
// The keys of the panel's request that describe the planet; the rest belongs to the simulation.
const wildRequest = request => {
  const r = { ...request };
  for (const k of ['generations', 'style', 'creatures', 'interventions', 'atEpoch', 'budgetMs']) delete r[k];
  return r;
};
const speed = mmS => unit((mmS / 1000).toFixed(1) + ' m') + (LANG === 'ru' ? '/с' : '/s');

function WildView({ h, React, studio, t, request, ui, setError, plants }) {
  const opName = plants ? OPS.wildflora : OPS.wildlife;
  const [open, setOpen] = React.useState(false);
  const [picked, setPicked] = React.useState(0);
  const [saving, setSaving] = React.useState(false);
  const [saved, setSaved] = React.useState('');
  const planet = wildRequest(request), key = JSON.stringify(planet);
  const job = useJob(React, studio, opName, open ? planet : null, 700);
  React.useEffect(() => { setPicked(0); setSaved(''); }, [key]);
  const kinds = job.status === 'ready' ? job.reply.kinds : [];
  const kind = kinds.find(k => k.number === picked);
  const title = k => plants ? t.plantOf[k.layer] + ' ' + metres(k.heightMm) : t.way[k.way] + (k.like ? ', ' + t.likeWord + ' ' + (t.like[k.like] || k.like) : '');
  const save = async () => {
    setSaving(true);
    try {
      let r = { status: 'pending' };
      while (r.status === 'pending') {
        r = await op(studio, opName, { ...planet, number: picked, save: true });
        if (r.status === 'pending') await new Promise(done => setTimeout(done, 400));
      }
      if (r.status === 'failed') throw new Error(r.error);
      setSaved(r.reply.saved);
      setError('');
    } catch (e) { setError(String(e && e.message || e)); }
    setSaving(false);
  };
  const Button = ui.StudioButton || 'button';
  return h('section', { className: 'genesis-wild', 'data-wild': plants ? 'plants' : 'animals' },
    h('div', { className: 'genesis-toolbar' }, h('h3', null, plants ? t.greens : t.wild),
      h(Button, { onClick: () => setOpen(!open), 'data-action': plants ? 'greens' : 'wild' }, open ? t.wildHide : t.wildShow)),
    h('p', { className: 'genesis-muted' }, plants ? t.greensAbout : t.wildAbout),
    !open ? null : job.status === 'pending' ? h('p', { className: 'genesis-muted' }, plants ? t.greensPending : t.wildPending)
      : job.status === 'failed' ? h('p', { className: 'genesis-warning', title: job.error }, (plants ? t.greensFailed : t.wildFailed) + ': ' + job.error)
      : job.status === 'ready' && !kinds.length ? h('p', { className: 'genesis-warning' }, plants ? t.greensFailed : t.wildFailed) : null,
    open && kinds.length ? h('div', { className: 'genesis-top' },
      h('div', null,
        kind ? h(MeshView, { h, React, studio, t, plan: { title: title(kind), op: opName, wild: { ...planet, number: kind.number } } })
          : h('div', { className: 'genesis-mesh genesis-muted' }, plants ? t.greensPick : t.wildPick),
        kind ? h('div', { className: 'genesis-toolbar' },
          h(Button, { variant: 'primary', disabled: saving, onClick: save, 'data-action': 'wild-save' }, saving ? t.wildSaving : t.wildSave),
          saved ? h('span', { className: 'genesis-muted', 'data-saved': saved }, t.saved + ' ' + saved) : null) : null),
      h('div', { className: 'genesis-grid' }, kinds.map(k =>
        h('button', { key: k.number, className: 'genesis-card' + (picked === k.number ? ' is-selected' : ''), 'data-kind': k.number, title: k.description, onClick: () => { setPicked(k.number); setSaved(''); } },
          h('div', { className: 'genesis-card-title' }, title(k)),
          h('div', { className: 'genesis-card-facts' },
            h('span', { className: 'genesis-swatch', style: { background: rgb(plants ? k.leafPermille.map(c => c / 1000) : k.color) } }),
            plants ? h('span', null, t.crown + ' ' + metres(k.crownMm)) : null,
            plants ? null : h('span', null, metres(k.lengthMm)), plants ? null : h('span', null, mass(k.massMg)), plants ? null : h('span', null, speed(k.speedMmS)),
            k.groupMax > 1 ? h('span', null, t.herdOf + ' ' + k.groupMin + '–' + k.groupMax) : null))))) : null);
}

function fact(h, changed, text) { return h('span', { className: 'genesis-fact' + (changed ? ' is-changed' : '') }, text); }

function describeChange(h, t, c) {
  const fmt = v => {
    if (typeof v === 'boolean') return v ? '✓' : t.notViable;
    if (Array.isArray(v)) return h('span', { className: 'genesis-swatch', style: { background: rgb(v) } });
    if (c.field === 'legPairs') return count(2 * v, t.legs, t.legForms);
    if (c.field === 'wingPairs') return count(2 * v, t.wings, t.wingForms);
    if (c.field === 'finPairs') return count(2 * v, t.fins, t.finForms);
    if (c.field === 'massMg') return mass(v);
    if (/Mm$/.test(c.field)) return metres(v);
    if (c.field === 'status') return t[v] || v;
    return c.field === 'description' ? W.plan(v) : String(v);
  };
  return h('span', null, fmt(c.from), ' → ', fmt(c.to));
}

// ---- window "exoplanet": a real planet from astronomy ------------------------------------------
//
// The designer picks a measured planet (genesis_exoplanet catalogue) or moves the astronomy:
// star, orbit, mass, radius, the age to model it at, the starting water and air. Every change
// runs `exoplanet` (40-200 ms, cached natively) and shows the air, climate and verdict with
// where each number comes from and why. The slow parts run on the module's background worker
// and fill in when ready: the planet at every age, what would change the verdict (levers), the
// spread from the catalogue errors and the atlas of its life. "Scene" populates a map from the
// planet and saves the request for the live scene (GENESIS_SCENE_EXOPLANET).

// key, min, max, step, scale, group, format. Log sliders run 0..1000 over log10(min..max).
const EXO_KEYS = [
  ['starTemperatureK', 2300, 7500, 10, 'lin', 'star', v => Number.isFinite(v) ? Math.round(v) + ' K' : '—'],
  ['starLuminositySun', 1e-4, 10, 0, 'log', 'star', v => sig(v) + ' L☉'],
  ['starMassSun', 0.08, 1.5, 0.01, 'lin', 'star', v => sig(v) + ' M☉'],
  ['semiMajorAU', 0.01, 5, 0, 'log', 'orbit', v => sig(v) + ' AU'],
  ['eccentricity', 0, 0.6, 0.01, 'lin', 'orbit', v => sig(v)],
  ['massEarth', 0.05, 20, 0, 'log', 'body', v => sig(v) + ' M⊕'],
  ['radiusEarth', 0.3, 3, 0.01, 'lin', 'body', v => sig(v) + ' R⊕'],
  ['atAgeGyr', 0.1, 14, 0.1, 'lin', 'body', v => sig(v) + ' Gyr'],
  ['waterOceans', 0.01, 100, 0, 'log', 'volatiles', v => sig(v) + '×'],
  ['volatilesPermille', 10, 100000, 0, 'log', 'volatiles', v => sig(v / 1000) + '×'],
  ['photosynthesisEdgeNm', 600, 1100, 10, 'lin', 'volatiles', v => Math.round(v) + ' nm'],
];
for (const k of EXO_KEYS) { const f = k[6]; k[6] = v => unit(f(v)); }
// Defaults when the reply has no value for a slider (starting inventories are inputs only).
const EXO_DEFAULTS = { waterOceans: 1, volatilesPermille: 1000, photosynthesisEdgeNm: 750, eccentricity: 0 };
// Moving one of these makes another catalogue value stale: forget that one.
const EXO_STALE = { semiMajorAU: ['periodDays'], massEarth: ['minimumMassEarth'] };
// Surface values measured on Solar System planets; "physics only" forgets them.
const SURFACE_KEYS = ['pressurePa', 'carbonDioxidePpm', 'oxygenPpm', 'temperatureC', 'bondAlbedo', 'oceanPermille',
  'magneticPermille', 'waterVapourPpm', 'acidClouds'];
const STAGES = ['none', 'subsurface', 'microbial', 'plants', 'animals'];
const STAGE_COLOR = { none: '#5a5f66', subsurface: '#4a6d8c', microbial: '#7a6aa8', plants: '#3f8a4f', animals: '#c08a2e' };
// Climate facts: derived key, how to show it.
const CLIMATE = [
  ['surfaceK', v => sig(v - 273.15, 3) + ' °C'],
  ['pressurePa', v => v >= 1e5 ? sig(v / 1e5) + ' bar' : sig(v / 1000) + ' kPa'],
  ['carbonDioxidePpm', v => v >= 10000 ? sig(v / 10000) + ' %' : sig(v) + ' ppm'],
  ['oxygenPermille', v => sig(v / 10) + ' %'],
  ['oceanPermille', v => sig(v / 10) + ' %'],
  ['rainMm', v => Math.round(v) + ' mm'],
  ['gravityG', v => sig(v) + ' g'],
  ['fluxEarth', v => sig(v) + ' S⊕'],
  ['equilibriumK', v => Math.round(v) + ' K'],
  ['greenhouseK', v => '+' + sig(v) + ' K'],
  ['dayHours', v => sig(v) + ' h'],
  ['locked', v => (v ? '✓' : '—')],
  ['photosynthesisPermille', v => sig(v / 10) + ' %'],
  ['radiationPermille', v => sig(v / 1000) + '×'],
  ['magneticPermille', v => sig(v / 1000) + '×'],
  ['waterOceans', v => sig(v) + '×'],
];
for (const k of CLIMATE) { const f = k[1]; k[1] = v => unit(f(v)); }

const EXO_TEXT = {
  en: {
    title: 'Exoplanet', subtitle: 'GENESIS: a real planet from its measurements: air, climate, life',
    planet: 'Planet', custom: 'Custom planet', retained: 'Assume it kept an Earth-like air (what-if)', physicsOnly: 'Physics only (forget measured surface values)',
    star: 'Star', orbit: 'Orbit', body: 'Planet and age', volatiles: 'Water, air, life',
    starTemperatureK: 'Temperature', starLuminositySun: 'Luminosity', starMassSun: 'Mass', semiMajorAU: 'Distance', eccentricity: 'Eccentricity',
    massEarth: 'Mass', radiusEarth: 'Radius', atAgeGyr: 'Age', waterOceans: 'Starting water', volatilesPermille: 'Starting air',
    photosynthesisEdgeNm: 'Photosynthesis edge',
    surfaceK: 'Surface', pressurePa: 'Pressure', carbonDioxidePpm: 'CO₂', oxygenPermille: 'O₂', oceanPermille: 'Ocean', rainMm: 'Rain',
    gravityG: 'Gravity', fluxEarth: 'Starlight', equilibriumK: 'Equilibrium', greenhouseK: 'Greenhouse', dayHours: 'Day', locked: 'Locked',
    photosynthesisPermille: 'Photosynthesis', radiationPermille: 'Radiation', magneticPermille: 'Magnetic shield',
    climate: 'Air and climate', why: 'Why', biochemistry: 'Biochemistry', habitats: 'Habitats', life: 'Life', microbes: 'Microbes',
    observed: 'observed', derived: 'derived', assumed: 'assumed',
    stage: { none: 'no conditions for life', subsurface: 'conditions: under ice', microbial: 'conditions: up to microbes', plants: 'conditions: up to plants', animals: 'conditions: up to animals' },
    stageShort: { none: 'none', subsurface: 'under ice', microbial: 'microbes', plants: 'plants', animals: 'animals' },
    stageObserved: { microbial: 'life observed: microbes', plants: 'life observed: plants', animals: 'life observed: animals' },
    conditionsShare: 'conditions allow (share of samples)',
    chance: 'Chance of life', chanceNone: 'The chance of life is not in this GENESIS build.', assumption: 'Assumption',
    originAssumed: 'Origin of life is an assumption', conditionsHold: 'conditions', ofSamples: 'of samples', yes: 'hold', no: 'do not hold', lostWater: 'the low end counts the water lost under the young star',
    ifConditions: 'if the conditions hold', twinModel: 'the model for an Earth twin', ifLife: 'if life has begun', noChance: 'no chance is given: the conditions do not hold', observedNow: 'observed', hiddenLife: 'Under ice or rock',
    level: { life: 'life', photosynthesis: 'oxygenic photosynthesis', animals: 'large animals' }, readingsLine: 'by reading',
    zone: 'Habitable zone', zoneIn: { conservative: 'in the conservative zone', optimistic: 'in the optimistic zone only', outside: 'outside the zone' }, zoneSide: { hot: 'too close', cold: 'too far' },
    zoneCons: 'conservative', zoneOpt: 'optimistic',
    climates: { temperate: 'temperate', frozen: 'frozen', dry: 'dry', airless: 'airless', runaway: 'runaway greenhouse', envelope: 'gas envelope', 'giant-star': 'red giant star' },
    liquid: 'liquid water', noLiquid: 'no liquid water', habitable: 'habitable',
    ages: 'Through the ages', agesHint: 'Click an age to model the planet then.', levers: 'What would change the verdict', apply: 'Apply',
    spread: 'Spread from catalogue errors', spreadNone: 'No spread: this GENESIS build or this planet has no catalogue errors.',
    pigments: 'Leaf pigments', leafNow: 'summer', leafAutumn: 'autumn', leafFrost: 'after frost', antenna: 'antenna', redEdge: 'red edge',
    oddsTitle: 'Timeline of life: odds', oddsNone: 'Odds of life are not in this GENESIS build.', window: 'Window for life', closedBy: 'closed by', ageNow: 'planet now',
    gated: 'gated', hard: 'hard steps', gatedWhy: "Earth's waits typical once the environment allows each step (Mills et al. 2025)",
    hardWhy: 'conditioned on our own existence, slow steps stay possible (Snyder-Beattie et al. 2021)', byAge: 'by now', ever: 'ever', when: 'when, Gyr (16–84 %)',
    curves: 'Curves', oddsNote: 'Probabilities from paper B: each stage is a wait on the planet\'s own clocks of water, light and oxygen; the two readings of Earth\'s record bracket the answer.',
    oddsChip: 'if the conditions hold: the chance this stage ever happens, range over both readings (hard steps … gated)',
    steps: { life: 'life', oxygenic: 'oxygenic photosynthesis', oxygen: 'oxygen in the air', complexCells: 'complex cells', animalAir: 'air for animals', animals: 'animals', intelligence: 'intelligence' },
    minds: 'Minds', vsEarth: 'vs Earth', habitat: 'Where', ceiling: 'Technology ceiling', bodyLine: 'Body', size: 'Earth mind size', supportLegs: 'support legs',
    habitatKind: { land: 'land', sea: 'sea', 'under-ice': 'under ice', none: 'none' },
    rungs: { none: 'none', tools: 'tools', fire: 'fire', metal: 'metal', industry: 'industry', astronomy: 'astronomy', spaceflight: 'spaceflight' },
    basis: { physics: 'physics', evidence: 'evidence', hypothesis: 'hypothesis', game: 'game' },
    atlas: 'Atlas of life', atlasNone: 'The atlas is not in this GENESIS build yet.', tree: 'Tree of species', reasons: 'Why it looks so',
    evLevel: { physics: ['Physics', 'follows from measured or derived conditions of the planet'], pattern: ['Pattern', 'agrees with Earth data the model was not tuned to'], hypothesis: ['Hypothesis', 'a conclusion of the model with nothing to check it against yet'], drawn: ['Drawn', 'needed for the picture; the planet does not decide it'] },
    evRuns: 'of runs', evChance: 'random model', evElsewhere: 'other planets', evWithin: 'within ×', evPlace: 'niche filled in',
    evVerdict: { planet: 'Says something about this planet.', general: 'Not random, but most planets would give it too.', chance: 'No different from chance: not a sign of this planet.', chanceNum: 'No different from a random planet.', rule: 'The niche rules leave almost no other choice.' },
    evMiss: 'Check against Earth: {n} of {m} rows disagree.', evRepaired: 'Agrees with Earth data only after the model was corrected, so it is no evidence.',
    evOutside: 'The planet is outside the range of Earth data: an extrapolation.', evDrawnRest: 'decided by neither the planet nor the model',
    evVariants: 'Who else could live here', evVariantsNote: 'How often each body wins this niche if the model prices are off by up to ×{x}. Shares measure how robust the choice is inside the model, not the odds of meeting such a creature.',
    evShown: 'shown', evLegend: 'Labels', evNoEnsemble: 'Shares of runs come with the ensemble.',
    pending: 'Computing in the background…', failed: 'Failed', scene: 'Scene', saveFor: 'Save for the live scene', sceneCmd: 'Run the live scene',
    open: 'Open in the Planet window', fauna: 'Animals', flora: 'Plants', noAnimals: 'No animals at this stage.', future: 'Animals from',
    samples: 'samples; ranges under the tiles are 16-84 %', waterLeft: 'Water left', gyr: 'Gyr', ms: 'ms', cached: 'from cache', error: 'Error', notes: 'Notes', copy: 'Copy', copied: 'Copied', name: 'Name', saved: 'Saved',
  },
  ru: {
    title: 'Экзопланета', subtitle: 'GENESIS: настоящая планета по измерениям: воздух, климат, жизнь',
    planet: 'Планета', custom: 'Своя планета', retained: 'Считать, что земной воздух сохранился (что если)', physicsOnly: 'Только физика (забыть измерения поверхности)',
    star: 'Звезда', orbit: 'Орбита', body: 'Планета и возраст', volatiles: 'Вода, воздух, жизнь',
    starTemperatureK: 'Температура', starLuminositySun: 'Светимость', starMassSun: 'Масса', semiMajorAU: 'Расстояние', eccentricity: 'Эксцентриситет',
    massEarth: 'Масса', radiusEarth: 'Радиус', atAgeGyr: 'Возраст', waterOceans: 'Вода вначале', volatilesPermille: 'Воздух вначале',
    photosynthesisEdgeNm: 'Край фотосинтеза',
    surfaceK: 'Поверхность', pressurePa: 'Давление', carbonDioxidePpm: 'CO₂', oxygenPermille: 'O₂', oceanPermille: 'Океан', rainMm: 'Осадки',
    gravityG: 'Тяжесть', fluxEarth: 'Свет звезды', equilibriumK: 'Равновесная', greenhouseK: 'Парниковый', dayHours: 'Сутки', locked: 'Захват',
    photosynthesisPermille: 'Фотосинтез', radiationPermille: 'Радиация', magneticPermille: 'Магнитный щит',
    climate: 'Воздух и климат', why: 'Почему', biochemistry: 'Биохимия', habitats: 'Где жить', life: 'Жизнь', microbes: 'Микробы',
    observed: 'измерено', derived: 'выведено', assumed: 'допущение',
    stage: { none: 'условий для жизни нет', subsurface: 'условия: подо льдом', microbial: 'условия: до микробов', plants: 'условия: до растений', animals: 'условия: до животных' },
    stageShort: { none: 'нет условий', subsurface: 'подо льдом', microbial: 'до микробов', plants: 'до растений', animals: 'до животных' },
    stageObserved: { microbial: 'жизнь наблюдается: микробы', plants: 'жизнь наблюдается: растения', animals: 'жизнь наблюдается: животные' },
    conditionsShare: 'условия допускают (доля выборок)',
    chance: 'Шанс жизни', chanceNone: 'Шанса жизни в этой сборке GENESIS нет.', assumption: 'Допущение',
    originAssumed: 'Зарождение: допущение', assumptionText: 'как часто зарождается жизнь, неизвестно: Земля — единственный случай. Вилка предполагает, что ни один шаг не длится в среднем дольше 1000 млрд лет; нижний край задаёт этот выбор, а не данные, и земная летопись допускает, что жизнь ещё реже.', hiddenBecause: 'вода подо льдом или в породе могла бы приютить микробов, но на Земле такого зарождения не видно, и шанс узнать не из чего.', conditionsHold: 'условия', ofSamples: 'выборок', yes: 'есть', no: 'нет', lostWater: 'нижний край — если учесть воду, потерянную при молодой звезде',
    ifConditions: 'при подходящих условиях', twinModel: 'модель для двойника Земли', ifLife: 'если жизнь уже зародилась', noChance: 'шанс не оцениваем: условий нет', observedNow: 'наблюдается', hiddenLife: 'Подо льдом или в породе',
    level: { life: 'жизнь', photosynthesis: 'кислородный фотосинтез', animals: 'крупные животные' }, readingsLine: 'по прочтениям',
    zone: 'Зона обитаемости', zoneIn: { conservative: 'в консервативной зоне', optimistic: 'только в оптимистичной зоне', outside: 'вне зоны' }, zoneSide: { hot: 'слишком близко', cold: 'слишком далеко' },
    zoneCons: 'консервативная', zoneOpt: 'оптимистичная',
    climates: { temperate: 'умеренный', frozen: 'замёрзший', dry: 'сухой', airless: 'без воздуха', runaway: 'парниковый разгон', envelope: 'газовая оболочка', 'giant-star': 'звезда-гигант' },
    liquid: 'жидкая вода', noLiquid: 'нет жидкой воды', habitable: 'обитаемо',
    ages: 'По возрастам', agesHint: 'Клик по возрасту — смоделировать планету в нём.', levers: 'Что изменит вердикт', apply: 'Применить',
    spread: 'Разброс из погрешностей каталога', spreadNone: 'Разброса нет: в этой сборке GENESIS или у этой планеты нет погрешностей каталога.',
    pigments: 'Пигменты листа', leafNow: 'лето', leafAutumn: 'осень', leafFrost: 'после заморозков', antenna: 'антенна', redEdge: 'красный край',
    oddsTitle: 'Лента жизни: вероятности', oddsNone: 'Вероятностей жизни в этой сборке GENESIS нет.', window: 'Окно для жизни', closedBy: 'закрыл', ageNow: 'планете сейчас',
    gated: 'ворота', hard: 'трудные шаги', gatedWhy: 'Земные сроки типичны, как только среда позволяет шаг (Mills et al. 2025)',
    hardWhy: 'с поправкой на то, что мы есть: медленные шаги остаются возможными (Snyder-Beattie et al. 2021)', byAge: 'к этому возрасту', ever: 'когда-нибудь', when: 'когда, млрд лет (16–84 %)',
    curves: 'Кривые', oddsNote: 'Вероятности из статьи B: каждая стадия ждёт по собственным часам планеты (вода, свет, кислород); два прочтения земной летописи дают вилку ответа.',
    oddsChip: 'при подходящих условиях: шанс, что стадия когда-нибудь наступит, вилка двух прочтений (трудные шаги … ворота)',
    steps: { life: 'жизнь', oxygenic: 'кислородный фотосинтез', oxygen: 'кислород в воздухе', complexCells: 'сложные клетки', animalAir: 'воздух для животных', animals: 'животные', intelligence: 'разум' },
    minds: 'Разум', vsEarth: 'к Земле', habitat: 'Где', ceiling: 'Потолок техники', bodyLine: 'Тело', size: 'размера земного', supportLegs: 'опорных ног', supportForms: ['опорная нога', 'опорные ноги', 'опорных ног'],
    habitatKind: { land: 'суша', sea: 'море', 'under-ice': 'подо льдом', none: 'нигде' },
    rungs: { none: 'нет', tools: 'орудия', fire: 'огонь', metal: 'металл', industry: 'промышленность', astronomy: 'астрономия', spaceflight: 'космос' },
    basis: { physics: 'физика', evidence: 'данные', hypothesis: 'гипотеза', game: 'игровое' },
    atlas: 'Атлас жизни', atlasNone: 'Атласа в этой сборке GENESIS пока нет.', tree: 'Дерево видов', reasons: 'Почему такой', causes: { catastrophe: 'катастрофа', 'habitat lost': 'потеря среды', outcompeted: 'вытеснена' },
    evLevel: { physics: ['Физика', 'следует из измеренных или выведенных условий планеты'], pattern: ['Закономерность', 'сошлось с земными данными, под которые модель не настраивали'], hypothesis: ['Гипотеза', 'вывод нашей модели, проверить его пока нечем'], drawn: ['Дорисовано', 'нужно для картинки, планета этого не задаёт'] },
    evRuns: 'прогонов', evChance: 'случайная модель', evElsewhere: 'другие планеты', evWithin: 'в пределах ×', evPlace: 'ниша занята в',
    evVerdict: { planet: 'Признак говорит об этой планете.', general: 'Признак не случаен, но так было бы и на большинстве планет.', chance: 'Не отличается от случайности: признаком планеты его считать нельзя.', chanceNum: 'Не отличается от случайной планеты.', rule: 'Правила ниши почти не оставляют другого выбора.' },
    evMiss: 'Сверка с Землёй: {n} из {m} не сходится.', evRepaired: 'С земными данными сходится, но только после правки модели, поэтому доказательством не считается.',
    evOutside: 'Планета вне диапазона земных данных: это экстраполяция.', evDrawnRest: 'ни планета, ни модель этого не решают',
    evVariants: 'Кто ещё мог бы здесь жить', evVariantsNote: 'Как часто каждое тело выигрывает эту нишу, если цены модели неточны до ×{x}. Доли говорят об устойчивости выбора внутри модели, а не о вероятности встретить такое существо.',
    levelNeeds: { life: 'жидкая вода на поверхности, не горячее 122 °C', photosynthesis: 'жидкая вода не горячее 122 °C и достаточно света', animals: 'не меньше 2,1 кПа кислорода, если фотосинтез начался так же рано, как на Земле; не больше 5 кПа CO₂ и не горячее 50 °C' },
    surfaceKind: { rocky: 'каменная', 'water-world': 'мир-океан', hycean: 'океан под водородом', envelope: 'газовая оболочка' },
    evShown: 'показан', evLegend: 'Метки', evNoEnsemble: 'Доли прогонов приходят с ансамблем.',
    pending: 'Считаю в фоне…', failed: 'Не вышло', scene: 'Сцена', saveFor: 'Сохранить для живой сцены', sceneCmd: 'Запуск живой сцены',
    open: 'Открыть в окне «Планета»', fauna: 'Животные', flora: 'Растения', noAnimals: 'На этой стадии животных нет.', future: 'Животные с',
    samples: 'выборок; диапазоны под плитками — 16–84 %', waterLeft: 'Воды осталось', gyr: 'млрд лет', ms: 'мс', cached: 'из кэша', error: 'Ошибка', notes: 'Заметки', copy: 'Копировать', copied: 'Скопировано', name: 'Имя', saved: 'Сохранено',
  },
};

function sig(v, digits = 3) {
  if (v === undefined || v === null || !isFinite(v)) return '—';
  if (v === 0) return '0';
  const a = Math.abs(v);
  if (a >= 1e5 || a < 1e-3) return v.toExponential(1);
  return String(Number(v.toPrecision(digits)));
}
const toSlider = (v, min, max) => Math.round(1000 * (Math.log10(v) - Math.log10(min)) / (Math.log10(max) - Math.log10(min)));
const fromSlider = (x, min, max) => Number(Math.pow(10, Math.log10(min) + x / 1000 * (Math.log10(max) - Math.log10(min))).toPrecision(3));

// Keys only the panel uses (never sent to the runtime as part of the planet).
export function exoplanetJobs(request) {
  return {
    timeline: { ...request, timeline: true, background: true },
    spread: { ...request, uncertainty: 64, background: true },
    levers: { ...request, levers: true, background: true },
    atlas: { exoplanet: request, biosphere: 1, minds: 1, ensemble: 1024 },
    odds: { ...request, biosphere: { curves: true }, minds: true, background: true },
    chance: { ...request, odds: true, background: true },
  };
}

// Polls a background job while `params` stays the same: {status, reply, error, ms}.
function useJob(React, studio, opName, params, delayMs) {
  const [state, setState] = React.useState({ status: 'idle' });
  const key = params ? JSON.stringify(params) : '';
  React.useEffect(() => {
    if (!params) { setState({ status: 'idle' }); return undefined; }
    let live = true, timer = 0;
    setState(s => ({ status: 'pending', stale: s.reply }));
    const poll = async () => {
      try {
        const r = await op(studio, opName, params);
        if (!live) return;
        if (r.status === 'ready' || r.status === 'failed') setState(r);
        else timer = setTimeout(poll, 500);
      } catch (e) { if (live) setState({ status: 'failed', error: String(e && e.message || e) }); }
    };
    timer = setTimeout(poll, delayMs || 0);
    return () => { live = false; clearTimeout(timer); };
  }, [key]);
  return state;
}

function JobNote({ h, t, job, none }) {
  if (job.status === 'pending') return h('p', { className: 'genesis-muted', 'data-job': 'pending' }, t.pending);
  if (job.status === 'failed') return h('p', { className: 'genesis-muted', 'data-job': 'failed', title: job.error }, none || (t.failed + ': ' + job.error));
  return null;
}

function Badge({ h, kind, value, text }) {
  return h('span', { className: 'genesis-badge', ['data-' + kind]: value }, text);
}

// The planet at every age: one cell per age, coloured by stage of life, the current age marked.
function AgesStrip({ h, t, job, current, onSeek }) {
  const steps = job.status === 'ready' ? job.reply.timeline || [] : [];
  if (!steps.length) return h(JobNote, { h, t, job });
  return h('div', null,
    h('div', { className: 'genesis-ages' }, steps.map(s => {
      const on = current !== undefined && Math.abs(s.ageGyr - current) < 0.05;
      return h('button', { key: s.ageGyr, className: 'genesis-age' + (on ? ' is-selected' : ''), 'data-age': s.ageGyr,
        style: { borderBottomColor: STAGE_COLOR[s.verdict.stage] || '#555' }, onClick: () => onSeek(s.ageGyr),
        title: `${s.ageGyr} ${t.gyr}: ${t.climates[s.verdict.climate] || s.verdict.climate}, ${t.stage[s.verdict.stage] || s.verdict.stage}, ${sig(s.surfaceC)} °C` },
        h('b', null, sig(s.ageGyr)), h('span', null, sig(s.surfaceC, 2) + '°'), h('i', null, t.stageShort[s.verdict.stage] || s.verdict.stage));
    })),
    h('p', { className: 'genesis-muted genesis-ages-hint' }, t.agesHint));
}

function LeversView({ h, t, job, apply, ui }) {
  const Button = ui.StudioButton || 'button';
  const levers = job.status === 'ready' ? job.reply.levers : null;
  if (!levers) return h(JobNote, { h, t, job });
  return h('div', null,
    levers.baseline ? h('p', { className: 'genesis-muted' }, W.why(levers.baseline)) : null,
    h('ul', { className: 'genesis-levers' }, (levers.changes || []).map((c, i) => h('li', { key: i, 'data-lever': c.key },
      h('b', null, c.key === 'atmosphere' ? t.retained : (t[c.key] || c.key) + ' ' + sig(c.from) + ' → ' + sig(c.to)), ' ',
      h(Badge, { h, kind: 'stage', value: c.stage, text: (t.climates[c.climate] || c.climate) + ' · ' + (t.stage[c.stage] || c.stage) }), ' ',
      EXO_KEYS.some(k => k[0] === c.key) || c.key === 'atmosphere'
        ? h(Button, { onClick: () => apply(c.key, c.key === 'atmosphere' ? 'retained' : c.to) }, t.apply) : null,
      h('div', { className: 'genesis-muted' }, W.why(c.because))))));
}

function SpreadView({ h, t, job }) {
  const u = job.status === 'ready' ? job.reply.uncertainty : null;
  if (job.status === 'failed' || (job.status === 'ready' && !u)) return h('p', { className: 'genesis-muted', 'data-job': 'none', title: job.error || '' }, t.spreadNone);
  if (!u) return h(JobNote, { h, t, job });
  const bar = (shares, names, colors) => h('div', { className: 'genesis-share' }, Object.entries(shares || {}).filter(([, v]) => v > 0).map(([k, v]) =>
    h('span', { key: k, style: { flexGrow: v, background: colors[k] || '#666' }, title: `${names[k] || k}: ${Math.round(v / 10)} %` }, v >= 120 ? (names[k] || k) + ' ' + Math.round(v / 10) + '%' : '')));
  const climateColor = { temperate: '#3f8a4f', frozen: '#4a7ab0', dry: '#a08040', airless: '#666', runaway: '#b04a3a', envelope: '#7a5aa0' };
  // The 16-84 % range of each number sits under its climate tile; here the shares of verdicts.
  return h('div', { 'data-job': 'ready' },
    bar(u.climatePermille, t.climates, climateColor),
    h('div', { className: 'genesis-muted' }, t.conditionsShare), bar(u.stagePermille, t.stageShort, STAGE_COLOR),
    u.samples ? h('p', { className: 'genesis-muted' }, u.samples + ' ' + t.samples) : null);
}

// ---- the odds of life and minds (exoplanet `biosphere` and `minds`, paper B) ---------------------
const STEPS = ['life', 'oxygenic', 'oxygen', 'complexCells', 'animalAir', 'animals', 'intelligence'];
const STEP_COLOR = { life: '#7a6aa8', oxygenic: '#3f8a4f', oxygen: '#4a8fb0', complexCells: '#b08a3a', animalAir: '#5aa0a0', animals: '#c08a2e', intelligence: '#d0573a' };
const pct = v => (v === undefined || v === null ? '—' : v >= 0.995 ? '>99 %' : v >= 0.1 ? Math.round(v * 100) + ' %' : v >= 0.001 ? sig(v * 100, 2) + ' %' : '<0.1 %');

// Probability of each stage by age, one line per step (curves of the chosen reading), the
// window of liquid water shaded and the planet's age marked.
function OddsChart({ h, t, hyp, window: w, atGyr }) {
  const rows = (hyp && hyp.curves) || [];
  if (!rows.length) return null;
  const W = 640, H = 150, L = 34, R = 8, T = 8, B = 20;
  const maxAge = Math.min(20, Math.max(2, (w && w.endGyr ? w.endGyr * 1.15 : 20)));
  const x = a => L + (Math.min(a, maxAge) / maxAge) * (W - L - R), y = p => T + (1 - p) * (H - T - B);
  const parts = [];
  if (w) parts.push(h('rect', { key: 'w', x: x(w.onsetGyr || 0), y: T, width: Math.max(0, x(w.endGyr || maxAge) - x(w.onsetGyr || 0)), height: H - T - B, fill: 'rgba(90,160,220,0.08)' }));
  for (const p of [0, 0.5, 1]) parts.push(h('line', { key: 'g' + p, x1: L, x2: W - R, y1: y(p), y2: y(p), stroke: 'var(--aiverse-border, #3a3f46)', strokeWidth: 1 }),
    h('text', { key: 'gt' + p, x: 2, y: y(p) + 3, fontSize: 9, fill: 'var(--aiverse-muted, #888)' }, Math.round(p * 100) + '%'));
  for (let a = 0; a <= maxAge; a += maxAge > 10 ? 4 : maxAge > 4 ? 2 : 1)
    parts.push(h('text', { key: 'a' + a, x: x(a) - 4, y: H - 6, fontSize: 9, fill: 'var(--aiverse-muted, #888)' }, String(a)));
  STEPS.forEach((step, k) => {
    const pts = rows.filter(r => r[0] <= maxAge).map(r => `${x(r[0]).toFixed(1)},${y(r[k + 1]).toFixed(1)}`).join(' ');
    parts.push(h('polyline', { key: step, points: pts, fill: 'none', stroke: STEP_COLOR[step], strokeWidth: step === 'intelligence' || step === 'animals' ? 2.2 : 1.4, 'data-step': step },
      h('title', null, t.steps[step])));
  });
  if (atGyr) parts.push(h('line', { key: 'now', x1: x(atGyr), x2: x(atGyr), y1: T, y2: H - B, stroke: 'var(--aiverse-accent, #6aa7ff)', strokeWidth: 1.5, strokeDasharray: '3 2' }));
  return h('div', null,
    h('svg', { className: 'genesis-odds-chart', viewBox: `0 0 ${W} ${H}`, width: '100%', height: H, role: 'img' }, parts),
    h('div', { className: 'genesis-legend genesis-muted' }, STEPS.map(s => h('span', { key: s }, h('i', { className: 'genesis-swatch-line', style: { background: STEP_COLOR[s] } }), t.steps[s])),
      h('span', null, t.gyr)));
}

function OddsView({ h, React, t, job }) {
  const [reading, setReading] = React.useState('hard');
  const b = job.status === 'ready' ? job.reply.biosphere : null;
  if (!b) return h(JobNote, { h, t, job, none: job.status === 'failed' ? t.oddsNone : null });
  const hyps = b.hypotheses || [];
  const by = name => hyps.find(x => x.name === name) || { steps: [] };
  const w = b.window || {};
  const step = (name, k) => by(name).steps.find(s => s.step === k) || {};
  const when = s => s.medianGyr === undefined ? '—' : sig(s.medianGyr, 2) + ' (' + sig(s.lowGyr, 2) + '–' + sig(s.highGyr, 2) + ')';
  return h('div', { 'data-odds': 'ready' },
    h('p', { className: 'genesis-muted' }, t.window + ': ' + sig(w.onsetGyr, 2) + ' – ' + (w.endGyr ? sig(w.endGyr, 3) : '>20') + ' ' + t.gyr +
      (w.closedBy && !/^none/.test(w.closedBy) ? ' · ' + t.closedBy + ' ' + (t.climates[w.closedBy] || w.closedBy) : '') + ' · ' + t.ageNow + ' ' + sig(b.atGyr, 3) + ' ' + t.gyr),
    h('table', { className: 'genesis-odds' },
      h('thead', null, h('tr', null, h('th', null, ''),
        h('th', { colSpan: 3, title: t.gatedWhy }, t.gated), h('th', { colSpan: 3, title: t.hardWhy }, t.hard)),
        h('tr', null, h('th', null, ''), [t.byAge, t.ever, t.when, t.byAge, t.ever, t.when].map((c, i) => h('th', { key: i }, c)))),
      h('tbody', null, STEPS.map(k => h('tr', { key: k, 'data-step': k },
        h('td', null, h('i', { className: 'genesis-swatch-line', style: { background: STEP_COLOR[k] } }), t.steps[k]),
        h('td', null, pct(step('gated', k).byAge)), h('td', null, pct(step('gated', k).ever)), h('td', { className: 'genesis-muted' }, when(step('gated', k))),
        h('td', null, pct(step('hard', k).byAge)), h('td', null, pct(step('hard', k).ever)), h('td', { className: 'genesis-muted' }, when(step('hard', k))))))),
    h('div', { className: 'genesis-toolbar' }, t.curves + ':',
      ['gated', 'hard'].map(r => h('label', { key: r, className: 'genesis-check' },
        h('input', { type: 'radio', name: 'genesis-reading', checked: reading === r, 'data-reading': r, onChange: () => setReading(r) }), t[r]))),
    h(OddsChart, { h, t, hyp: by(reading), window: w, atGyr: b.atGyr }),
    h('p', { className: 'genesis-muted' }, t.oddsNote));
}

// ---- the honest chance of life (exoplanet `odds`): conditions and the chance kept apart ----------
// Conditions are a share of samples (a pair: the low end counts the water lost under the young
// star); the chance is only ever a range "if the conditions hold", and the assumption that sets
// its low end is always on screen. No single overall life percent is shown anywhere.
const sh = v => Math.round(100 * v) + ' %';
const share = (lo, hi, n, t) => n > 1 ? (lo === undefined || sh(lo) === sh(hi) ? sh(hi) : sh(lo).replace(' %', '') + '–' + sh(hi)) + ' ' + t.ofSamples : hi >= 0.5 ? t.yes : t.no;
const range = r => r ? (pct(r.low) === pct(r.high) ? pct(r.high) : pct(r.low).replace(' %', '') + ' – ' + pct(r.high)) : '—';
export function oddsRange(odds) {
  const ever = ['gated', 'hard'].map(k => odds && odds[k] && odds[k].ever).filter(v => typeof v === 'number');
  return ever.length ? range({ low: Math.min(...ever), high: Math.max(...ever) }) : '—';
}

function ChanceView({ h, t, job }) {
  const o = job.status === 'ready' ? job.reply.odds : null;
  if (!o) return h(JobNote, { h, t, job, none: job.status === 'failed' ? t.chanceNone : null });
  const row = l => h('div', { key: l.level, className: 'genesis-chance-row', 'data-level': l.level, title: l.text || '' },
    h('div', null, h('b', null, t.level[l.level] || l.level), h('span', { className: 'genesis-muted', title: l.needs }, ' · ' + ((t.levelNeeds && t.levelNeeds[l.level]) || l.needs))),
    l.observed ? h('div', null, h('span', { className: 'genesis-chip', 'data-observed': 'true' }, t.observedNow)) : null,
    h('div', { 'data-conditions': l.conditionsLow + '-' + l.conditions },
      t.conditionsHold + ': ' + share(l.conditionsLow, l.conditions, o.samples, t) +
      (o.samples > 1 && l.conditionsLow < l.conditions ? ' (' + t.lostWater + ')' : '')),
    l.given ? h('div', { 'data-given': 'true' }, (l.observed ? t.twinModel : t.ifConditions) + ': ', h('b', { className: 'genesis-chance' }, range(l.given)),
      l.givenLife ? h('span', { className: 'genesis-muted' }, ' · ' + t.ifLife + ': ' + range(l.givenLife)) : null,
      (l.readings || []).length ? h('span', { className: 'genesis-muted' }, ' · ' + t.readingsLine + ' ' +
        l.readings.map(r => (t[r.name] || r.name) + ' ' + range(r)).join(', ')) : null)
      : h('div', { className: 'genesis-muted' }, t.noChance));
  return h('div', { 'data-chance': 'ready' },
    (o.levels || []).map(row),
    o.hidden ? h('div', { className: 'genesis-chance-row', 'data-level': 'hidden' },
      h('b', null, t.hiddenLife), h('div', { className: 'genesis-muted' }, t.conditionsHold + ': ' + share(undefined, o.hidden.conditions, o.samples, t) + ' · ' + (o.hidden.given == null && t.hiddenBecause || o.hidden.because))) : null,
    h('p', { className: 'genesis-assumption', 'data-assumption': 'true', title: o.assumption }, h('b', null, t.originAssumed + ': '), (/^How often life begins/.test(o.assumption || '') && t.assumptionText) || o.assumption),);
}

// Habitable zone (Kopparapu edges, `zone` key): two bands in stellar flux and the planet's dot.
function ZoneView({ h, t, zone }) {
  if (!zone || !zone.conservative) return null;
  const c = zone.conservative, o = zone.optimistic || c;
  const hi = Math.max(o.innerFluxEarth, zone.fluxEarth) * 1.4, lo = Math.min(o.outerFluxEarth, zone.fluxEarth) / 1.4;
  const W = 640, H = 34, x = f => 8 + (Math.log(hi / f) / Math.log(hi / lo)) * (W - 16);
  const band = (b, fill, key) => h('rect', { key, x: x(b.innerFluxEarth), y: 6, width: x(b.outerFluxEarth) - x(b.innerFluxEarth), height: 14, fill, rx: 3 },
    h('title', null, (key === 'c' ? t.zoneCons : t.zoneOpt) + ': ' + sig(b.innerAU, 3) + '–' + sig(b.outerAU, 3) + ' AU · ' + b.innerEdge + ' / ' + b.outerEdge));
  return h('div', { 'data-zone': zone.in },
    h('svg', { viewBox: `0 0 ${W} ${H}`, width: '100%', height: H, role: 'img', className: 'genesis-zone' },
      band(o, 'rgba(90,170,110,0.25)', 'o'), band(c, 'rgba(90,170,110,0.6)', 'c'),
      h('circle', { cx: x(zone.fluxEarth), cy: 13, r: 5, fill: 'var(--aiverse-accent, #6aa7ff)', stroke: '#fff', strokeWidth: 1 }),
      h('text', { x: 8, y: 31, fontSize: 9, fill: 'var(--aiverse-muted, #888)' }, '← ' + t.zoneSide.hot),
      h('text', { x: W - 8, y: 31, fontSize: 9, textAnchor: 'end', fill: 'var(--aiverse-muted, #888)' }, t.zoneSide.cold + ' →')),
    h('p', { className: 'genesis-muted' }, (t.zoneIn[zone.in] || zone.in) + (zone.side ? ' (' + (t.zoneSide[zone.side] || zone.side) + ')' : '') +
      ' · ' + unit(sig(zone.semiMajorAU, 3) + ' AU') + ' · S = ' + sig(zone.fluxEarth, 3) + ' S⊕ · ' + t.zoneCons + ' ' + unit(sig(c.innerAU, 3) + '–' + sig(c.outerAU, 3) + ' AU')));
}

function MindsView({ h, t, job }) {
  const m = job.status === 'ready' ? job.reply.minds : null;
  if (!m) return job.status === 'ready' ? null : h(JobNote, { h, t, job, none: job.status === 'failed' ? t.oddsNone : null });
  const row = name => {
    const o = m[name] || {};
    return h('tr', { key: name, 'data-reading': name }, h('td', null, t[name] + (m.reading === name ? ' *' : '')),
      h('td', null, pct(o.byAge)), h('td', null, pct(o.ever)), h('td', null, o.vsEarth === undefined ? '—' : sig(o.vsEarth, 2) + '×'),
      h('td', { className: 'genesis-muted' }, o.medianGyr === undefined ? '—' : sig(o.medianGyr, 2) + ' ' + t.gyr));
  };
  const body = m.body || {};
  return h('div', { 'data-minds': m.ceiling || 'none' },
    h('table', { className: 'genesis-odds' },
      h('thead', null, h('tr', null, h('th', null, ''), [t.byAge, t.ever, t.vsEarth, t.when].map((c, i) => h('th', { key: i }, c)))),
      h('tbody', null, row('hard'), row('gated'))),
    h('p', null, h('b', null, t.habitat + ': '), (t.habitatKind[m.habitat] || m.habitat || '—'), m.habitatWhy ? h('span', { className: 'genesis-muted' }, ' — ' + W.why(m.habitatWhy)) : null),
    h('p', null, h('b', null, t.ceiling + ': '), t.rungs[m.ceiling] || m.ceiling || '—',
      m.stoppedBy ? h('span', { className: 'genesis-muted' }, ' — ' + W.why(m.stoppedBy)) : null,
      m.atGyr ? h('span', { className: 'genesis-muted' }, ' · ' + t.minds + ' ~' + sig(m.atGyr, 2) + ' ' + t.gyr) : null),
    (m.ladder || []).length ? h('ol', { className: 'genesis-ladder' }, m.ladder.map(r => h('li', { key: r.rung, 'data-passed': r.passed ? '1' : '0' },
      h('b', null, (r.passed ? '✓ ' : '✗ ') + (t.rungs[r.rung] || r.rung)), ' ', h('span', { className: 'genesis-muted' }, W.why(r.because) + (r.basis ? ' [' + (t.basis[r.basis] || r.basis) + ']' : ''))))) : null,
    body.sense ? h('p', { className: 'genesis-muted' }, t.bodyLine + ': ' + [body.sizeVsEarth !== undefined ? sig(body.sizeVsEarth, 2) + '× ' + t.size : null,
      body.supportLegs !== undefined ? count(body.supportLegs, t.supportLegs, t.supportForms) : null, W.why(body.sense), body.visionNm ? unit(Math.round(body.visionNm[0]) + '–' + Math.round(body.visionNm[1]) + ' nm') : null, W.why(body.days)].filter(Boolean).join(' · ')) : null);
}

// The atlas (method `atlas`, another GENESIS thread): tree of species and the reasons for each trait.
// How well each trait is argued (atlas `ensemble`, src/Ensemble.h, src/Evidence.h, docs/evidence.md):
// a label per reason, the share of runs against the null models, other bodies for the niche.
const EV_COLOR = { physics: '#2b6cb0', pattern: '#23805a', hypothesis: '#a86400', drawn: '#6f7572' };
const NUMERIC_TRAIT = { size: 1.6, height: 1.6, eyes: 1.25, proportions: 1.25, colour: 0 };
const permille = v => Math.round(v / 10) + ' %';
function EvLabel({ h, t, level }) {
  const [name, why] = t.evLevel[level] || [level, ''];
  return h('span', { className: 'genesis-ev-label', 'data-level': level, title: why, style: { '--ev': EV_COLOR[level] || '#888' } }, name);
}
function EvidenceLine({ h, t, r }) {
  const e = r.evidence;
  if (!e) return null;
  const say = [];
  if (e.share !== undefined && e.share !== null) {
    if (r.trait === 'place') say.push(t.evPlace + ' ' + permille(e.share) + ' ' + t.evRuns + ' · ' + t.evElsewhere + ' ' + permille(e.elsewhere) + '.');
    else {
      const num = r.trait in NUMERIC_TRAIT;
      say.push(permille(e.share) + ' ' + t.evRuns + (num && NUMERIC_TRAIT[r.trait] ? ' (' + t.evWithin + NUMERIC_TRAIT[r.trait] + ')' : '') +
        (num ? '' : ' · ' + t.evChance + ' ' + permille(e.chance)) + ' · ' + t.evElsewhere + ' ' + permille(e.elsewhere) + '.');
      const v = e.verdict === 'chance' && num ? t.evVerdict.chanceNum : t.evVerdict[e.verdict];
      if (v) say.push(v);
    }
  }
  const rows = e.rows || [];
  if (rows.length && e.level !== 'pattern' && rows.some(x => !x.agrees)) say.push(t.evMiss.replace('{n}', rows.filter(x => !x.agrees).length).replace('{m}', rows.length));
  if (rows.some(x => x.agrees && x.repaired)) say.push(t.evRepaired);
  if (e.outsideEarth) say.push(t.evOutside);
  const mark = r.trait === 'place' || r.trait in NUMERIC_TRAIT ? e.elsewhere : e.chance;
  return h('div', { className: 'genesis-ev', 'data-verdict': e.verdict || '' },
    e.share !== undefined && e.share !== null ? h('div', { className: 'genesis-ev-bar', role: 'img', 'aria-label': permille(e.share) },
      h('i', { style: { width: e.share / 10 + '%', background: EV_COLOR[e.level] } }),
      mark !== undefined ? h('u', { style: { left: 'calc(' + mark / 10 + '% - 1px)' } }) : null) : null,
    say.length ? h('div', { className: 'genesis-muted' }, say.join(' ')) : null);
}
function VariantsView({ h, t, sp, spread }) {
  const vs = sp.variants || [];
  if (!vs.length) return null;
  return h('div', { className: 'genesis-variants' },
    h('h4', null, t.evVariants),
    h('p', { className: 'genesis-muted' }, t.evVariantsNote.replace('{x}', sig(spread / 100, 2))),
    h('ul', null, vs.map(v => h('li', { key: v.topology, className: v.shown ? 'is-shown' : '', 'data-share': v.share },
      h('b', null, permille(v.share)), ' ', W.variant(sp, v),
      v.shown ? h('span', { className: 'genesis-chip' }, t.evShown) : null))));
}

function AtlasView({ h, React, studio, t, job }) {
  const [pick, setPick] = React.useState(null);
  const a = job.status === 'ready' ? job.reply : null;
  if (!a) return h(JobNote, { h, t, job, none: job.status === 'failed' ? t.atlasNone : null });
  const tree = a.tree || [], species = a.species || [], forms = a.forms || [];
  const kids = new Map();
  for (const n of tree) { const p = n.parent ?? null; if (!kids.has(p)) kids.set(p, []); kids.get(p).push(n); }
  const node = n => h('li', { key: n.id, 'data-kind': n.kind },
    h('span', { className: 'genesis-tree-node' + (n.species && pick === n.species ? ' is-selected' : ''), onClick: () => n.species && setPick(n.species) },
      W.node(n, n.species ? species.find(s => s.id === n.species) : null, a.claim === 'observed'), n.kind === 'extinct' ? ' †' : '',
      n.cause && n.cause !== 'alive' ? h('i', { className: 'genesis-muted' }, ' · ' + ((t.causes && t.causes[n.cause]) || n.cause)) : null,
      n.odds ? h('span', { className: 'genesis-chip genesis-odds-chip', 'data-odds': n.odds.step, title: t.oddsChip },
        oddsRange(n.odds)) : null),
    kids.has(n.id) ? h('ul', null, kids.get(n.id).map(node)) : null);
  const roots = tree.filter(n => n.parent === undefined || n.parent === null || !tree.some(m => m.id === n.parent));
  const sp = species.find(s => s.id === pick) || species.find(s => s.kingdom === 'animal') || species[0];
  const form = sp && forms.find(f => f.id === (sp.mesh || sp.form));
  return h('div', { className: 'genesis-atlas', 'data-job': 'ready' },
    h('div', { className: 'genesis-atlas-cols' },
      h('div', null, h('h4', null, t.tree), h('ul', { className: 'genesis-tree' }, roots.map(node))),
      sp ? h('div', null,
        h('h4', null, W.title(sp)),
        sp.kingdom === 'animal' && form && form.vector ? h(MeshView, { h, React, studio, t: meshText(studio, sp.group), plan: { niche: sp.group, vector: form.vector } }) : null,
        h('h4', null, t.reasons),
        h('div', { className: 'genesis-legend genesis-muted' }, t.evLegend + ':', Object.keys(t.evLevel).map(k => h(EvLabel, { key: k, h, t, level: k }))),
        h('ul', { className: 'genesis-reasons' }, (sp.reasons || []).map((r, i) => h('li', { key: i, 'data-trait': r.trait },
          r.evidence ? h(EvLabel, { h, t, level: r.evidence.level }) : null, ' ',
          h('b', null, W.trait(r.trait) + (r.value !== undefined && !(r.trait === 'colour' && /^rgb /.test(r.value)) ? ': ' + W.value(r) : '')),
          r.trait === 'colour' && /^rgb /.test(r.value) ? h('span', { className: 'genesis-swatch', title: r.value, style: { background: rgb(r.value.split(' ').slice(1, 4).map(Number)) } }) : null, ' — ', W.ru(r.because),
          h(EvidenceLine, { h, t, r })))),
        sp.drawn && sp.drawn.length ? h('p', { className: 'genesis-muted', 'data-drawn': 'true' }, h(EvLabel, { h, t, level: 'drawn' }), ' ', t.evDrawnRest + ': ' + sp.drawn.map(W.drawn).join(', ') + '.') : null,
        h(VariantsView, { h, t, sp, spread: (a.evidence && a.evidence.ensemble && a.evidence.ensemble.spreadPercent) || 200 })) : null));
}

// Leaf pigments under this star and air (biochemistry.leaf, src/Pigment.h): reflectance 400-1150 nm,
// the antenna, reaction centre and red edge, and the summer, autumn and frost colours.
function LeafPigments({ h, t, leaf }) {
  const SW = 300, H = 90, x = nm => 10 + (nm - 400) / 750 * (SW - 20), y = r => H - 14 - r / 600 * (H - 24);
  const pts = (leaf.reflectance || []).map((r, i) => x(400 + 50 * i).toFixed(1) + ',' + y(r).toFixed(1)).join(' ');
  const mark = (nm, c) => h('line', { x1: x(nm), x2: x(nm), y1: 4, y2: H - 14, stroke: c, strokeDasharray: '3 3' });
  const sw = (c, label) => h('span', { className: 'genesis-chip' }, h('span', { className: 'genesis-swatch', style: { background: rgb(c) } }), ' ' + label);
  return h('div', { className: 'genesis-pigments', 'data-look': leaf.look },
    h('h4', null, t.pigments + ': ' + W.colour(leaf.look)),
    h('svg', { viewBox: '0 0 ' + SW + ' ' + H, width: '100%', style: { maxWidth: 420 } },
      h('rect', { x: x(400), y: H - 12, width: x(700) - x(400), height: 5, fill: 'url(#genesis-visible)' }),
      h('defs', null, h('linearGradient', { id: 'genesis-visible' }, ['#7a2cff', '#2c5cff', '#22c8c8', '#3fd13f', '#f2e02a', '#ff8a1f', '#e3261b'].map((c, i) => h('stop', { key: i, offset: (i / 6 * 100) + '%', stopColor: c })))),
      h('polyline', { points: pts, fill: 'none', stroke: 'currentColor', strokeWidth: 2 }),
      mark(leaf.peakNm, '#c0392b'), mark(leaf.coreNm, '#8e44ad'), mark(leaf.redEdgeNm, '#7f8c8d')),
    h('div', { className: 'genesis-understood' },
      sw(leaf.leafColor, t.leafNow), sw(leaf.autumnColor, t.leafAutumn), sw(leaf.chillColor, t.leafFrost),
      h('span', { className: 'genesis-chip' }, t.antenna + ' ' + unit(leaf.peakNm + ' nm') + ' · ' + t.redEdge + ' ' + unit(leaf.redEdgeNm + ' nm') + ' · O₃ ' + leaf.ozoneDu + ' DU')));
}

function meshText(studio, group) {
  const tw = TEXT[studio.locale() === 'ru' ? 'ru' : 'en'];
  return { ...tw, niche: { ...tw.niche, [group]: tw.niche[group] || group || '' } };
}

function ExoplanetWindow({ studio }) {
  const React = studio.React, h = React.createElement, ui = studio.ui || {};
  const lang = studio.locale() === 'ru' ? 'ru' : 'en';
  const t = EXO_TEXT[lang], tw = TEXT[lang];
  W = words(lang);
  LANG = lang;
  const Button = ui.StudioButton || 'button', Select = ui.StudioSelect || 'select';
  const saved = (() => { try { return JSON.parse(studio.storage.get('exoplanet') || 'null'); } catch { return null; } })();
  const [request, setRequest] = React.useState(saved || { planet: 'trappist-1e' });
  const [catalogue, setCatalogue] = React.useState([]);
  const [reply, setReply] = React.useState(null);
  const [world, setWorld] = React.useState(null);
  const [timing, setTiming] = React.useState(null);
  const [error, setError] = React.useState('');
  const [selected, setSelected] = React.useState('grazer');
  const [areaM, setAreaM] = React.useState(500);
  const [population, setPopulation] = React.useState(null);
  const [name, setName] = React.useState('planet');
  const [savedAs, setSavedAs] = React.useState('');
  const [copied, setCopied] = React.useState(false);
  const [settled, setSettled] = React.useState(null);
  const flight = React.useRef({ running: false, next: null, seen: new Set() });

  React.useEffect(() => {
    op(studio, OPS.exoplanet, { catalogue: true }).then(c => setCatalogue(c.planets || [])).catch(e => setError(String(e && e.message || e)));
  }, []);

  const run = React.useCallback(params => {
    const f = flight.current;
    f.next = params;
    if (f.running) return;
    (async () => {
      f.running = true;
      while (f.next) {
        const p = f.next;
        f.next = null;
        const key = JSON.stringify(p);
        const t0 = performance.now();
        try {
          const r = await op(studio, OPS.exoplanet, p);
          // Animal plans with morphospace vectors for the 3D drafts (world reads the same planet).
          const w = r.verdict && r.verdict.stage === 'animals' ? await op(studio, OPS.world, { exoplanet: p, summary: true }).catch(() => null) : null;
          setTiming({ ms: Math.round(performance.now() - t0), cached: f.seen.has(key) });
          f.seen.add(key);
          setReply(r);
          setWorld(w);
          setError('');
        } catch (e) { setError(String(e && e.message || e)); }
      }
      f.running = false;
    })();
  }, []);
  const key = JSON.stringify(request);
  React.useEffect(() => {
    run(request);
    studio.storage.set('exoplanet', key);
    const timer = setTimeout(() => setSettled(request), 600);   // slow jobs wait until the sliders rest
    return () => clearTimeout(timer);
  }, [key]);

  const jobs = settled ? exoplanetJobs(settled) : null;
  const ages = useJob(React, studio, OPS.exoplanet, jobs && jobs.timeline);
  const spread = useJob(React, studio, OPS.exoplanet, jobs && jobs.spread);
  const levers = useJob(React, studio, OPS.exoplanet, jobs && jobs.levers);
  const atlas = useJob(React, studio, OPS.atlas, jobs && jobs.atlas);
  const odds = useJob(React, studio, OPS.exoplanet, jobs && jobs.odds);
  const chance = useJob(React, studio, OPS.exoplanet, jobs && jobs.chance);

  const entry = catalogue.find(c => c.id === request.planet);
  const derived = (reply && reply.derived) || {};
  const set = (k, v) => setRequest(r => {
    const n = { ...r, [k]: v };
    for (const s of EXO_STALE[k] || []) if (entry && entry.measured[s] !== undefined) n[s] = null;
    return n;
  });
  const unset = k => setRequest(r => { const n = { ...r }; delete n[k]; for (const s of EXO_STALE[k] || []) delete n[s]; return n; });
  const valueOf = k => request[k] !== undefined && request[k] !== null ? request[k]
    : k === 'atAgeGyr' ? (derived.atAgeGyr || derived.ageGyr || { value: 4.6 }).value
    : derived[k] && k !== 'waterOceans' ? derived[k].value : EXO_DEFAULTS[k];

  const slider = ([k, min, max, step, scale, , format]) => {
    const v = valueOf(k);
    const pinned = request[k] !== undefined;
    const src = derived[k] && derived[k].source;
    const pos = scale === 'log' ? toSlider(Math.max(min, Math.min(max, v ?? min)), min, max) : Math.max(min, Math.min(max, v ?? min));
    return h('div', { key: k, className: 'genesis-slider' + (pinned ? ' is-pinned' : '') },
      h('label', { htmlFor: 'exo-' + k, title: derived[k] && derived[k].how }, t[k], !pinned && src ? h('i', { className: 'genesis-src', 'data-source': src, title: t[src] }) : null),
      h('input', { id: 'exo-' + k, type: 'range', min: scale === 'log' ? 0 : min, max: scale === 'log' ? 1000 : max, step: scale === 'log' ? 1 : step, value: pos, 'data-key': k,
        onChange: e => set(k, scale === 'log' ? fromSlider(Number(e.target.value), min, max) : Number(Number(e.target.value).toFixed(3))) }),
      h('span', { className: 'genesis-value' }, format(v)),
      h('button', { className: 'genesis-reset', title: tw.reset, disabled: !pinned, onClick: () => unset(k) }, '↺'));
  };
  const group = g => h('section', { key: g, className: 'genesis-group' }, h('h3', null, t[g]), EXO_KEYS.filter(k => k[5] === g).map(slider));

  const measuredSurface = entry && SURFACE_KEYS.some(k => entry.measured[k] !== undefined);
  const physicsOnly = measuredSurface && SURFACE_KEYS.every(k => entry.measured[k] === undefined || request[k] === null);
  const header = h('div', { className: 'genesis-toolbar' },
    h('label', null, t.planet, ' ', h(Select, { value: request.planet || '', 'data-key': 'planet',
      onChange: e => setRequest(e.target.value ? { planet: e.target.value } : customFrom(reply)) },
      h('option', { value: '' }, t.custom), catalogue.map(c => h('option', { key: c.id, value: c.id }, W.planet(c.name))))),
    entry ? h('span', { className: 'genesis-muted' }, entry.reference) : null,
    h('label', { className: 'genesis-check' }, h('input', { type: 'checkbox', checked: request.atmosphere === 'retained', 'data-key': 'atmosphere',
      onChange: e => e.target.checked ? set('atmosphere', 'retained') : unset('atmosphere') }), t.retained),
    measuredSurface ? h('label', { className: 'genesis-check' }, h('input', { type: 'checkbox', checked: physicsOnly, 'data-key': 'physics-only',
      onChange: e => setRequest(r => { const n = { ...r }; for (const k of SURFACE_KEYS) if (entry.measured[k] !== undefined) { if (e.target.checked) n[k] = null; else delete n[k]; } return n; }) }),
      t.physicsOnly) : null);

  const v = reply && reply.verdict;
  const verdict = v ? h('div', { className: 'genesis-status' },
    h('b', { className: 'genesis-exo-name' }, W.planet(reply.name)),
    h(Badge, { h, kind: 'stage', value: v.stage, text: (v.claim === 'observed' && t.stageObserved[v.stage]) || t.stage[v.stage] || v.stage }),
    h(Badge, { h, kind: 'climate', value: v.climate, text: t.climates[v.climate] || v.climate }),
    h('span', { className: 'genesis-chip' }, (t.surfaceKind && t.surfaceKind[v.surface]) || v.surface),
    h('span', { className: 'genesis-chip' }, v.liquidWater ? t.liquid : t.noLiquid),
    h('span', { className: 'genesis-chip' }, t.habitable + ' ' + Math.round(v.habitablePermille / 10) + ' %'),
    timing ? h('span', { className: 'genesis-timing' }, timing.ms + ' ' + t.ms + (timing.cached ? ' · ' + t.cached : '')) : null) : null;

  const spreadQ = spread.status === 'ready' && spread.reply.uncertainty ? spread.reply.uncertainty.quantities || {} : {};
  const climate = reply ? h('section', null, h('h3', null, t.climate),
    h('div', { className: 'genesis-facts' }, CLIMATE.filter(([k]) => derived[k]).map(([k, fmt]) => h('div', { key: k, className: 'genesis-factbox', 'data-fact': k, title: derived[k].how || '' },
      h('span', { className: 'genesis-muted' }, k === 'waterOceans' ? t.waterLeft : t[k] || k, h('i', { className: 'genesis-src', 'data-source': derived[k].source, title: t[derived[k].source] })),
      h('b', null, fmt(derived[k].value)),
      spreadQ[k] ? h('span', { className: 'genesis-muted genesis-range' }, fmt(spreadQ[k].low) + ' … ' + fmt(spreadQ[k].high)) : null))),
    h('div', { className: 'genesis-legend genesis-muted' }, ['observed', 'derived', 'assumed'].map(s => h('span', { key: s }, h('i', { className: 'genesis-src', 'data-source': s }), t[s])))) : null;

  const why = reply ? h('section', null, h('h3', null, t.why),
    h('ul', { className: 'genesis-why' }, (reply.why || []).map((w, i) => h('li', { key: i, 'data-topic': w.topic },
      h('b', null, W.topic(w.topic)), ' ', W.why(w.because),
      (w.links || []).length ? h('span', { className: 'genesis-muted' }, ' [' + (w.sources || []).length + ']') : null))),
    (reply.notes || []).length ? h('ul', { className: 'genesis-muted' }, reply.notes.map((n, i) => h('li', { key: i }, W.why(n)))) : null) : null;

  const bio = reply && reply.biochemistry;
  const biochemistry = bio ? h('section', null, h('h3', null, t.biochemistry),
    h('p', null, h('b', null, W.liquid(bio.solvent)), bio.speculative ? ' ?' : '', ' · ', W.why(bio.chemistry || '')),
    h('div', { className: 'genesis-understood' }, t.habitats + ': ', (bio.habitats || []).map((x, i) => h('span', { key: i, className: 'genesis-chip', title: W.why(x.because) },
      W.where(x.where) + ' · ' + W.liquid(x.solvent) + (x.speculative ? ' ?' : '') + (x.temperatureC !== undefined ? ' · ' + sig(x.temperatureC, 2) + ' °C' : '')))),
    bio.leaf ? h(LeafPigments, { h, t, leaf: bio.leaf }) : null) : null;

  const life = reply && reply.life;
  const plantCards = life && life.plants ? life.plants.map(p => h('div', { key: p.layer, className: 'genesis-card' + (p.viable ? '' : ' is-off'), 'data-layer': p.layer },
    h('div', { className: 'genesis-card-title' }, tw.layer[p.layer] || p.layer), h(PlantSketch, { h, plan: p }),
    h('div', { className: 'genesis-card-text' }, p.viable ? W.plan(p.description) : tw.notViable),
    h('div', { className: 'genesis-card-facts' }, fact(h, false, tw.height + ' ' + metres(p.heightMm)), h('span', { className: 'genesis-swatch', style: { background: rgb(p.leafColor) } })))) : [];
  const animalCards = life && life.animals ? life.animals.map(p => h('button', { key: p.niche, className: 'genesis-card' + (p.viable ? '' : ' is-off') + (selected === p.niche ? ' is-selected' : ''),
    'data-niche': p.niche, onClick: () => setSelected(p.niche) },
    h('div', { className: 'genesis-card-title' }, tw.niche[p.niche] || p.niche), h(AnimalSketch, { h, plan: p }),
    h('div', { className: 'genesis-card-text' }, p.viable ? W.plan(p.description) : tw.notViable),
    h('div', { className: 'genesis-card-facts' }, fact(h, false, count(2 * p.legPairs, tw.legs, tw.legForms)), fact(h, false, metres(p.lengthMm)), fact(h, false, mass(p.massMg))))) : [];
  const meshPlan = world && (world.bodyPlans || []).find(p => p.niche === selected && p.viable);
  const futureAge = derived.animalsFromAgeGyr && derived.animalsFromAgeGyr.value <= 20 && reply.future && reply.future.verdict.stage === 'animals' ? derived.animalsFromAgeGyr.value : null;
  const lifeView = life ? h('section', { className: 'genesis-cards' }, h('h3', null, t.life),
    life.microbes ? h('p', null, h('b', null, t.microbes + ': '), [life.microbes.where, life.microbes.energy, life.microbes.look].filter(Boolean).map(W.why).join(' · ')) : null,
    (life.biomes || []).length ? h('div', { className: 'genesis-share' }, life.biomes.map(b => h('span', { key: b.kind, style: { flexGrow: b.areaPpm, background: `hsl(${(b.kind.length * 47) % 360},35%,38%)` },
      title: `${W.biome(b.kind)}: ${sig(b.areaPpm / 1e4, 2)} %` }, b.areaPpm > 120000 ? W.biome(b.kind) : ''))) : null,
    plantCards.length ? h('div', null, h('h4', null, t.flora), h('div', { className: 'genesis-grid' }, plantCards)) : null,
    h('h4', null, t.fauna),
    animalCards.length ? h('div', { className: 'genesis-top' }, h(MeshView, { h, React, studio, t: tw, plan: meshPlan }), h('div', { className: 'genesis-grid' }, animalCards))
      : h('p', { className: 'genesis-muted' }, t.noAnimals, futureAge ? ' ' + t.future + ' ' + sig(futureAge) + ' ' + t.gyr + '.' : '',
        futureAge ? [' ', h(Button, { key: 'f', 'data-action': 'future', onClick: () => set('atAgeGyr', Number(Math.min(14, futureAge + 0.5).toFixed(1))) }, '→ ' + sig(Math.min(14, futureAge + 0.5)) + ' ' + t.gyr)] : null)) : null;

  const guard = f => async () => { try { await f(); setError(''); } catch (e) { setError(String(e && e.message || e)); } };
  const populate = guard(async () => setPopulation(await op(studio, OPS.populate, { exoplanet: request, areaM, save: true, name })));
  const save = guard(async () => { const r = await op(studio, OPS.exoplanet, { ...request, saveAs: name }); setSavedAs(r.saved); });
  const command = savedAs ? `GENESIS_SCENE_EXOPLANET=${savedAs} genesis_wild` : `genesis_wild '${JSON.stringify({ exoplanet: request })}'`;
  const copy = async () => { try { await navigator.clipboard.writeText(command); setCopied(true); } catch { setCopied(false); } };
  const scene = h('section', { className: 'genesis-populate' }, h('h3', null, t.scene),
    h('div', { className: 'genesis-toolbar' },
      h('label', null, t.name, ' ', h('input', { value: name, className: 'genesis-number', 'data-key': 'name',
        onChange: e => setName(e.target.value.toLowerCase().replace(/[^a-z0-9-]/g, '-').slice(0, 48) || 'planet') })),
      h('label', null, tw.area, ' ', h('input', { type: 'number', min: 50, max: 10000, step: 50, value: areaM, className: 'genesis-number',
        onChange: e => setAreaM(Math.max(50, Math.min(10000, Math.round(Number(e.target.value) || 500)))) }), unit(' m')),
      h(Button, { variant: 'primary', 'data-action': 'populate', onClick: populate }, tw.populate),
      h(Button, { 'data-action': 'save-planet', onClick: save }, t.saveFor)),
    population ? h('p', null, population.spawn.agents + ' ' + tw.agents + ', ' + population.spawn.plants + ' ' + tw.plants +
      (population.saved ? ' · ' + t.saved + ' ' + population.saved : '')) : null,
    h('div', { className: 'genesis-toolbar genesis-code' }, h('span', null, t.sceneCmd),
      h('input', { readOnly: true, value: command, className: 'genesis-code-text genesis-command', 'data-key': 'command', onFocus: e => e.target.select() }),
      h(Button, { onClick: copy }, copied ? t.copied : t.copy)));

  return h('div', { className: 'genesis-planet genesis-exoplanet' },
    h('header', null, h('h2', null, t.title), h('p', { className: 'genesis-muted' }, t.subtitle)),
    header,
    h('div', { className: 'genesis-columns' },
      h('div', { className: 'genesis-controls' }, ['star', 'orbit', 'body', 'volatiles'].map(group)),
      h('div', { className: 'genesis-results' },
        error ? h('div', { className: 'genesis-error' }, t.error + ': ' + error) : null,
        verdict, climate,
        h('section', null, h('h3', null, t.ages), h(AgesStrip, { h, t, job: ages, current: request.atAgeGyr, onSeek: a => set('atAgeGyr', a) })),
        h('section', null, h('h3', null, t.spread), h(SpreadView, { h, t, job: spread })),
        reply && reply.zone ? h('section', null, h('h3', null, t.zone), h(ZoneView, { h, t, zone: reply.zone })) : null,
        h('section', { className: 'genesis-chance-section' }, h('h3', null, t.chance), h(ChanceView, { h, t, job: chance })),
        lifeView,
        h('section', { className: 'genesis-odds-section' }, h('h3', null, t.oddsTitle), h(OddsView, { h, React, t, job: odds })),
        h('section', { className: 'genesis-minds-section' }, h('h3', null, t.minds), h(MindsView, { h, t, job: odds })),
        h('section', null, h('h3', null, t.atlas), h(AtlasView, { h, React, studio, t, job: atlas })),
        h('section', null, h('h3', null, t.levers), h(LeversView, { h, t, job: levers, ui, apply: set })),
        why, biochemistry, scene)));
}

// "Custom planet" starts from the numbers on screen, without the catalogue id.
export function customFrom(reply) {
  const out = { name: 'Custom' };
  const d = (reply && reply.derived) || {};
  for (const k of ['starTemperatureK', 'starLuminositySun', 'starMassSun', 'semiMajorAU', 'massEarth', 'radiusEarth'])
    if (d[k]) out[k] = Number(d[k].value.toPrecision(4));
  if (!out.starTemperatureK) Object.assign(out, { starTemperatureK: 5772, starLuminositySun: 1, starMassSun: 1, semiMajorAU: 1, massEarth: 1, radiusEarth: 1 });
  return out;
}

export function activate(studio) {
  const render = Window => props => {
    if (props && props.projectPath) projectPath = props.projectPath;
    return studio.React.createElement(Window, { studio, key: (props && props.projectPath) || '' });
  };
  studio.windows.register('planet', render(PlanetWindow));
  studio.windows.register('exoplanet', render(ExoplanetWindow));
  studio.log.info('planet and exoplanet panels ready');
}

export function deactivate() {}
