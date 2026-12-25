// One glass for the panels that lie over the pictures: `class="glass"` on a block, `glass-round` on a round button in it.
//
// The glass is the page's, not the viewer's: it blurs and bends whatever is drawn behind it, a WebGL canvas, a WebGPU
// one or a frame. The bent rim needs an SVG filter over the backdrop, which only Chromium draws; elsewhere the glass is the
// same without the bend. Blocks that appear later are found by themselves. Words on it are light: the glass is tinted dark
// enough to read them over snow. A phone gets an even tint instead: the blur cost a third of its time (16 ms a frame on a Galaxy A05s).
// Sizes are the block's own: --glass-r is the corner, 22px unless the block sets it.
// Small buttons and labels, of which there are many, take the same dress without the blur, --pill and --pill-rim: each blur is one more
// copy of the picture for the card to make.
// A window with words to read is `glass window`: the same glass, darker, and what is long in it scrolls in a `scrolls` block inside the
// rim. S lists all that scrolls: one bar, thin, white, within the round corners. Nothing there may set scrollbar-width or
// scrollbar-color: Safari and Chrome then draw their own bar and forget this one.
(function(){
'use strict';
if(window.GenesisGlass)return;
const S=':is(.scrolls,.gauges.long,.gauges:has(.gauge.nest),.craft-panel,.forge-in,.forge-sheet,.g-in,.g-fall)',CSS=`:root{--window:linear-gradient(160deg,#ffffff24,#ffffff08 42%,#ffffff12),#0f1629a6;--rim:inset 0 1px 1px #ffffff73,inset 0 -1px 1px #ffffff2b,inset 1px 0 1px #ffffff24,inset -1px 0 1px #ffffff24;
--pill:linear-gradient(160deg,#ffffff33,#ffffff0d 45%,#ffffff1f),#101626a3;--pill-rim:inset 0 1px 1px #ffffff66,inset 0 -1px 1px #ffffff29,inset 1px 0 1px #ffffff1a,inset -1px 0 1px #ffffff1a}
.glass{--glass-r:22px;border-radius:var(--glass-r);color:#f6f8fc;background:linear-gradient(160deg,#ffffff2e,#ffffff0a 42%,#ffffff17),#10162663;-webkit-backdrop-filter:blur(14px) saturate(1.7);backdrop-filter:blur(14px) saturate(1.7);box-shadow:inset 0 1px 1px #ffffff73,inset 0 -1px 1px #ffffff2b,inset 1px 0 1px #ffffff24,inset -1px 0 1px #ffffff24,inset 0 0 18px #ffffff12,0 10px 34px #0005,0 1px 4px #0004}
.glass[style*="--lens"]{backdrop-filter:blur(5px) var(--lens) saturate(1.7)}
.glass.window{background:var(--window);-webkit-backdrop-filter:blur(26px) saturate(1.6)!important;backdrop-filter:blur(26px) saturate(1.6)!important}
.scrolls,.craft-panel{overflow:hidden auto;overscroll-behavior:contain}${S}{color-scheme:dark}
@media(pointer:fine){${S}::-webkit-scrollbar{width:12px;height:12px}${S}::-webkit-scrollbar-track{background:none;margin:var(--glass-r,12px) 0}
${S}::-webkit-scrollbar-thumb{min-height:44px;border:4px solid transparent;border-radius:6px;background:#ffffffd9 padding-box}${S}::-webkit-scrollbar-thumb:hover{background-color:#fff}
.craft-panel{overflow-y:scroll;padding-right:4px}.craft-panel .sheet-reel{margin-right:-4px;padding-right:4px}
@supports not selector(::-webkit-scrollbar){${S}{scrollbar-width:thin;scrollbar-color:#ffffffd9 transparent}}}
.glass-round{display:grid;place-items:center;border:0;border-radius:50%;color:inherit;background:#ffffff24;box-shadow:inset 0 1px 1px #ffffff70,inset 0 -1px 1px #ffffff20;cursor:pointer;transition:background .2s,color .2s,transform .2s}
.glass-round:hover:not(:disabled){background:#fffffff0;color:#0a0f1f}.glass-round:active:not(:disabled){transform:scale(.94)}
@supports not ((backdrop-filter:blur(1px)) or (-webkit-backdrop-filter:blur(1px))){:root{--window:#0e1424f2}.glass{background:#0e1424e6}}
@media(prefers-reduced-transparency:reduce){:root{--window:#0e1424f7}.glass,.glass[style*="--lens"]{background:#0e1424f5;-webkit-backdrop-filter:none;backdrop-filter:none}}
@media(pointer:coarse){:root{--window:linear-gradient(160deg,#ffffff24,#ffffff08 42%,#ffffff12),#131a2ff2}*{-webkit-backdrop-filter:none!important;backdrop-filter:none!important}.glass:not(.window),.g-fall,.explore.pilot #home{background-color:#161e34c9}.mano .hand path{filter:none}}`;
const style=document.createElement('style');style.textContent=CSS;document.head.append(style);
const brands=navigator.userAgentData&&navigator.userAgentData.brands||[],bends=brands.some(b=>/Chromium/.test(b.brand))&&!matchMedia('(prefers-reduced-transparency:reduce)').matches&&!matchMedia('(pointer:coarse)').matches;
const NS='http://www.w3.org/2000/svg',seen=new WeakMap();let defs=null,n=0;
// Where each point of the block looks from: nowhere else in the middle, towards the middle near the rim, like the edge of a lens.
function chart(w,h,r){
  const c=document.createElement('canvas'),W=c.width=Math.ceil(w/2),H=c.height=Math.ceil(h/2),g=c.getContext('2d',{willReadFrequently:true}),im=g.createImageData(W,H),rim=Math.min(20,w/3,h/3);r=Math.min(r,w/2,h/2);
  new Uint32Array(im.data.buffer).fill(0xff808080);const edge=Math.ceil(Math.max(rim,r)/w*W)+1;      // nothing bends in the middle, and most of a panel is middle
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    if(x===edge&&W>2*edge&&Math.abs((y+.5)/H*h-h/2)<h/2-Math.max(rim,r))x=W-edge;
    const px=(x+.5)/W*w-w/2,py=(y+.5)/H*h-h/2,qx=Math.abs(px)-w/2+r,qy=Math.abs(py)-h/2+r,out=qx>0&&qy>0,l=out?Math.hypot(qx,qy):Math.max(qx,qy);
    const k=Math.pow(Math.min(1,Math.max(0,1-(r-l)/rim)),2.2),nx=out?qx/l:+(qx>qy),ny=out?qy/l:+(qx<=qy),i=(y*W+x)*4;
    im.data[i]=128-127*k*nx*Math.sign(px);im.data[i+1]=128-127*k*ny*Math.sign(py);im.data[i+2]=128;im.data[i+3]=255;}
  g.putImageData(im,0,0);return c.toDataURL();
}
function bend(e){
  const l=seen.get(e),[w,h]=l.size||[e.offsetWidth,e.offsetHeight];if(!w||!h||l.w===w&&l.h===h)return;l.w=w;l.h=h;
  if(!defs){defs=document.createElementNS(NS,'svg');defs.setAttribute('width',0);defs.setAttribute('height',0);defs.setAttribute('aria-hidden','true');defs.style.position='absolute';document.body.append(defs);}
  if(l.f)l.f.remove();const f=l.f=document.createElementNS(NS,'filter'),id='glass-'+(++n),put=(t,a)=>{const x=document.createElementNS(NS,t);for(const k in a)x.setAttribute(k,a[k]);f.append(x);};   // a new name, or the old picture stays
  for(const [k,v] of Object.entries({id,x:0,y:0,width:w,height:h,filterUnits:'userSpaceOnUse',primitiveUnits:'userSpaceOnUse','color-interpolation-filters':'sRGB'}))f.setAttribute(k,v);
  put('feImage',{href:chart(w,h,parseFloat(getComputedStyle(e).borderTopLeftRadius)||0),x:0,y:0,width:w,height:h,preserveAspectRatio:'none',result:'m'});
  put('feDisplacementMap',{in:'SourceGraphic',in2:'m',scale:44,xChannelSelector:'R',yChannelSelector:'G'});
  defs.append(f);e.style.setProperty('--lens',`url(#${id})`);
}
// The size settles before the lens is ground: a panel that opens would otherwise cost one every frame.
const sizes=bends&&new ResizeObserver(l=>{for(const {target:e,borderBoxSize:b} of l){const s=seen.get(e);if(b&&b[0])s.size=[Math.round(b[0].inlineSize),Math.round(b[0].blockSize)];      // measured already: asking the element would lay the page out once more
  clearTimeout(s.t);s.t=setTimeout(()=>bend(e),s.w?90:0);}});
function add(e){if(!bends||seen.has(e))return;seen.set(e,{});sizes.observe(e);}
const find=r=>{if(r.nodeType!==1)return;if(r.classList.contains('glass'))add(r);r.querySelectorAll('.glass').forEach(add);};
window.GenesisGlass={add};
if(bends){new MutationObserver(l=>{for(const m of l)if(m.type==='attributes')find(m.target);else m.addedNodes.forEach(find);}).observe(document.documentElement,{childList:true,subtree:true,attributes:true,attributeFilter:['class']});find(document.documentElement);}
})();
