// Other galaxies among «Другие звёзды»: their worlds for the wheel, the panel of numbers and its drawing. The same contract as clusters.js.
// The data: world/galaxies/book.js, every galaxy of the scene by its row, name or address. The black hole in the middle of one has a card of its own.
//
//   const g=GenesisGalaxies({T,fmt,near2});
//   g.stars(await g.load())   those with a name in every language as worlds, set 'far', id 'galaxy-m33', each with w.deep=g
//   g.world(q)         one of the 46 thousand as a world, q from the book or from view.galaxy(row);  await g.open(id)  the same by its address
//   await g.more(text,only)   worlds for a search;  g.title(q)  the name in the language of the page
//   g.home(w)          the galaxy a body stands in, {id, title}, w.inGalaxy: its key, 'lmc'
//   g.words(w)         its words again;  g.cells(w,cell)  the panel;  g.draw  its drawings: (g,w,W,H)
((root)=>{
'use strict';
const LY=3.261564,PC=3.0857e13,HOME=17.5;                       // light years and km in a parsec; radius of our Galaxy as the scene draws it, kpc
const TOLD={
  m31:'Ближайшая к нам большая галактика. В тёмную ночь её видно простым глазом.',
  m87:'Огромная галактика в скоплении Девы. Её чёрную дыру сфотографировали первой.',
  'cen-a':'Тёмная полоса пыли поперёк неё, скорее всего, осталась от галактики, которую она поглотила.',
  'ngc-4258':'По движению водяного пара у её чёрной дыры расстояние до неё измерили точнее, чем до большинства галактик.',
  'perseus-a':'Галактика в середине скопления Персея. Её чёрная дыра раздувает вокруг пузыри в горячем газе.',
  lmc:'Спутник нашей Галактики. В южном полушарии его видно простым глазом.',
  smc:'Маленький спутник нашей Галактики, сосед Большого Магелланова Облака.',
  m33:'Третья по величине галактика нашей Местной группы, после Туманности Андромеды и Млечного Пути.',
  m81:'Соседка Сигары: несколько сотен миллионов лет назад они прошли рядом.',
  m82:'Звёзды здесь рождаются так быстро, что горячий газ вылетает из галактики наружу.',
  m83:'Спираль с перемычкой, повёрнутая к нам почти плашмя.',
  'ngc-253':'Одна из самых ярких галактик неба. Мы видим её почти с ребра.',
  m51:'Первая галактика, у которой разглядели спираль. Это сделал лорд Росс в 1845 году.',
  m101:'Большая спираль, повёрнутая к нам плашмя. Она шире нашей Галактики.',
  m104:'Мы видим её почти с ребра, и тёмная полоса пыли делает её похожей на шляпу.',
  'ngc-6946':'За сто лет в ней заметили десять вспышек сверхновых.',
  'ic-342':'Большая соседка, которую трудно увидеть: её заслоняет пыль нашей Галактики.',
  m100:'Одна из самых ярких спиралей скопления Девы.',
  m49:'Ближайшее к нам большое скопление галактик. M49 в нём самая яркая.',
  'ngc-1399':'Соседнее с нами скопление, меньше скопления Девы.',
  'eso-137-6':'Стоит в области Великого аттрактора: туда движутся тысячи галактик, и наша тоже.',
  'ngc-4889':'По движению этих галактик Фриц Цвикки в 1933 году догадался о тёмной материи.',
  'ngc-6166':'В середине стоит NGC 6166, огромная галактика, которая росла, поглощая соседей.',
  'ngc-383':'Цепочка галактик, часть длинной нити Персея и Рыб.',
  'eso-350-40':'Через её середину пролетела другая галактика. Удар пустил по газу волну, и на ней загорелось кольцо молодых звёзд.',
  'pgc-54559':'Почти ровное кольцо молодых звёзд вокруг старого жёлтого шара. Как оно получилось, точно не известно.',
  'ngc-4038':'Две спирали сталкиваются. Притяжение вытянуло из них два длинных хвоста звёзд.',
  'ngc-4676a':'Две галактики уже прошли друг сквозь друга и сойдутся снова. Длинные хвосты вытянуло их притяжение.',
  'ugc-10214':'Длинный хвост звёзд и газа вытянула из неё маленькая галактика, которая пролетела рядом.',
  'ugc-1810':'Её рукава исказило притяжение соседки. Вместе они похожи на розу.',
  'ngc-4826':'Тёмная пыль перед ярким ядром дала ей имя. Газ снаружи вращается в обратную сторону.',
  'ngc-1300':'Образец спирали с перемычкой: рукава начинаются от концов прямой полосы звёзд.',
  'ngc-1365':'Огромная спираль с перемычкой в скоплении Печи. Вдоль перемычки газ стекает к середине.',
  'ngc-1068':'Её чёрная дыра глотает газ за толстым кольцом пыли. Оттуда до Земли долетели нейтрино.',
  'ngc-5055':'Вместо двух длинных рукавов у неё много коротких, как лепестки подсолнуха.',
  'ngc-4565':'Мы видим её точно с ребра. Наша Галактика со стороны выглядела бы похоже.',
  'ngc-891':'Повёрнута к нам ребром и похожа на нашу Галактику. Из её диска поднимаются нити пыли.',
  'ngc-628':'Спираль, повёрнутая к нам плашмя: два ровных рукава с розовыми облаками, где рождаются звёзды.',
  'ngc-7331':'Её часто называли близнецом нашей Галактики. Но у нашей в середине есть перемычка, а здесь её не видно.',
  'ngc-6744':'Очень похожа на нашу Галактику, только крупнее. У неё есть и спутник, как Магеллановы Облака у нас.',
  'ngc-2207':'Две спирали проходят одна мимо другой. Притяжение большей уже искривило меньшую.',
  'ngc-4622':'Её внешние рукава смотрят вперёд по вращению. У других спиралей они почти всегда отстают.',
  'ngc-6822':'Наша маленькая соседка. В 1925 году Эдвин Хаббл показал по ней, что звёзды есть и далеко за пределами нашей Галактики.',
  'eso-97-13':'Она рядом, но открыли её только в 1977 году: её закрывает пыль нашей Галактики.',
  'ngc-221':'Маленький плотный спутник Туманности Андромеды. Возможно, это середина большой галактики, которую та разорвала.',
  'ngc-5195':'Спутница Водоворота. Она прошла совсем рядом с ним и, возможно, усилила его рукава.',
  'ngc-5907':'Вокруг неё тянется тонкая петля звёзд, остаток маленькой галактики, которую она разорвала.',
  'ngc-2685':'Поперёк неё стоит кольцо из газа, пыли и звёзд. Скорее всего, это остаток другой галактики.',
  'ngc-3314a':'Две галактики стоят на одной линии с нами и просто закрывают друг друга. Между ними большое расстояние.',
  'ngc-6240':'Здесь слились две галактики, и в середине сближаются две огромные чёрные дыры.',
  'eso-137-1':'Она падает в скопление, и встречный горячий газ выдувает из неё её собственный. В хвосте за ней рождаются звёзды.',
  'ngc-7318':'Входит в Квинтет Стефана, тесную группу, где галактики сталкиваются.'};
const KIND={disc:'спиральная галактика',ball:'эллиптическая галактика',ragged:'неправильная галактика',round:'скопление галактик'};
const GROUP={disc:'Плоский диск из звёзд, газа и пыли. В рукавах рождаются молодые голубые звёзды.',ball:'Шар из старых звёзд. Новые здесь почти не рождаются.',ragged:'Галактика без ясной формы: в ней нет ни ровных рукавов, ни большого шара старых звёзд.',round:'Сотни галактик держатся вместе своим притяжением. Место скопления отмечает галактика в его середине.'};
// Names people use beside the numbers; the catalogue has them in English.
const CALLED={'Cartwheel Galaxy':'Колесо Телеги',"Hoag's Object":'Объект Хога','Needle Galaxy':'Игла','Sunflower Galaxy':'Подсолнух','Black Eye Galaxy':'Чёрный Глаз','Spindle Galaxy':'Веретено','Antennae Galaxies':'Антенны','Whale Galaxy':'Кит','Cocoon Galaxy':'Кокон','Umbrella Galaxy':'Зонтик','Eyes':'Глаза',
  'Butterfly Galaxies':'Сиамские близнецы','Medusa Galaxy Merger':'Медуза','Helix Galaxy':'Спираль','Bear Claw Nebula':'Медвежий Коготь',"Barnard's Galaxy":'Галактика Барнарда','Mice Galaxy':'Мышки','Circinus Galaxy':'Галактика Циркуль','Fornax A':'Печь A','Coma Pinwheel':'Вертушка Девы'};
// How a distance was measured, the marks of the Updated Nearby Galaxy Catalog.
const HOW={TRGB:'измерено по самым ярким красным гигантам',Cep:'измерено по цефеидам',SN:'измерено по сверхновой',SBF:'измерено по зернистости её света',TF:'оценка по скорости вращения',BS:'оценка по самым ярким звёздам',HB:'измерено по старым звёздам',RR:'измерено по звёздам RR Лиры',
  CMD:'измерено по цвету и блеску звёзд',mem:'оценка по группе, в которую она входит',geom:'измерено геометрически',PNLF:'измерено по планетарным туманностям',FP:'оценка по движению её звёзд',txt:'оценка',h:'оценка по скорости, с которой она удаляется',v:'оценка по скорости, с которой она удаляется',c:'оценка по средней скорости скопления'};
const LACK=[['bh','чёрная дыра'],['h','водород'],['y','скорость вращения'],['f','рождение звёзд'],['s','масса звёзд'],['t','точный вид']];
const NEAR={'NGC 224':'M31','NGC 598':'M33','NGC 3031':'M81','NGC 5194':'M51','NGC 5236':'M83','NGC 5457':'M101','NGC 4594':'M104','NGC 4736':'M94','NGC 4826':'M64','NGC 4258':'M106','NGC 5128':'NGC 5128'};
const FIRST=['m31','lmc','smc','m33','m51','m104','m82','m101','m49','ngc-4889'];

const make=({T,fmt,near2})=>{
  const skies=root.GenesisSkies&&root.GenesisSkies({T}),where=q=>skies?skies.line(q.ra,q.dec):'';      // skies.js
  const self={key:'galaxy',chip:'Галактики'},kind=q=>q.round!=null?'round':q.kind;let book=null;const reads=()=>book=book||root.GenesisGalaxyBook('world/galaxies/');
  // Two digits in the order the language counts in; years and light years alike.
  const large=x=>/^(zh|ja)$/.test(T.code)&&x>=1e4?x.toLocaleString(T.locale,{notation:'compact',maximumSignificantDigits:2}):x>=9.995e8?near2(x/1e9)+' '+T('млрд'):x>=9.995e5?near2(x/1e6)+' '+T('млн'):x>=1e4?near2(x/1e3)+' '+T('тыс.'):fmt(+x.toPrecision(2));
  const light=x=>T('{n} св. лет',{n:large(x)});
  const wide=q=>2*q.kpc*1e3*LY;
  // 13h37m +24°23′ for one that nobody has named.
  const spot=q=>{const m=Math.round(q.ra*4),d=Math.round(Math.abs(q.dec)*60),z=n=>String(n).padStart(2,'0');return `${z(Math.floor(m/60)%24)}h${z(m%60)}m ${q.dec<0?'−':'+'}${z(Math.floor(d/60))}°${z(d%60)}′`;};
  function title(q){
    if(q.ru)return q[T.code]||q.en;if(/^(ton-618|3c-273)$/.test(q.key))return T('Галактика квазара {n}',{n:q.key==='ton-618'?'TON 618':'3C 273'});
    const n=(q.facts||{n:[]}).n,called=n.find(x=>CALLED[x]),number=n.find(x=>/^M \d/.test(x))||n.find(x=>/^(NGC|IC) \d/.test(x)),word=called&&T(CALLED[called]);
    return word?number?number+', '+word:word:number||n[0]||T('Галактика {n}',{n:spot(q)});}
  function words(w){const q=w.galaxy,k=kind(q),f=q.facts||{n:[]};w.title=title(q);w.type=w.sub=T(KIND[k]);w.line=T(TOLD[q.key]||GROUP[k])+where(q);w.about=TOLD[q.key]?T(GROUP[k]):'';
    w.caption=k==='round'?T('Направления галактик измерены, глубина внутри скопления условная'):T('Место, размер и наклон измерены, звёзды нарисованы');
    w.find=[w.title,q.ru,q.en,q.key,q.key.replace(/-/g,' '),q.key.replace(/-/g,''),...f.n,...f.n.map(n=>n.replace(/[\s-]/g,'')),k==='round'?w.type:''].join(' ').toLowerCase();w.notes={heat:'',size:'',mass:'',light:''};return w;}
  // One galaxy as a drawing: a disc with two arms, a ball or a heap, leaning as it does on the sky.
  function one(g,q,x,y,r,rnd){const old='#ffd9a8',young='#bcd2ff';g.save();g.translate(x,y);g.rotate((90-q.turn)*Math.PI/180);g.scale(1,Math.max(q.flat,.24));
    const glow=(R,c,a)=>{const s=g.createRadialGradient(0,0,0,0,0,R);s.addColorStop(0,c+a);s.addColorStop(.35,c+'50');s.addColorStop(1,c+'00');g.fillStyle=s;g.beginPath();g.arc(0,0,R,0,7);g.fill();};
    if(q.kind==='ball')glow(r,old,'ff');
    else{glow(r,q.kind==='ragged'?young:'#9fb6e8','60');const n=Math.round(clamp(r*9,40,700));
      for(let i=0;i<n;i++){const t=Math.sqrt(rnd()),arm=q.kind==='disc'&&rnd()<.8,a=arm?(i%2)*Math.PI+t*5.4+(rnd()-.5)*.7:rnd()*7,s=(rnd()-.5)*(q.kind==='ragged'?.35:.05);g.globalAlpha=.25+.6*rnd()*(1-t*.5);g.fillStyle=rnd()<.08?'#ff9fb0':t<.25?old:young;g.beginPath();g.arc((t+s)*r*Math.cos(a),(t+s)*r*Math.sin(a),Math.max(.4,r*(.008+.02*rnd())),0,7);g.fill();}
      g.globalAlpha=1;if(q.kind==='disc')glow(r*.3,old,'ff');}
    g.restore();}
  const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),chance=q=>{let s=1;for(const x of q.key)s=(s*31+x.charCodeAt(0))>>>0;return()=>{s^=s<<13;s^=s>>>17;s^=s<<5;s>>>=0;return s/4294967296;};};
  function portrait(w){const n=176,c=document.createElement('canvas');c.width=c.height=n;const g=c.getContext('2d'),q=w.galaxy,rnd=chance(q);
    if(q.round==null)one(g,q,n/2,n/2,n*.46,rnd);
    else for(let i=0;i<26;i++){const r=i?n*.44*Math.pow(rnd(),.7):0,a=rnd()*7;one(g,i?{kind:rnd()<.6?'ball':'disc',flat:.3+.7*rnd(),turn:rnd()*180}:q,n/2+r*Math.cos(a),n/2+r*Math.sin(a),i?n*(.025+.05*rnd()*rnd()):n*.16,rnd);}
    return c.toDataURL('image/png');}
  function world(q){const ly=q.mpc*1e6*LY,first=FIRST.indexOf(q.key),name=(q.facts&&q.facts.n||[]).find(x=>/^(NGC|IC|UGC|ESO|PGC) /.test(x))||q.key.replace('-',' ');
    const w={id:q.id,set:'far',kind:'galaxy',deep:self,galaxy:q,parent:null,order:first<0?FIRST.length:first,kids:[],moons:0,starK:q.kind==='ball'?4500:6500,ly,star:[q.ra,q.dec,ly],radiusKm:q.kpc*1e3*PC,system:()=>null,
      links:[...(q.photo?[q.photo.page]:[]),'https://ned.ipac.caltech.edu/byname?objname='+encodeURIComponent(name),'https://github.com/mattiaverga/OpenNGC','https://tdc-www.harvard.edu/2mrs/']};
    let small='';Object.defineProperty(w,'thumb',{enumerable:true,get:()=>small||(small=portrait(w))});return words(w);}
  // The galaxy a body beyond ours stands in: {id, title}. Data tell it by the field galaxy, black holes by their own name.
  const known=new Map(),HOLES=new Set(['m31','m87','cen-a','ngc-4258','perseus-a']);
  const place=w=>w.kind==='galaxy'?null:w.inGalaxy||(w.kind==='hole'&&HOLES.has(w.id)?w.id:null);
  const home=w=>{const q=known.get(place(w));return q?{id:q.id,title:title(q)}:null;};
  // Their names alone, 10 KB; true: there is something new to say of this body.
  const learn=async w=>{if(!place(w)||known.has(place(w)))return false;for(const q of await reads().named())if(q.ru)known.set(q.key,q);return known.has(place(w));};
  const stars=list=>list.map(q=>{known.set(q.key,q);return world(q);}).sort((a,b)=>a.order-b.order);
  const load=async()=>{const b=reads(),keys=await b.keys();return(await b.rows(keys.map((k,i)=>i))).filter(q=>q.ru&&q.kind!=='home');};
  const open=async id=>{const q=await reads().id(id);return q&&q.kind!=='home'?world(q):null;};
  async function more(text,only){const b=reads(),t=text.trim(),known=Object.keys(CALLED).filter(k=>t.length>2&&T(CALLED[k]).toLowerCase().includes(t));
    const rows=t?[...await b.find(t),...(await Promise.all(known.map(k=>b.find(k,3)))).flat()]:only?await b.told():[];return(await b.rows([...new Set(rows)])).filter(q=>q&&q.kind!=='home').map(world);}
  const day=d=>{const [y,m,n]=d.split('-').map(Number);return new Date(Date.UTC(y,(m||1)-1,n||1)).toLocaleDateString(T.locale,{timeZone:'UTC',year:'numeric',...m?{month:'long'}:{},...n?{day:'numeric'}:{}});};
  function cells(w,cell){const q=w.galaxy,k=kind(q),times=q.kpc/HOME;
    if(q.photo)cell('photo',T('Настоящий снимок'),'',T('Снимок: {who}',{who:q.photo.by})+' · '+(/^public/i.test(q.photo.free)?T('общественное достояние'):q.photo.free),true);
    const f=q.facts||{n:[]},one=x=>near2(x),suns=x=>T('{n} масс Солнца',{n:large(10**x)}),names=f.n.filter(n=>n!==q.en&&!w.title.includes(n)&&!/^(2MASX|IRAS|MCG)/.test(n)&&!CALLED[n]).slice(0,4).join(', ');
    if(q.round>=10)cell('many',T('Галактик на нашей карте'),fmt(q.round),T('Только яркие, в 10 миллионах световых лет от середины'));
    cell('span',T(k==='round'?'Поперечник главной галактики':'Поперечник'),light(wide(q)),T('{n} ширины нашей Галактики',{n:near2(times)}),true);
    cell('away',T('От Земли'),light(w.ly),T(HOW[f.how]||(q.mpc>50?HOW.v:'измерено')));
    cell('then',T('Свет в пути'),T('{n} лет',{n:large(w.ly)}),T('Такой давней мы её видим'));
    if(f.t)cell('klass2',T('Вид по Хабблу'),f.t,T(KIND[q.kind]));
    if(f.b||f.w)cell('seen',T('Блеск на небе'),T('{n} зв. вел.',{n:(f.w||f.b).toLocaleString(T.locale,{maximumFractionDigits:1})}),T((f.w||f.b)<6.5?'Видна простым глазом в тёмном месте':(f.w||f.b)<9.5?'Видна в бинокль':(f.w||f.b)<13?'Видна в любительский телескоп':'Видна только в большой телескоп'));
    if(f.a)cell('angle',T('Размер на небе'),f.a>=60?one(f.a/60)+'°':one(f.a)+'′',T('Луна занимает 31′'));
    if(f.v)cell('speed',T(f.v<0?'Приближается к нам':'Удаляется от нас'),T('{n} км/с',{n:fmt(Math.abs(f.v))}),T('Красное смещение {n}',{n:(f.v/299792.458).toLocaleString(T.locale,{maximumSignificantDigits:3})}));
    if(f.i&&q.kind==='disc')cell('tilt',T('Наклон'),fmt(f.i)+'°',T('0° плашмя к нам, 90° ребром'));
    if(f.s)cell('stars2',T('Масса звёзд'),suns(f.s),T('Оценка по инфракрасному свету'));
    if(f.h)cell('gas',T('Масса водорода'),suns(f.h),T('Измерено по радиоволнам'));
    if(f.y)cell('spin',T('Вращение'),T('{n} км/с',{n:fmt(f.y)}),T('Измерено по водороду'));
    if(f.f)cell('birth',T('Новые звёзды'),T('{n} масс Солнца в год',{n:one(f.f)}),T('Оценка по ультрафиолетовому и инфракрасному свету'));
    if(f.bh)cell('pit',T('Чёрная дыра в середине'),f.bh<0?T('легче {n} масс Солнца',{n:large(10**-f.bh)}):suns(f.bh),T(f.bh<0?'Точнее измерить не удалось':'Измерено по движению звёзд и газа'));
    if(f.gc)cell('balls',T('Шаровые скопления'),fmt(f.gc),T('Плотных звёздных шаров вокруг неё, оценка'));
    if(f.by||f.on)cell('found',T('Открыта'),f.on?String(f.on):'',f.by?f.by[T.code]||f.by.en||f.by.fr||'':'');
    if(f.sn){const l=f.sn,z=l.at(-1),mark=x=>'SN '+x.name+(x.type?' ('+x.type+')':'');cell('nova',T('Сверхновые'),l.slice(-6).reverse().map(mark).join(', ')+(l.length>6?' …':''),T('Всего {n}, последняя {d}. Каталог до 2015 года.',{n:fmt(l.length),d:z.day?day(z.day).replace(/\.$/,''):'?'}),true);}
    if(f.g)cell('group',T('В группе или скоплении'),T('Галактик: {n}',{n:fmt(f.g)}),T('Наш подсчёт по обзору 2MRS, только яркие'));
    if(f.near&&f.near!=='Milky Way')cell('mate',T('Сильнее всех её тянет'),NEAR[f.near]||f.near,T('Соседняя галактика'));else if(f.near)cell('mate',T('Сильнее всех её тянет'),T('Млечный Путь'),T('Соседняя галактика'));
    if(names)cell('alias',T('Другие обозначения'),names,'',true);
    const lack=LACK.filter(([x])=>!f[x]).map(x=>T(x[1]));if(lack.length)cell('lack',T('Нет в наших каталогах'),lack.join(', '),'',true);
    cell('known',T('Что здесь нарисовано'),k==='round'?T('Направления галактик измерены'):k==='ball'?T('Форма и размер измерены'):T('Размер и наклон измерены'),
      (k==='round'?T('Глубина галактик внутри скопления условная.'):q.kind==='ball'?T('Свет распределён как в похожих галактиках.'):q.disc?T('Диск взят с её собственного снимка.'):T('Диск взят со снимка похожей галактики.'))+' '+T('Звёзды вблизи нарисованы.')+' '+T('Яркость показана как на снимке с выдержкой.'),true);}
  const shots=new Map(),shot=q=>{let i=shots.get(q.id);if(!i){i=new Image();i.decoding='async';i.onload=()=>self.again&&self.again();i.src=q.photo.file+(root.GENESIS_V||'');shots.set(q.id,i);if(shots.size>12)shots.delete(shots.keys().next().value);}return i;};
  const draw={
    // The photograph whole: the canvas takes its shape.
    photo(g,w,W,H){const q=w.galaxy;if(!q.photo)return;const c=g.canvas,as=String(q.photo.wide);if(c.style.getPropertyValue('--as')!==as)c.style.setProperty('--as',as);const i=shot(q);if(!i.complete||!i.naturalWidth)return;
      const s=Math.min(W/i.naturalWidth,H/i.naturalHeight),x=i.naturalWidth*s,y=i.naturalHeight*s;g.imageSmoothingQuality='high';g.drawImage(i,(W-x)/2,(H-y)/2,x,y);},
    // It and, beside it in the same scale, our own.
    span(g,w,W,H){const q=w.galaxy,rnd=chance(q),r=Math.min(H*.46,(W-36)/2/(1+HOME/q.kpc)),R=r*HOME/q.kpc,f=Math.min(1,H*.46/R),x=12+r*f;one(g,{...q,flat:Math.max(q.flat,.5),turn:90},x,H/2,Math.max(r*f,1.5),rnd);
      const X=Math.min(W-12-R*f,x+r*f+12+R*f);g.strokeStyle='#ffffff70';g.setLineDash([3,3]);g.lineWidth=1;g.beginPath();g.ellipse(X,H/2,R*f,R*f*.5,0,0,7);g.stroke();g.setLineDash([]);if(R*f>24){g.fillStyle='#ffffffa0';g.font='11px system-ui,sans-serif';g.textAlign='center';g.textBaseline='middle';const t=T('Млечный Путь');if(g.measureText(t).width<R*f*1.8)g.fillText(t,X,H/2);}}
  };
  return Object.assign(self,{load,stars,home,learn,abroad:w=>!!place(w),world,open,more,title,words,cells,draw});
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisGalaxies=make;
})(typeof window!=="undefined"?window:globalThis);
