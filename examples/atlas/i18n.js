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
