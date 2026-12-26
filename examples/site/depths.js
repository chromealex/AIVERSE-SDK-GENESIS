// Going down into a giant planet: the scale of its layers with the camera on it, and what the air is like there.
//
//   const deep = GenesisDepths(parent);
//   deep.show(planet, reading);       // planet: view.strata(), a row of world/giants.json or one worked out by world/gas.js; reading: view.depth; null hides it
//
//   deep.sea(water, afar);         // the same for a sea: water is view.under of world/world.js, zones of the sea instead of clouds
//                                  // afar: a world of another star, where the light is not the Sun's; show() takes it too
//
// Beside a chosen craft the left side belongs to the wheel (class `orbiting` of the page): only heat and pressure stay, on the right.
// The scale is one of pressure, in powers of ten from the thin air above the haze to the middle of the planet; the clouds take up half of it.
(()=>{
'use strict';
const TOP=.03,clamp=(x,a,b)=>Math.min(b,Math.max(a,x));
const CSS=`.dive-panel{position:absolute;z-index:3;left:var(--edge);top:84px;bottom:92px;width:min(330px,42vw);opacity:0;visibility:hidden;transition:opacity .6s,visibility 0s .6s;pointer-events:none;color:#fff;font-size:14px;line-height:1.3;text-shadow:0 0 10px #000c,0 0 3px #000b,0 1px 1px #0008}
.dive-panel.on{opacity:1;visibility:visible;transition:opacity .6s}.dive-panel b{display:block;font-size:34px;font-weight:500;line-height:1.05;letter-spacing:-.02em}.dive-panel :is(b,.p){font-variant-numeric:tabular-nums}.dive-read .p{font-size:20px}.dive-read .s{font-size:13px}
.dive-note{margin-top:6px;height:56px}.dive-strip,.dive-names{position:absolute;top:158px;bottom:12px}.dive-strip{left:0;width:26px;border-radius:13px;overflow:hidden;box-shadow:0 0 0 1px #ffffff30}.dive-strip canvas{width:100%;height:100%;display:block}
.dive-names{left:44px;right:0}.dive-names span{position:absolute;left:0;transform:translateY(-50%);color:#d5dcec;transition:color .3s;white-space:nowrap}.dive-names .now{color:#fff;font-weight:600}
.dive-panel.sea b{font-size:26px;line-height:1.15}.dive-names small{font-size:12px;opacity:.8}
.dive-names s{position:absolute;left:-44px;width:26px;height:1px;background:#ffffff59}.dive-names .past{opacity:.62}.dive-panel:not(.sea) .dive-names span{line-height:1.1}.dive-panel.giant b{font-size:26px;line-height:1.12}.dive-panel.giant .dive-read .p{font-size:16px}.dive-panel.giant .dive-note{height:62px}.dive-panel.giant :is(.dive-strip,.dive-names){top:176px}
.dive-bead{position:absolute;left:-49px;width:36px;height:3px;margin-top:-1.5px;border-radius:2px;background:#fff;box-shadow:0 0 6px #000}
@media(max-width:820px){.dive-panel{left:20px;top:104px;bottom:auto;width:62vw}.dive-panel b{font-size:26px}.dive-strip,.dive-names,.dive-note{display:none}}
@media(min-width:821px) and (max-width:1100px){.dive-panel{top:190px}}
@media(max-height:560px){.dive-panel .dive-note{display:none}.dive-panel :is(.dive-strip,.dive-names),.dive-panel.giant :is(.dive-strip,.dive-names){top:96px}}
.orbiting>.dive-panel{left:auto;right:var(--edge);bottom:auto;width:auto;text-align:right}.orbiting>.dive-panel :is(.dive-strip,.dive-names,.dive-note){display:none}.reading>.dive-panel{opacity:0;visibility:hidden}`;
// Colour of a glowing gas, nothing below 800 K.
const glow=K=>{const k=clamp((K-800)/2600,0,1);return [Math.pow(k,.6),.75*k*k+.2*k,.45*k*k*k];};

// Zones of the sea by depth in metres, and how much of red, green and blue each metre of clear water takes.
const ZONES=[[0,'Солнечная зона'],[200,'Сумеречная зона'],[1000,'Полуночная зона'],[4000,'Абиссаль'],[6000,'Ультраабиссаль']],CLEAR=[.35,.055,.024];

window.GenesisDepths=parent=>{
  const e=document.createElement('style');e.textContent=CSS;document.head.append(e);
  const el=document.createElement('div');el.className='dive-panel';el.innerHTML='<div class="dive-read"><b></b><div class="p"></div><div class="s"></div></div><div class="dive-note"></div><div class="dive-strip"><canvas width="52"></canvas></div><div class="dive-names"></div>';parent.append(el);
  const $=q=>el.querySelector(q),big=$('b'),small=$('.p'),basis=$('.s'),note=$('.dive-note'),canvas=$('canvas'),names=$('.dive-names'),bead=document.createElement('div');bead.className='dive-bead';
  // The first zone and the words where no light comes: the Sun's light only where it is the Sun.
  const zoned=(name,afar)=>afar&&name===ZONES[0][1]?'Освещённая зона':name,dark=afar=>T(afar?'Свет звезды сюда не доходит.':'Солнечный свет сюда не доходит.');
  let of=null,size=0,code='',told=-1e3;const set=(n,t)=>{if(n.textContent!==t)n.textContent=t;};
  const warm=(P,bar)=>{const p=P.profile;let i=1;while(i<p.length-1&&p[i][0]<bar)i++;const [a,Ta]=p[i-1],[b,Tb]=p[i],k=Math.log(Math.max(bar,1e-9)/a)/Math.log(b/a);return Ta*Math.pow(Tb/Ta,bar>b?k:clamp(k,0,1));};
  // What the scale is made of: pressures at its bends with their places, depths under 1 bar, and every layer from the haze to the middle.
  const known=new WeakMap(),BELOW='Горячий газ';
  function plan(P){
    let q=known.get(P);if(q)return q;const L=P.layers,last=Math.max(...L.map(l=>l.baseBar)),end=P.endBar,I=P.inside&&P.radius?P.inside:null,[pe,Te]=P.profile[P.profile.length-1];
    // Depth of a pressure: the weight of the gas over it. Under the last row of the profile gas warms as it does when it is pressed.
    const heat=b=>b>pe?Te*Math.pow(b/pe,.285):warm(P,b),deep=bar=>{const n=48,to=Math.log(bar);let z=0;for(let i=0;i<n;i++)z+=heat(Math.exp(to*(i+.5)/n))*to/n;return z*8.314462/(P.mu*1e-3*P.gravity);};
    const bars=I?[[1-deep(end)/P.radius,end],...I.rows]:[],inner=r=>{for(let i=1;i<bars.length;i++)if(r>=bars[i][0]){const [a,A]=bars[i-1],[b,B]=bars[i];return A*Math.pow(B/A,clamp((a-r)/(a-b||1),0,1));}return bars[bars.length-1][1];};
    const all=L.map(l=>({name:l.name,note:l.note,basis:l.basis,from:l.topBar,to:l.baseBar,top:deep(l.topBar),cloud:l}));
    all.push({name:BELOW,note:'Облака остались наверху. Газ становится всё плотнее и горячее, света здесь уже нет.',basis:'computed',from:last,to:end,top:deep(last)});
    if(I)for(const l of I.layers)all.push({name:l.name,note:l.note,basis:l.basis,from:l.from<1?inner(l.from):end,to:inner(l.to),top:l.from<1?(1-l.from)*P.radius:deep(end),inside:true});
    const bends=[[TOP,0],[last*1.6,I?.5:.8],[end,I?.62:1]];if(I)bends.push([bars[bars.length-1][1],1]);q={all,bends,last};known.set(P,q);return q;
  }
  const at=(P,bar)=>{const b=plan(P).bends,x=Math.log(Math.max(bar,1e-9));for(let i=1;i<b.length;i++)if(bar<=b[i][0]||i===b.length-1){const u=Math.log(b[i-1][0]),v=Math.log(b[i][0]);return clamp(b[i-1][1]+(b[i][1]-b[i-1][1])*(x-u)/(v-u),0,1);}return 1;};
  const back=(P,y)=>{const b=plan(P).bends;let i=1;while(i<b.length-1&&y>b[i][1])i++;return Math.exp(Math.log(b[i-1][0])+(Math.log(b[i][0]/b[i-1][0]))*(y-b[i-1][1])/(b[i][1]-b[i-1][1]));};
  const INNER={'Жидкий водород':[.45,.20,.10],'Горячий водород':[.45,.20,.10],'Гелиевый дождь':[.72,.42,.20],'Металлический водород':[.80,.76,.70],'Водяная мантия':[.30,.52,.62],'Сжатый лёд и углерод':[.55,.66,.74]};
  const km=m=>{const k=m/1e3,s=10**Math.max(0,Math.floor(Math.log10(Math.max(k,1)))-1);return T.num(Math.round(k/s)*s)+' '+T('км');};
  function draw(P){
    const h=canvas.height=Math.max(120,canvas.parentNode.clientHeight)*2,g=canvas.getContext('2d'),im=g.createImageData(52,h),L=P.layers,{all,last}=plan(P),deeps=all.filter(l=>l.inside);
    for(let y=0;y<h;y++){const bar=back(P,y/(h-1)),light=1/(1+Math.pow(bar/last*.9,1.6)),hot=glow(warm(P,Math.min(bar,P.endBar)));
      for(let x=0;x<52;x++){let c=[.42,.50,.62];L.forEach((l,i)=>{const s=l.kind==='haze'?0:.16*Math.sin(x*.16+i*2.3)+.10*Math.sin(x*.31+i),a=l.topBar*Math.pow(l.baseBar/l.topBar,.2+s);if(bar>(l.kind==='haze'?l.topBar:a)&&bar<l.baseBar)c=l.kind==='haze'?c.map((v,j)=>v+(l.tint[j]*.85-v)*.45):l.tint.map(v=>v*.95);});
        c=c.map((v,j)=>v*light+hot[j]);if(bar>P.endBar){const b=bar*(1+.10*Math.sin(x*.22+bar%7)),l=deeps.find(l=>b<=l.to)||deeps[deeps.length-1];if(l)c=INNER[l.name]||[.62,.44,.32];}
        const o=(y*52+x)*4;for(let j=0;j<3;j++)im.data[o+j]=255*clamp(c[j],0,1);im.data[o+3]=240;}}
    g.putImageData(im,0,0);names.textContent='';const H=names.clientHeight,put=all.map(l=>({l,y:(at(P,l.from)+at(P,l.to))/2*H}));
    // Names keep a line apart: pushed down from above, then up from the end of the scale.
    for(let i=0,low=-1e9;i<put.length;i++)low=put[i].y=Math.max(put[i].y,low+19);for(let i=put.length-1,high=H-2;i>=0;i--){put[i].y=Math.min(put[i].y,high);high=put[i].y-19;}
    for(const {l,y} of put){const n=document.createElement('span'),s=document.createElement('small'),t=document.createElement('s');n.textContent=T(l.name);if(l.top>5e3){s.textContent=' '+T('от')+' '+km(l.top);n.append(s);}n.style.top=y+'px';n.dataset.name=l.name;t.style.top=100*at(P,l.from)+'%';names.append(n,t);}
    names.append(bead);
  }
  // Near the surface metres count, far down kilometres do: the scale is that of the wheel of depth.
  const down=(z,bed)=>clamp(Math.asinh(z/5)/Math.asinh(Math.max(bed,1)/5),0,1),long=m=>m>=1e3?T.num(m/1e3,m<1e4?1:0)+' '+T('км'):T.num(Math.round(m))+' '+T('м');
  function water(bed,afar){
    const h=canvas.height=Math.max(120,canvas.parentNode.clientHeight)*2,g=canvas.getContext('2d'),im=g.createImageData(52,h),top=Math.asinh(Math.max(bed,1)/5);
    for(let y=0;y<h;y++)for(let x=0;x<52;x++){const z=5*Math.sinh(top*y/(h-1)),E=CLEAR.map(k=>Math.exp(-k*z)),m=Math.max(...E),f=Math.pow(m,.33),floor=y>h-16+3*Math.sin(x*.2)+2*Math.sin(x*.47),o=(y*52+x)*4;
      for(let j=0;j<3;j++)im.data[o+j]=floor?[118,98,70][j]*(.55+.45*f):6+255*Math.pow(E[j]/m,.5)*f*[.45,.78,.92][j];im.data[o+3]=240;}
    g.putImageData(im,0,0);names.textContent='';let low=-1e9;const H=names.clientHeight;
    ZONES.forEach(([z,known],i)=>{const name=zoned(known,afar);if(z>=bed)return;const a=down(z,bed)*H,b=down(Math.min(bed,ZONES[i+1]?ZONES[i+1][0]:bed),bed)*H,y=(a+b)/2;if(b-a<14||y-low<19)return;low=y;
      const n=document.createElement('span'),s=document.createElement('small');n.textContent=T(name);n.style.top=y+'px';n.dataset.name=name;if(z){s.textContent=' '+T('от')+' '+T.num(z)+' '+T('м');n.append(s);}names.append(n);});
    names.append(bead);
  }
  return {sea(u,afar=false){
    const on=!!u;if(!on)return this.show(null,null);const now=performance.now();if(now-told<90)return;told=now;
    const h=canvas.parentNode.clientHeight,bed=Math.max(u.bedM,u.depthM+.15),was=of&&of.sea;el.classList.add('on');if(!was||Math.abs(was-bed)>bed*.03||of.afar!==afar||size!==h||code!==T.code){of={sea:bed,afar};size=h;code=T.code;if(h)water(bed,afar);}
    const zone=ZONES.filter(z=>z[0]<=u.depthM).pop()||ZONES[0];el.classList.add('sea');set(big,T(zoned(zone[1],afar)));set(small,T('дно на глубине {h}',{h:long(bed)}));set(basis,'');set(note,u.light<1e-5?dark(afar):'');
    for(const n of names.children)if(n!==bead)n.classList.toggle('now',n.dataset.name===zoned(zone[1],afar));bead.style.top=100*down(u.depthM,of.sea)+'%';
  },show(P,r,afar=false){el.classList.remove('sea');
    const on=!!(P&&r);el.classList.toggle('on',on);el.classList.toggle('giant',on);if(!on)return;const now=performance.now();if(now-told<90)return;told=now;
    const h=canvas.parentNode.clientHeight;if(of!==P||size!==h||code!==T.code){of=P;size=h;code=T.code;if(h)draw(P);}
    // Between two clouds there is clear gas; above the first of them nothing but the thin air. What comes next is said too.
    const {all}=plan(P),bar=r.pressurePa/1e5,here=all.find(l=>l.name===r.layer)||all.find(l=>!l.cloud&&bar>=l.from&&bar<l.to),i=here?all.indexOf(here):-1,next=all.find((l,k)=>k>i&&l.from>=bar)||all[i<0?all.length:i+1],long=bar<1e4?bar:+bar.toPrecision(2),num=T.num(long,clamp(1-Math.floor(Math.log10(Math.max(bar,1e-4))),0,3));
    set(big,T(here?here.name:bar<all[0].from?'Над облаками':'Просвет между облаками'));set(small,next?T('Ниже: {x}',{x:T(next.name)}):T('Глубже ничего нет: это середина планеты'));
    set(basis,T(r.basis==='measured'?'измерено':'расчёт модели')+' · '+num+' '+T('бар'));
    set(note,here&&here.note?T(here.note):r.temperatureC>600?T('Газ раскалён и светится сам. Ни один аппарат сюда не добирался.'):r.light<1e-5?dark(afar):'');
    for(const n of names.children)if(n.dataset.name){const l=all.findIndex(q=>q.name===n.dataset.name);n.classList.toggle('now',l===i);n.classList.toggle('past',l!==i&&all[l].to<bar);}bead.style.top=100*at(P,bar)+'%';
  }};
};
})();
