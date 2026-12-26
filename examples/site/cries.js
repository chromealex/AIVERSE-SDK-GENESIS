// The voice of one body, sample by sample: no recording and no ready sound. The numbers come from src/Call.h (`voice` of a kind in the table of Made.h); here the folds swing, a file is drawn
// over its edge, a bag is beaten, and the air runs through a throat of that length and width. docs/voice.md
//
//   GenesisCries.render(voice, why)   // -> {x: Float32Array, rate}; why: 0 to its own, 1 alarm, 2 threat, 3 a child
//   GenesisCries.make(voice, why)     // the same off the main thread, a promise
//
// voice: [how, tube m, mouth m, windpipe m, ring Hz, rattle Hz, speed of sound m/s, [call, call, call, call]]; how: 1 folds, 2 syrinx, 3 file, 4 breath, 5 drum
// call: [Hz at its start, middle, end, seconds of a note, seconds from note to note, share that swells, rough, trill Hz, its depth, second voice, dB, open mouth, notes]
//
// The throat is a row of pieces, each as long as sound goes in a sample: a wave down and a wave up in each, thrown back where the width changes (Kelly & Lochbaum 1962). At the lips most of
// what is long against the mouth turns back, so a throat rings by itself where it should, and a mouth that opens is heard to open.
(function(root){
'use strict';
const TAU=Math.PI*2,clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
function dice(seed){let s=seed>>>0||1;return ()=>{s^=s<<13;s>>>=0;s^=s>>>17;s^=s<<5;s>>>=0;return s/4294967296;};}
// A thing that rings at f and dies away in q turns over pi.
function bell(f,q,rate){const w=TAU*Math.min(f,rate*.45)/rate,r=Math.exp(-w/2/q),a=2*r*Math.cos(w),b=-r*r,g=1-r;let p=0,o=0;return v=>{const y=v*g+a*p+b*o;o=p;p=y;return y;};}
function throat(tube,mouth,wide,c,rate){
  const n=clamp(Math.round(rate*tube/c),3,600),down=new Float64Array(n+1),up=new Float64Array(n+1),k=new Float64Array(n+1),keep=Math.exp(-.0035*Math.sqrt(.01/Math.max(wide,.001))*Math.min(1,20/n+.35)),width=new Float64Array(n);
  let soft=0;const bend=Math.exp(-c/Math.max(mouth,1e-3)/rate*.9);
  const shape=open=>{for(let i=0;i<n;i++){const u=i/(n-1),m=Math.pow(clamp((u-.55)/.45,0,1),1.3);width[i]=wide*(1+.7*Math.sin(Math.PI*Math.min(1,u/.6))*(u<.6?1:0))*(1-m)+mouth*(.12+.88*open)*m;}for(let i=1;i<n;i++){const a=width[i-1]*width[i-1],b=width[i]*width[i];k[i]=(a-b)/(a+b);}};
  return {shape,step(push){                       // push: air that the folds let through; what comes out of the lips
    for(let i=1;i<n;i++){const d=down[i-1],e=up[i],w=k[i]*(d-e);k_down[i]=d+w;up[i-1]=(e+w)*keep;}
    const end=down[n-1];soft+=(1-bend)*(end-soft);const back=-soft*.88,turn=up[0];
    for(let i=n-1;i>0;i--)down[i]=k_down[i]*keep;down[0]=push+turn*.55;up[n-1]=back;return end+back;}};
}
const k_down=new Float64Array(700);
function render(v,why){
  const [how,tube,mouth,wide,ring,rattle,c,calls]=v,[h0,h1,h2,sec,gap,swell,rough,trill,deep,two,,open,notes]=calls[why];
  const top=how<3?Math.max(h0,h1,h2)*(two||1):Math.max(ring,rattle),rate=top>2200?44100:22050,rnd=dice(97+Math.round(h0*7+h2*13+sec*1000+why*31)),shaken=why===2&&rattle>0;
  const total=(notes-1)*gap+sec,n=Math.ceil((total+.28)*rate),x=new Float32Array(n);
  // The pitch through its three points, even to the ear.
  const l0=Math.log(h0),l1=Math.log(h1),l2=Math.log(h2),pitch=u=>Math.exp(l0*(2*u-1)*(u-1)+l1*4*u*(1-u)+l2*u*(2*u-1));
  const lift=u=>{const s=Math.max(swell,.012);if(u<0||u>=1)return 0;const e=Math.min(1,u/s,(1-u)/Math.max(s*1.6,.05));return e*e*(3-2*e);};
  const pipe=how<3||how===4?throat(tube,mouth,wide,c,rate):null,bells=how===3?[[1,11,1],[2.32,8,.16],[4.1,6,.04]]:how===5?[[1,7,1],[1.9,5,.18]]:[[1,2.2,1],[2.1,2,.5]],rings=bells.map(([m,q,g])=>[bell(ring*m,q,rate),g]);
  const quills=shaken?[[1,14],[1.31,11],[1.83,9]].map(([m,q])=>bell(rattle*m,q,rate)):[];
  let a=rnd(),b=rnd(),beat=0,weak=1,drift=0,aim=0,tick=0,tooth=0,air=0,shake=0,o=0,duck=0;
  const windy=1-Math.exp(-TAU*Math.min(8/wide,9000)/rate),loud=1/Math.sqrt(windy/(2-windy));      // the breath roars at .2 u/d, lower in a wide windpipe
  const deepest=how===5?18:Math.max(18,.35*Math.min(h0,h1,h2)),slow=1-Math.exp(-TAU*deepest/rate);let o2=0,o3=0;const hush=1-Math.exp(-TAU*Math.min(ring*.7,rate*.4)/rate);
  const beats=how===5?clamp(14+260/Math.pow(ring,.4),12,90):0;
  for(let i=0;i<n;i++){
    const t=i/rate,j=Math.min(notes-1,Math.floor(t/gap)),u=(t-j*gap)/sec,e=lift(u),live=e>0,white=rnd()*2-1;
    if(!(i&63)){aim=rnd()*2-1;if(pipe)pipe.shape(.1+.9*open*Math.pow(e,.6));}drift+=.004*(aim-drift);
    let y=0;
    if(how<3){
      const wave=trill?Math.sin(TAU*trill*t):0,f=live?pitch(u)*(1-.03*j)*(1+deep*wave+.035*drift*(1+2*rough)):h2;a+=f/rate;
      if(a>=1){a-=1;beat++;weak=1-rough*((beat&1)?.55:0)*(.5+.5*rnd())-.25*rough*rnd();}
      // The folds part slowly and clap together; those of a syrinx never quite close, so theirs is a round wave.
      const part=how===1?.6-.14*rough:.9,g=a<part?(a<part*.84?.5-.5*Math.cos(Math.PI*a/(part*.84)):Math.cos(Math.PI/2*(a-part*.84)/(part*.16))):0;air+=windy*(white-air);
      let push=how===1?g*weak*(1+air*loud*(.05+.5*rough)):.5-.5*Math.cos(TAU*a)+.02*air;
      if(two){b+=f*two/rate;b-=Math.floor(b);push=.6*push+.4*(.5-.5*Math.cos(TAU*b));}
      push*=e*(1+(how===2?.6:.35)*deep*6*wave*.5);y=pipe.step(push);
    }else if(how===3){
      // Teeth are not even, the limb slows down along its stroke and the plate sits on a body that swallows its ringing: a reed and not a whistle.
      // Every tooth gives the plate a knock. In a call they come as fast as the plate rings, in a threat anyhow. A note is made of strokes of the limb, as fast as so small a limb can go.
      const stroke=clamp(ring/110,5,42),s=(t-j*gap)*stroke,go=s%1,on=live?Math.pow(Math.sin(Math.PI*go),2):0;let knock=0;tooth+=ring*(why===2?.11:1.05-.13*go+.05*drift)*(1+rough*(rnd()-.5)*(why===2?6:.4))/rate;if(tooth>=1){tooth%=1;tooth-=why===2?0:.08*rnd();knock=(why===2?5:2.2)*(1-.35*rnd());}
      const hit=e*on*(knock*Math.sqrt(rate/22050)*3+.06*white);for(const [r,w] of rings)y+=w*r(hit);
    }else if(how===4){let hit=e*white*(1+.3*drift);for(const [r,w] of rings)y+=w*r(hit);shake+=hush*(pipe.step(y)-shake);o3+=hush*(shake-o3);y=o3;
    }else{                                          // the muscle of a bag: every twitch sets it ringing
      tick+=beats*(1+.12*drift)*(1-.25*u)/rate;let hit=0;if(tick>=1){tick%=1;hit=live?e*(1-.25*rnd())*60:0;}shake+=.2*(hit-shake);for(const [r,w] of rings)y+=w*r(shake+.02*e*white);
    }
    if(shaken){duck=e*(rnd()<38/rate*(1+2*e)?1.6*rnd()+.4:0)*26;let q=0;for(const r of quills)q+=r(duck);y+=q*.5*(how<3?.06:.2);}
    o+=slow*(y-o);y-=o;o2+=slow*(y-o2);x[i]=y-o2;             // nobody feels the slow push of the breath
  }
  // Every sound has the same strength on the mean of the time it sounds, so that how loud it is comes from the body alone (dB of the call): by its highest peak a steady tone would be twice as strong as a roar.
  let most=0;for(const w of x)most=Math.max(most,Math.abs(w));const hot=1.2+1.3*rough,scale=most>0?1/most:0;let sum=0,much=0;const cut=Math.pow(.05,2);for(let i=0;i<n;i++){x[i]=Math.tanh(hot*x[i]*scale)/Math.tanh(hot)*Math.min(1,(n-i)/(rate*.03));const q=x[i]*x[i];if(q>cut){sum+=q;much++;}}
  const even=Math.min(.9,.2/Math.sqrt(sum/Math.max(1,much)));for(let i=0;i<n;i++)x[i]*=even;
  return {x,rate};
}
// Off the main thread, so that a picture is never late for a voice. Where there are no workers it is made between two pictures.
let hand=null,turn=0;const waits=new Map();
function make(v,why){
  if(hand===null&&typeof Worker!=='undefined'&&root.document){try{hand=new Worker(make.at);hand.onmessage=e=>{const w=waits.get(e.data.id);waits.delete(e.data.id);if(w)w(e.data);};hand.onerror=()=>{for(const w of waits.values())w(null);waits.clear();hand=false;};}catch(e){hand=false;}}
  const here=()=>new Promise(ok=>setTimeout(()=>ok(render(v,why)),30));
  if(!hand)return here();const id=++turn;return new Promise(ok=>{waits.set(id,ok);hand.postMessage({id,v,why});}).then(r=>r||here());
}
make.at=root.document&&document.currentScript?document.currentScript.src:'cries.js';
if(typeof WorkerGlobalScope!=='undefined'&&root instanceof WorkerGlobalScope)root.onmessage=e=>{const {id,v,why}=e.data,r=render(v,why);root.postMessage({id,...r},[r.x.buffer]);};
root.GenesisCries={render,make};if(typeof module!=='undefined')module.exports=root.GenesisCries;
})(typeof self!=='undefined'?self:globalThis);
