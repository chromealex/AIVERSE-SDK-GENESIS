// Who can live on a world of «Собрать свою систему», in the words of the page. The model says how far life may go there (verdict.stage of docs/exoplanet.md),
// the ground what grows on it (plants of globe.json), the scene which animals its numbers give (docs/alien-systems.md). A variant, not a forecast.
//
//   GenesisLife.story(reply, info)   {stage, lines: [[text, numbers]], advice: [text, numbers] | null}: how far life goes, why no further, what to change
//   GenesisLife.plants(info)         [[text, numbers]]: what grows there, tallest first
(root => {
'use strict';
const PLANTS_FROM = 1.5, LIFE_FROM = .7;      // Gyr on the Earth's clock (docs/exoplanet.md)
const value = (r, k) => r.derived[k] ? r.derived[k].value : null;
function story(r, info) {
  const { climate, stage, surface } = r.verdict, age = value(r, 'ageGyr'), T = (value(r, 'surfaceK') || 0) - 273.15, pa = value(r, 'pressurePa') || 0, co2 = (value(r, 'carbonDioxidePpm') || 0) / 1e6 * pa, say = (lines, advice = null) => ({ stage, lines, advice });
  if (surface === 'envelope') return say([['У газовой планеты нет ни суши, ни моря: жить негде.']], ['Поищите жизнь на её спутниках']);
  if (climate === 'giant-star') return say([['Звезда состарилась и раздулась: рядом с ней не выжить.']], ['Уменьшите возраст звезды']);
  if (T > 1100) return say([['Камень здесь расплавлен: жить негде.']]);
  if (climate === 'runaway') return say([['Слишком жарко: море выкипело, а без жидкой воды жизни нет.']], ['Отодвиньте от звезды']);
  const under = stage === 'subsurface' ? [['Под льдом и в породе могли бы жить микробы, но их не увидеть.']] : [];
  if (climate === 'airless') return say([['Атмосферы почти нет, и вода на поверхности не держится.'], ...under], ['Добавьте атмосферы, а маленькому телу и размера']);
  if ((climate === 'dry' || climate === 'frozen') && !(value(r, 'waterOceans') > 1e-6)) return say([['Воды почти нет, а без неё жизни нет.']], ['Добавьте воды']);
  if (climate === 'frozen') return say([['Вся вода замёрзла: ни леса, ни звери здесь не выживут.'], ...under], ['Придвиньте планету ближе к звезде или сделайте атмосферу плотнее']);
  if (climate === 'dry') return say([['Воды почти нет, а без неё жизни нет.'], ...under], ['Добавьте воды']);
  if (stage === 'none') return age < .1 ? say([['Планете всего {n} млн лет. На Земле первая жизнь появилась примерно через 0,7 млрд лет.', { n: Math.round(age * 1e3), w: Math.round(age * 1e5) }]], ['Увеличьте возраст звезды']) : age < LIFE_FROM ? say([['Планете всего {n} млрд лет. На Земле первая жизнь появилась примерно через 0,7 млрд лет.', { n: age, e: age * 10 }]], ['Увеличьте возраст звезды']) : say([['Вода есть, но здесь {n} °C: горячее, чем выдерживает любая известная жизнь.', { n: Math.round(T) }]], ['Отодвиньте от звезды']);
  if (stage === 'microbial') return age < PLANTS_FROM ? say([['Здесь могли бы жить микробы. Для растений рано: планете {n} млрд лет, а на Земле им понадобилось полтора.', { n: age, e: age * 10 }]], ['Увеличьте возраст звезды']) : say([['Здесь могли бы жить микробы. Растениям не хватает света.']], ['Придвиньте планету ближе к звезде']);
  const bare = info && !(info.plants || {}).canopy && !(info.plants || {}).ground ? [['На суше пусто: растения могут жить только в воде.']] : [];
  // What helps by the model's own clock of oxygen: warmth, which also buries the carbon dioxide, and time.
  const sooner = [T > 35 ? 'Увеличьте возраст звезды' : 'Придвиньте планету ближе к звезде или увеличьте возраст звезды'];
  if (stage === 'plants') return co2 > 5000 ? say([['Растения здесь могут жить, а крупные животные нет: в атмосфере слишком много углекислого газа.'], ...bare], sooner) : T > 45 ? say([['Растения здесь могут жить, а животным слишком жарко.'], ...bare], ['Отодвиньте от звезды']) : say([['Растения здесь могут жить, а крупным животным не хватает кислорода.'], ...bare], sooner);
  return say(bare.length ? [['Условия допускают животных'], ...bare] : [['Условия допускают леса и крупных животных.']]);
}
function plants(info) {
  const { canopy, ground, aquatic } = info && info.plants || {}, shares = info && info.shares || {}, out = [], n = m => +m.toPrecision(m < 10 ? 1 : 2);
  if (canopy && shares.trees > .002) out.push([canopy.heightM >= 4 ? 'Деревья высотой до {n} м' : 'Кусты высотой до {n} м', { n: n(canopy.heightM) }]);
  if (ground) out.push([ground.habit === 'mat' ? 'Ковёр из мхов и лишайников' : 'Травы высотой до {n} см', { n: n(ground.heightM * 100) }]);
  if (aquatic) out.push(['Водоросли в море', {}]);
  return out;
}
const api = { story, plants }; if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.GenesisLife = api;
})(typeof self !== 'undefined' ? self : this);
