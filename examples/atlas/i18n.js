// Languages of the site. The Russian text in the code is the key; lang/<code>.js holds the rest:
//   GENESIS_LANG({"Воздух":"Air", "Прыжок при {g} g":"Jump at {g} g", "#день":{one:"day",other:"days"}, ...})
// T(text, {name: value}) translates and fills in, T.n(5,'день') counts, T.num formats a number the local way.
// Fixed text of the page is translated by T.page(); what has no translation stays as it is written.
// The language: ?lang=, then the visitor's choice, then the browser, then English.
(()=>{
const NAMES={ru:'Русский',en:'English',es:'Español',pt:'Português',fr:'Français',de:'Deutsch',zh:'中文',ja:'日本語'};
const store={get(){try{return localStorage.getItem('genesis-lang');}catch(e){return null;}},set(v){try{localStorage.setItem('genesis-lang',v);}catch(e){}}};
const known=c=>{c=String(c||'').slice(0,2).toLowerCase();return NAMES[c]?c:/^(be|uk|kk)$/.test(c)?'ru':null;};
const asked=known(new URLSearchParams(location.search).get('lang'));if(asked)store.set(asked);
const code=asked||known(store.get())||(navigator.languages||[navigator.language]).map(known).find(Boolean)||'en';
const LOCALE={ru:'ru-RU',en:'en-GB',es:'es-ES',pt:'pt-BR',fr:'fr-FR',de:'de-DE',zh:'zh-CN',ja:'ja-JP'}[code],words={},plural=new Intl.PluralRules(LOCALE);
const RU={'день':['день','дня','дней'],'год':['год','года','лет'],'нога':['нога','ноги','ног'],'вид животных':['вид животных','вида животных','видов животных'],
  'вид':['вид','вида','видов'],'форма':['форма','формы','форм'],'форма растений':['форма растений','формы растений','форм растений'],'3D-модель':['3D-модель','3D-модели','3D-моделей'],'крыло':['крыло','крыла','крыльев'],
  'ласт':['ласт','ласта','ластов'],'плавник':['плавник','плавника','плавников'],'щупальце':['щупальце','щупальца','щупалец']};
window.GENESIS_LANG=o=>Object.assign(words,o);
const T=(text,v)=>{let s=words[text];if(s==null){const m=/^(\s*)([^]*?)(\s*)$/.exec(text);s=words[m[2]]!=null?m[1]+words[m[2]]+m[3]:text;}if(v)s=s.replace(/\{(\w+)\}/g,(m,k)=>v[k]??m);return s;};
T.code=code;T.locale=LOCALE;T.names=NAMES;
T.num=(x,d=0)=>Number(x).toLocaleString(LOCALE,{maximumFractionDigits:d}).replace('-','\u2212');
T.n=(n,word,d=1)=>{const f=words['#'+word],ru=RU[word]||[word,word,word],c=plural.select(n);
  const w=f?f[c]??f.other:{one:ru[0],few:ru[1],many:ru[2],other:ru[1]}[c];return (f&&f.glue===''?T.num(n,d)+w:T.num(n,d)+' '+w);};
const ATTR=['aria-label','alt','title','placeholder','content'];
T.page=(root=document.documentElement)=>{
  document.documentElement.lang=code;if(code==='ru')return;
  const skip=/^(SCRIPT|STYLE|TEXTAREA)$/,walk=document.createTreeWalker(root,NodeFilter.SHOW_TEXT);let n;
  while((n=walk.nextNode())){if(skip.test(n.parentNode.nodeName))continue;const t=n.nodeValue.replace(/\s+/g,' ').trim();if(words[t]!=null)n.nodeValue=n.nodeValue.match(/^\s*/)[0].slice(0,1)+words[t]+n.nodeValue.match(/\s*$/)[0].slice(0,1);}
  for(const e of root.querySelectorAll(ATTR.map(a=>'['+a+']').join()))for(const a of ATTR){const t=e.getAttribute(a);if(t&&words[t]!=null)e.setAttribute(a,words[t]);}
};
// Running text with numbers from the model. The key is a run of text with its <a> and <b>, every number a {1}, {2}, ...
// in order, so new numbers need no new translation: "от {1} до {2} <b>океанов</b>". T.missing lists what has no entry.
T.missing=[];
const NUM=/(?<![A-Za-z]-?|\d)\d+(?:[ \u00a0\u202f]\d{3})*(?:,\d+)?(?![\da-f]*[a-f]\d)|\b(?=\w*\d)[\da-f]{7}\b/g;
const local=t=>/^(en|zh|ja)$/.test(code)?t.replace(/(\d)[ \u00a0\u202f](?=\d{3})/g,'$1,').replace(/^(\d+),(\d+)$/,(m,a,b)=>b.length===3&&/\s/.test(t)?m:a+'.'+b):t;
T.prose=(root=document.body)=>{
  if(code==='ru')return;
  const inline=n=>n.nodeType===3||(n.nodeType===1&&/^(A|B)$/.test(n.nodeName)&&!n.className),keep=/^(SCRIPT|STYLE|SELECT)$/;
  const run=ns=>{const box=document.createElement('div'),links=[],nums=[];for(const n of ns)box.append(n.cloneNode(true));
    for(const a of box.querySelectorAll('a')){links.push(a);a.replaceWith(Object.assign(document.createElement('a'),{textContent:a.textContent}));}
    const text=box.innerHTML.replace(/\s+/g,' '),key=text.trim().replace(NUM,m=>'{'+nums.push(m)+'}');
    if(!/[а-яё]/i.test(key)){if(ns.length===1&&ns[0].nodeType===3)ns[0].nodeValue=ns[0].nodeValue.replace(NUM,local);return;}
    const w=words[key];if(w==null){if(words[text.trim()]==null)T.missing.push(key);return;}
    const out=w.replace(/\{(\d+)\}/g,(m,i)=>local(nums[i-1]??m)),parent=ns[0].parentNode,lead=/^\s/.test(text)?' ':'',tail=/\s$/.test(text)?' ':'';
    if(ns.length===1&&ns[0].nodeType===3){ns[0].nodeValue=lead+out+tail;return;}
    box.innerHTML=lead+out+tail;box.querySelectorAll('a').forEach((a,i)=>{const l=links[i];if(l){l.textContent=a.textContent;a.replaceWith(l);}});
    ns[0].before(...box.childNodes);for(const n of ns)n.remove();};
  const visit=el=>{let ns=[];const flush=()=>{if(ns.some(n=>n.nodeType===3&&n.nodeValue.trim()))run(ns);else ns.filter(n=>n.nodeType===1).forEach(visit);ns=[];};
    for(const n of [...el.childNodes])if(inline(n))ns.push(n);else{flush();if(n.nodeType===1&&!keep.test(n.nodeName))visit(n);}flush();};
  visit(root);
  for(const e of root.querySelectorAll('[aria-label],[alt]'))for(const a of ['aria-label','alt']){const t=e.getAttribute(a),nums=[];if(!t||!/[а-яё]/i.test(t))continue;
    const key=t.replace(NUM,m=>'{'+nums.push(m)+'}');if(words[key]!=null)e.setAttribute(a,words[key].replace(/\{(\d+)\}/g,(m,i)=>local(nums[i-1]??m)));else T.missing.push(key);}
};
// The list of languages for the page's own navigation.
T.menu=()=>{const s=document.createElement('select');s.className='langs';s.setAttribute('aria-label','Language');
  s.innerHTML=Object.entries(NAMES).map(([k,v])=>`<option value="${k}" lang="${k}"${k===code?' selected':''}>${v}</option>`).join('');
  s.onchange=()=>{store.set(s.value);const u=new URL(location.href);u.searchParams.delete('lang');if(u.href===location.href)location.reload();else location.href=u.href;};return s;};
window.T=T;
const here=document.currentScript.src.replace(/[^/]*$/,'');
if(code!=='ru')document.write(`<script src="${here}lang/${code}.js"><\/script>`);
const cjk={zh:'Noto Sans SC',ja:'Noto Sans JP'}[code];
document.write(`<style>.langs{font:inherit;font-size:16px;color:inherit;background:#0000;border:0;min-height:44px;padding:0 2px;cursor:pointer;pointer-events:auto}.langs option{color:#111;background:#fff}${cjk?`:root{--cjk:"${cjk}"}html body,html button,html input{font-family:Geologica,"${cjk}",sans-serif}html h1,html h2,html h3{letter-spacing:0;line-height:1.15;word-break:auto-phrase}`:''}</style>`);
if(cjk)document.write(`<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=${cjk.replace(/ /g,'+')}:wght@300..800&display=swap">`);
})();
