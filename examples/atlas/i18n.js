// Languages of the site. The Russian text in the code is the key; lang/<code>.js holds the rest:
//   GENESIS_LANG({"Атмосфера":"Air", "Прыжок при {g} g":"Jump at {g} g", "#день":{one:"day",other:"days"}, ...})
// T(text, {name: value}) translates and fills in, T.n(5,'день') counts, T.num formats a number the local way.
// Fixed text of the page is translated by T.page(); what has no translation stays as it is written.
// T.menu() is the switch for the page's navigation. A page that can speak another language at once sets T.live=true and
// redraws its own words in T.onchange(fn, stage): stage 0 (left out) names the things, 1 fills the page with them, 2 is
// for what reads the page; any other page is opened again in the new language, at the same place.
// T.words('lang/') adds a folder with more dictionaries, T.book('lang/') does so once the page is read.
// T.tongue() is a second T for one part of the page, a film for example: it speaks as the page does until its own set(code) is
// called, and nothing else on the page changes with it: const F=T.tongue(); F(text), F.num, F.code, await F.set('de'), F.onchange(fn).
// The language: ?lang=, then the visitor's choice, then the browser, then English.
(()=>{
const V=window.GENESIS_V||'';                  // site.py stamps every build, so no browser mixes old files with new ones
const NAMES={ru:'Русский',en:'English',es:'Español',pt:'Português',fr:'Français',de:'Deutsch',zh:'中文',ja:'日本語'};
const store={get(){try{return localStorage.getItem('genesis-lang');}catch(e){return null;}},set(v){try{localStorage.setItem('genesis-lang',v);}catch(e){}}};
const known=c=>{c=String(c||'').slice(0,2).toLowerCase();return NAMES[c]?c:/^(be|uk|kk)$/.test(c)?'ru':null;};
const asked=known(new URLSearchParams(location.search).get('lang'));if(asked)store.set(asked);
let code=asked||known(store.get())||(navigator.languages||[navigator.language]).map(known).find(Boolean)||'en';
const LOCALES={ru:'ru-RU',en:'en-GB',es:'es-ES',pt:'pt-BR',fr:'fr-FR',de:'de-DE',zh:'zh-CN',ja:'ja-JP'},books={},folders=new Set(),got=new Map();      // got: the dictionaries asked for, by address
// A kind of animal and where it lives, a no-break space between them (named() of examples/world/Made.h): each has an entry of its own.
const pair=(words,text)=>{const i=text.indexOf('\u00a0'),a=i>0&&words[text.slice(0,i)],b=a&&words[text.slice(i+1)];return !b?text:words['#where']==='first'?b+a:a+' '+b;};
let LOCALE,words,plural;const say=(words,text,v)=>{let s=words[text];if(s==null){const m=/^(\s*)([^]*?)(\s*)$/.exec(text);s=words[m[2]]!=null?m[1]+words[m[2]]+m[3]:pair(words,text);}if(v)s=s.replace(/\{(\w+)\}/g,(m,k)=>v[k]??m);return s;};
const speak=c=>{code=c;LOCALE=LOCALES[c];words=books[c]=books[c]||{};plural=new Intl.PluralRules(LOCALE);};speak(code);
const RU={'планета':['планета','планеты','планет'],'день':['день','дня','дней'],'год':['год','года','лет'],'нога':['нога','ноги','ног'],'вид животных':['вид животных','вида животных','видов животных'],'вид растений':['вид растений','вида растений','видов растений'],
  'вид':['вид','вида','видов'],'форма':['форма','формы','форм'],'форма растений':['форма растений','формы растений','форм растений'],'3D-модель':['3D-модель','3D-модели','3D-моделей'],'крыло':['крыло','крыла','крыльев'],
  'ласт':['ласт','ласта','ластов'],'плавник':['плавник','плавника','плавников'],'щупальце':['щупальце','щупальца','щупалец']};
// French puts a space before : ; ! ? and inside its quotes: it must not break there, or the sign begins the next line.
const bound=x=>{if(typeof x==='string')return x.replace(/ (?=[:;!?»])/g,'\u00a0').replace(/« /g,'«\u00a0');if(x&&typeof x==='object')for(const k of Object.keys(x))x[k]=bound(x[k]);return x;};
window.GENESIS_LANG=o=>{const m=/^(.*\/)(\w\w)\.js/.exec(document.currentScript&&document.currentScript.src||''),c=m&&NAMES[m[2]]?m[2]:code;if(m){folders.add(m[1]);got.set(m[1]+m[2]+'.js',null);}Object.assign(books[c]=books[c]||{},c==='fr'?bound(o):o);};
const T=(text,v)=>say(words,text,v);
T.names=NAMES;const tell=()=>{T.code=code;T.locale=LOCALE;};tell();
const forms={},figure=(L,x,d)=>(forms[L+d]=forms[L+d]||new Intl.NumberFormat(L,{maximumFractionDigits:d})).format(x).replace('-','\u2212');T.num=(x,d=0)=>figure(LOCALE,x,d);
T.n=(n,word,d=1)=>{const f=words['#'+word],ru=RU[word]||[word,word,word],c=plural.select(n);
  const w=f?f[c]??f.other:{one:ru[0],few:ru[1],many:ru[2],other:ru[1]}[c];return (f&&f.glue===''?T.num(n,d)+w:T.num(n,d)+' '+w);};
const ATTR=['aria-label','alt','title','placeholder','content'];
const fixed=[];                                // what T.page translated: the node or the attribute, and its Russian text
const written=(t,ru)=>/^\s*/.exec(ru)[0].slice(0,1)+t+/\s*$/.exec(ru)[0].slice(0,1),plain=t=>t.replace(/\s+/g,' ').trim();
const put=f=>{const w=words[plain(f.ru)],t=code==='ru'||w==null?f.ru:f.a?w:written(w,f.ru);if(f.a)f.n.setAttribute(f.a,t);else if(f.n.nodeValue!==t)f.n.nodeValue=t;};
T.page=(root=document.documentElement)=>{
  document.documentElement.lang=code;const skip=/^(SCRIPT|STYLE|TEXTAREA)$/,walk=document.createTreeWalker(root,NodeFilter.SHOW_TEXT),seen=new Set(fixed.map(f=>f.n));let n;
  const add=f=>{fixed.push(f);put(f);},ru=/[а-яё]/i;
  while((n=walk.nextNode()))if(!skip.test(n.parentNode.nodeName)&&!seen.has(n)&&ru.test(n.nodeValue))add({n,ru:n.nodeValue});
  for(const e of root.querySelectorAll(ATTR.map(a=>'['+a+']').join()))if(!seen.has(e))for(const a of ATTR){const t=e.getAttribute(a);if(t&&ru.test(t))add({n:e,a,ru:t});}
};
// Running text with numbers from the model. The key is a run of text with its <a> and <b>, every number a {1}, {2}, ...
// in order, so new numbers need no new translation: "от {1} до {2} <b>океанов</b>". T.missing lists what has no entry.
T.missing=[];
// The last part is what is no number: digits behind a letter, as in H2. (Looking back in a pattern stops the whole file in Safari before 16.4.)
const NUM=/\d+(?:[ \u00a0\u202f]\d{3})*(?:,\d+)?(?![\da-f]*[a-f]\d)|\b(?=\w*\d)[\da-f]{7}\b|([A-Za-z]-?\d+|\d+)/g,numbers=(t,f)=>t.replace(NUM,(m,no)=>no?m:f(m));
const local=t=>/^(en|zh|ja)$/.test(code)?t.replace(/(\d)[ \u00a0\u202f](?=\d{3})/g,'$1,').replace(/^(\d+),(\d+)$/,(m,a,b)=>b.length===3&&/\s/.test(t)?m:a+'.'+b):t;
T.prose=(root=document.body)=>{
  if(code==='ru')return;
  const inline=n=>n.nodeType===3||(n.nodeType===1&&/^(A|B)$/.test(n.nodeName)&&!n.className),keep=/^(SCRIPT|STYLE|SELECT)$/;
  const run=ns=>{const box=document.createElement('div'),links=[],nums=[];for(const n of ns)box.append(n.cloneNode(true));
    for(const a of box.querySelectorAll('a')){links.push(a);a.replaceWith(Object.assign(document.createElement('a'),{textContent:a.textContent}));}
    const text=box.innerHTML.replace(/\s+/g,' '),key=numbers(text.trim(),m=>'{'+nums.push(m)+'}');
    if(!/[а-яё]/i.test(key)){if(ns.length===1&&ns[0].nodeType===3)ns[0].nodeValue=numbers(ns[0].nodeValue,local);return;}
    const w=words[key];if(w==null){if(words[text.trim()]==null)T.missing.push(key);return;}
    const out=w.replace(/\{(\d+)\}/g,(m,i)=>local(nums[i-1]??m)),parent=ns[0].parentNode,lead=/^\s/.test(text)?' ':'',tail=/\s$/.test(text)?' ':'';
    if(ns.length===1&&ns[0].nodeType===3){ns[0].nodeValue=lead+out+tail;return;}
    box.innerHTML=lead+out+tail;box.querySelectorAll('a').forEach((a,i)=>{const l=links[i];if(l){l.textContent=a.textContent;a.replaceWith(l);}});
    ns[0].before(...box.childNodes);for(const n of ns)n.remove();};
  const visit=el=>{let ns=[];const flush=()=>{if(ns.some(n=>n.nodeType===3&&n.nodeValue.trim()))run(ns);else ns.filter(n=>n.nodeType===1).forEach(visit);ns=[];};
    for(const n of [...el.childNodes])if(inline(n))ns.push(n);else{flush();if(n.nodeType===1&&!keep.test(n.nodeName))visit(n);}flush();};
  visit(root);
  for(const e of root.querySelectorAll('[aria-label],[alt]'))for(const a of ['aria-label','alt']){const t=e.getAttribute(a),nums=[];if(!t||!/[а-яё]/i.test(t))continue;
    const key=numbers(t,m=>'{'+nums.push(m)+'}');if(words[key]!=null)e.setAttribute(a,words[key].replace(/\{(\d+)\}/g,(m,i)=>local(nums[i-1]??m)));else T.missing.push(key);}
};
// ---- another language --------------------------------------------------------------
const hears=[],load=src=>new Promise(ok=>{const e=document.createElement('script');e.src=src;e.onload=e.onerror=ok;document.head.append(e);});
T.onchange=(fn,stage=0)=>{hears.push([fn,stage]);};
const book=(u,c)=>{const src=u+c+'.js';if(c==='ru')return null;if(!got.has(src))got.set(src,load(src+V));return got.get(src);};
T.book=dir=>{const u=new URL(dir,document.baseURI).href;folders.add(u);return book(u,code);};
T.words=dir=>{const u=new URL(dir,document.baseURI).href;folders.add(u);if(code!=='ru'&&document.readyState==='loading')document.write(`<script src="${u+code}.js${V}"><\/script>`);else return book(u,code);};
T.set=async c=>{
  if(!NAMES[c]||c===code)return;store.set(c);
  if(!T.live){try{sessionStorage.setItem('genesis-scroll',scrollY);}catch(e){}const u=new URL(location.href);u.searchParams.set('lang',c);location.replace(u.href);return;}
  await Promise.all([...folders].map(f=>book(f,c)));font(c);
  const turn=async()=>{speak(c);tell();document.documentElement.lang=c;for(let i=fixed.length;i--;)if(fixed[i].n.isConnected||fixed[i].n===document.documentElement)put(fixed[i]);else fixed.splice(i,1);
    for(const k of [0,1,2])await Promise.all(hears.filter(h=>h[1]===k).map(async h=>{try{await h[0](c);}catch(e){console.error(e);}}));
    const u=new URL(location.href);if(u.searchParams.has('lang')){u.searchParams.delete('lang');history.replaceState(null,'',u.href);}};
  if(document.startViewTransition&&!document.hidden&&!matchMedia('(prefers-reduced-motion:reduce)').matches){const v=document.startViewTransition(turn);v.finished.catch(()=>{});await v.updateCallbackDone;}else await turn();
};
// A part of the page with a language of its own. The dictionary of the site is enough for it; the visitor's choice for the page is not touched.
T.tongue=()=>{
  let own=null,last=0;const heard=[],F=(text,v)=>say(own?books[own]||{}:words,text,v),tell=()=>{for(const f of heard)try{f(F.code);}catch(e){console.error(e);}};
  F.num=(x,d=0)=>figure(own?LOCALES[own]:LOCALE,x,d);F.onchange=f=>{heard.push(f);};F.face=()=>CJK[F.code]?`Geologica,"${CJK[F.code]}",sans-serif`:'';Object.defineProperty(F,'code',{get:()=>own||code});
  F.set=async c=>{if(!NAMES[c])return;const mine=++last;if(c!==F.code){await book(here+'lang/',c);letters(c);}if(mine!==last)return;const was=F.code;own=c;if(was!==c)tell();};
  T.onchange(()=>{if(!own)tell();},2);return F;};
// The switch: every language by its own name, the whole list at a glance.
const GLOBE='<svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.5" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c5 5.4 5 12.6 0 18M12 3c-5 5.4-5 12.6 0 18"/></svg>';
T.menu=()=>{
  const box=document.createElement('div');box.className='langs';
  box.innerHTML=`<button type="button" class="langs-now" aria-haspopup="menu" aria-expanded="false" aria-label="Language">${GLOBE}<span></span></button><div class="langs-list" role="menu" aria-label="Language" hidden>${Object.entries(NAMES).map(([k,v],i)=>`<button type="button" role="menuitemradio" lang="${k}" data-lang="${k}" tabindex="-1" style="--i:${i}">${v}</button>`).join('')}</div>`;
  const [now,list]=box.children,all=[...list.children];
  const mark=()=>{now.lastChild.textContent=NAMES[code];for(const b of all)b.setAttribute('aria-checked',b.dataset.lang===code);};mark();
  const out=e=>{if(!box.contains(e.target))show(false);};
  const show=(on,back)=>{if(on===!list.hidden)return;list.hidden=!on;now.setAttribute('aria-expanded',on);(on?addEventListener:removeEventListener)('pointerdown',out,true);
    if(on){list.style.translate='';const r=list.getBoundingClientRect(),w=document.documentElement.clientWidth;list.style.translate=(r.left<10?10-r.left:r.right>w-10?w-10-r.right:0)+'px 0';(all.find(b=>b.dataset.lang===code)||all[0]).focus({preventScroll:true});}else if(back)now.focus({preventScroll:true});};
  now.onclick=()=>show(list.hidden,true);
  list.onclick=e=>{const b=e.target.closest('[data-lang]');if(!b)return;for(const x of all)x.setAttribute('aria-checked',x===b);show(false,true);T.set(b.dataset.lang);};
  box.addEventListener('focusout',e=>{if(e.relatedTarget&&!box.contains(e.relatedTarget))show(false);});
  box.onkeydown=e=>{if(list.hidden){if(e.key==='ArrowDown'){e.preventDefault();show(true);}return;}const i=all.indexOf(document.activeElement),to={ArrowDown:i+2,ArrowUp:i-2,ArrowRight:i+1,ArrowLeft:i-1,Home:0,End:all.length-1}[e.key];
    if(e.key==='Escape'){e.stopPropagation();show(false,true);}else if(to!=null){e.preventDefault();all[(to+all.length)%all.length].focus();}};
  T.onchange(mark);return box;};
window.T=T;
const here=document.currentScript.src.replace(/[^/]*$/,'');folders.add(here+'lang/');
if(code!=='ru')document.write(`<script src="${here}lang/${code}.js${V}"><\/script>`);
const CJK={zh:'Noto Sans SC',ja:'Noto Sans JP'};
function font(c){                              // Chinese and Japanese need letters of their own
  const f=CJK[c];let e=document.getElementById('genesis-cjk');if(!e){e=document.createElement('style');e.id='genesis-cjk';document.head.append(e);}
  e.textContent=f?`:root{--cjk:"${f}"}html body,html button,html input{font-family:Geologica,"${f}",sans-serif}html h1,html h2,html h3{letter-spacing:0;line-height:1.15;word-break:auto-phrase}`:'';
  letters(c);
}
function letters(c){
  const f=CJK[c];if(f&&!document.querySelector(`link[data-cjk=${c}]`)){const l=document.createElement('link');l.rel='stylesheet';l.dataset.cjk=c;l.href=`https://fonts.googleapis.com/css2?family=${f.replace(/ /g,'+')}:wght@300..800&display=swap`;document.head.append(l);}
}
const css=document.createElement('style');css.textContent=`@view-transition{navigation:auto}
.langs{position:relative;z-index:30;pointer-events:auto;font-size:16px;line-height:1.2}.langs button{font:inherit;color:inherit;background:none;border:0;cursor:pointer;min-height:44px;margin:0}
.langs .langs-now{display:flex;align-items:center;gap:8px;padding:0 4px;white-space:nowrap}.langs-now svg{transition:transform .6s cubic-bezier(.2,.8,.2,1)}.langs-now[aria-expanded=true] svg{transform:rotate(180deg)}
.langs .langs-list{position:absolute;right:0;top:calc(100% + 6px);display:grid;grid-template-columns:1fr 1fr;gap:2px;width:320px;max-width:calc(100vw - 20px);padding:10px;border-radius:20px;background:var(--window,#0b1122f5);color:#dfe6f4;box-shadow:var(--rim,inset 0 0 0 1px #ffffff1f),0 14px 44px #0006;-webkit-backdrop-filter:blur(22px) saturate(1.6);backdrop-filter:blur(22px) saturate(1.6);animation:langs-in .28s cubic-bezier(.2,.8,.2,1)}.langs .langs-list[hidden]{display:none}
.langs-list button{display:flex;align-items:center;gap:10px;padding:0 12px;border-radius:10px;font-size:18px;text-align:left;font-family:Geologica,"Noto Sans SC","Noto Sans JP",sans-serif;animation:langs-in .35s cubic-bezier(.2,.8,.2,1) calc(var(--i)*22ms) backwards}
.langs-list button::before{content:"";width:8px;height:8px;border-radius:50%;flex:none;box-shadow:inset 0 0 0 1px #ffffff55;transition:.2s}.langs-list button:hover,.langs-list button:focus-visible{background:#ffffff14;color:#fff;outline:0}.langs-list button:focus-visible{box-shadow:inset 0 0 0 2px #8fb4ff}
.langs-list button[aria-checked=true]{color:#fff}.langs-list button[aria-checked=true]::before{background:#ffd98a;box-shadow:0 0 12px #ffc65c}
@keyframes langs-in{from{opacity:0;transform:translateY(-8px)}}@media(prefers-reduced-motion:reduce){.langs *{animation:none!important;transition:none!important}}`;
document.head.append(css);font(code);
if(asked){const u=new URL(location.href);u.searchParams.delete('lang');history.replaceState(null,'',u.href);}
try{const y=sessionStorage.getItem('genesis-scroll');if(y!=null){sessionStorage.removeItem('genesis-scroll');addEventListener('load',()=>scrollTo({top:+y,behavior:'instant'}));}}catch(e){}
})();
