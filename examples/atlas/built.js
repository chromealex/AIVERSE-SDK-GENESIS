// What the houses of a people are built of, in words: the short line under a settlement (docs/building-stuffs.md).
//
//   GenesisBuilt.read(view.townBuilt())   // {lines: ["...", ...], notes: [...]}; null where there is nothing to say
//
// `lines` is what the model derived from the ground, the plants and the air of the planet; `notes` says plainly what of that was computed and what was assumed.
(function(){
const ROCK={basalt:'базальт',granite:'гранит',sandstone:'песчаник',limestone:'известняк',slate:'сланец',marble:'мрамор',tuff:'туф',salt:'каменная соль'};
const OF={hide:'шкуры',felt:'войлок из местных растений',turf:'дёрн',cob:'сырая глина',fired:'обожжённый кирпич из местной глины',rubble:'неотёсанный камень, {r}',ashlar:'тёсаный камень, {r}',hewn:'вырублено в скале, {r}',cast:'литой базальт',ice:'лёд',timber:'местное дерево',woven:'плетёные ветви',
  thatch:'солома',living:'живые растения',lime:'известь, которую откладывают мелкие существа',plaster:'известковая штукатурка',concrete:'бетон из местного камня',metal:'{m} из местной руды',glass:'стекло из местного песка',thread:'нить, которую прядут сами жители',grown:'материал, собранный по атомам',film:'прозрачная плёнка',carbon:'угольная нить',
  adobe:'сырцовый кирпич с соломой',rammed:'утрамбованная земля',reed:'тростник',bone:'кость',gypsum:'гипс',bitumen:'битум',reinforced:'железобетон',sulfur:'бетон на сере, без воды',ceramic:'прочная керамика',plastic:'пластик',foam:'пеностекло'};
const METAL={iron:'железо',aluminium:'алюминий',magnesium:'магний',titanium:'титан',nickel:'никель',copper:'медь',steel:'сталь',bronze:'бронза'};
const FAR={timber:'дерево из других городов',ashlar:'привозной тёсаный камень, {r}',metal:'{m} из других городов'};
const GLAZE={ochre:'глазурь, цвет дало железо',greenearth:'глазурь, цвет дало железо',malachite:'глазурь, цвет дала медь',cobalt:'глазурь, цвет дал кобальт',manganese:'глазурь, цвет дал марганец',chalk:'белая глазурь из золы'};
const PAINT={hematite:'красная охра',ochre:'жёлтая охра',chalk:'мел',soot:'сажа',greenearth:'зелёная земля',malachite:'малахит',azurite:'азурит',cobalt:'кобальт',manganese:'оксид марганца',leafdye:'краска из листьев',flowerdye:'краска из цветов'};
const name=s=>{const w=s.from==='trade'&&FAR[s.of]||OF[s.of];return w?T(w,{r:T(ROCK[s.rock]||''),m:T(METAL[s.metal]||'металл')}):'';}, same=(a,b)=>a.of===b.of&&a.rock===b.rock&&a.from===b.from;
function read(b){
  if(!b||!b.wall||!name(b.wall))return null;const lines=[],add=(k,s)=>{const a=s&&(s.of==='glaze'?T(GLAZE[b.glaze]||''):name(s));if(a)lines.push(T(k,{a}));};
  add('Стены: {a}',b.wall);if(!same(b.frame,b.wall))add('Каркас: {a}',b.frame);if(!same(b.roof,b.wall))add('Кровля: {a}',b.roof);if(!same(b.trim,b.wall))add('Отделка: {a}',b.trim);
  if(b.fill&&!same(b.fill,b.wall))add('Утепление: {a}',b.fill);
  if(PAINT[b.paint]&&PAINT[b.second])lines.push(T('Краски: {a}, {b}',{a:T(PAINT[b.paint]),b:T(PAINT[b.second])}));
  const n=b.wall.years,years=n>=1000?Math.round(n/500)*500:n>=100?Math.round(n/50)*50:n>=10?Math.round(n/5)*5:Math.max(1,Math.round(n));lines.push(T('Стена простоит примерно {n}',{n:T.n(years,'год')}));
  const notes=[T('Почву, породы, растения и погоду посчитала модель, материалы выведены из них.')];if([b.wall,b.frame,b.roof].some(s=>s.drawn))notes.push(T('Какой камень лежит именно здесь, модель не знает: он выбран случайно из возможных на этой планете.'));notes.push(T('Рудные жилы и вкус жителей приняты нами.'));
  return {lines,notes};
}
window.GenesisBuilt={read,words:()=>[...new Set([ROCK,METAL,OF,FAR,GLAZE,PAINT].flatMap(o=>Object.values(o)))]};
})();
