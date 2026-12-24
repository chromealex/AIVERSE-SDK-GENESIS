// Stars that go round one another, one system inside another like nested dolls: Alpha Centauri A and B make a pair, Proxima goes round
// the pair, its planets round Proxima. A map of the orbits for the panel, whose scale follows the camera of the scene: levels a million times
// apart pass into one another without a jump. It knows no system by name: any star of the page with `kids` that are stars gets the map.
//
//   const n=GenesisNest({T,fmt,near2,up,find,calm,state,choose,wide,short});
//     up(w)            the world this one goes round (`parent`)       state()   {body, au}: where the camera is and how far around it one sees; null: no scene yet
//     choose(w)        opens a world                                  wide(w,au) opens it and leads the camera out until au round it are seen
//   n.cell(w)          the words of the panel, null where there is one star only
//   n.dress(e,w)       buttons of the levels in the element of the cell
//   n.draw(g,w,W,H,t)  one picture;  n.touch(canvas)  makes its bodies answer a press
//
// What it reads of a world: id, title, kids, kind ('star', 'planet'), au (half the long axis of its orbit round `parent`), ecc, periodDays, phase0
// (degrees, today; may be missing), starK and starR of a star, `short`: a name for the map, `whole`, `part`: the name of the system, and of the close pair a star belongs to.
((root)=>{
'use strict';
const TURN=9,FAR=1.12,STOPS=[1,2,5];             // TURN: s, how long the orbit at the edge of the map takes; FAR: the map is this much wider than its widest orbit
const clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),ease=(x,a,b)=>{x=clamp((x-a)/(b-a),0,1);return x*x*(3-2*x);},isStar=w=>!!w&&w.kind==='star';
const orbiters=w=>(w.kids||[]).filter(k=>k.au>0&&!k.moonlet).sort((a,b)=>a.au-b.au),reach=k=>k.au*(1+(k.ecc||0));

// The levels of a system, from the outermost in: the star in the middle, how far they go, au, and who is seen there.
function levels(top){
  const out=[];
  (function walk(w){
    const all=orbiters(w),stars=all.filter(isStar),own=stars.length?all.filter(k=>k.au<stars[0].au):all;
    for(let i=stars.length;i--;)out.push({star:w,au:FAR*reach(stars[i]),with:stars.slice(0,i+1),stars:true});
    const wide=stars.length?all.filter(k=>!isStar(k)&&k.au>stars[0].au):[];      // planets of the whole pair, Tatooine
    if(wide.length&&reach(wide.at(-1))>reach(stars.at(-1)))out.push({star:w,au:FAR*Math.max(...wide.map(reach)),with:all,stars:true,whole:true});
    if(own.length)out.push({star:w,au:FAR*Math.max(...own.map(reach)),with:own,stars:false});
    for(const s of stars)if(orbiters(s).length)walk(s);
  })(top);
  return out.sort((a,b)=>b.au-a.au);
}
const many=top=>orbiters(top).some(isStar);

const make=({T,fmt,near2,up,calm=false,state=()=>null,choose=()=>{},wide=()=>{}})=>{
  const topOf=w=>{let h=w;for(let p;!h.loose&&(p=up(h));)h=p;return h;},hold=w=>isStar(w)?w:up(w)||w,call=w=>w.short||w.title;
  // A star that is a system itself is called by the name of the system on the levels above it.
  const inner=(w,l)=>w.part&&orbiters(w).some(k=>isStar(k)&&(w!==l.star||k.au<l.with.at(-1).au))?w.part:call(w);
  const list=names=>{const s=[...new Set(names)],z=s.pop();return s.length?T('{a} и {b}',{a:s.join(', '),b:z}):z;};
  function label(l,all){
    if(l===all[0])return T(l.whole?'Вся система':'Все звёзды');if(!l.stars&&l.with.length>1)return T('{a} и планеты',{a:call(l.star)});
    return list([l.stars?inner(l.star,l):call(l.star),...l.with.filter(k=>isStar(k)===l.stars&&(!l.star.part||k===l.with.at(-1))).map(k=>l.stars?inner(k,l):call(k))]);
  }
  const known=new WeakMap(),plan=top=>{let n='';(function sum(w){for(const k of w.kids||[]){n+=k.id+(k.au||0).toPrecision(3);sum(k);}})(top);      // the levels change with the age of the stars (lives.js)
    let p=known.get(top);if(!p||p.n!==n)known.set(top,p={n,all:levels(top)});return p.all;};

  // ---- where the map looks: a star it hangs on, how far off it the middle is, half the width, au ----
  const cam={star:null,x:0,y:0,wide:1,last:0,days:0,to:0},marks=[];let shown=null,mapped=null;
  const solve=(M,e)=>{let E=M+e*Math.sin(M);for(let i=0;i<9;i++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));return E;};
  function spot(k){                         // a body from the star it goes round, seen from over its own orbit
    const e=k.ecc||0,M=((k.phase0??[...k.id].reduce((a,c)=>(a*31+c.charCodeAt(0))%360,7))/180*Math.PI+2*Math.PI*(cam.days/(k.periodDays||365.25*Math.sqrt(k.au**3))%1))%(2*Math.PI),E=solve(M,e);return [k.au*(Math.cos(E)-e),-k.au*Math.sqrt(1-e*e)*Math.sin(E)];}
  const place=(w,top)=>{let x=0,y=0;for(let k=w;k&&k!==top;k=up(k)){const [a,b]=spot(k);x+=a;y+=b;}return [x,y];};
  // The level the camera is at. Near a body it is the smallest one that holds it.
  function aim(w,all){
    const star=hold(w),here=all.filter(l=>l.star===star||l.with.includes(star)&&l.stars),near=here.length?here[here.length-1].au:all[all.length-1].au,s=state(),seen=s&&s.body===w.id&&s.au||0;
    return {star,wide:clamp(seen,near,Math.max(near,all[0].au*1.05))};
  }
  function follow(w,top,all,t){
    const to=aim(w,all),fresh=mapped!==top;mapped=top;
    if(cam.star!==to.star){if(cam.star&&!fresh){const [ax,ay]=place(cam.star,top),[bx,by]=place(to.star,top);cam.x+=ax-bx;cam.y+=ay-by;}else cam.x=cam.y=0;cam.star=to.star;}
    const dt=clamp(t-cam.last,0,.1);cam.last=t;cam.to=to.wide;
    if(calm||fresh){cam.x=cam.y=0;cam.wide=to.wide;}
    else{const k=1-Math.exp(-2.6*dt),off=Math.hypot(cam.x,cam.y);cam.wide=Math.exp(Math.log(cam.wide)+(Math.log(Math.max(to.wide,off*1.25))-Math.log(cam.wide))*k);cam.x-=cam.x*k;cam.y-=cam.y*k;}
    if(!calm)cam.days=(cam.days+dt/TURN*365.25*Math.sqrt(cam.wide**3/(to.star.starM||1)))%1e12;
  }
  function draw(g,w,W,H,t){
    const top=topOf(w);if(!many(top))return;const all=plan(top);follow(w,top,all,t);marks.length=0;
    const k=Math.min(W/2-6,H/2-8)/cam.wide,X=W/2,Y=H/2-3,boxes=[],words=[];
    g.save();g.beginPath();g.rect(0,0,W,H);g.clip();g.lineWidth=1;
    const at=(x,y)=>[X+(x-cam.x)*k,Y+(y-cam.y)*k],home=place(cam.star,top);
    const ball=(b,x,y,alpha,px)=>{
      if(alpha<.03||x<-20||y<-20||x>W+20||y>H+20)return;g.globalAlpha=alpha;const star=isStar(b),r=star?clamp(5+1.6*Math.log10(b.starR||1),2.5,9):b.radiusKm>25000?3.4:2.4;
      if(star)root.GenesisStar.paint(g,x,y,r,b.starK,.7,r+12);else{g.fillStyle=b.sun?'#0000':'#cdd8f2';g.strokeStyle='#cdd8f2';g.beginPath();g.arc(x,y,r,0,7);g.fill();if(b.sun)g.stroke();}      // a ring for a planet nobody has confirmed
      const doll=star&&px>0&&px<9;if(doll){g.globalAlpha=alpha*(1-ease(px,5,9))*.8;g.strokeStyle='#ffffff';g.setLineDash([2,3]);g.beginPath();g.arc(x,y,r+6,0,7);g.stroke();g.setLineDash([]);}
      if(b===w){g.globalAlpha=alpha*.9;g.strokeStyle='#fff';g.beginPath();g.arc(x,y,r+(doll?9:3.5),0,7);g.stroke();}
      if(alpha>.5){marks.push({w:b,x,y,doll});words.push([b,x,y,r+(doll?6:2),alpha,doll]);}};
    (function walk(b,x,y,alpha){
      const kids=orbiters(b),mate=kids.find(isStar),widest=(mate?mate.au:Math.max(0,...kids.map(q=>q.au)))*k;
      for(const q of kids){
        const px=q.au*k,on=alpha*ease(px,6,16)*(1-ease(px,60*W,400*W)),[dx,dy]=spot(q),e=q.ecc||0;
        if(on>.02){const [cx,cy]=at(x-q.au*e,y);g.globalAlpha=on*(isStar(q)?.6:.38);g.strokeStyle='#dfe7ff';if(q.sun&&!isStar(q))g.setLineDash([3,4]);g.beginPath();g.ellipse(cx,cy,px,px*Math.sqrt(1-e*e),0,0,2*Math.PI);g.stroke();g.setLineDash([]);}
        walk(q,x+dx,y+dy,alpha*ease(px,6,16));}
      const [sx,sy]=at(x,y);ball(b,sx,sy,alpha,widest);
    })(top,-home[0],-home[1],1);
    // Names: stars first, and none over another.
    g.textBaseline='middle';words.sort((a,b)=>(b[0]===w)-(a[0]===w)||isStar(b[0])-isStar(a[0]));
    for(const [b,x,y,r,alpha,doll] of words){const s=doll?b.part||b.whole||(b===top?list([call(b),...orbiters(b).filter(q=>isStar(q)&&q.au*k<9).map(call)]):call(b)):call(b),n=g.measureText(s).width;
      for(const [lx,ly] of [[x+r+5,y],[x-r-5-n,y],[x-n/2,y-r-9],[x-n/2,y+r+9]]){const q=[lx-2,ly-8,lx+n+2,ly+8];if(q[0]<0||q[1]<0||q[2]>W||q[3]>H-14||boxes.some(o=>q[0]<o[2]&&q[2]>o[0]&&q[1]<o[3]&&q[3]>o[1]))continue;boxes.push(q);g.globalAlpha=alpha;g.fillStyle=b===w?'#fff':'#c5cfe4';g.textAlign='left';g.fillText(s,lx,ly);break;}}
    // How long a piece of the map is.
    const most=W*.3/k,p=10**Math.floor(Math.log10(most)),n=p*STOPS.filter(s=>s*p<=most).at(-1),L=n*k;g.globalAlpha=1;g.fillStyle='#a9b4cf';g.fillRect(0,H-3,L,1);g.fillRect(0,H-6,1,4);g.fillRect(L-1,H-6,1,4);g.textAlign='left';g.fillText(T('{n} а. е.',{n:n<1?near2(n):fmt(n)}),L+7,H-6);
    g.restore();g.textBaseline='alphabetic';if(shown)press(shown.e);
  }
  // ---- the buttons of the levels --------------------------------------------------------------------
  const nearest=(all,w)=>{const star=hold(w),l=all.filter(l=>l.star===star||l.stars&&l.with.includes(star));let best=null;for(const x of l)if(!best||Math.abs(Math.log(x.au/cam.to))<Math.abs(Math.log(best.au/cam.to)))best=x;return best;};
  function press(e){if(!shown||!e.isConnected)return;const on=nearest(shown.all,shown.w);for(const b of e.children){const v=String(shown.all[b.dataset.level]===on);if(b.getAttribute('aria-pressed')!==v)b.setAttribute('aria-pressed',v);}}
  const go=l=>wide(l.star,l.au);
  function dress(el,w){
    const top=topOf(w),all=plan(top);let e=el.querySelector('.levels');
    if(!e){e=document.createElement('div');e.className='levels';e.setAttribute('role','group');el.insertBefore(e,el.querySelector('canvas'));e.addEventListener('click',q=>{const b=q.target.closest('button');if(b)go(shown.all[b.dataset.level]);});touch(el.querySelector('canvas'));}
    e.setAttribute('aria-label',T('Уровни матрёшки'));const html=all.map((l,i)=>`<button type="button" data-level="${i}" aria-pressed="false">${label(l,all).replace(/[&<>"]/g,c=>`&#${c.charCodeAt(0)};`)}</button>`).join('');
    if(e.dataset.key!==html){e.dataset.key=html;e.innerHTML=html;}shown={e,all,w};cam.to=aim(w,all).wide;press(e);
  }
  function touch(c){
    const hit=e=>{const b=c.getBoundingClientRect(),x=e.clientX-b.left,y=e.clientY-b.top;let best=null,far=24;for(const m of marks){const d=Math.hypot(m.x-x,m.y-y);if(d<far){far=d;best=m;}}return best;};
    c.addEventListener('pointermove',e=>{c.style.cursor=hit(e)?'pointer':'';});
    c.addEventListener('click',e=>{const m=hit(e);if(!m||!shown)return;const l=m.doll&&shown.all.find(l=>l.star===m.w&&l.au<cam.wide*.5);if(l)go(l);else choose(m.w);});
  }
  const cell=w=>{const top=topOf(w);if(!isStar(top)||!many(top))return null;const n=(function count(b){return 1+orbiters(b).filter(isStar).reduce((a,k)=>a+count(k),0);})(top);
    return {id:'nest',h:T('Система в системе'),b:'',s:T('Звёзд: {n}. Каждая орбита показана сверху, время ускорено',{n}),wide:true};};
  return {cell,dress,draw,levels:w=>plan(topOf(w)),label};
};
make.levels=levels;
if(typeof module!=='undefined')module.exports=make;else root.GenesisNest=make;
})(globalThis);
