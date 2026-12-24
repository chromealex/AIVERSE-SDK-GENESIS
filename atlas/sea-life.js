/* GENESIS sea life: who lives in the water around the camera. Loaded and driven by sea.js. No dependencies.
 *
 *   Earth only has kinds that live there, by basin, water temperature, depth of the bed and depth in the water.
 *   Ranges are rounded from FishBase, SeaLifeBase and the papers named in docs/sea.md. Animals are models (tools/blender/sea.py), their
 *   places and paths are drawn: a kind shown here lives in such a place, nobody claims it was seen at this very point.
 *
 *   Any other planet has what the model of GENESIS computed for it (globe/sea.json, written by examples/atlas.py): body plan, size, colours
 *   and the seas it lives in. Its models are the plan_* ones, stretched to those numbers; the names say that it is a computation.
 *
 *   What sits on the bed is laid on a grid fixed to the globe, so it is where it was when you come back.
 */
(function () {
"use strict";
const { HEAD, NOISE, SHADE, TEX, EDGE, INNER, HERE, dot, add, len, unit, mulS, cross, clamp, mix, smooth, latOf, lonOf, word } = window.GenesisOrbit.parts;
const TAU = Math.PI * 2, within = (x, a, b) => x >= a && x <= b;

/* ---------- who lives where ------------------------------------------------------------------------------ */
// The basin a place belongs to, as coarse as the ranges below.
function basin(lat, lon) {
  if (lat > 66) return "arctic"; if (within(lat, 30, 46) && within(lon, -6, 36) && !(lat > 43 && lon < 0)) return "med"; if (lat < -60) return "south";
  if (within(lon, 20, 146.9) && !(lat > 30 && lon < 100)) return lon > 100 && !(lat < -10 && lon < 130) || lat > 30 ? "pacific" : "indian";
  if (lon > 146.9 || lon < -100 || (lon < -84 && lat < 14) || (lon < -78 && lat < 8.5) || (lon < -67 && lat < 8)) return "pacific"; return "atlantic";
}
const VENTS = [["ТАГ", 26.14, -44.83], ["Лаки-Страйк", 37.29, -32.28], ["Восточно-Тихоокеанское поднятие", 9.83, -104.29], ["Индевор", 47.95, -129.1], ["Галапагосский рифт", .8, -86.2]];
const west = e => e.basin === "pacific" || e.basin === "indian", oceans = e => e.basin !== "med" && e.basin !== "arctic", atl = e => e.basin === "atlantic";
// model, name, Latin, motion, [rate of the stroke, its size], speed m/s, how it goes about, [shallowest, deepest] in the water, [least, most] above the bed or null, how many, where
const S = (model, name, latin, move, stroke, speed, way, deep, off, n, where) => ({ model, name, latin, move, stroke, speed, way, deep, off, n, where });
const SWIM = [
  S("bluetang", "Синий хирург", "Paracanthurus hepatus", 1, [5, .5], .5, "roam", [2, 40], [.4, 4], 6, e => west(e) && e.reef > .35),
  S("idol", "Мавританский идол", "Zanclus cornutus", 1, [4, .5], .4, "roam", [3, 60], [.4, 4], 3, e => west(e) && e.reef > .3),
  S("sergeant", "Рыба-сержант", "Abudefduf saxatilis", 1, [6, .6], .5, "school", [1, 15], [.6, 5], 34, e => atl(e) && e.reef > .25),
  S("sergeant", "Рыба-сержант", "Abudefduf vaigiensis", 1, [6, .6], .5, "school", [1, 15], [.6, 5], 34, e => west(e) && e.reef > .25),
  S("reefshark", "Серая рифовая акула", "Carcharhinus amblyrhynchos", 1, [2.2, .8], .9, "cruise", [3, 90], [1, 14], 2, e => west(e) && e.reef > .2 && e.bed > 7),
  S("turtle", "Зелёная черепаха", "Chelonia mydas", 5, [1.5, 1], .5, "cruise", [1, 40], [.8, 30], 1, e => oceans(e) && e.sst > 20 && e.bed < 200),
  S("manta", "Гигантская манта", "Mobula birostris", 3, [1.3, 1], 1.3, "cruise", [2, 120], [3, 4e3], 1, e => oceans(e) && e.sst > 23 && e.bed > 14),
  S("tuna", "Желтопёрый тунец", "Thunnus albacares", 1, [7, .5], 3, "school", [2, 150], [8, 9e3], 14, e => oceans(e) && e.sst > 21 && e.bed > 120),
  S("blueshark", "Синяя акула", "Prionace glauca", 1, [2, .9], 1, "cruise", [2, 300], [10, 9e3], 1, e => e.basin !== "arctic" && e.sst > 9 && e.bed > 150),
  S("dolphin", "Афалина", "Tursiops truncatus", 2, [5, .8], 2.6, "school", [.8, 30], [1.5, 9e3], 5, e => e.basin !== "arctic" && e.sst > 11 && e.bed > 12),
  S("humpback", "Горбатый кит", "Megaptera novaeangliae", 2, [.8, 1], 1.6, "cruise", [4, 150], [5, 9e3], 1, e => e.basin !== "med" && e.bed > 45),
  S("spermwhale", "Кашалот", "Physeter macrocephalus", 2, [.8, 1], 1.7, "cruise", [6, 1300], [25, 9e3], 1, e => e.basin !== "arctic" && e.bed > 900),
  S("sardine", "Европейская сардина", "Sardina pilchardus", 1, [9, .7], .9, "school", [4, 90], [2, 200], 420, e => (e.basin === "med" || atl(e) && e.lon > -32) && within(e.lat, 14, 62) && within(e.sst, 9, 24) && e.bed < 400),
  S("sardine", "Тихоокеанская сардина", "Sardinops sagax", 1, [9, .7], .9, "school", [4, 90], [2, 200], 420, e => west(e) && within(e.sst, 10, 23) && Math.abs(e.lat) < 58 && e.bed < 400),
  S("cod", "Атлантическая треска", "Gadus morhua", 1, [3, .6], .5, "school", [5, 420], [.5, 14], 9, e => (atl(e) || e.basin === "arctic" && within(e.lon, -60, 60)) && e.lat > 40 && e.sst < 15 && e.bed < 500),
  S("moonjelly", "Ушастая аурелия", "Aurelia aurita", 4, [2.2, 1], .06, "drift", [1, 60], [1, 200], 9, e => (atl(e) || e.basin === "med") && within(e.sst, 5, 24) && e.bed < 250),
  S("hatchetfish", "Рыба-топорик", "Argyropelecus aculeatus", 1, [6, .5], .12, "roam", [200, 900], [30, 9e3], 7, e => e.basin !== "arctic" && e.bed > 350),
  S("lanternfish", "Светящийся анчоус", "Benthosema glaciale", 1, [7, .7], .3, "school", [250, 1100], [20, 9e3], 60, e => atl(e) && e.lat > 25 || e.basin === "med"),
  S("lanternfish", "Светящийся анчоус", "Myctophum punctatum", 1, [7, .7], .3, "school", [250, 1000], [20, 9e3], 60, e => atl(e) && within(e.lat, 0, 25)),
  S("lanternfish", "Светящийся анчоус", "Diaphus", 1, [7, .7], .3, "school", [250, 1000], [20, 9e3], 60, e => west(e) && Math.abs(e.lat) < 55),
  S("oarfish", "Сельдяной король", "Regalecus glesne", 1, [1.6, .35], .4, "cruise", [150, 1000], [30, 9e3], 1, e => e.basin !== "arctic" && e.sst > 13 && e.bed > 400 && e.luck < .3),
  S("vampire", "Адский вампир", "Vampyroteuthis infernalis", 7, [1.1, 1], .1, "drift", [600, 1500], [100, 9e3], 2, e => oceans(e) && Math.abs(e.lat) < 45 && e.bed > 900),
  S("squid", "Гигантский кальмар", "Architeuthis dux", 9, [1.2, 1], .7, "cruise", [400, 1000], [60, 9e3], 1, e => e.basin !== "arctic" && e.bed > 700 && e.luck > .45),
  S("crownjelly", "Перифилла", "Periphylla periphylla", 4, [1.1, 1], .07, "drift", [500, 2800], [20, 9e3], 3, e => e.basin !== "med" && e.bed > 600),
  S("atolla", "Атолла", "Atolla wyvillei", 4, [1.6, 1], .05, "drift", [600, 4500], [40, 9e3], 4, e => e.basin !== "med" && e.bed > 800),
  S("anglerfish", "Чёрный удильщик", "Melanocetus johnsonii", 1, [1.3, .4], .05, "drift", [900, 3000], [60, 9e3], 1, e => oceans(e) && Math.abs(e.lat) < 60 && e.bed > 1200),
  S("rattail", "Абиссальный макрурус", "Coryphaenoides armatus", 1, [1.8, .7], .15, "roam", [2000, 4900], [.2, 3], 3, e => e.basin !== "med" && e.basin !== "arctic"),
  S("dumbo", "Осьминог-гримпотевтис", "Grimpoteuthis", 7, [1.2, 1], .09, "drift", [1000, 5500], [.5, 6], 1, e => oceans(e)),
  S("tripodfish", "Рыба-тренога", "Bathypterois grallator", 0, [0, 0], 0, "stand", [900, 4700], [.32, .33], 2, e => oceans(e) && within(e.lat, -27, 45) && !(e.basin === "pacific" && e.lon < -100)),
  S("seapig", "Морская свинья (голотурия)", "Scotoplanes", 8, [.6, 1], .004, "walk", [1200, 5900], [.028, .03], 14, e => oceans(e)),
  S("isopod", "Гигантский изопод", "Bathynomus giganteus", 8, [2, 1], .02, "walk", [310, 2300], [.05, .055], 5, e => atl(e) && e.lon < -40 && within(e.lat, -15, 40)),
  S("snailfish", "Марианский морской слизень", "Pseudoliparis swirei", 1, [3, .6], .12, "roam", [6200, 8100], [.1, 1.2], 6, e => within(e.lat, 10, 18) && within(e.lon, 140, 149)),
  S("amphipod", "Бокоплав хирондиллея", "Hirondellea gigas", 8, [6, 1], .08, "walk", [6000, 11000], [.012, .05], 60, e => e.basin === "pacific" && e.lon > 120),
  S("ventshrimp", "Креветка-римикарис", "Rimicaris exoculata", 8, [5, 1], .05, "walk", [1700, 4100], [.012, .3], 160, e => atl(e) && e.vent && e.lat < 37),
];
// model, name, Latin, motion, sway, tiles of the globe's grid (m), share of cells, size range, [shallowest, deepest] bed, may tilt with the slope, where it takes hold: (h: {reef, rock, up}, e) -> chance
const B = (model, name, latin, move, sway, grid, share, size, deep, tilt, holds) => ({ model, name, latin, move, sway, grid, share, size, deep, tilt, holds, still: true });
const reefy = (h, k = 1) => smooth(.35, .75, h.reef) * smooth(.45, .75, h.up) * k, soft = h => smooth(.35, .12, h.rock) * smooth(.85, .95, h.up);
const SIT = [
  B("staghorn", "Акропора", "Acropora cervicornis", 0, 0, 2.2, .55, [.6, 1.5], [2, 25], .5, (h, e) => atl(e) && reefy(h)),
  B("staghorn", "Акропора", "Acropora muricata", 0, 0, 1.9, .62, [.6, 1.6], [2, 25], .5, (h, e) => west(e) && reefy(h)),
  B("tablecoral", "Столовая акропора", "Acropora hyacinthus", 0, 0, 3.4, .55, [.6, 1.7], [2, 22], .35, (h, e) => west(e) && reefy(h)),
  B("braincoral", "Лабиринтовый коралл", "Pseudodiploria strigosa", 0, 0, 3.6, .6, [.5, 2.0], [2, 35], .8, (h, e) => atl(e) && reefy(h)),
  B("braincoral", "Коралл-мозговик", "Platygyra daedalea", 0, 0, 4.4, .5, [.4, 1.6], [2, 30], .8, (h, e) => west(e) && reefy(h)),
  B("seafan", "Веер Венеры", "Gorgonia ventalina", 6, .10, 2.6, .55, [.6, 1.6], [2, 20], .2, (h, e) => atl(e) && reefy(h)),
  B("barrelsponge", "Бочкообразная губка", "Xestospongia muta", 0, 0, 7, .4, [.6, 1.5], [10, 120], .2, (h, e) => atl(e) && reefy(h)),
  B("barrelsponge", "Бочкообразная губка", "Xestospongia testudinaria", 0, 0, 9, .35, [.6, 1.4], [5, 50], .2, (h, e) => west(e) && reefy(h)),
  B("anemone", "Великолепная актиния", "Heteractis magnifica", 6, .09, 5.2, .5, [.8, 1.4], [2, 20], .8, (h, e) => west(e) && reefy(h)),
  B("giantclam", "Гигантская тридакна", "Tridacna gigas", 0, 0, 13, .5, [.7, 1.4], [2, 20], .5, (h, e) => west(e) && within(e.lon, 95, 180) && reefy(h)),
  B("seastar", "Синяя морская звезда", "Linckia laevigata", 0, 0, 4.6, .4, [.8, 1.3], [1, 60], 1, (h, e) => west(e) && smooth(.1, .5, h.reef)),
  B("urchin", "Морской ёж-диадема", "Diadema antillarum", 6, .02, 4.4, .45, [.8, 1.3], [1, 25], 1, (h, e) => atl(e) && smooth(.1, .5, h.reef)),
  B("urchin", "Морской ёж-диадема", "Diadema setosum", 6, .02, 4.8, .45, [.8, 1.3], [1, 40], 1, (h, e) => west(e) && smooth(.1, .5, h.reef)),
  B("seagrass", "Посидония", "Posidonia oceanica", 6, .5, .62, .85, [.8, 1.3], [1, 38], .3, (h, e) => e.basin === "med" && soft(h)),
  B("kelp", "Гигантская ламинария (макроцистис)", "Macrocystis pyrifera", 6, .10, 3.4, .55, [.7, 1.25], [5, 32], 0, (h, e) => e.basin === "pacific" && within(e.sst, 7, 20) && (within(e.lat, 27, 60) && within(e.lon, -155, -112) || e.lat < -5 && within(e.lon, -82, -68) || within(e.lat, -56, -38) && e.lon > 144) && smooth(.1, .4, h.rock)),
  B("seapen", "Умбеллула", "Umbellula", 6, .12, 13, .35, [.7, 1.5], [500, 6200], 0, (h, e) => oceans(e) && soft(h)),
  B("smoker", "Чёрный курильщик", "", 0, 0, 9, .6, [.6, 1.5], [1500, 4500], 0, (h, e) => e.vent && Math.exp(-((e.ventM / 45) ** 2))),
  B("riftia", "Рифтия", "Riftia pachyptila", 6, .03, 2.3, .55, [.5, 1.3], [1500, 3600], .2, (h, e) => e.basin === "pacific" && e.vent && e.lat < 28 && Math.exp(-((e.ventM / 38) ** 2))),
];

/* ---------- the seas of a computed planet ------------------------------------------------------------------ */
// plan: the name shown, motion, stroke, how it goes about, how many together, sizes of the model itself (length, height, width), and the axes these mean
const PLANS = {
  plan_finned: { name: "Пловец с плавниками", move: 1, stroke: [5, .55], way: "school", n: 16, of: [1, .25, .18] },
  plan_tentacled: { name: "Мягкотелый пловец со щупальцами", move: 7, stroke: [1.5, .8], way: "drift", n: 3, of: [.645, .33, .33], upright: true },
  plan_radial: { name: "Дрейфующий купол", move: 4, stroke: [1.9, 1], way: "drift", n: 6, of: [.36, 1, 1], bell: true },
  plan_flippered: { name: "Пловец с ластами", move: 5, stroke: [2, .9], way: "cruise", n: 2, of: [1, .246, .232] },
  plan_frond: { name: "Водное растение с перистыми листьями", still: true, sway: .10 }, plan_tuft: { name: "Водная трава", still: true, sway: .32 },
};
const NEAREST = { reef: 40, "coastal-sea": 200, "open-ocean": 1e5 };                                                     // depth of the bed a kind of sea goes down to
function seaOf(biomes, e, lat) { // which of the planet's seas this place belongs to
  let best = null, least = 1e9; for (const b of biomes) { const kind = b.kind === "sea-ice" ? (e.sst < 0 ? 0 : 60) : e.bed > (NEAREST[b.kind] || 1e5) ? 45 : e.bed < (b.kind === "open-ocean" ? 200 : 0) ? 20 : 0, d = Math.abs(lat - b.lat) + kind; if (d < least) { least = d; best = b.id; } } return best;
}
function computed(data) {
  const swim = [], sit = []; for (const l of data.life) {
    const P = PLANS[l.plan]; if (!P || l.share < 100) continue; const share = Math.round(l.share / 10), at = e => l.biomes.includes(e.biome), note = () => word("расчёт модели, такое тело в {n} % прогонов").replace("{n}", share), s = { model: l.plan, name: P.name, latin: l.plan + l.id, note, move: P.move, tint: l.colors, id: l.id };
    if (P.still) { const h = l.height, frond = l.plan === "plan_frond", tall = frond && h > 3; sit.push({ ...s, model: tall ? "plan_tall" : l.plan, move: 6, sway: P.sway, still: true, size: [.55, 1.1], grid: frond ? clamp(h * .32, .8, 4) : clamp(h * .9, .4, 1.2), share: .62 * share / 100, deep: [frond ? Math.max(2, h * .7) : 1, 45], tilt: frond ? .1 : .4, hard: frond, scale: tall ? h / 14 : h, form: [1, 1, 1], holds: (q, e) => at(e) && smooth(.8, .92, q.up) * (frond ? smooth(.05, .35, q.rock) : smooth(.4, .15, q.rock)) }); continue; }
    const k = P.bell ? l.width : l.length / P.of[0], a = clamp(l.height / k / P.of[1], .6, 1.7), b = clamp(l.width / k / P.of[2], .6, 1.7), len0 = clamp(l.length / k / P.of[0], .6, 1.7);
    swim.push({ ...s, stroke: P.stroke, way: P.way, speed: P.move === 1 ? 1.1 * l.length + .1 : P.move === 5 ? .9 * l.length + .2 : .08, deep: [1, 260], off: [.5, 9e3], n: Math.max(1, Math.round(P.n * (.4 + l.share / 1000))), where: at, scale: k, form: P.bell ? [1, len0, 1] : P.upright ? [b, 1, a] : [1, a, b] });
  } return { swim, sit, biomes: data.biomes };
}

/* ---------- drawing ------------------------------------------------------------------------------------------ */
const BEAST_VS = HEAD + `
layout(location=0) in vec4 aP; layout(location=1) in vec3 aN; layout(location=2) in float aK; layout(location=3) in vec2 aT; layout(location=4) in vec4 iA; layout(location=5) in vec4 iB; layout(location=6) in vec4 iC;
uniform mat4 uVP; uniform float uK,uHalf,uLong,uTime,uSurge; uniform vec3 uForm; uniform vec2 uWay; uniform vec3 uFlow; out vec3 vP; out vec3 vN; out vec2 vT; out float vAo; flat out float vK; flat out float vDeep; uniform float uDeep;
void main(){ vec3 p=aP.xyz*uHalf*uForm, n=normalize(aN/uForm); float f=max(aP.w,0.), L=uLong, ph=iB.w, m=uWay.x, A=iC.w*uWay.y; int k=int(aK+.5); vAo=1.; vec3 sway=vec3(0);
  float s=clamp(.5-p.x/L,0.,1.3);
  if(m==1.){ float a=L*A*(.012+.135*s*s), w=ph-s*5.6; p.z+=a*sin(w); n.x+=n.z*(a/L)*5.6*cos(w)*-1.; if(k==1) p.z+=sign(p.z)*f*L*.03*sin(ph*.6+p.x*9.), p.y+=f*L*.02*sin(ph*.6); }
  else if(m==2.){ float a=L*A*(.004+.085*s*s*s), w=ph-s*3.; p.y+=a*sin(w); n.x+=n.y*(a/L)*3.*cos(w)*-1.; if(k==1) p.y+=f*L*.035*sin(ph*.5+.7); }
  else if(m==3.){ if(k==1){ float g=pow(f,.75), w=ph-s*1.6-g*1.1; p.y+=L*A*.21*g*sin(w); float sl=L*A*.21*.75*sin(w)/(uHalf*max(pow(f,.17),.35)); n.z-=n.y*sl*sign(p.z); p.z*=1.-.06*g*(1.+sin(w)); } }
  else if(m==4.){ float q=sin(ph), c=.5+.5*q; if(k==5){ p.xz*=1.-.24*A*f*c; p.y+=uHalf*.10*A*(1.-f)*c; } else if(k==2){ p.xz*=1.-.16*A*c*(1.-f*.5); sway=vec3(sin(ph*.5-f*4.+p.z*30.),0.,cos(ph*.45-f*3.6+p.x*30.))*f*L*.05; } }
  else if(m==5.){ if(k==1){ p.y+=f*f*L*.20*A*sin(ph); p.x+=f*L*.10*A*cos(ph); } else if(k==6) p.y+=f*L*.03*sin(ph+1.); }
  else if(m==7.){ float c=.5+.5*sin(ph); if(k==2){ p.xz*=1.-.30*A*f*c; p.y-=f*L*.05*c; p.xz+=f*f*L*.02*vec2(sin(ph*.7+p.y*20.),cos(ph*.6+p.y*18.)); } if(k==1) p.y+=f*L*.14*sin(ph*2.); }
  else if(m==8.){ if(k==2){ float w=ph+p.x/L*26.+(p.z>0.?3.14:0.); p.x+=f*L*.05*sin(w); p.y+=f*L*.02*max(cos(w),0.); } }
  else if(m==9.){ if(k==2) p.yz+=f*f*L*.018*vec2(sin(ph-f*7.+p.z*3.),cos(ph*.9-f*6.+p.y*3.)); if(k==1) p.y+=f*L*.012*sin(ph*3.+p.x/L*40.); }
  vec3 F=iB.xyz, U=iC.xyz, R=cross(F,U); vec3 q=(F*p.x+U*p.y+R*p.z)*iA.w; q+=(F*sway.x+U*sway.y+R*sway.z)*iA.w;
  if(m==6.){ float g=f*f*uHalf*iA.w*A; q+=uFlow*g*(.55+uSurge*sin(uTime*.9+ph)+.18*sin(uTime*2.3+ph*3.+f*4.)); q+=cross(uFlow,U)*g*.25*sin(uTime*1.3+ph*2.+f*5.); }
  if(m==0.||m==6.) vAo=mix(.45,1.,smoothstep(0.,.45,(p.y/uHalf+.1)));
  vP=iA.xyz+q; vN=F*n.x+U*n.y+R*n.z; vT=aT; vK=aK; vDeep=uDeep*uHalf*iA.w; gl_Position=uVP*vec4(vP*uK,1); }`;
const beastFS = LIT => HEAD + NOISE + `
uniform vec3 uNear;   // lamp and white balance are set for the bed some metres off: an animal close by would burn out, and orange
#define LAMP_NEAR(r) mix(uNear,vec3(1.),smoothstep(.8,14.,r))
in vec3 vP; in vec3 vN; in vec2 vT; in float vAo; flat in float vK; flat in float vDeep; uniform sampler2D uRelief; layout(location=0) out vec4 o; uniform sampler2D uSkin; uniform float uClearJ,uTime,uShine,uTinted; uniform vec3 uMainC,uSecond; uniform vec3 uBehind; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn;
${SHADE}${LIT}
// The height of the skin tilts the normal: scales, folds, suckers. uRelief: rgb height, a 1 - .7 of the light that comes through.
// A step of one in 255 is the grain of the picture itself, not relief: it would draw contour lines on a smooth shell.
vec3 relief(vec3 N){ vec2 z=1./vec2(textureSize(uRelief,0)), g=vec2(texture(uRelief,vT+vec2(z.x,0.)).r-texture(uRelief,vT-vec2(z.x,0.)).r,texture(uRelief,vT+vec2(0.,z.y)).r-texture(uRelief,vT-vec2(0.,z.y)).r);
  g=(g-clamp(g,-.006,.006))/z*.5*vDeep;
  vec3 px=dFdx(vP), py=dFdy(vP), a=cross(py,N), b=cross(N,px); float d=dot(px,a); return normalize(max(abs(d),1e-12)*N-sign(d)*(dot(g,dFdx(vT))*a+dot(g,dFdy(vT))*b)); }
void main(){ vec4 s=texture(uSkin,vT); vec3 a=s.rgb*s.rgb; if(uTinted>0.) a=uMainC*a.r+uSecond*a.g+vec3(a.b);
  a=mix(a,vec3(dot(a,vec3(.2,.6,.2))),.75*smoothstep(0.,14.,uDepth)*smoothstep(200.,90.,uDepth)*smoothstep(.3,.9,1.-a.b/max(a.g,1e-4)));   // yellow in blue light is a dull olive, not a green lamp
  vec3 N=normalize(vN), V=normalize(-vP); if(dot(N,V)<0.) N=-N; float sh=shade(N), thin=(1.-texture(uRelief,vT).a)/.7; N=relief(N);
  vec3 c=lit(a,N,vP,vAo,sh,s.a*.45); float al=1.;
  c+=lit(a,-N,vP,vAo,sh,0.)*thin*.6;                                                        // fins, blades and soft bodies let light through
  { float dusk=smoothstep(40.,220.,uDepth)*smoothstep(900.,600.,uDepth), h=.5+.5*dot(N,uUp), up=dot(reflect(-V,N),uUp), m=.94*min(1.,s.a*1.25)*smoothstep(.14,.42,dot(a,vec3(.3,.4,.3)));
    c*=mix(1.,.22+.78*h*h,dusk);                                                       // in the twilight light comes straight from above: a side gets a quarter of what a back gets, a belly next to nothing
    c=mix(c,uBehind*(.35+2.2*a*a)*exp(2.*up),m*dusk); }                                // silver sides mirror the water around: bright where they face up, dark below
  if(uClearJ>0.&&vK==5.){ float e=1.-abs(dot(N,V)); c=c*.55+lit(a,-N,vP,1.,1.,0.)*.65; al=mix(.42,.95,smoothstep(.2,.95,e))*mix(1.,uClearJ,.5); al=clamp(al+max(a.r-a.g,0.)*1.6,0.,1.); }
  if(uClearJ>0.) c+=uBehind*(1.-al)/max(al,.05);                                        // the lit water one sees through it
  if(vK==4.) c+=a*uShine*(.55+.45*sin(uTime*1.7+vP.x));                                                  // light organs
  o=vec4(c*al,al); }`;
const DARK_FS = HEAD + "void main(){}";

/* ---------- one kind's model -------------------------------------------------------------------------------- */
class Model {
  constructor(life, name) { this.life = life; this.name = name; this.state = "asked"; this.load().catch(e => { this.state = "none"; console.warn("sea-life.js " + name + ":", e.message); }); }
  async load() {
    const base = HERE + "../world/sea/" + this.name, get = async q => { const r = await fetch(base + q); if (!r.ok) throw new Error(r.status); return r; };
    const pic = end => get(end).then(r => r.blob()).then(b => createImageBitmap(b, { premultiplyAlpha: "none", colorSpaceConversion: "none", ...(this.life.v.mobile ? { resizeWidth: 768, resizeHeight: 576 } : {}) }));
    const [bin, img, low] = await Promise.all([get(".bin").then(r => new Response(r.body.pipeThrough(new DecompressionStream("deflate"))).arrayBuffer()), pic(".webp"), pic(".r.webp")]);
    if (this.life.gone) return; const gl = this.life.gl, n = new Uint32Array(bin, 0, 1)[0], h = new DataView(bin); let at = 4 + 12 * n; this.half = h.getFloat32(12, true); this.deep = h.getFloat32(bin.byteLength - 4, true) / this.half; this.levels = [];
    for (let i = 0; i < n; i++) {
      const nv = h.getUint32(4 + i * 12, true), ni = h.getUint32(8 + i * 12, true), vao = gl.createVertexArray(), vb = gl.createBuffer(), ib = gl.createBuffer(); gl.bindVertexArray(vao); gl.bindBuffer(gl.ARRAY_BUFFER, vb); gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(bin, at, nv * 16), gl.STATIC_DRAW);
      if (!i) { const q = new Int16Array(bin, at, nv * 8); let a = 0, b = 0, lo = 0, hi = 0; for (let j = 0; j < nv; j++) { a = Math.min(a, q[j * 8]); b = Math.max(b, q[j * 8]); lo = Math.min(lo, q[j * 8 + 1]); hi = Math.max(hi, q[j * 8 + 1]); } this.long = (b - a) / 32767 * this.half; this.low = lo / 32767 * this.half; this.high = hi / 32767 * this.half; }
      [[0, 4, gl.SHORT, true, 0], [1, 3, gl.BYTE, true, 8], [2, 1, gl.UNSIGNED_BYTE, false, 11], [3, 2, gl.UNSIGNED_SHORT, true, 12]].forEach(([l, c, t, z, o]) => { gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, c, t, z, 16, o); }); at += nv * 16;
      gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ib); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint8Array(bin, at, ni * 2), gl.STATIC_DRAW); at += ni * 2 + 3 & ~3; [4, 5, 6].forEach(l => { gl.enableVertexAttribArray(l); gl.vertexAttribDivisor(l, 1); }); gl.bindVertexArray(null); this.levels.push({ vao, vb, ib, count: ni });
    }
    [this.skin, this.relief] = [img, low].map(i => { const t = this.life.v.texture(i.width, i.height, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, i, { mips: 7 }); i.close(); return t; }); this.state = "ready"; this.life.v.still = false; this.life.v.wake();
  }
  dispose() { const gl = this.life.gl; for (const l of this.levels || []) { gl.deleteVertexArray(l.vao); gl.deleteBuffer(l.vb); gl.deleteBuffer(l.ib); } for (const t of [this.skin, this.relief]) if (t) gl.deleteTexture(t); }
}
const hash = (a, b, c) => { let h = Math.imul(a | 0, 0x9E3779B1) ^ Math.imul(b | 0, 0x85EBCA77) ^ Math.imul(c | 0, 0xC2B2AE3D); h = Math.imul(h ^ h >>> 15, 0x2C1B3C6D); h = Math.imul(h ^ h >>> 12, 0x297A2D39); h ^= h >>> 15; return () => { h = Math.imul(h ^ h >>> 15, 0x2C1B3C6D) + 0x6D2B79F5 | 0; const t = Math.imul(h ^ h >>> 14, h | 61); return ((t ^ t >>> 12) >>> 0) / 4294967296; }; };

class Life {
  constructor(sea) {
    this.sea = sea; this.v = sea.v; this.gl = sea.v.gl; this.models = this.v.beasts = this.v.beasts || new Map(); this.earth = this.v.g.name === "Earth"; this.patches = new Map(); this.herds = new Map(); this.rnd = hash(this.v.g.seed || 1, 7, 9); this.buf = this.gl.createBuffer(); this.clock = 0; this.on = false; this.luck = this.rnd(); this.swims = this.earth ? SWIM : []; this.sits = this.earth ? SIT : []; this.fits3 = new Map(); if (!this.earth) this.ask();
    if (!this.v.programs.beast) { this.v.program("beast", BEAST_VS, beastFS(window.GenesisSea.LIT)); this.v.program("beastDark", BEAST_VS, DARK_FS); }
  }
  async ask() { try { const r = await fetch(this.v.from + "sea.json"); if (!r.ok) return; const l = computed(await r.json()); if (this.gone) return; this.biomes = l.biomes; this.swims = l.swim; this.sits = l.sit; this.patches.clear(); this.v.wake(); } catch (e) { console.warn("sea-life.js sea.json:", e.message); } }
  enter() { this.on = true; this.patches.clear(); this.herds.clear(); this.clock = 0; this.luck = this.rnd(); }
  leave() { this.on = false; this.herds.clear(); if (this.tags) this.tags.style.opacity = 0; }
  dispose() { this.gone = true; for (const m of this.models.values()) m.dispose && m.dispose(); this.models.clear(); this.gl.deleteBuffer(this.buf); if (this.tags) this.tags.remove(); }
  model(name) { let m = this.models.get(name); if (!m) this.models.set(name, m = new Model(this, name)); return m; }
  modelOf(s) { // the model of a kind; that of a computed body is a plan stretched to its numbers
    const m = this.model(s.model); if (!s.scale || m.state !== "ready") return m; let f = this.fits3.get(s); if (!f) { const k = s.scale, [x, y, z] = s.form; f = Object.assign(Object.create(m), { half: m.half * k * Math.max(x, y, z), long: m.long * k * x, low: m.low * k * y, high: m.high * k * y, form: s.form, bare: m.half * k }); this.fits3.set(s, f); } return f;
  }
  get here() { return [this.sea.at[0], this.sea.y, this.sea.at[1]]; }                                                 // east, up from the level of the sea, north of where the dive began

  /* ----- the bed around: height, reef and rock read back from the shader that makes them ----- */
  bedPatch(want) { // tiles of about 35 m; one is asked for at a time
    const v = this.v, sea = this.sea, slow = v.instant || v.o.manual, level = this.level = this.level || Math.round(Math.log2(2 * v.R / 36)), S = 2 ** level, d = sea.dir, q = v.probeTile(d), face = q.q0 && [0, 1, 2, 3, 4, 5].reduce((a, f) => { const t = v.tile(f, 0, 0, 0, null); const n = add(add(t.q0, t.U), t.V); return dot(n, d) > a[1] ? [f, dot(n, d)] : a; }, [0, -9])[0];
    const F = v.tile(face, 0, 0, 0, null), n = add(add(F.q0, F.U), F.V), w = dot(d, n), u = (dot(d, F.U) / w + 1) / 2 * S, y = (dot(d, F.V) / w + 1) / 2 * S, r = want; const list = [];
    for (let i = Math.floor(u - r); i <= Math.floor(u + r); i++) for (let j = Math.floor(y - r); j <= Math.floor(y + r); j++) { if (i < 0 || j < 0 || i >= S || j >= S) continue; const dx = Math.max(i - u, u - i - 1, 0), dy = Math.max(j - y, y - j - 1, 0); if (Math.hypot(dx, dy) < r) list.push([Math.hypot(i + .5 - u, j + .5 - y), i, j]); }
    list.sort((a, b) => a[0] - b[0]); const keep = new Set(), out = []; for (const [, i, j] of list) { const key = face + "/" + i + "/" + j; keep.add(key); let p = this.patches.get(key); if (p && p.h && !this.asking && p.t.on !== undefined && v.lands && p.t.on !== v.landOf(p.t)) p = null; if (!p && (slow || !this.asking)) { p = this.readPatch(face, level, i, j, slow); this.patches.set(key, p); } if (p && p.h) out.push(p); }
    if (this.patches.size > 40) for (const k of this.patches.keys()) if (!keep.has(k)) this.patches.delete(k); return out;
  }
  readPatch(face, level, i, j, slow) {
    const v = this.v, gl = this.gl, t = v.place(v.tile(face, level, i, j, null)), p = { t, i, j, face, h: null, key: hash(i, j, face) }, N = TEX * TEX, was = v.dry; v.dry = true; gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.bindVertexArray(v.empty); gl.viewport(0, 0, TEX, TEX); gl.bindFramebuffer(gl.FRAMEBUFFER, v.scratchF); v.heightPass(t, v.R * t.span / INNER * .82); gl.drawArrays(gl.TRIANGLES, 0, 3); v.dry = was;
    const done = (H, B, C) => { const h = new Float32Array(N), reef = new Uint8Array(N), rock = new Float32Array(N); for (let k = 0; k < N; k++) { h[k] = H[k * 4] + H[k * 4 + 1]; reef[k] = B[k * 4]; rock[k] = C[k * 4 + 2]; } Object.assign(p, { h, reef, rock }); this.settle(p); v.still = false; };
    const read = [[0, gl.FLOAT, Float32Array], [2, gl.UNSIGNED_BYTE, Uint8Array], [3, gl.FLOAT, Float32Array]];
    if (slow) { const r = read.map(([a, type, K]) => { const x = new K(N * 4); gl.readBuffer(gl.COLOR_ATTACHMENT0 + a); gl.readPixels(0, 0, TEX, TEX, gl.RGBA, type, x); return x; }); gl.readBuffer(gl.COLOR_ATTACHMENT0); done(...r); return p; }
    const packs = read.map(([a, type, K]) => { const b = gl.createBuffer(); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, b); gl.bufferData(gl.PIXEL_PACK_BUFFER, N * 4 * K.BYTES_PER_ELEMENT, gl.STREAM_READ); gl.readBuffer(gl.COLOR_ATTACHMENT0 + a); gl.readPixels(0, 0, TEX, TEX, gl.RGBA, type, 0); return b; }); gl.readBuffer(gl.COLOR_ATTACHMENT0); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); this.asking = { p, packs, read, done, N, sync: gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0) }; return p;
  }
  arrive() { const q = this.asking, gl = this.gl; if (!q || gl.getSyncParameter(q.sync, gl.SYNC_STATUS) !== gl.SIGNALED) return; this.asking = null; gl.deleteSync(q.sync); const r = q.packs.map((b, i) => { const x = new q.read[i][2](q.N * 4); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, b); gl.getBufferSubData(gl.PIXEL_PACK_BUFFER, 0, x); gl.deleteBuffer(b); return x; }); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); q.done(...r); }
  // u, v in a patch -> height, slope, what the bed is
  bedIn(p, u, w) { const x = EDGE + clamp(u, 0, 1) * INNER, y = EDGE + clamp(w, 0, 1) * INNER, i = Math.min(TEX - 2, x | 0), j = Math.min(TEX - 2, y | 0), f = x - i, g = y - j, k = j * TEX + i, h = p.h; return mix(mix(h[k], h[k + 1], f), mix(h[k + TEX], h[k + TEX + 1], f), g); }
  dirIn(t, u, w) { return unit(add(add(t.q0, t.U, u * t.span), t.V, w * t.span)); }
  // What sits in this patch: a grid of every kind, one draw of luck per cell, kept if the bed there suits it.
  settle(p) {
    p.sits = []; if (!this.sits.length) return; const v = this.v, t = p.t, e0 = this.place(this.dirIn(t, .5, .5)), size = v.R * t.span * .82, mid = this.bedIn(p, .5, .5); if (mid > -1) return; const thin = v.mobile ? .5 : 1;
    this.sits.forEach((s, si) => {
      if (-mid < s.deep[0] - 12 || -mid > s.deep[1] + 25) return; if (!(s.holds({ reef: 1, rock: s.model === "kelp" || s.hard ? 1 : 0, up: 1 }, { ...e0, ventM: 0 }) > 0)) return; const n = Math.max(1, Math.round(size / s.grid)), r = hash(p.i * 7 + p.face, p.j * 13, si + 1);
      for (let a = 0; a < n; a++) for (let b = 0; b < n; b++) {
        const u = (a + r()) / n, w = (b + r()) / n, luck = r(), k = mix(s.size[0], s.size[1], r() ** 1.6), yaw = r() * TAU, ph = r(), h = this.bedIn(p, u, w), z = -h; if (z < s.deep[0] || z > s.deep[1]) continue;
        const du = 1.2 / INNER, sx = (this.bedIn(p, u + du, w) - this.bedIn(p, u - du, w)) / (2 * du * size), sy = (this.bedIn(p, u, w + du) - this.bedIn(p, u, w - du)) / (2 * du * size), up = 1 / Math.sqrt(1 + sx * sx + sy * sy), at = (EDGE + w * INNER | 0) * TEX + (EDGE + u * INNER | 0), d = this.dirIn(t, u, w);
        const e = e0.vent ? { ...e0, ventM: Math.hypot((latOf(d) - e0.vent[1]) * 111195, (lonOf(d) - e0.vent[2]) * 111195 * Math.cos(latOf(d) * Math.PI / 180)) } : e0; if (luck > s.share * thin * s.holds({ reef: p.reef[at] / 255, rock: p.rock[at], up }, e)) continue;
        const N = unit(add(add(d, unit(t.U), -sx * s.tilt), unit(t.V), -sy * s.tilt)), side = unit(cross(N, Math.abs(N[1]) > .9 ? [1, 0, 0] : [0, 1, 0])), f = add(mulS(side, Math.cos(yaw)), cross(N, side), Math.sin(yaw)); p.sits.push({ s, d, h, k, f, N, ph, luck });
      }
    });
    p.sits.sort((a, b) => a.s.model < b.s.model ? -1 : 1);
  }
  place(dir = this.sea.dir, bed) { // what a kind asks about a place
    const lat = latOf(dir), lon = lonOf(dir), z = -this.sea.y; const e = { lat, lon, basin: basin(lat, lon), bed: bed === undefined ? -(this.sea.bed || -4000) : bed, z, sst: this.sea.surfaceC === undefined ? (this.sea.temperature(0), this.sea.surfaceC) : this.sea.surfaceC, reef: this.reef || 0, luck: this.luck };
    const v = VENTS.find(q => Math.hypot(lat - q[1], (lon - q[2]) * Math.cos(lat * Math.PI / 180)) * 111195 < 400); e.vent = this.earth && v || null; if (this.biomes) e.biome = seaOf(this.biomes, e, this.v.g.locked ? Math.acos(clamp(dot(dir, this.v.sun0), -1, 1)) * 180 / Math.PI - 90 : lat); return e;
  }

  /* ----- those who move ----- */
  bedNear(x, z) { // height of the bed at a place of the dive's own frame
    const sea = this.sea, R = this.v.R, d = unit(add(add(sea.o, sea.oe, x / R), sea.on0, z / R)); for (const p of this.ground || []) { const t = p.t, w = dot(d, p.n || (p.n = v0(t))), u = (dot(d, t.U) / w + 1) / t.span - t.x, y = (dot(d, t.V) / w + 1) / t.span - t.y; if (u >= 0 && u <= 1 && y >= 0 && y <= 1) return this.bedIn(p, u, y); } return sea.bed;
  }
  reach(s, m) { const see = this.sea.sight, far = clamp(m.half * (s.n > 20 ? 60 : 30), s.n > 20 ? 5 : 2.4, see * .62); return this.sea.dark > .5 ? Math.min(far, 5 + m.half * 6) : far; }
  // A place near the camera for a kind: mostly where the camera looks.
  spot(s, m, ahead, r) {
    const sea = this.sea, c = this.here, R = this.reach(s, m), q = r || this.rnd, near = Math.max(m.half * (s.n > 20 ? 5 : 1.9), .8); for (let k = 0; k < 9; k++) {
      const a = sea.head + (ahead ? (q() - .5) * 1.3 : q() * TAU), d = mix(near, R, ahead ? .15 + .5 * q() : Math.sqrt(q())), x = c[0] + Math.sin(a) * d, z = c[2] + Math.cos(a) * d, b = this.bedNear(x, z); let y;
      if (s.way === "walk" || s.way === "stand") y = b + s.off[0]; else { const lo = Math.max(-s.deep[1], b + s.off[0] + m.half * .3), hi = Math.min(-s.deep[0], b + s.off[1], -m.half * .6 - .2); if (lo > hi) continue; y = clamp(c[1] + (ahead ? Math.tan(clamp(sea.el, -.9, .9)) * d : 0) + (q() - .5) * Math.min(d * .6, 14), lo, hi); }
      if (Math.abs(y - c[1]) > sea.sight) continue; return [x, y, z]; } return null;
  }
  fits(s, e) { return e.z > s.deep[0] - 12 && e.z < s.deep[1] + 15 && (s.off[1] > 200 || e.bed - e.z < Math.min(s.off[1] + 22, sight0(this.sea) * .8)) && s.where(e); }
  census(slow) { // once a second: who should be here, who has gone out of sight
    const e = this.place(), c = this.here; let big = 0; for (const s of this.swims) if (this.herds.has(s) && this.modelOf(s).half > 2) big++;
    this.swims.forEach((s, si) => {
      const fits = this.fits(s, e), herd = this.herds.get(s); if (!fits) { if (herd) { herd.gone = true; if (herd.all.every(a => Math.hypot(a.p[0] - c[0], a.p[1] - c[1], a.p[2] - c[2]) > this.sea.sight)) this.herds.delete(s); } return; }
      if (herd) { herd.gone = false; return; } const m = this.modelOf(s); if (m.state !== "ready") return; if (m.half > 2 && s.model !== "manta") { if (big || !slow && this.rnd() > .12) return; big++; } const q = slow ? hash(si, 5, Math.round(e.lat * 50)) : this.rnd, n = Math.max(1, Math.round(s.n * (this.v.mobile ? .4 : 1) * (s.n > 1 ? .75 + .5 * q() : 1))); const h = { s, m, all: [], shape: null };
      if (s.way === "school") { const p = this.spot(s, m, slow || q() < .6, q); if (!p) return; const a = this.agent(p, q); a.n = n; const loose = s.model === "lanternfish"; a.r = Math.cbrt(n) * m.long * (n > 100 ? .62 : loose ? 3.4 : 1.05); a.trail = []; /* lantern fish hang in a thin layer, not in a ball */ a.at = Float32Array.from({ length: n * 4 }, () => 0); for (let i = 0; i < n; i++) { let x, y, z; do { x = q() * 2 - 1; y = q() * 2 - 1; z = q() * 2 - 1; } while (x * x + y * y + z * z > 1); a.at.set([x * 1.25, y * (loose ? .3 : .62), z, q()], i * 4); } h.all.push(a); }
      else for (let i = 0; i < n; i++) { const p = this.spot(s, m, slow || q() < .5, q); if (p) h.all.push(this.agent(p, q)); } if (h.all.length) this.herds.set(s, h);
    });
    if (this.earth) this.clowns(e, slow);
  }
  agent(p, q) { const a = q() * TAU; return { p, v: [Math.sin(a), 0, Math.cos(a)], goal: null, ph: q() * 20, k: .82 + .3 * q(), luck: q() }; }
  clowns(e, slow) { // they live in the arms of an anemone and nowhere else
    if (!west(e) || !within(e.lon, 90, 175) || !within(e.lat, -21, 31) || e.lon > 143 && e.lat < -19 || e.z > 18) return; const key = CLOWN[e.lon > 143 ? 1 : 0]; let h = this.herds.get(key); const m = this.model("clownfish"); if (m.state !== "ready") return; if (!h) this.herds.set(key, h = { s: key, m, all: [], homes: new Set() }); const c = this.here, R = this.v.R, sea = this.sea;
    for (const p of this.ground || []) for (const s of p.sits) if (s.s.model === "anemone" && !h.homes.has(s)) { const o = add(s.d, sea.o, -1), x = dot(o, sea.oe) * R, z = dot(o, sea.on0) * R; if (Math.hypot(x - c[0], z - c[2]) > 14) continue; h.homes.add(s); const q = hash(s.ph * 1e6, 3, 1); for (let i = 0; i < 3 + q() * 2; i++) { const a = this.agent([x + (q() - .5) * .3, s.h + .24 * s.k + q() * .16, z + (q() - .5) * .3], q); a.home = [x, s.h + .27 * s.k, z]; a.k = i ? .55 + .3 * q() : 1; h.all.push(a); } }
    h.all = h.all.filter(a => Math.hypot(a.p[0] - c[0], a.p[2] - c[2]) < 24 || (h.homes.clear(), false));
  }
  swim(h, a, dt) {
    const { s, m } = h, c = this.here, q = this.rnd; let speed = s.speed; const dx = c[0] - a.p[0], dy = c[1] - a.p[1], dz = c[2] - a.p[2], far = Math.hypot(dx, dy, dz), R = this.reach(s, m);
    if (s.way === "stand") return; if (a.home) { if (!a.goal || Math.hypot(a.goal[0] - a.p[0], a.goal[1] - a.p[1], a.goal[2] - a.p[2]) < .05 || q() < dt * .5) a.goal = [a.home[0] + (q() - .5) * .42, a.home[1] + q() * .22, a.home[2] + (q() - .5) * .42]; speed = .16; }
    else { if (far > Math.max(R * 1.9, 6) && far > this.sea.sight * (m.half > 1 ? 1.05 : .75) || far > R * 4) { if (h.gone) return; const p = this.spot(s, m, q() < .5); if (p) { const u = this.sea.dark > .5 || m.half < 1 ? 1 : this.sea.sight * .95 / Math.max(R, 1); a.p = [c[0] + (p[0] - c[0]) * u, p[1], c[2] + (p[2] - c[2]) * u]; const b = this.bedNear(a.p[0], a.p[2]) + s.off[0]; a.p[1] = Math.max(a.p[1], b); a.goal = null; if (a.trail) a.trail.length = 0; } }
      if (!a.goal || Math.hypot(a.goal[0] - a.p[0], a.goal[1] - a.p[1], a.goal[2] - a.p[2]) < Math.max(m.long * .8, .25) || q() < dt * .03) a.goal = this.spot(s, m, q() < .55) || a.goal || [a.p[0] + a.v[0], a.p[1], a.p[2] + a.v[2]]; }
    const g = [a.goal[0] - a.p[0], a.goal[1] - a.p[1], a.goal[2] - a.p[2]], l = Math.max(1e-4, Math.hypot(...g)); let w = g.map(x => x / l); w[1] = clamp(w[1], -.45, .45);
    const shy = m.half < 1 && !a.home ? smooth(1.3, .4, far) : m.half >= 1 ? smooth(m.half * 1.5 + 1.2, m.half, far) : 0; if (shy > 0) { w = [w[0] - dx / far * 2 * shy, w[1] - dy / far * shy, w[2] - dz / far * 2 * shy]; speed *= 1 + 1.6 * shy; }   // nobody swims through the lens
    const turn = 1 - Math.exp(-dt * clamp(speed / Math.max(m.long, .08) * 1.6, .25, 5)); a.v = unit(a.v.map((x, i) => mix(x, w[i], turn))); const pull = s.way === "drift" ? .6 + .4 * Math.sin(a.ph) : 1, st = speed * pull * dt; a.p[0] += a.v[0] * st; a.p[1] += a.v[1] * st; a.p[2] += a.v[2] * st;
    const b = this.bedNear(a.p[0], a.p[2]); if (s.way === "walk") a.p[1] = mix(a.p[1], b + s.off[0], .3); else { a.p[1] = clamp(a.p[1], b + Math.max(s.off[0], m.half * .35), -m.half * .5 - .1); } a.ph += dt * s.stroke[0] * (.7 + .6 * a.luck) * (1 + shy);
    if (a.trail && dt > 0) { const t = a.trail; a.age = (a.age || 0) + dt; t.push([a.age, ...a.p, ...a.v]); while (t.length > 2 && t[1][0] < a.age - 4) t.shift(); }
  }

  // Where the school was `ago` seconds before: place and heading. A turn runs through it from fish to fish, nobody turns with the whole.
  was(a, ago) {
    const l = a.trail, t = (a.age || 0) - ago; if (!l || !l.length || l[0][0] >= t) { const o = l && l[0], k = o ? o[0] - t : ago, p = o ? o.slice(1, 4) : a.p, v = o ? o.slice(4) : a.v, s = a.pace || 0; return [p.map((x, i) => x - v[i] * s * k), v]; }
    let i = l.length - 1; while (i > 0 && l[i][0] > t) i--; const p = l[i], q = l[Math.min(i + 1, l.length - 1)], k = q[0] > p[0] ? clamp((t - p[0]) / (q[0] - p[0]), 0, 1) : 0, at = j => mix(p[j], q[j], k); return [[at(1), at(2), at(3)], [at(4), at(5), at(6)]];
  }

  /* ----- a frame ----- */
  // rows of 12 numbers per animal, sorted by model and level of detail
  gather(dt) {
    const sea = this.sea, v = this.v, R = v.R, slow = v.instant || v.o.manual, up = sea.dir, sight = sea.see ? 90 : sea.sight; this.arrive(); this.ground = this.bedPatch(sea.gap > 60 ? .4 : v.mobile ? .8 : 1.15); this.seen = new Map(); const bins = new Map(), P = v.planes, px = v.focal;
    { let r = 0, n = 0; for (const p of this.ground) if (p.reef && Math.hypot(...add(mulS(p.t.c || up, 1), up, -1)) * R < 60) { for (let i = 0; i < p.reef.length; i += 97) { r += p.reef[i]; n++; } } this.reef = n ? r / n / 255 : this.reef || 0; }
    const put = (s, m, k, x, y, z, f, u, ph, amp, near = 0) => { const r = m.half * k, d = Math.hypot(x, y, z); if (d - r > sight) return; for (const p of P) if (p[0] * x + p[1] * y + p[2] * z < -r * 1.1) return; const size = r / Math.max(d, .1) * px; if (size < .7) return; const l = Math.min(m.levels.length - 1, s.still ? size > 170 ? 0 : size > 42 ? 1 : 2 : size > (s.n > 20 ? 120 : 55) ? 0 : size > (s.n > 100 ? 40 : 14) ? 1 : 2) , lv = Math.min(l + (v.mobile ? 1 : 0) + (m.levels.length > 3 ? 1 : 0), m.levels.length - 1), key = s.model + "|" + s.latin + "|" + lv; let b = bins.get(key); if (!b) bins.set(key, b = { s, m, lv, a: [] }); b.a.push(x, y, z, k, f[0], f[1], f[2], ph, u[0], u[1], u[2], amp); const w = this.seen.get(s), score = size * smooth(sight, sight * .4, d); if (!w || w.score < score) this.seen.set(s, { score, p: [x, y, z], r, d, k, high: m.high * k }); };
    const E = v.eye, far = Math.min(sight, v.mobile ? 24 : 46); if (sea.gap < 80) for (const p of this.ground) for (const q of p.sits) { const m = this.modelOf(q.s); if (m.state !== "ready") continue; const H = R + q.h - .05 * q.k * m.half, x = q.d[0] * H - E[0], y = q.d[1] * H - E[1], z = q.d[2] * H - E[2], d = Math.hypot(x, y, z), lim = Math.min(sight, Math.max(far, m.half * 14)); if (d > lim) continue; const k = q.k * smooth(lim, lim * .85, d), low = q.s.model === "seagrass" ? 0 : m.low * k; put(q.s, m, k, x - q.N[0] * low, y - q.N[1] * low, z - q.N[2] * low, q.f, q.N, q.ph * TAU, 1); }
    this.clock -= dt; if (this.clock <= 0 || slow) { this.clock = 1; this.census(slow); }
    const { e, n } = sea.frameAt(), c = this.here, W = (x, y, z) => add(add(mulS(e, x), up, y), n, z);
    for (const h of this.herds.values()) for (const a of h.all) {
      this.swim(h, a, Math.min(dt, .05)); const { s, m } = h, rel = W(a.p[0] - c[0], a.p[1] - c[1], a.p[2] - c[2]), F = W(...a.v);
      if (s.way === "school") { const t = v.time * .35, q = a.at, sp = a.r, wave = clamp(2.2 * sp / Math.max(s.speed, .2), .5, 2.4); a.pace = s.speed; for (let i = 0; i < a.n; i++) { const o = q[i * 4 + 3] * TAU, x = q[i * 4] + .22 * Math.sin(t + o * 3), y = q[i * 4 + 1] + .16 * Math.sin(t * .8 + o * 5), z = q[i * 4 + 2] + .22 * Math.cos(t * .9 + o * 4); const [P0, V0] = this.was(a, wave * (.5 + .3 * q[i * 4] + .2 * q[i * 4 + 2]) + .25 * q[i * 4 + 3]), sd = add(mulS(e, V0[2]), n, -V0[0]); let r = W(P0[0] - c[0] + x * sp, P0[1] - c[1] + y * sp, P0[2] - c[2] + z * sp); const d = len(r), away = 1.1 + m.half * 1.5; if (d < away) r = mulS(r, away / Math.max(d, .01)); const high = dot(r, up) + sea.y; if (high > -m.half) r = add(r, up, -m.half - high); const f = unit(add(add(W(...V0), sd, .07 * Math.sin(t * 1.3 + o * 7)), up, .05 * Math.sin(t + o * 2))); put(s, m, a.k * (.88 + .24 * q[i * 4 + 3]), r[0], r[1], r[2], f, unit(add(up, f, -dot(up, f))), a.ph + o * 3, 1); } continue; }
      let f = F, u; if (s.way === "drift" || s.way === "stand") { f = unit(add(F, up, -dot(F, up))); u = unit(add(up, f, .22 * Math.sin(a.ph * .13 + a.luck * 9))); f = unit(add(f, u, -dot(f, u))); if (s.move === 1) { f = F; u = unit(add(up, f, -dot(up, f))); } } else u = unit(add(up, f, -dot(up, f))); put(s, m, a.k, rel[0], rel[1], rel[2], f, u, a.ph, 1);
    }
    this.lots = [...bins.values()].sort((a, b) => (CLEARLY[a.s.model] || 0) - (CLEARLY[b.s.model] || 0)); let at = 0; const all = new Float32Array(this.lots.reduce((x, b) => x + b.a.length, 0)); for (const b of this.lots) { b.first = at; all.set(b.a, at); at += b.a.length; } const gl = this.gl; gl.bindBuffer(gl.ARRAY_BUFFER, this.buf); gl.bufferData(gl.ARRAY_BUFFER, all, gl.DYNAMIC_DRAW);
  }
  pass(VP, K, main, cut) {
    const v = this.v, gl = this.gl, sea = this.sea; v.use(main ? "beast" : "beastDark"); v.m4("uVP", VP); v.f("uK", K); v.f("uTime", v.time % 4096); v.f("uSurge", 1.2 * Math.exp(sea.y / 18) + .25); v.v3("uFlow", unit(add(sea.frameAt().e, sea.frameAt().n, .4)));
    if (main) { sea.common(); v.tex("uShadow", v.shadowT); v.f("uShadowOn", v.shadowOn ? 1 : 0); v.v3("uSR", v.SR || [0, 0, 0]); v.v3("uSB", v.SB || [0, 0, 0]); if (v.shadowOn && v.cur.u.uSM) gl.uniformMatrix4fv(v.cur.u.uSM, false, v.SM); v.f("uShine", .5 / sea.exposure); const band = sea.see ? 0 : smooth(8, 90, -sea.y) * (1 - (sea.veil || 0)); v.v3("uNear", [.63, .28, .64].map((q, i) => Math.min(1, mix(.5, q, band) / sea.white[i]))); /* what the camera makes white again */ v.v3("uBehind", sea.E.map((q, i) => q * sea.scatter[i] / sea.c[i] * .0796)); }
    for (const b of this.lots || []) {
      const clear = CLEARLY[b.s.model] || 0; if (!main && clear) continue; const l = b.m.levels[main ? b.lv : Math.min(b.m.levels.length - 1, Math.max(b.lv, 1) + cut)]; v.f("uHalf", b.m.bare || b.m.half); v.v3("uForm", b.m.form || [1, 1, 1]); if (main) { v.f("uTinted", b.s.tint ? 1 : 0); if (b.s.tint) { v.v3("uMainC", b.s.tint[0]); v.v3("uSecond", b.s.tint[1]); } } v.f("uLong", b.m.long); v.f("uWay", b.s.move, b.s.still ? b.s.sway : b.s.stroke[1]); if (main) { v.tex("uSkin", b.m.skin); v.tex("uRelief", b.m.relief); v.f("uDeep", b.m.deep); v.f("uClearJ", clear); }
      gl.bindVertexArray(l.vao); gl.bindBuffer(gl.ARRAY_BUFFER, this.buf); [4, 5, 6].forEach((a, i) => gl.vertexAttribPointer(a, 4, gl.FLOAT, false, 48, b.first * 4 + i * 16));
      if (clear && main) { gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); } gl.drawElementsInstanced(gl.TRIANGLES, l.count, gl.UNSIGNED_SHORT, 0, b.a.length / 12); if (clear && main) gl.disable(gl.BLEND);
    }
    gl.bindVertexArray(null);
  }
  shadows() { // into the same cascades as the bed
    const v = this.v, gl = this.gl, N = v.shadowSize; if (!v.shadowOn || !this.lots || !this.lots.length) return; gl.bindFramebuffer(gl.FRAMEBUFFER, v.shadowF); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.6, 2.5); gl.disable(gl.CULL_FACE); for (let i = 0; i < 3; i++) { gl.viewport(i * N, 0, N, N); gl.scissor(i * N, 0, N, N); gl.enable(gl.SCISSOR_TEST); this.pass(v.SM.slice(i * 16, i * 16 + 16), 1, false, i > 1 ? 1 : 0); } gl.disable(gl.SCISSOR_TEST); gl.disable(gl.POLYGON_OFFSET_FILL);
  }
  draw() { this.gl.disable(this.gl.CULL_FACE); this.pass(this.v.VP, this.v.K, true, 0); }

  /* ----- names ----- */
  near() { return this.seen ? [...this.seen].sort((a, b) => b[1].score - a[1].score).filter((q, i, l) => l.findIndex(o => o[0].name === q[0].name) === i).map(([s, w]) => ({ name: word(s.name), latin: s.note ? "" : s.latin, note: s.note ? s.note() : undefined, distanceM: +w.d.toFixed(1), animal: !s.still })) : []; }
  labels() { // the three most in view carry their names
    const v = this.v; if (v.o.bare || v.bare) return; const box = this.tags || (this.tags = this.makeTags()), w = v.canvas.clientWidth, h = v.canvas.clientHeight; box.style.opacity = this.on ? 1 : 0; const best = [...this.seen].filter(([, q]) => q.score > 16).sort((a, b) => b[1].score * (b[0].still ? .45 : 1) - a[1].score * (a[0].still ? .45 : 1)), used = [], names = new Set();
    let i = 0; for (const [s, q] of best) { if (i >= (v.mobile ? 2 : 3)) break; if (names.has(s.name)) continue; const top = add(q.p, this.sea.dir, Math.min(q.r * .75, q.high || q.r)), m = v.VP, K = v.K, x = top[0] * K, y = top[1] * K, z = top[2] * K, W = m[3] * x + m[7] * y + m[11] * z + m[15]; if (W <= 0) continue; const sx = ((m[0] * x + m[4] * y + m[8] * z + m[12]) / W * .5 + .5) * w, sy = (.5 - (m[1] * x + m[5] * y + m[9] * z + m[13]) / W * .5) * h - 10; if (sx < w * .06 || sx > w * .94 || sy < h * .12 || sy > h * .93 || used.some(u => Math.abs(u[0] - sx) < 150 && Math.abs(u[1] - sy) < 44)) continue; used.push([sx, sy]); names.add(s.name); const t = box.children[i++]; const a = word(s.name); if (t.firstChild.textContent !== a) t.firstChild.textContent = a; const under = s.note ? s.note() : s.latin; if (t.lastChild.textContent !== under) { t.lastChild.textContent = under; t.lastChild.style.fontStyle = s.note ? "normal" : ""; } t.style.transform = `translate(${sx.toFixed(1)}px,${sy.toFixed(1)}px) translate(-50%,-100%)`; t.style.opacity = 1; }
    for (; i < 3; i++) box.children[i].style.opacity = 0;
  }
  makeTags() { const b = document.createElement("div"); b.style.cssText = "position:absolute;inset:0;overflow:hidden;pointer-events:none;color:#fff;font-size:13px;line-height:1.25;text-align:center;text-shadow:0 0 6px #000c,0 0 2px #000a;transition:opacity .4s"; for (let i = 0; i < 3; i++) { const t = document.createElement("div"); t.style.cssText = "position:absolute;left:0;top:0;opacity:0;white-space:nowrap;transition:opacity .35s"; const n = document.createElement("div"), l = document.createElement("i"); l.style.cssText = "font-size:12px;color:#dbe3f3"; t.append(n, l); b.append(t); } (this.v.canvas.parentElement || document.body).append(b); return b; }
}
const v0 = t => add(add(t.q0, t.U, 1 - t.x * t.span), t.V, 1 - t.y * t.span), sight0 = sea => sea.sight || 60;           // the middle of the tile's face of the cube
const CLEARLY = { moonjelly: 1, crownjelly: .6, atolla: .5, plan_radial: .8 };
const CLOWN = [S("clownfish", "Рыба-клоун", "Amphiprion ocellaris", 1, [8, .8], .16, "home", [1, 15], [.1, 2], 4, () => false), S("clownfish", "Рыба-клоун", "Amphiprion percula", 1, [8, .8], .16, "home", [1, 15], [.1, 2], 4, () => false)];
window.GenesisSeaLife = { Life, SWIM, SIT, VENTS };
})();
