// One glass for the panels that lie over the pictures: `class="glass"` on a block, `glass-round` on a round button in it.
//
// The glass is the page's, not the viewer's: it blurs and bends whatever is drawn behind it, a WebGL canvas, a WebGPU
// one or a frame. The bent rim needs an SVG filter over the backdrop, which only Chromium draws; elsewhere the glass is the
// same without the bend. Blocks that appear later are found by themselves. Words on it are light: the glass is tinted dark
// enough to read them over snow. A phone gets an even tint instead: the blur cost a third of its time (16 ms a frame on a Galaxy A05s).
// Sizes are the block's own: --glass-r is the corner, 22px unless the block sets it.
(function(){
'use strict';
if(window.GenesisGlass)return;
const CSS=`.glass{--glass-r:22px;border-radius:var(--glass-r);color:#f6f8fc;background:linear-gradient(160deg,#ffffff2e,#ffffff0a 42%,#ffffff17),#10162663;-webkit-backdrop-filter:blur(14px) saturate(1.7);backdrop-filter:blur(14px) saturate(1.7);box-shadow:inset 0 1px 1px #ffffff73,inset 0 -1px 1px #ffffff2b,inset 1px 0 1px #ffffff24,inset -1px 0 1px #ffffff24,inset 0 0 18px #ffffff12,0 10px 34px #0005,0 1px 4px #0004}
.glass[style*="--lens"]{backdrop-filter:blur(5px) var(--lens) saturate(1.7)}
.glass-round{display:grid;place-items:center;border:0;border-radius:50%;color:inherit;background:#ffffff24;box-shadow:inset 0 1px 1px #ffffff70,inset 0 -1px 1px #ffffff20;cursor:pointer;transition:background .2s,color .2s,transform .2s}
.glass-round:hover:not(:disabled){background:#fffffff0;color:#0a0f1f}.glass-round:active:not(:disabled){transform:scale(.94)}
@supports not ((backdrop-filter:blur(1px)) or (-webkit-backdrop-filter:blur(1px))){.glass{background:#0e1424e6}}
@media(prefers-reduced-transparency:reduce){.glass,.glass[style*="--lens"]{background:#0e1424f5;-webkit-backdrop-filter:none;backdrop-filter:none}}
@media(pointer:coarse){*{-webkit-backdrop-filter:none!important;backdrop-filter:none!important}.glass,.g-fall,.explore.pilot #home{background-color:#161e34c9}.mano .hand path{filter:none}}`;
const style=document.createElement('style');style.textContent=CSS;document.head.append(style);
const brands=navigator.userAgentData&&navigator.userAgentData.brands||[],bends=brands.some(b=>/Chromium/.test(b.brand))&&!matchMedia('(prefers-reduced-transparency:reduce)').matches&&!matchMedia('(pointer:coarse)').matches;
const NS='http://www.w3.org/2000/svg',seen=new WeakMap();let defs=null,n=0;
// Where each point of the block looks from: nowhere else in the middle, towards the middle near the rim, like the edge of a lens.
function chart(w,h,r){
  const c=document.createElement('canvas'),W=c.width=Math.ceil(w/2),H=c.height=Math.ceil(h/2),g=c.getContext('2d',{willReadFrequently:true}),im=g.createImageData(W,H),rim=Math.min(20,w/3,h/3);r=Math.min(r,w/2,h/2);
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const px=(x+.5)/W*w-w/2,py=(y+.5)/H*h-h/2,qx=Math.abs(px)-w/2+r,qy=Math.abs(py)-h/2+r,out=qx>0&&qy>0,l=out?Math.hypot(qx,qy):Math.max(qx,qy);
    const k=Math.pow(Math.min(1,Math.max(0,1-(r-l)/rim)),2.2),nx=out?qx/l:+(qx>qy),ny=out?qy/l:+(qx<=qy),i=(y*W+x)*4;
    im.data[i]=128-127*k*nx*Math.sign(px);im.data[i+1]=128-127*k*ny*Math.sign(py);im.data[i+2]=128;im.data[i+3]=255;}
  g.putImageData(im,0,0);return c.toDataURL();
}
function bend(e){
  const w=e.offsetWidth,h=e.offsetHeight,l=seen.get(e);if(!w||!h||l.w===w&&l.h===h)return;l.w=w;l.h=h;
  if(!defs){defs=document.createElementNS(NS,'svg');defs.setAttribute('width',0);defs.setAttribute('height',0);defs.setAttribute('aria-hidden','true');defs.style.position='absolute';document.body.append(defs);}
  if(l.f)l.f.remove();const f=l.f=document.createElementNS(NS,'filter'),id='glass-'+(++n),put=(t,a)=>{const x=document.createElementNS(NS,t);for(const k in a)x.setAttribute(k,a[k]);f.append(x);};   // a new name, or the old picture stays
  for(const [k,v] of Object.entries({id,x:0,y:0,width:w,height:h,filterUnits:'userSpaceOnUse',primitiveUnits:'userSpaceOnUse','color-interpolation-filters':'sRGB'}))f.setAttribute(k,v);
  put('feImage',{href:chart(w,h,parseFloat(getComputedStyle(e).borderTopLeftRadius)||0),x:0,y:0,width:w,height:h,preserveAspectRatio:'none',result:'m'});
  put('feDisplacementMap',{in:'SourceGraphic',in2:'m',scale:44,xChannelSelector:'R',yChannelSelector:'G'});
  defs.append(f);e.style.setProperty('--lens',`url(#${id})`);
}
// The size settles before the lens is ground: a panel that opens would otherwise cost one every frame.
const sizes=bends&&new ResizeObserver(l=>{for(const {target:e} of l){const s=seen.get(e);clearTimeout(s.t);s.t=setTimeout(()=>bend(e),s.w?90:0);}});
function add(e){if(!bends||seen.has(e))return;seen.set(e,{});sizes.observe(e);}
const find=r=>{if(r.nodeType!==1)return;if(r.classList.contains('glass'))add(r);r.querySelectorAll('.glass').forEach(add);};
window.GenesisGlass={add};
if(bends){new MutationObserver(l=>{for(const m of l)if(m.type==='attributes')find(m.target);else m.addedNodes.forEach(find);}).observe(document.documentElement,{childList:true,subtree:true,attributes:true,attributeFilter:['class']});find(document.documentElement);}
})();
