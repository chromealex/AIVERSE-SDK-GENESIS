// GENESIS planet panel for AIVERSE Studio (trusted UI module of the `genesis` Studio plugin).
//
// Window "planet": sliders for the planet's numbers. Every change runs genesis_world
// (about 10 ms, cached by request in the native module) and redraws the five animal
// body plans and four plant layers at once, with what changed since the last run.
// A selected animal gets a draft 3D mesh from genesis_form_mesh: the C++ mesher runs
// on a background worker (2-9 s) and its results are cached by plan vector, so only
// niches whose plan changed are meshed again. "Populate map" calls genesis_populate
// and writes genesis/<name>.population.json into the project.
//
// Uses only Studio's React and UI library (no bundled React) and studio.invoke.

const OPS = { world: 'genesis_world', mesh: 'genesis_form_mesh', populate: 'genesis_populate', catalog: 'genesis_catalog', share: 'genesis_share', describe: 'genesis_describe' };

// Planet sliders: key, min, max, step, unit, group. Values not in the world reply
// (CO2, day, tilt) are sent only once the designer moves them.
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
    result: { applied: 'applied', lethal: 'not viable', 'no-species': 'niche empty', later: 'after the rewind point', 'past-end': 'past the end', past: 'too early' },
  },
  ru: {
    title: 'Планета', subtitle: 'GENESIS: меняй планету и смотри, как меняется жизнь',
    preset: 'Пресет', seed: 'Сид', style: 'Стиль', generations: 'Поколений', newWorld: 'Новый мир', reset: 'Сброс',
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
    populating: 'Заселяю…', extinct: 'Животные вымерли в симуляции; показаны планы, которые выбрала бы эта планета.', warnings: 'Предупреждения', legs: 'ног', wings: 'крыльев', fins: 'плавников', length: 'длина',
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
    result: { applied: 'применено', lethal: 'нежизнеспособно', 'no-species': 'ниша пуста', later: 'после точки перемотки', 'past-end': 'после конца', past: 'слишком рано' },
  },
};

const rgb = c => 'rgb(' + c.map(x => Math.round(Math.max(0, Math.min(1, x)) * 255)).join(',') + ')';
const metres = mm => (mm >= 1000 ? (mm / 1000).toFixed(mm >= 10000 ? 0 : 1) + ' m' : mm >= 10 ? Math.round(mm / 10) + ' cm' : mm + ' mm');
const mass = mg => (mg >= 1e6 ? (mg / 1e6).toFixed(mg >= 1e7 ? 0 : 1) + ' kg' : mg >= 1000 ? Math.round(mg / 1000) + ' g' : mg + ' mg');

async function op(studio, name, params) {
  const reply = await studio.invoke('studio.op', { op: name, params });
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
  const vector = plan && plan.vector;
  const vectorText = vector ? JSON.stringify(vector) : '';
  React.useEffect(() => {
    if (!vector) return undefined;
    let live = true, timer = 0;
    const started = Date.now();
    setState({ status: 'pending' });
    const poll = async () => {
      try {
        const r = await op(studio, OPS.mesh, { vector });
        if (!live) return;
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
    ? `${t.niche[plan.niche]} · ${state.triangles} △ · ${state.waited < 300 ? t.cached : state.ms + ' ' + t.ms}`
    : state.status === 'failed' ? t.meshFailed + ': ' + state.error
    : t.meshPending + (state.queued ? ' (' + state.queued + ' ' + t.meshQueued + ')' : '');
  return h('div', { className: 'genesis-mesh' },
    h('canvas', { ref: canvas, width: 360, height: 240, onPointerDown: down, onPointerMove: move, onPointerUp: up, onPointerLeave: up,
      style: { opacity: state.status === 'ready' ? 1 : 0.25 } }),
    h('div', { className: 'genesis-mesh-label', 'data-status': state.status }, label));
}

// ---- evolution history: timeline strip, rewind, interventions ----------------------------------
const lineHue = id => (id * 137.508) % 360;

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
    parts.push(h('text', { key: 'a' + e, x: x(e) - 8, y: H - 2, fontSize: 9, fill: 'var(--aiverse-muted, #888)' }, String(e)));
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
        ev ? h('span', { className: 'genesis-muted' }, ' — ' + (t.result[ev.result] || ev.result) + (ev.topology ? ' · ' + ev.topology : '')) : null,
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
      PRESETS.map(p => h('option', { key: p, value: p }, p)))),
    h('label', null, t.style, ' ', h(Select, { value: request.style || 'natural', onChange: e => set('style', e.target.value) },
      STYLES.map(p => h('option', { key: p, value: p }, p)))),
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
        h('div', { className: 'genesis-card-text' + (changed.has('description') ? ' is-changed' : '') }, p.viable ? p.description : t.notViable),
        h('div', { className: 'genesis-card-facts' },
          fact(h, changed.has('legPairs'), 2 * p.legPairs + ' ' + t.legs),
          p.wingPairs ? fact(h, changed.has('wingPairs'), 2 * p.wingPairs + ' ' + t.wings) : null,
          p.finPairs ? fact(h, changed.has('finPairs'), 2 * p.finPairs + ' ' + t.fins) : null,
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
        h('div', { className: 'genesis-card-text' + (changed.has('description') ? ' is-changed' : '') }, p.viable ? p.description : t.notViable),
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
        onChange: e => setAreaM(Math.max(50, Math.min(10000, Math.round(Number(e.target.value) || 500)))) }), ' m'),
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
        animals, plants, populationView)));
}

function fact(h, changed, text) { return h('span', { className: 'genesis-fact' + (changed ? ' is-changed' : '') }, text); }

function describeChange(h, t, c) {
  const fmt = v => {
    if (typeof v === 'boolean') return v ? '✓' : t.notViable;
    if (Array.isArray(v)) return h('span', { className: 'genesis-swatch', style: { background: rgb(v) } });
    if (c.field === 'legPairs') return (2 * v) + ' ' + t.legs;
    if (c.field === 'wingPairs') return (2 * v) + ' ' + t.wings;
    if (c.field === 'finPairs') return (2 * v) + ' ' + t.fins;
    if (c.field === 'massMg') return mass(v);
    if (/Mm$/.test(c.field)) return metres(v);
    if (c.field === 'status') return t[v] || v;
    return String(v);
  };
  return h('span', null, fmt(c.from), ' → ', fmt(c.to));
}

export function activate(studio) {
  studio.windows.register('planet', () => studio.React.createElement(PlanetWindow, { studio }));
  studio.log.info('planet panel ready');
}

export function deactivate() {}
