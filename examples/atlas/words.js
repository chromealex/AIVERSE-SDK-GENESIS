// The model's English replies in the reader's language: species, the tree, reasons, why the planet is so.
// One file for the atlas page (index.html, after i18n.js) and the Studio windows (studio/panel/main.js, packaged
// in front of it). The Russian in the patterns is the key of lang/<code>.js; a sentence with no pattern stays in English.
// Without i18n.js (Studio) T is Russian as written.
(function(g){
const make=()=>{
const T=g.T&&g.T.locale?g.T:(()=>{const RU={'день':['день','дня','дней'],'год':['год','года','лет'],'нога':['нога','ноги','ног'],'крыло':['крыло','крыла','крыльев'],
  'ласт':['ласт','ласта','ластов'],'плавник':['плавник','плавника','плавников'],'щупальце':['щупальце','щупальца','щупалец'],'вид':['вид','вида','видов']};
  const T=(s,v)=>v?String(s).replace(/\{(\w+)\}/g,(m,k)=>v[k]??m):s;T.code='ru';T.locale='ru-RU';
  T.num=(x,d=0)=>Number(x).toLocaleString('ru-RU',{maximumFractionDigits:d}).replace('-','\u2212');
  T.n=(n,w,d=1)=>{const f=RU[w]||[w,w,w],m=n%10,h=n%100;return T.num(n,d)+' '+(m==1&&h!=11?f[0]:m>=2&&m<=4&&(h<12||h>14)?f[1]:f[2]);};return T;})();
const fmt=(x,d=1)=>Number(x).toLocaleString(T.locale,{maximumFractionDigits:d});
const mass=mg=>mg>=1e9?fmt(mg/1e9)+T(' т'):mg>=1e6?fmt(mg/1e6)+T(' кг'):mg>=1e3?fmt(mg/1e3)+T(' г'):fmt(mg,0)+T(' мг');
const len=mm=>mm>=1000?fmt(mm/1000,2)+T(' м'):mm>=10?fmt(mm/10)+T(' см'):fmt(mm,0)+T(' мм');
const NICHE={grazer:T('травоядное'),predator:T('хищник'),flyer:T('летун'),crawler:T('мелкий ползун'),swimmer:T('пловец')};
const NICHES={grazer:T('Травоядные'),predator:T('Хищники'),flyer:T('Летуны'),crawler:T('Мелкие ползуны'),swimmer:T('Пловцы')};
const BIOME={'ice':T('ледник'),'tundra':T('тундра'),'needleleaf-forest':T('хвойный лес'),'broadleaf-forest':T('лиственный лес'),'rainforest':T('тропический лес'),'succulent-forest':T('суккулентный лес'),'woodland':T('редколесье'),'savanna':T('саванна'),'grassland':T('степь'),'shrubland':T('кустарники'),'desert':T('пустыня'),'barren':T('голые скалы'),'sea-ice':T('морской лёд'),'reef':T('риф'),'coastal-sea':T('прибрежное море'),'open-ocean':T('открытый океан')};
const ZONE={tropical:T('тропики'),temperate:T('умеренный пояс'),continental:T('континентальный климат'),polar:T('полярный пояс')};
const COVER={fur:T('в шерсти'),feathers:T('в перьях'),scales:T('в чешуе'),skin:T('с голой кожей'),chitin:T('в хитине'),shell:T('в панцире'),plates:T('в пластинчатой броне')};
const SKEL={endo:T('внутренний скелет'),exo:T('наружный скелет'),hydro:T('мягкое тело (гидроскелет)')};
const FORM={legged:T('на ногах'),limbless:T('безногое, ползает волной тела'),radial:T('колокол с венцом щупалец'),tentacled:T('мягкое тело с венцом рук'),gliding:T('планирует на кожных перепонках')};
const ONE={canopy:T('Дерево'),shrub:T('Куст'),ground:T('Трава'),aquatic:T('Водное растение')};
const NAME=n=>{const b=n.replace(' (hypothetical)','');return (RUNAME[b]||b)+(b===n?'':T(' (гипотетическая)'));};
const RUNAME={Earth:T('Земля'),Mars:T('Марс'),Venus:T('Венера'),'Planet of an F star':T('Планета звезды класса F'),'Super-Earth of a K star':T('Суперземля звезды класса K'),'Proxima Centauri b, near-infrared photosynthesis':T('Proxima Centauri b, фотосинтез в инфракрасном свете')};
const LAYER={canopy:T('Деревья'),shrub:T('Кустарники'),ground:T('Травы и наземный покров'),aquatic:T('Водные растения')};
const HABIT={branched:T('ветвистое'),columnar:T('колонновидное'),rosette:T('розетка'),tuft:T('дерновина'),cushion:T('подушка'),frond:T('гибкий стебель')};
const STEM={woody:T('деревянистый ствол'),succulent:T('сочный стебель'),herbaceous:T('травянистый'),flexible:T('гибкий')};
const LEAF={broad:T('широкие листья'),needle:T('хвоя'),frond:T('крупные рассечённые листья'),spine:T('листья стали колючками'),fleshy:T('толстые мясистые листья'),blade:T('узкие листья-лезвия'),scale:T('мелкие чешуевидные листья'),trap:T('листья-ловушки'),pitcher:T('листья-кувшины')};
const TRAIT={size:T('Размер'),form:T('Форма тела'),skeleton:T('Скелет'),blood:T('Кровь'),cover:T('Покров'),legs:T('Ноги'),wings:T('Крылья'),eyes:T('Глаза'),colour:T('Окраска'),place:T('Где живёт'),proportions:T('Пропорции'),history:T('История'),height:T('Высота'),habitat:T('Среда')};
const DRV={gravity:T('тяжесть'),productivity:T('продуктивность'),land:T('доля суши'),oxygen:T('кислород (pO₂)'),'air density':T('плотность атмосферы'),wind:T('ветер'),ocean:T('доля океана'),'body length':T('длина тела'),temperature:T('температура'),'radiation dose':T('доза радиации'),'flight index':T('индекс полёта'),'light at the eye':T('свет у глаза'),'red share of starlight':T('доля красного в свете'),'lives in':T('живёт'),'grows in':T('растёт'),'wind load':T('ветровая нагрузка'),aridity:T('сухость'),'growing season':T('вегетационный сезон'),'radiation to block':T('радиация, которую надо блокировать'),habitat:T('среда'),'cost of this body':T('цена этого тела'),'cheapest body':T('самое дешёвое тело'),'star':T('звезда'),'photon peak at the leaf':T('пик фотонов у листа'),'reaction centre':T('реакционный центр'),'red edge':T('красный край'),'photosynthesis edge':T('край фотосинтеза'),'ozone':T('озон'),'water vapour':T('водяной пар'),'usable photons':T('полезные фотоны')};
// Colour words of src/Pigment.h words().
const COLW={'near-black':T('почти чёрный'),'grey':T('серый'),'red':T('красный'),'orange-red':T('оранжево-красный'),'orange':T('оранжевый'),'yellow':T('жёлтый'),'yellow-green':T('жёлто-зелёный'),'green':T('зелёный'),'teal':T('сине-зелёный'),'blue':T('синий'),'violet':T('фиолетовый'),'purple':T('пурпурный'),'brown':T('бурый')};
const colw=w=>{w=String(w);if(COLW[w])return COLW[w];const m=/^(near-black|dark|pale) (.+)$/.exec(w);return m?T({'near-black':T('почти чёрный, {c}'),dark:T('тёмно-{c}'),pale:T('бледно-{c}')}[m[1]],{c:COLW[m[2]]||m[2]}):w;};
const VAL={legged:T('ноги'),limbless:T('без ног'),radial:T('радиальное'),tentacled:T('щупальца'),gliding:T('планер'),endo:T('внутренний'),exo:T('наружный'),hydro:T('гидроскелет'),endotherm:T('теплокровное'),ectotherm:T('холоднокровное'),fur:T('шерсть'),feathers:T('перья'),scales:T('чешуя'),skin:T('голая кожа'),chitin:T('хитин'),shell:T('панцирь'),plates:T('пластины'),burrowing:T('роющее')};
const tv=v=>{const [h,st,lf,...more]=String(v).split(' ');   // a plant: habit, stem, leaf
  return HABIT[h]&&STEM[st]&&LEAF[lf]&&!more.length?[HABIT[h],STEM[st],LEAF[lf]].join(', '):words(v);};
const words=v=>String(v).replace(/(\d+) legs/,(m,n)=>T.n(+n,'нога')).replace(/(\d+) wings/,(m,n)=>T.n(+n,'крыло')).replace(/\b[a-z]+\b/g,w=>VAL[w]||w);
const unitsRu=s=>local(s.replace(/(\d\.\d\d) g\b/g,'$1\u00a0g').replace(/ long$/,'').replace(/(\d) (t|kg|g|mg|m|cm|mm)\b/g,(m,d,u)=>d+' '+({t:T('т'),kg:T('кг'),g:T('г'),mg:T('мг'),m:T('м'),cm:T('см'),mm:T('мм')}[u]))).replace(/ C\b/g,' °C');
const name=w=>BIOME[w]||w;
const local=t=>T.locale&&!/^(en|zh|ja)/.test(T.locale)?t.replace(/(\d)\.(\d)/g,'$1,$2'):t;   // decimal comma
// Patterns for the atlas reasons (src/Atlas.h); a sentence with no pattern stays in English.
const RU=[
[/Body mass of the niche here (.+?)\. /,'Масса тела этой ниши здесь $1. '],
[/ for the food plants make \(sqrt of productivity, like the land area\)/,' for the food plants make (productivity)'],
[/ Cold blood needs far less food, so the same food grows a body x(\S+) heavier\./,' Холоднокровным нужно намного меньше пищи, поэтому на той же пище тело в $1 раза тяжелее.'],
[/A wing grows with the body and longer where flight is harder \(square root of the flight index\)\./,'Крыло растёт с телом и длиннее там, где летать труднее (корень из индекса полёта).'],
[/Legs grow with the body, shorter under gravity \(g\^-0\.5\); their thickness follows elastic similarity \(mass\^3\/8\)\./,'Ноги растут с телом и короче при сильной тяжести (g^−0,5); их толщина следует упругому подобию (масса^3/8).'],
[/Earth's grazer is 70 kg/,'Травоядное Земли — 70 кг'],
[/Earth's hunter is 31\.5 kg \(0\.45 of the grazer\)/,'хищник Земли — 31,5 кг (0,45 травоядного)'],
[/; here x(\S+) for the food plants make \(productivity\), x(\S+) for bones under gravity \(g\^-1\.5, square-cube\), x(\S+) for the land area \(sqrt\) and x(\S+) for the oxygen of aerobic power \(sqrt of the O2 partial pressure\)\./,'; здесь ×$1 за пищу (√ продуктивности растений), ×$2 за кости под тяжестью (g^−1,5, закон квадрата–куба), ×$3 за площадь суши (√) и ×$4 за кислород для аэробной мощности (√ парциального давления O₂).'],
[/Earth's flyer is 400 g; flight carries more in denser air \(x(\S+), density\^1\.5\) and less under gravity \(x(\S+), g\^-3\); O2 x(\S+), wind x(\S+)\./,'Летун Земли — 400 г; плотная атмосфера держит больше (×$1, плотность^1,5), тяжесть — меньше (×$2, g^−3); кислород ×$3, ветер ×$4.'],
[/Earth's crawler is 80 mg; tracheae set its length by the O2 partial pressure, so mass goes as pO2\^3 \(x(\S+)\), and x(\S+) for gravity\./,'Ползун Земли — 80 мг; трахеи ограничивают длину тела парциальным давлением O₂, поэтому масса ∝ pO₂³ (×$1), и ×$2 за тяжесть.'],
[/Earth's swimmer is 2 kg; x(\S+) for productivity, x(\S+) for the ocean's share of the planet, x(\S+) for oxygen; water carries the weight, so gravity does not enter\./,'Пловец Земли — 2 кг; ×$1 за продуктивность, ×$2 за долю океана, ×$3 за кислород; вес несёт вода, поэтому тяжесть не входит.'],
[/Not the cheapest body here: (\S+) would cost (\d+) less\. Evolution keeps a working body until a cheaper rival arrives and wins, so this line holds the niche by history \(who got there first\), not by design\./,'Здесь это не самое дешёвое тело: $1 стоило бы на $2 меньше. Эволюция держит работающее тело, пока не придёт и не победит более дешёвый соперник, поэтому линия держит нишу по праву истории (кто пришёл первым), а не по расчёту.'],
[/Fins, a soft body or a bell: water carries every swimmer, so the form is a matter of how it breathes and sees\./,'Плавники, мягкое тело или колокол: в воде вес несёт вода, форма решается дыханием и зрением.'],
[/Legs, a crawling body or gliding membranes, priced by load, heat and flight\./,'Ноги, ползание или перепонки: цена — нагрузка, тепло и полёт.'],
[/Skeleton price: load = length x gravity; an exoskeleton also suffocates past 150 mm x the O2 pressure \(tracheae\)\./,'Цена скелета: нагрузка = длина × тяжесть; наружный скелет ещё и задыхается длиннее 150 мм × давление O₂ (трахеи).'],
[/Warm blood costs food \(60 \/ sqrt of productivity\) and leaks heat as \(37 C - T\) \/ body length; cold blood is sluggish below 34 C\./,'Тёплая кровь стоит еды (60 / √продуктивность) и теряет тепло ∝ (37 °C − T) / длина тела; холоднокровные вялы ниже 34 °C.'],
[/Cover trades insulation \(fur, feathers\) against overheating above 28 C, blocking the radiation that passes the magnetic field \(scales, shell, plates\), its weight under gravity, and bare skin drying out\./,'Покров — это баланс: утепление (шерсть, перья) против перегрева выше 28 °C, защита от радиации, прошедшей магнитное поле (чешуя, панцирь, пластины), вес под тяжестью и пересыхание голой кожи.'],
[/Every leg pair has an overhead; the load \(length x gravity\) is shared between the pairs; two legs need balance a small or simple brain lacks\./,'Каждая пара ног стоит своих затрат; нагрузка (длина × тяжесть) делится между парами; двуногость требует равновесия, которого нет у мелкого или простого мозга.'],
[/Wings cost 250 x the flight index \(gravity\^1\.5 \/ sqrt\(air density\) x wind x sqrt\(size\); Earth's crow 1\.00\); flight fails past 4\./,'Крылья стоят 250 × индекс полёта (g^1,5 / √плотность атмосферы × ветер × √размер; ворона Земли = 1,00); выше 4 полёт невозможен.'],
[/ Here the best body with (.+?) instead costs (\d+) more\./,(m,a,b)=>' '+T('Лучшее тело с признаком «{a}» вместо этого дороже на {b}.',{a:tv(a),b})],
[/ Here the best body with (.+?) instead costs (-?\d+) less \(kept by history\)\./,(m,a,b)=>' '+T('Тело с признаком «{a}» здесь дешевле на {b} — признак удержан историей.',{a:tv(a),b})],
[/ No body without it works in this niche here\./,' Без этого признака тело в этой нише здесь не работает.'],
[/Eye size follows the light that reaches the eye as light\^-0\.5; a red star's light is partly lost to eyes like ours\./,'Размер глаза ∝ свет^−0,5; часть света красной звезды глазу недоступна.'],
[/Camouflage against the local foliage, whose pigment follows the star's light; darker where the radiation dose is high\./,'Маскировка под местную листву, чей пигмент подстроен под свет звезды; темнее там, где выше доза радиации.'],
[/The climate of the biome sets the prices above: (.+?), (\d+) mm of rain a year, light (\S+) x Earth's\./,'Климат биома задаёт все цены выше: $1, $2 мм осадков в год, свет ×$3 от земного.'],
[/A stem holds its own weight and the wind: taller under weak gravity and in still, thin air, shorter under heavy gravity, strong wind or little light\./,'Стебель держит свой вес и ветер: выше при слабой тяжести и тихой разреженной атмосфере, ниже при сильной тяжести, ветре или нехватке света.'],
[/The leaf, stem and habit with the lowest cost here: water loss \(aridity\), cold, wind, light and the radiation dose decide it\./,'Лист, стебель и облик с наименьшей ценой здесь: решают потеря воды (сухость), холод, ветер, свет и доза радиации.'],
[/ Next best: (.+?), (\d+) more\./,(m,a,b)=>' '+T('Следующий вариант: $1, дороже на $2.').replace('$1',tv(a)).replace('$2',b)],
[/Grows where its layer is viable: (.+?), (\d+) mm of rain\./,'Растёт там, где выживает его ярус: $1, $2 мм осадков.'],
[/Pigments sit where the light at the (leaf \(through this air\)|frond \(through the sea above it\)) is: the antenna absorbs at its photon peak, the reaction centre at the long end of the usable light, accessory pigments at the short end\. What they leave is the leaf's colour: ([a-z -]+)\./,(m,w,c)=>T(w.startsWith('leaf')?'Пигменты стоят там, где свет у листа (после этой атмосферы): антенна поглощает на пике фотонов, реакционный центр — на длинном краю полезного света, вспомогательные пигменты — на коротком. Что они оставляют, и есть цвет листа: {c}.':'Пигменты стоят там, где свет у слоевища (под толщей воды над ним): антенна поглощает на пике фотонов, реакционный центр — на длинном краю полезного света, вспомогательные пигменты — на коротком. Что они оставляют, и есть цвет листа: {c}.',{c:colw(c)})],
[/ Usable photons are scarce \((\S+) of Earth's\), so the antenna spreads over all the light and the leaf darkens\./,' Полезных фотонов мало ($1 от земных), поэтому антенна расползается на весь свет и лист темнеет.'],
[/ Photosynthesis here reaches (\d+) nm, so the main pigment sits in the near infrared and visible light is partly reflected\./,' Фотосинтез здесь доходит до $1 нм, поэтому главный пигмент сидит в ближнем ИК, а видимый свет частично отражается.'],
[/ In autumn the accessory pigment stays \(([a-z -]+)\), after cold nights a screening pigment adds ([a-z -]+)\./,(m,a,b)=>' '+T('Осенью остаётся вспомогательный пигмент ({a}), после холодных ночей экранирующий пигмент добавляет {b}.',{a:colw(a),b:colw(b)})],
[/ The star's photons peak near (\d+) nm \(the Sun's: 636 nm\); through this air the light at the ground peaks at (\d+) nm \(Earth: ~685 nm\), where a light-harvesting pigment would absorb, with its reaction centre near (\d+) nm and a red edge at (\d+) nm \(photosynthesis edge (\d+) nm\)\. Leaves would look ([a-z -]+?)(: usable photons are scarce, so the antenna would spread over all the light there is)?\./,(m,a,b,c,d,e,w,x)=>' '+T('Фотоны звезды на пике около {a} нм (у Солнца 636 нм); после этой атмосферы свет у земли пикует на {b} нм (Земля ~685 нм) — там поглощал бы светособирающий пигмент, реакционный центр около {c} нм, красный край на {d} нм (край фотосинтеза {e} нм). Листья были бы {w}.',{a,b,c,d,e,w:colw(w)})+(x?' '+T('Полезных фотонов мало, поэтому антенна ловила бы весь доступный свет.'):'')],
];
// Patterns for why the planet is as it is (src/Exoplanet.h, ExoplanetSolvent.h, ExoplanetMinds.h `because`).
const WHERE={surface:T('Поверхность'),subsurface:T('Под поверхностью'),clouds:T('Облака')};
const LIQ={water:T('вода'),'water-under-ice':T('вода подо льдом'),'sulfuric-acid':T('серная кислота'),none:T('нет'),ammonia:T('аммиак'),methane:T('метан')};
const WHY=[
[/A (\S+) K star of (\S+) M_sun at (\S+) Gyr: (\S+) L_sun \(it brightens over its (\S+) Gyr on the main sequence\); (\d+) % of its visible light is red \(the Sun gives 50 %\)\./,'Звезда с температурой $1 K, $2 массы Солнца, возраст $3 млрд лет, светимость $4 солнечной (за $5 млрд лет на главной последовательности она постепенно разгорается). На красный свет приходится $6 % её видимого света, у Солнца 50 %.'],
[/The planet gets (\S+) times Earth's sunlight\./,'Планета получает $1 земного потока света.'],
[/For this star the conservative habitable zone is (\S+) \(maximum CO2 greenhouse\) to (\S+) \(runaway greenhouse\), the optimistic one (\S+) \(early Mars\) to (\S+) \(recent Venus\):/,'Для этой звезды осторожная зона обитаемости лежит от $1 (предел парника CO₂) до $2 (неудержимый парник), широкая — от $3 (ранний Марс) до $4 (недавняя Венера):'],
[/the planet is in the conservative zone\./,'планета в осторожной зоне.'],
[/the planet is outside both, too hot\./,'планета вне обеих зон, там слишком жарко.'],
[/the planet is outside both, too cold\./,'планета вне обеих зон, там слишком холодно.'],
[/Mass (\S+) M_earth and radius (\S+) R_earth fit Earth-like rock: surface gravity (\S+) g\./,'Масса $1 и радиус $2 земных подходят каменной планете: тяжесть $3 g.'],
[/The star's lifetime X-ray and ultraviolet dose is (\S+) times Earth's; against escape velocity (\S+) km\/s that keeps (\d+) % of an Earth-like air \(shoreline index (\S+), Earth 2\.8\)\./,'Доза рентгена и ультрафиолета за всю жизнь звезды — $1 земной. При скорости убегания $2 км/с планета удержит $3 % атмосферы земного типа (индекс береговой линии $4, у Земли 2.8).'],
[/Surface pressure (\d+) Pa\./,(m,p)=>T('Давление у поверхности {p} кПа.',{p:fmt(p/1000,p<10000?2:0)})],
[/Assumed to have kept an Earth-like inventory of air \(what-if\): (\d+) Pa\./,(m,p)=>T('Допущение «что если»: планета сохранила запас атмосферы, как у Земли, давление {p} кПа.',{p:fmt(p/1000,0)})],
[/Today's output is measured: X-ray plus the EUV it implies is (\S+) of the starlight \((\S+) times the Sun's share\)\./,'Сегодняшнее излучение измерено: рентген и связанный с ним крайний ультрафиолет дают $1 света звезды ($2 доли Солнца).'],
[/Water left: (\S+) Earth oceans \(escape index (\S+), Earth 1\); (\d+) % of the surface is open water\./,'Осталось воды: $1 земного океана (индекс убегания $2, у Земли 1). Открытая вода занимает $3 % поверхности.'],
[/Mean surface (\S+) C: absorbed sunlight gives (\d+) K, the greenhouse adds (-?\d+) K \((?:at a notional surface; )?CO2 ([\d.e+-]+) ppm(, water vapour)?, longwave optical depth (\S+)\)\./,(m,t,a,g,c,v,d)=>T('Средняя температура поверхности {t} C: поглощённый свет даёт {a} K, парник добавляет {g} K ({c}, оптическая толщина в тепловых лучах {d}).',{t,a,g,d,c:'CO₂ '+(c>=10000?fmt(c/10000,1)+' %':c+' ppm')+(v?', '+T('водяной пар'):'')})],
[/The air's pressure or CO2 is measured; only the temperature is solved\./,'Давление атмосферы или CO₂ измерены, расчёт находит только температуру.'],
[/Rock weathering in rain removes CO2 faster when warm, so CO2 settles where outgassing and weathering balance\./,'В тепле дожди быстрее связывают CO₂ в породах, поэтому его ровно столько, при котором вулканы и выветривание уравновешены.'],
[/Too little water is left to make seas: what remains is frozen or trapped, so the surface stays dry\./,'Для морей воды слишком мало: остаток замёрз или связан, поверхность сухая.'],
[/Above the runaway edge the oceans evaporated and the carbon stayed in the air\./,'За порогом неудержимого парника океаны испарились, а углерод остался в атмосфере.'],
[/The air holds no stable wet balance at this light: the oceans boil away\./,'При таком свете влажная атмосфера не находит устойчивого равновесия: океаны выкипают.'],
[/Without liquid water nothing weathers the CO2, but at this cold it freezes onto the ground: the air holds only (\S+) Pa of it\./,'Без жидкой воды CO₂ не уходит в породу, но на таком холоде он вымерзает на поверхность: в атмосфере остаётся только $1 Па.'],
[/The planet still spins \(day (\S+) h\), so heat spreads around it; its tropics run ~15 K above the mean\./,'Планета вращается (сутки $1 ч), тепло расходится по ней, тропики примерно на 15 K теплее среднего.'],
[/Tides stopped the spin \(despinning takes (\S+) Gyr of the star's (\S+)\): one side always faces the star\./,'Приливы остановили вращение (на это нужно $1 млрд лет, звезде $2): к звезде всегда повёрнута одна сторона.'],
[/The radius is (\S+) % above an Earth-like rock: (\S+) % of water over a core like Earth's would explain it, and so would a dry rock with less iron\. The density does not decide, so no more water is assumed than Earth had\./,'Радиус на $1 % больше, чем у каменной планеты с земным составом. Это объяснят $2 % воды поверх земного ядра, но так же и сухая порода, где меньше железа. Плотность не решает, поэтому воды взято столько, сколько было у Земли.'],
[/The surface pressure is given \((\S+) Pa\), so assuming that the air was retained changes nothing in it\. Leave the pressure out to try that\./,'Давление задано измерением ($1 Па), поэтому допущение «атмосфера сохранилась» его не меняет.'],
[/Weathering has taken the air down to water's triple point \(611 Pa\) and stopped there: any lower and no liquid water is left to weather rock, any higher and it goes on\./,'Выветривание довело атмосферу до тройной точки воды (611 Па) и остановилось: ниже неё нет жидкой воды, которая разъедает породу.'],
[/Brines and ice below ground could still hold microbes\./,'В рассолах и льду под поверхностью ещё могут жить микробы.'],
[/Photosynthesis would leave (\S+) ppm of oxygen by now, starlight splitting CO2 (\S+) ppm: this trace is not a sign of life\. It is far below what an ozone layer or animals need, so the verdict is the same\./,'Фотосинтез оставил бы к этому времени $1 ppm кислорода, а распад CO₂ на свету даёт $2 ppm: такой след кислорода не признак жизни. Для озонового слоя и животных его слишком мало.'],
[/Weathering took CO2 out until the air reached water's triple point, where liquid water and weathering end\./,'Выветривание забирало CO₂, пока атмосфера не дошла до тройной точки воды: дальше нет ни жидкой воды, ни выветривания.'],
[/The air carries (\d+) % of the possible heat to the night side, so the warmest point is (\S+) C and the night side (\S+) C\./,'Атмосфера переносит на ночную сторону $1 % возможного тепла: в самой тёплой точке $2 C, на ночной стороне $3 C.'],
[/If microbes that make methane live there, they keep (\S+) ppm of CH4 in the air \(the climate counts it\); oxygen destroys it, so the less O2, the more CH4 \(an anoxic biosphere keeps hundreds of ppm, like the young Earth\)\./,'Если там живут микробы, выделяющие метан, они держат в атмосфере $1 ppm CH₄, и климат это учитывает. Кислород разрушает метан: чем меньше O₂, тем больше CH₄ (без кислорода его сотни ppm, как на молодой Земле).'],
[/Photosynthesis, if life has begun, gets (\S+) times Earth's usable photons \((\S+) nm\) and makes (\S+) % of Earth's output; over (\S+) Gyr that gives (\S+) % O2 \((\d+) Pa\)\./,(m,a,n,b,g,o,p)=>T('Если жизнь зародилась, фотосинтезу достаётся {a} земных полезных фотонов ({n} нм), и он даёт {b} % земной продукции. За {g} млрд лет это {o} % O₂{p}.',{a,n,b,g,o:+o<.01?'<0.01':o,p:p>=100?' ('+fmt(p/1000,1)+' '+T('кПа')+')':''})],
[/Earth needed ~3\.9 Gyr of life to reach 21 %\./,'Земле, чтобы дойти до 21 %, понадобилось около 3.9 млрд лет жизни.'],
[/No liquid water at the surface: no photosynthesis, no oxygen in the air\./,'На поверхности нет жидкой воды: нет ни фотосинтеза, ни кислорода в атмосфере.'],
[/Conditions allow life up to animals, which is not a claim that it is there: liquid water, light for producers and, if they have been at work as long as on Earth, enough oxygen \(above 2\.1 kPa\) for large animals\./,'Условия допускают жизнь вплоть до животных, но не доказывают, что она там есть: жидкая вода, свет для фотосинтеза и, если он идёт так же давно, как на Земле, достаточно кислорода для крупных животных (больше 2.1 кПа).'],
[/Conditions allow life up to plants, which is not a claim that it is there: liquid water and light for producers, but large animals need about 2\.1 kPa of O2 and the air would have (\d+) Pa\./,'Условия допускают жизнь вплоть до растений, но не доказывают, что она там есть: жидкая вода и свет для фотосинтеза. Крупным животным нужно около 2.1 кПа O₂, а в атмосфере было бы $1 Па.'],
[/Conditions allow life up to plants, which is not a claim that it is there: liquid water, light for producers and (\d+) Pa of O2, but no large animals\./,'Условия допускают жизнь вплоть до растений, но не доказывают, что она там есть: жидкая вода, свет для фотосинтеза и $1 Па O₂, но крупных животных нет.'],
[/The (\S+) kPa of CO2 in the air would kill large animals \(fish die at 3-5 kPa\)\./,'$1 кПа CO₂ в атмосфере убили бы крупных животных (рыбы гибнут при 3–5 кПа).'],
[/Even the coolest part of the surface, (\d+) C, is hotter than any animal stands \(50 C\)\./,'Даже самое прохладное место на поверхности, $1 °C, горячее, чем выдерживает любое животное (50 °C).'],
[/Its CO2 and heat are within what animals stand \(5 kPa, 50 C\)\./,'CO₂ и жара в пределах, которые животные выдерживают (5 кПа, 50 °C).'],
[/Conditions allow no life, which is not a claim that it is there: liquid water under pressure, but even the coolest part of the surface is hotter than any known life stands \(122 C\)\./,'Условия не допускают жизни: жидкая вода под давлением есть, но даже самое прохладное место на поверхности горячее, чем выдерживает любая известная жизнь (122 °C).'],
[/Conditions allow microbes under ice or rock, which is not a claim that it is there: the surface is hostile, but water under the ice or rock could host microbes fed by rock chemistry\./,'Условия допускают микробов подо льдом или в породе, но не доказывают, что они там есть: поверхность непригодна, а в воде под ней могли бы жить микробы на химии пород.'],
[/Conditions allow no life, which is not a claim that it is there: no liquid water anywhere this model can see\./,'Условия не допускают жизни: модель нигде не находит жидкой воды.'],
[/Age (\S+) Gyr \(life from ~0\.7, oxygenic photosynthesis from ~1\.5 Gyr, as on Earth\)\./,'Возраст $1 млрд лет (жизнь примерно с 0.7, кислородный фотосинтез примерно с 1.5 млрд лет, как на Земле).'],
[/Land plants: an ozone layer or a star weak in UV-B \((\S+) of Earth's\) would let them leave the water\./,'Растения могли бы выйти на сушу под озоновым слоем или у звезды со слабым ультрафиолетом (UV-B здесь $1 земного).'],
[/Solvent: ([a-z-]+)\./,(m,a)=>T('Растворитель: {a}.',{a:LIQ[a]||a})],
[/Carbon chemistry in water, as on Earth: proteins, DNA\/RNA, phospholipid membranes\./,'Углеродная химия в воде, как на Земле: белки, ДНК и РНК, мембраны из фосфолипидов.'],
[/Carbon chemistry in hot water: heat-stable proteins and saturated membranes, like Earth's thermophiles\./,'Углеродная химия в горячей воде: стойкие к жару белки и насыщенные мембраны, как у земных термофилов.'],
[/Chemolithotrophs in water under ice or rock, living on hydrogen from water-rock reactions \(no sunlight\)\./,'Микробы в воде подо льдом или в породе живут без света, на водороде из реакций воды с породой.'],
[/Metabolism would run at (\S+) times the pace of Earth's life \(at (\S+) C where producers would live\)\./,'Обмен веществ шёл бы со скоростью $1 земной (при $2 C там, где жили бы фотосинтетики).'],
[/No liquid that life could use at these temperatures\./,'При таких температурах нет жидкости, пригодной для жизни.'],
[/Too hot: no known chemistry of life survives above 122 C\./,'Слишком жарко: ни одна известная химия жизни не выдерживает больше 122 C.'],
[/The star's photons peak near (\d+) nm \(the Sun's: 636 nm\); through this air the light at the ground peaks at (\d+) nm \(Earth: ~685 nm\), where a light-harvesting pigment would absorb, with its reaction centre near (\d+) nm and a red edge at (\d+) nm \(photosynthesis edge (\d+) nm\)\./,'Больше всего фотонов звезда даёт около $1 нм (Солнце 636 нм). У поверхности максимум на $2 нм (на Земле около 685): там поглощал бы пигмент-антенна, реакционный центр был бы у $3 нм, красный край листвы у $4 нм (граница фотосинтеза $5 нм).'],
[/Leaves would look ([a-z -]+)(: usable photons are scarce, so the antenna would spread over all the light there is)?\./,(m,c,s)=>T('Цвет листвы: {c}.',{c:colw(c)})+(s?' '+T('Полезных фотонов мало, поэтому антенна ловила бы весь доступный свет.'):'')],
[/(surface|subsurface|clouds) \(([a-z-]+)(, speculative)?\): /g,(m,w,l,s)=>WHERE[w]+' ('+(LIQ[l]||l)+(s?', '+T('гипотеза'):'')+'): '],
[/Liquid water at the surface: the habitat of Earth's own life\./,'Жидкая вода на поверхности, среда земной жизни.'],
[/No liquid that life could use anywhere this model can see: (\S+) is ([a-z]+) here\./,(m,f,p)=>T('Модель нигде не находит жидкости, пригодной для жизни: {f} здесь {p}.',{f:f.replace('H2O',T('вода')),p:({solid:T('твёрдая'),gas:T('в виде пара'),vapour:T('в виде пара'),supercritical:T('сверхкритическая')}[p]||p)})],
[/Internal heat (\d+) mW\/m2 \(Earth 87\) keeps water liquid under (\S+) km of ice \(conduction through ice from (\S+) C to 0 C\)\. Ice this thick blocks starlight: life there would feed on rock chemistry\./,'Тепло недр, $1 мВт/м² (у Земли 87), держит воду жидкой под $2 км льда (от $3 C наверху до 0 C внизу). Такой лёд не пропускает свет: жизнь там питалась бы химией пород.'],
[/The air cools upward: at (\S+) bar it is 27 C, as in Venus's middle clouds \(~55 km\)\. But clouds over a dry hot planet are concentrated sulfuric acid: water activity ~0\.004, far below the 0\.585 at which any known cell divides\. Only a life that does not need free water could live there\./,'Кверху атмосфера остывает: на уровне $1 бар там 27 C, как в средних облаках Венеры (около 55 км). Но облака сухой горячей планеты состоят из концентрированной серной кислоты: активность воды около 0.004, а известные клетки делятся только выше 0.585. Там могла бы жить лишь жизнь, которой не нужна свободная вода.'],
[/Oxygen (\S+) % of the air: wood does not keep burning below about 16 %, however dense the air\./,'Кислорода в атмосфере $1 %: ниже примерно 16 % дерево не горит при любой плотности атмосферы.'],
[/Land plants for only (\S+) Gyr before the minds: little coal or oil buried\./,'До появления разума растения на суше прожили лишь $1 млрд лет: угля и нефти накопилось мало.'],
];
const why=s=>{let t=String(s||'');if(T.code==='en')return t;for(const [a,b] of WHY)t=t.replace(a,typeof b==='string'?T(b):b);return t===String(s||'')?t:local(t).replace(/(\d) C\b/g,'$1 °C');};
const ru=s=>{if(T.code==='en')return s;let t=why(s);for(const [a,b] of RU)t=t.replace(a,typeof b==='string'?T(b):b);return unitsRu(t);};
const PLACE=p=>{if(p==='subsurface')return T('под поверхностью');if(p==='surface')return T('поверхность');const m=/^([a-z-]+) \(([a-z]+)(?:, (north|south))?\)$/.exec(p||'');return m?name(m[1])+' ('+(ZONE[m[2]]||m[2])+(m[3]?', '+(m[3]=='north'?T('север'):T('юг')):'')+')':p=='the whole planet'?T('вся планета'):p;};
const DRAWN={'coat pattern':T('узор покрова'),'exact shade':T('точный оттенок'),'face':T('морда'),'head, neck and tail':T('доли головы, шеи и хвоста'),'antlers':T('рога'),'beak':T('клюв'),'ears':T('уши'),'antennae':T('усики'),'toes and claws':T('пальцы и когти'),'bark':T('кора'),'flower colour':T('цвет цветков'),'branch layout':T('расположение ветвей')};
function bodyWords(s,t){
  const p=t.split('/');
  if(s.kingdom==='plant')return (HABIT[p[0]]||p[0])+', '+(LEAF[p[2]]||p[2]);
  const f=p[5]||'legged',limbs=[];
  if(+p[3])limbs.push(f==='flippered'?T.n(p[3]*2,'ласт'):T.n(p[3]*2,'нога'));if(+p[4])limbs.push(T.n(p[4]*2,'крыло'));
  const extra={limbless:T('без ног'),gliding:T('планирует'),burrowing:T('роет норы'),tentacled:T('щупальца'),radial:T('колокол'),flippered:''}[f];if(extra)limbs.push(extra);
  if(!limbs.length)limbs.push(T('плавники'));
  return limbs.join(', ')+'; '+(p[1]==='endotherm'?T('теплокровное'):T('холоднокровное'))+', '+(VAL[p[2]]||p[2]);
}
function title(s){
  if(s.kingdom==='animal')return (NICHE[s.group]||s.group)[0].toUpperCase()+(NICHE[s.group]||s.group).slice(1)+' — '+PLACE(s.place).replace(/ \(.*/,'');
  if(s.kingdom==='plant')return (ONE[s.group]||s.group)+': '+(HABIT[s.habit]||s.habit)+', '+(LEAF[s.leaf]||s.leaf);
  return T('Микробы: ')+(s.group==='subsurface'?T('под поверхностью'):s.group==='surface'?T('на поверхности'):s.group);
}
const cap=t=>t[0].toUpperCase()+t.slice(1);
function describe(s){
  if(s.kingdom==='animal'){
    const parts=[cap(T('{blood} {who} {cover}',{blood:s.thermo==='endotherm'?T('теплокровное'):T('холоднокровное'),who:NICHE[s.group]||s.group,cover:COVER[s.cover]||s.cover}))];
    parts.push(SKEL[s.skeleton]||s.skeleton);
    if(s.form&&s.form!=='legged')parts.push(FORM[s.form]||s.form);
    const limbs=[];if(s.legPairs)limbs.push(T.n(s.legPairs*2,'нога'));if(s.wingPairs)limbs.push(T.n(s.wingPairs*2,'крыло'));if(s.finPairs)limbs.push(T.n(s.finPairs*2,'плавник'));if(s.arms)limbs.push(T.n(s.arms,'щупальце'));
    if(limbs.length)parts.push(limbs.join(', '));
    if(s.hornMm>0)parts.push(T('рога ')+len(s.hornMm));if(s.beak)parts.push(T('клюв'));if(s.antennae)parts.push(T('усики'));if(s.plates)parts.push(s.plates+T(' полос брони'));
    parts.push((s.forwardEyes?T('глаза вперёд, как у охотника'):T('глаза по бокам'))+(s.eyePermille!=1000?' (×'+fmt(s.eyePermille/1000,2)+T(' к земным)'):''));
    return parts.join('; ')+T('. Масса ')+mass(s.massMg)+T(', длина тела ')+len(s.lengthMm)+(s.legMm?T(', ноги ')+len(s.legMm):'')+(s.wingMm?T(', крыло ')+len(s.wingMm):'')+'.';
  }
  if(s.kingdom==='plant')return [(HABIT[s.habit]||s.habit)[0].toUpperCase()+(HABIT[s.habit]||s.habit).slice(1),STEM[s.stem]||s.stem,LEAF[s.leaf]||s.leaf].join(', ')+(s.floats?T(', с газовыми поплавками'):'')+(s.waxy?T(', восковой налёт'):'')+T('. Высота ')+len(s.heightMm)+T(', крона ')+len(s.crownMm)+T(', покрывает ')+fmt(s.coverPermille/10,0)+T(' % своего яруса.');
  const t=s.description||'';if(T.code==='en')return t;
  return t.replace(/^(\w+) microbes in ([\w-]+)/,(m,w,sv)=>T('Микробы ')+(w=='subsurface'?T('под поверхностью'):w=='surface'?T('на поверхности'):w)+T(' в ')+({water:T('воде'),'water-under-ice':T('воде подо льдом')}[sv]||LIQ[sv]||sv)).replace('living on starlight, then chemistry',T('питаются светом звезды, а где его нет — химией')).replace(/living on hydrogen from water-rock reactions \(serpentinisation\), no light/,T('питаются водородом из реакций воды с породой (серпентинизация), без света')).replace('(speculative: no known life uses this)',T('(гипотеза: известная жизнь так не живёт)'));
}

// A node of the atlas tree in Russian; s is its species, obs whether life is observed there.
const treeLabel=(n,s,obs)=>{
  if(n.kind==='minds'){const m=n.minds||{};if(m.ceiling==='none')return T('Разумных нет');
    return T('Разумные: ')+({land:T('суша'),sea:T('море'),'under-ice':T('подо льдом')}[m.habitat]||m.habitat||'')+', '+T('потолок:')+' '+({tools:T('орудия'),fire:T('огонь'),metal:T('металл'),industry:T('промышленность'),astronomy:T('астрономия'),spaceflight:T('космос')}[m.ceiling]||m.ceiling||'');}
  if(n.kind==='root')return n.id==='planet'?T('Условий для жизни нет'):obs?T('Первая жизнь'):T('Первая жизнь, если зародилась');
  if(n.id==='microbes')return T('Микробы');if(n.id==='plants')return T('Фотосинтез: растения')+(obs?'':T(' (если жизнь зародилась)'));if(n.id==='animals')return T('Животные');
  if(n.id.startsWith('layer-'))return LAYER[n.id.slice(6)]||n.id;
  if(n.species)return s?title(s):n.label;
  const t=(n.topology||'').split('/');return (NICHE[n.niche]||n.niche||'')+(t.length>2?' · '+(VAL[t[1]]||t[1])+', '+(VAL[t[2]]||t[2]):'');
};

// Patterns for the exoplanet window of Studio: levers, minds' ladder, microbes.
const CLIM={temperate:T('умеренный'),frozen:T('замёрзший'),dry:T('сухой'),airless:T('без атмосферы'),runaway:T('неудержимый парник'),envelope:T('газовая оболочка'),hot:T('горячий')};
const ALLOW={'no life':T('не допускают жизни'),'microbes':T('допускают микробов'),'life up to plants':T('допускают жизнь до растений'),'life up to animals':T('допускают жизнь до животных'),'microbes under ice or rock':T('допускают микробов подо льдом или в породе')};
const LEVER={'distance from the star':T('расстояние до звезды'),'starting water':T('вода вначале'),'starting air and carbon':T('атмосфера и углерод вначале'),'age':T('возраст'),'star temperature':T('температура звезды'),'star luminosity':T('светимость звезды'),'star mass':T('масса звезды'),'eccentricity':T('эксцентриситет'),'mass':T('масса'),'radius':T('радиус')};
WHY.push(
[/^([a-z ]+?) (-?[\d.]+) -> (-?[\d.]+): /,(m,k,a,b)=>(LEVER[k]||k)+' '+a+' → '+b+': '],
[/\b(temperate|frozen|dry|airless|runaway|envelope|hot), conditions allow (no life|microbes under ice or rock|microbes|life up to plants|life up to animals)(\.?)/,(m,c,a,d)=>(CLIM[c]||c)+T(', условия ')+ALLOW[a]+d],
[/ \(measured surface values set aside: the physics alone\)/,T(' (измерения поверхности отложены: только физика)')],
[/If the planet had kept an Earth-like air and ocean: /,T('Если бы планета сохранила земные атмосферу и океан: ')],
[/Hands or their like and stone, shell or bone: tool use is widespread among Earth's animals\./,T('Руки или их подобие и камень, раковина или кость: орудиями пользуются многие животные Земли.')],
[/Oxygen (\S+) % and dry wood: open fire lights and keeps burning\./,T('Кислорода $1 % и сухая древесина: открытый огонь разгорается и держится.')],
[/A charcoal fire reaches copper's 1083 C and iron's 1535 C; ores in the rock\./,T('Угольный огонь даёт 1083 C для меди и 1535 C для железа; руды есть в породе.')],
[/Land plants for (\S+) Gyr before the minds: coal and oil to burn\./,T('Растения на суше за $1 млрд лет до разума: есть уголь и нефть.')],
[/Clear skies show the stars\./,T('Ясное небо открывает звёзды.')],
[/Clear skies show the stars \(from the night side or the terminator\)\./,T('Ясное небо открывает звёзды (с ночной стороны или с линии терминатора).')],
[/No minds to use them\./,T('Некому ими пользоваться.')],[/No fire under water\./,T('Под водой огня нет.')],[/No fire without minds\./,T('Без разума нет огня.')],
[/Air of (\S+) kPa: below the lowest pressure at which anything was seen to burn\./,T('Атмосфера $1 кПа: ниже самого низкого давления, при котором что-либо горело.')],
[/Oxygen (\S+) %: fire burns but is hard to light below 18 %\./,T('Кислорода $1 %: огонь горит, но ниже 18 % его трудно разжечь.')],
[/ \(Thin air: thresholds measured above 41 kPa\.\)/,T(' (Разреженная атмосфера: пороги измерены выше 41 кПа.)')],
[/No fire to smelt with\./,T('Нет огня, чтобы плавить металл.')],
[/Oxygen (\S+) %: a charcoal fire does not reach copper's 1083 C below about 18 %\./,T('Кислорода $1 %: ниже примерно 18 % угольный огонь не даёт 1083 C, нужных меди.')],
[/No metal to build engines from\./,T('Нет металла для машин.')],[/No industry to build instruments\./,T('Нет промышленности для приборов.')],
[/A cloud deck over the whole planet hides the sky\./,T('Сплошной слой облаков скрывает небо.')],[/Methane haze hides the stars\./,T('Метановая дымка скрывает звёзды.')],
[/Air of (\S+) bar scatters the sky into a glow\./,T('Атмосфера в $1 бар рассеивает небо в сплошное свечение.')],
[/No astronomy to aim for\./,T('Нет астрономии, чтобы знать, куда лететь.')],
[/Escape velocity (\S+) km\/s: chemical rockets cannot reach orbit beyond about 27 km\/s\./,T('Вторая космическая скорость $1 км/с: химические ракеты не выходят на орбиту выше примерно 27 км/с.')],
[/The planet is never habitable: no liquid water for life to start\./,T('Планета никогда не бывает обитаемой: нет жидкой воды, чтобы зародилась жизнь.')],
[/The chain of life does not reach minds before the window closes \((.+?)\)\./,T('Цепочка жизни не доходит до разума, пока окно открыто ($1).')],
[/The chain of life does not reach minds within 20 Gyr: the conditions for its last steps do not come\./,T('За 20 млрд лет цепочка жизни не доходит до разума: условий для последних шагов не наступает.')],
[/Frozen at the minds' age: only an ocean under the ice, with no air to burn in\./,T('К возрасту разума планета замёрзла: только океан подо льдом, без атмосферы для огня.')],
[/A global ocean over high-pressure ice: no dry land for minds to walk on\./,T('Сплошной океан над льдом высокого давления: разуму негде выйти на сушу.')],
[/A global ocean: no dry land for minds to walk on\./,T('Сплошной океан: разуму негде выйти на сушу.')],
[/No ozone shield against the star's ultraviolet, so producers and the minds that eat them stay in the water\./,T('Нет озонового щита от ультрафиолета звезды, поэтому продуценты и питающийся ими разум остаются в воде.')],
[/Dry land \((\d+) % of the surface\) under a star too weak in ultraviolet to need an ozone shield, with land plants\./,T('Суша ($1 % поверхности) у звезды со слабым ультрафиолетом, где озоновый щит не нужен, с растениями.')],
[/^hearing and echolocation$/,T('слух и эхолокация')],[/^hearing \(dense air carries sound far\)$/,T('слух (плотная атмосфера далеко несёт звук)')],
[/^vision with large eyes \(dim light\)$/,T('зрение, большие глаза (тусклый свет)')],[/^vision$/,T('зрение')],
[/^no days: lives along the terminator ring$/,T('суток нет: живёт вдоль кольца терминатора')],[/^days of (\S+) h$/,T('сутки $1 ч')],
[/Escape velocity (\S+) km\/s: a rocket needs (\S+) times Earth's fuel per kilogram in orbit\./,T('Вторая космическая скорость $1 км/с: ракете нужно ×$2 земного топлива на килограмм груза на орбите.')],
[/Dry land \((\d+) % of the surface\) under an ozone shield, with land plants\./,T('Суша ($1 % поверхности) под озоновым щитом, с растениями.')],
[/^in water, wet ground and on sea floors$/,T('в воде, во влажной почве и на дне морей')],
[/^under the ice$/,T('подо льдом')],[/^in rock and brines below ground$/,T('в породе и рассолах под землёй')],
[/^chemical energy \(hydrogen, sulphur, iron\)$/,T('химическая энергия (водород, сера, железо)')],
[/^light, then chemistry where light fails$/,T('свет, а где его нет — химия')],
[/^starlight, then chemistry$/,T('свет звезды, затем химия')],
[/^near-black to deep purple mats \(bacteriochlorophyll-like, infrared light\)$/,T('почти чёрные и тёмно-фиолетовые маты (пигмент вроде бактериохлорофилла, инфракрасный свет)')],
[/^dark red-brown to purple mats$/,T('тёмные красно-бурые и фиолетовые маты')],[/^green-blue and brown mats$/,T('сине-зелёные и бурые маты')],
[/^colourless single cells and biofilms$/,T('бесцветные клетки и биоплёнки')]);
// Body and plant plans as src/BodyPlan.h and src/PlantPlan.h describe() write them.
const PLAN=[
[/^(fur|feathers|scales|skin|chitin|shell|plates) /,(m,c)=>({fur:T('шерсть'),feathers:T('перья'),scales:T('чешуя'),skin:T('голая кожа'),chitin:T('хитин'),shell:T('панцирь'),plates:T('пластины')}[c])+', '],
[/limbless crawler/,T('безногий ползун')],[/radial drifter with (\d+) tentacles/,T('дрейфующий колокол, щупалец: $1')],[/soft swimmer with (\d+) arms/,T('мягкий пловец, рук: $1')],
[/quadruped gliding on flank membranes/,T('четвероногое, планирует на кожных перепонках')],[/air-breathing swimmer with four flippers/,T('пловец с лёгкими и четырьмя ластами')],
[/ burrowing on short digging legs/,T(', роет норы короткими ногами')],[/ten-legged swimmer/,T('десятиногий пловец')],[/finned swimmer/,T('пловец с плавниками')],
[/\bbiped\b/,T('двуногое')],[/\bquadruped\b/,T('четвероногое')],[/\bhexapod\b/,T('шестиногое')],[/\boctopod\b/,T('восьминогое')],[/\bwalker\b/,T('многоногое')],
[/ with one pair of wings/,T(', одна пара крыльев')],[/ with two pairs of wings|, two pairs of wings/,T(', две пары крыльев')],
[/\bendotherm\b/,T('теплокровное')],[/\bectotherm\b/,T('холоднокровное')],[/\bexoskeleton\b/,T('наружный скелет')],[/\bhydrostatic body\b/,T('гидроскелет')],[/\bendoskeleton\b/,T('внутренний скелет')],
[/(\d+) armour bands/,T('полос брони: $1')],[/\bantlers\b|\bhorns\b/,T('рога')],[/\bsprawling\b/,T('ноги в стороны')],[/\bwinter fat\b/,T('зимний жир')],[/\bdormant in winter\b/,T('зимой в спячке')],
[/branched woody bush/,T('ветвистый кустарник')],[/branched woody plant/,T('ветвистое дерево')],[/succulent column/,T('сочная колонна')],[/unbranched woody column/,T('неветвящийся деревянистый ствол')],
[/succulent rosette/,T('сочная розетка')],[/leafy rosette/,T('розетка листьев')],[/^tuft\b/,T('дерновина')],[/low cushion/,T('низкая подушка')],[/flexible stalk/,T('гибкий стебель')],
[/, broad leaves/,T(', широкие листья')],[/, needle leaves/,T(', хвоя')],[/, strap blades/,T(', ленточные листья')],[/, large divided leaves on top/,T(', крупные рассечённые листья наверху')],
[/, ribbed, leaves reduced to spines/,T(', ребристая, листья стали колючками')],[/, thick fleshy leaves/,T(', толстые мясистые листья')],[/ of narrow blades/,T(' из узких листьев')],
[/ of tiny scale leaves/,T(' из мелких чешуевидных листьев')],[/, leaves ending in toothed snap traps/,T(', листья-ловушки с зубцами')],[/, leaves ending in lidded pitchers/,T(', листья-кувшины с крышками')],
[/, gas floats/,T(', газовые поплавки')],[/, waxy/,T(', восковой налёт')]];
const plan=s=>{let t=String(s||'');for(const [a,b] of PLAN)t=t.replace(a,b);return t;};
// The value of a reason (species[].reasons[].value) in Russian.
const traitValue=r=>r.trait==='place'?PLACE(r.value):r.trait==='size'||r.trait==='height'?unitsRu(r.value):r.trait==='eyes'?unitsRu(r.value).replace(" x Earth's eye of the niche",T(' × земного глаза этой ниши')):r.trait==='habitat'?(r.value=='subsurface'?T('под поверхностью'):r.value=='surface'?T('поверхность'):r.value):r.trait==='proportions'?unitsRu(r.value.replace(/^legs/,T('ноги')).replace(/^wings/,T('крылья'))):tv(r.value);
// Topics of the planet's `why`.
const TOPIC={star:T('Звезда'),zone:T('Зона обитаемости'),body:T('Тело планеты'),air:T('Атмосфера'),water:T('Вода'),climate:T('Климат'),spin:T('Вращение'),methane:T('Метан'),oxygen:T('Кислород'),life:T('Жизнь'),biochemistry:T('Биохимия'),habitats:T('Где могла бы жить жизнь')};

// Notes and the rest of `why` (src/Exoplanet.h).
// A pattern of this block leaves the English as it is in a language without its translation.
const own=(re,lead,key,vars)=>[re,(m,...g)=>T.code!=='ru'&&T(key)===key?m:(lead?' ':'')+T(key,vars&&Object.fromEntries(Object.entries(vars).map(([k,n])=>[k,g[n-1]])))];
WHY.push(
own(/ Producers would stay in the water: the star's UV-B is (\S+) of Earth's and there is no ozone yet\./,true,'Продуценты остались бы в воде: UV-B звезды — {x} земного, а озона ещё нет.',{x:1}),
own(/ There is no surface: the real ground, if any, lies under a deep hydrogen envelope\./,true,'Поверхности нет: настоящий грунт, если он есть, лежит под глубокой водородной оболочкой.'),
own(/ The hydrogen layer over the ocean is posed \(hycean hypothesis\); its temperature is solved, with H2 pairs absorbing the far infrared\./,true,'Водородный слой над океаном задан (гипотеза «гицеан»); его температура рассчитана, пары H₂ поглощают дальний инфракрасный свет.'),
own(/ Too little light for weathering to stop: CO2 builds up under ice until the warmest belt thaws, so the planet hovers at the snowball edge\./,true,'Света слишком мало, чтобы выветривание остановилось: CO₂ копится подо льдом, пока не оттает самый тёплый пояс, и планета держится на грани «снежка».'),
own(/ Without liquid water nothing weathers the CO2: volcanoes fill the air with it, yet even so the surface stays frozen\./,true,'Без жидкой воды CO₂ ничто не связывает: вулканы наполняют им атмосферу, и всё же поверхность остаётся замёрзшей.'),
own(/^Star age unknown: assumed 4\.57 Gyr, the Sun's\.$/,false,'Возраст звезды неизвестен: принят солнечный, 4,57 млрд лет.'),
own(/^Surface measurements are of today: at (\S+) Gyr the air, sea and temperature are derived\.$/,false,'Измерения поверхности относятся к сегодняшнему дню: на {x} млрд лет атмосфера, море и температура выведены моделью.',{x:1}),
own(/^At (\S+) Gyr the star has used up the hydrogen in its core \(main sequence (\S+) Gyr\): it swells into a red giant and scorches or swallows its inner planets\.$/,false,'К {a} млрд лет звезда выжгла водород в ядре (главная последовательность {b} млрд лет): она раздувается в красный гигант и опаляет или поглощает внутренние планеты.',{a:1,b:2}),
own(/^Only the minimum mass is measured: the median orientation \(sin i = 0\.866\) is assumed\.$/,false,'Измерена только минимальная масса: принят средний наклон орбиты (sin i = 0,866).'),
own(/^Mass not measured: an Earth-like rock of this radius is assumed \(Zeng et al\. 2016\)\.$/,false,'Масса не измерена: принят каменный шар земного состава этого радиуса (Zeng et al. 2016).'),
own(/^Star outside 2600-7200 K: habitable-zone edges extrapolated at the nearest end\.$/,false,'Звезда вне 2600–7200 K: края зоны обитаемости продолжены от ближайшего конца.'),
own(/^The star's X-ray luminosity is only an upper limit: today's XUV is the lower of the mass scaling and the limit\.$/,false,'Рентгеновская светимость звезды известна только как верхний предел: сегодняшний XUV — меньшее из оценки по массе и этого предела.'),
own(/^Tidally locked: one side always faces the star, any life at the surface would sit in the day-side ring\.$/,false,'Приливный захват: звезда всегда над одной стороной, жизнь на поверхности держалась бы кольца на дневной стороне.'),
own(/^Tidally locked: one side always faces the star\.$/,false,'Приливный захват: звезда всегда над одной стороной.'),
own(/^Axial tilt unknown: (\S+) degrees, drawn from what giant impacts leave; any other lean is as possible\.$/,false,'Наклон оси неизвестен: {a}°, жребий из того, что оставляют большие удары; любой другой наклон так же возможен.',{a:1}),
own(/^The tilt of the moon's orbit to its planet's year is unknown: (\S+) degrees, drawn from what giant impacts leave, for its seasons and its eclipses\.$/,false,'Наклон орбиты луны к году планеты неизвестен: {a}°, жребий из того, что оставляют большие удары; от него времена года и затмения.',{a:1}),
own(/^Length of the day unknown: (\S+) h, drawn from the spins giant impacts leave and slowed by the star\.$/,false,'Длина суток неизвестна: {a} ч, жребий из вращений, какие оставляют большие удары, дальше планету тормозила звезда.',{a:1}),
own(/^Length of the day unknown: (\S+) h, drawn from the spins giant impacts leave and slowed by the star and a moon made of the debris\.$/,false,'Длина суток неизвестна: {a} ч, жребий из вращений, какие оставляют большие удары, дальше планету тормозили звезда и луна из обломков.',{a:1}),
own(/^Flux (\S+) S_earth is above the runaway-greenhouse edge (\S+): the oceans boil away and the carbon stays in the air, as on Venus\.$/,false,'Поток {a} земного выше порога неудержимого парника {b}: океаны выкипают, углерод остаётся в атмосфере, как на Венере.',{a:1,b:2}),
own(/^Weathering is too weak for this light: the planet hovers at the edge of a snowball, thawing only in its warmest belt\.$/,false,'Для такого света выветривание слишком слабо: планета держится на грани «снежка» и оттаивает только в самом тёплом поясе.'),
own(/^Flux (\S+) S_earth is beyond the maximum-greenhouse edge (\S+): even a thick CO2 air cannot keep water liquid\.$/,false,'Поток {a} земного за краем максимального парника {b}: даже плотный CO₂ не удержит воду жидкой.',{a:1,b:2}),
own(/^The day side's air holds no stable wet balance this close to the runaway edge: the oceans boil away\.$/,false,'Так близко к порогу неудержимого парника атмосфера дневной стороны не находит влажного равновесия: океаны выкипают.'),
own(/^Surface pressure (\S+) Pa is below water's triple point \(611 Pa\): ice sublimates, no liquid water on the surface\./,false,'Давление у поверхности {p} Па ниже тройной точки воды (611 Па): лёд испаряется, жидкой воды на поверхности нет.',{p:1}),
own(/^Frozen over: liquid water only under the ice, where life could live on chemical energy\.$/,false,'Всё замёрзло: жидкая вода только подо льдом, где жизнь могла бы питаться химической энергией.'),
own(/^Frozen and nearly dry: what little water is left is ice, with no ocean under it\.$/,false,'Замёрзшая и почти сухая: остаток воды — лёд, океана под ним нет.'),
own(/^Almost no water left: too little for life even underground\.$/,false,'Воды почти не осталось: слишком мало для жизни даже под землёй.'),
own(/^No surface water left: life could survive only underground\.$/,false,'Воды на поверхности не осталось: жизнь могла бы уцелеть только под землёй.'),
own(/^Light enough for oxygenic photosynthesis, but at (\S+) Gyr too early for it on Earth's clock \(~1\.5 Gyr\): conditions allow microbial mats only\.$/,false,'Света хватает для кислородного фотосинтеза, но в {a} млрд лет по земным часам (~1,5 млрд лет) для него рано: условия допускают только микробные маты.',{a:1}),
own(/^Liquid water but too little usable light for oxygenic photosynthesis: conditions allow microbial mats only\.$/,false,'Жидкая вода есть, но полезного света мало для кислородного фотосинтеза: условия допускают только микробные маты.'),
own(/^Conditions allow plants \(oxygenic photosynthesis\), but by now their air would not hold enough oxygen \((\S+) Pa O2\) for large animals\.$/,false,'Условия допускают растения (кислородный фотосинтез), но к этому возрасту кислорода в атмосфере ({p} Па O₂) крупным животным не хватило бы.',{p:1}),
own(/^No ozone layer yet against the star's ultraviolet: producers could live in water only, the land would stay bare or crusted with microbes\.$/,false,'Озонового слоя от ультрафиолета звезды ещё нет: продуценты могли бы жить только в воде, суша осталась бы голой или в корке микробов.'),
own(/^At (\S+) Gyr the planet is too young: life appeared on Earth ~0\.7 Gyr after it formed\.$/,false,'В {a} млрд лет планета слишком молода: на Земле жизнь появилась примерно через 0,7 млрд лет после её рождения.',{a:1}));
return {code:T.code,again:make,fmt,mass,len,NICHE,NICHES,BIOME,ZONE,COVER,SKEL,FORM,ONE,NAME,RUNAME,LAYER,HABIT,STEM,LEAF,TRAIT,DRV,COLW,colw,VAL,tv,words,unitsRu,name,local,RU,WHERE,LIQ,WHY,why,ru,PLACE,DRAWN,bodyWords,title,cap,describe,treeLabel,plan,traitValue,TOPIC};
};
g.GENESIS_WORDS=make();
})(typeof window!=='undefined'?window:globalThis);
