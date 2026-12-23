// Nebulae among «Другие звёзды»: their worlds for the wheel, the panel of numbers and its switch of colours.
// The data are world/nebulae.json (tools/world/nebulae.py); what nobody has measured the panel names in its last line.
//
//   const c=GenesisNebulae({T,fmt,near2,bare:on=>{}});      bare: shows them as a bare eye would have them
//   c.stars(json)      the nebulae as worlds, set 'far', each with w.deep=c: what stars.js and explore.js ask about a thing that is neither star nor planet
//   c.words(w)         its words again;  c.cells(w,cell)  the panel;  c.draw  its drawings: (g,w,W,H)
((root)=>{
'use strict';
const LY=3.261564,PC=3.0857e13;                                 // light years and km in a parsec
const KIND={birth:'здесь рождаются звёзды',mirror:'отражает свет звёзд',death:'сброшена умирающей звездой',blast:'остаток взрыва звезды',dark:'облако тёмной пыли'};
const TOLD={
  'orion-nebula':'Ближайшее место, где рождаются массивные звёзды. Их свет выел в тёмном облаке чашу, и мы смотрим прямо в неё.',
  pillars:'Столбы холодного газа и пыли высотой в несколько световых лет. Свет молодых звёзд медленно их разрушает.',
  rosette:'Молодые звёзды в середине выдули в облаке полость. Можно встать внутри и увидеть её стены со всех сторон.',
  tarantula:'Самое бурное место рождения звёзд рядом с нами. Стоит в соседней галактике, Большом Магеллановом Облаке.',
  'merope-nebula':'Сама не светится: пыль отражает голубой свет Плеяд, которые сейчас пролетают сквозь неё.',
  'ring-nebula':'Звезда, похожая на Солнце, сбросила внешние слои. Мы смотрим почти вдоль оси этой бочки, поэтому видим кольцо.',
  'cats-eye':'Звезда сбрасывала газ много раз, поэтому вокруг стоят оболочки одна в другой.',
  butterfly:'Два крыла газа летят в разные стороны от умирающей звезды. Её саму закрывает плотное кольцо пыли.',
  'crab-nebula':'Газ звезды, которая взорвалась в 1054 году. В середине крутится пульсар, он и заставляет её светиться.',
  'cas-a-remnant':'Один из самых молодых остатков взрыва в нашей Галактике. Обрывки звезды всё ещё летят со скоростью тысячи километров в секунду.',
  'veil-nebula':'Волна от взрыва, который случился около двадцати тысяч лет назад. Газ светится там, где она догоняет облака.',
  'helix-nebula':'Одна из ближайших к нам туманностей этого рода. Когда-нибудь так может выглядеть и Солнце.',
  'horsehead-nebula':'Плотное облако пыли, которое видно лишь потому, что за ним светится водород.',
  'carina-nebula':'Одна из самых больших туманностей Галактики. В ней стоит Эта Киля, звезда, которая может взорваться.',
  'trifid-nebula':'Тёмные полосы пыли делят её на три части. Красный газ светится сам, голубая пыль рядом отражает свет звёзд.'};
const make=({T,fmt,near2,bare})=>{
  const skies=root.GenesisSkies&&root.GenesisSkies({T}),where=q=>skies?skies.line(q.ra,q.dec):'';      // skies.js
  const self={key:'nebula',chip:'Туманности'}; let grey=false;
  function words(w){const q=w.nebula;w.title=T(q.name.ru);w.type=w.sub=T(KIND[q.kind]);w.line=T(TOLD[q.id])+where(q);w.about='';w.caption=T('Вид с Земли взят со снимка, глубина нарисована');
    w.find=[w.title,q.name.en,q.name.ru,...q.also,...q.also.map(s=>s.replace(' ',''))].join(' ').toLowerCase();w.notes={heat:'',size:'',mass:'',light:''};return w;}
  const stars=s=>s.nebulae.map((q,i)=>words({id:q.id,set:'far',kind:'nebula',deep:self,nebula:q,inGalaxy:q.galaxy,parent:null,order:i,kids:[],moons:0,starK:9000,ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY],radiusKm:q.half*PC,system:()=>null,thumb:`world/nebulae/${q.id}-face.webp`,links:[q.photo.page,...q.sources.map(s=>s.url)]}));
  const age=q=>q.born===1054?[T('Взрыв видели в {y} году',{y:q.born}),'']:q.born?[T('Взрыв случился около {y} года',{y:q.born}),T('оценка')]:q.kyr?[T('≈ {n} лет',{n:fmt(q.kyr*1000)}),T('оценка')]:q.myr?['≈ '+T('{n} млн лет',{n:near2(q.myr),w:fmt(q.myr*100)}),T('Возраст её молодых звёзд, оценка')]:null;
  function cells(w,cell){const q=w.nebula,old=age(q);
    cell('across',T('Поперечник'),T('{n} св. лет',{n:near2(2*q.half*LY)}),T('По снимку и расстоянию'));
    cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(+w.ly.toPrecision(3))}),T('измерено'));
    if(old)cell('old',T('Возраст'),old[0],old[1]);
    cell('hue',T('Цвета'),grey?T('Как увидел бы глаз'):T('Как на снимке'),grey?T('Глаз почти не видит цвета в таком слабом свете'):T('Снимок копит свет долго и через цветные фильтры'));
    cell('known',T('Что здесь нарисовано'),T('Место и размер измерены, вид с Земли взят со снимка'),T('Глубину никто не измерял: она нарисована по форме, которую дают исследования.'),true);}
  const draw={
    // Two halves, the one that is on is lit; a touch changes them.
    hue(g,w,W,H){const c=g.canvas,r=Math.min(H*.36,W*.16),y=H/2;[['#ff6a8c','#5ab4ff'],['#8b9a91','#6d7a73']].forEach(([a,b],i)=>{const x=W/2+(i?1:-1)*r*1.35,on=grey===!!i,q=g.createLinearGradient(x-r,y-r,x+r,y+r);q.addColorStop(0,a);q.addColorStop(1,b);g.globalAlpha=on?1:.35;g.fillStyle=q;g.beginPath();g.arc(x,y,r,0,7);g.fill();if(on){g.lineWidth=2;g.strokeStyle='#fff';g.beginPath();g.arc(x,y,r+4,0,7);g.stroke();}g.globalAlpha=1;});
      const e=c.parentElement;e.style.cursor='pointer';e.tabIndex=0;e.setAttribute('role','button');e.setAttribute('aria-pressed',grey);e.onclick=()=>{grey=!grey;bare(grey);};e.onkeydown=k=>{if(k.key==='Enter'||k.key===' '){k.preventDefault();e.onclick();}};}
  };
  return Object.assign(self,{stars,words,cells,draw});
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisNebulae=make;
})(this);
