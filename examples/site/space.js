// Every sound of a world has a place, and what is left of it at the ear follows from the planet: its gas, cold and pressure, water, hills, houses, wood and snow. docs/sound.md
//
//   const m = GenesisSpace.medium({P, K, M, rho, speed, gases, wet});   // the stuff sound goes through; {water: true, depth} under water
//   GenesisSpace.absorb(m, hz)                 // dB a metre
//   GenesisSpace.path(m, {away, hz, reach, over, wall, woods, snow, more, blow, high, stands})   // {gain, low, late}: how loud, up to what pitch, how late; more: dB lost besides; blow: m/s of wind that comes with the sound, below zero against it
//   GenesisSpace.crossed(ear, m, at, hz)       // from water into air or back: {at: where it seems to come from, away, more: dB}; null: not a ray gets there
//   GenesisSpace.echoes(m, ear)                // [{late, gain, low, way}], the strongest four; GenesisSpace.hall(m, ear): a room or a wood, null in the open
//   GenesisSpace.turned(ear, at)               // from the axes of the body into those of the head: [right, up, back]
//   const s = GenesisSpace.stage(ctx, out);    // the half that sounds: s.hear(ear, m), s.play(buffer, {...}) -> source, s.tick()
//
// ear: what view.ear() of the viewer gives (examples/world/Hearing.h). The first half is sums without a browser, tests/space.js checks it.
(function(root){
'use strict';
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),dB=x=>Math.pow(10,x/20),TAU=Math.PI*2;
// ---- the stuff ------------------------------------------------------------------------------------------------------
const SEA=1500;
function medium(a){
  if(a.water)return {water:true,depth:a.depth||0,speed:SEA,rho:1025};
  const sum=(a.gases||[]).reduce((s,g)=>s+Math.max(g[1],0),0)||1,part=n=>(a.gases||[]).reduce((s,g)=>s+(g[0]===n?Math.max(g[1],0):0),0)/sum;
  return {speed:a.speed,rho:a.rho,K:a.K,bar:a.P/101325,M:a.M,wind:a.wind||0,o2:part('O₂'),n2:part('N₂'),co2:part('CO₂'),wet:a.wet??.5,h2o:part('H₂O')};
}
// What a metre swallows, dB. In a gas: stickiness and the leaking away of heat (Stokes, Kirchhoff), which grow as f2 and are the greater the thinner the gas; and molecules that take a share of every beat to swing in themselves and give it back
// too late: oxygen and nitrogen by ISO 9613-1, carbon dioxide by its own swing (960 K), which lags above 33 kHz at one bar and so above 240 Hz on Mars, as SuperCam has heard (Maurice et al. 2022). Of a mixture each gas counts by its share.
// GIVEN(damp): half of what the air can hold, as nobody has measured it elsewhere. In the sea: Thorp 1967.
function absorb(m,f){
  if(m.water){const k=f*f/1e6;return (.11*k/(1+k)+44*k/(4100+k)+2.75e-4*k+.003)/1000;}
  const T=clamp(m.K,40,1500),p=Math.max(m.bar,1e-6),q=T/293.15,classic=8.686*1.84e-11/p*Math.sqrt(q)*f*f;let a=classic;
  if(m.o2+m.n2>.01){const hold=T>200&&T<373?Math.pow(10,-6.8346*Math.pow(273.16/T,1.261)+4.6151):0,h=m.wet*100*Math.min(hold/p,.5)+m.h2o*100,o=p*(24+4.04e4*h*(.02+h)/(.391+h)),n=p/Math.sqrt(q)*(9+280*h*Math.exp(-4.17*(Math.pow(q,-1/3)-1)));
    a+=8.686*f*f*Math.pow(q,-2.5)*((m.o2/.21)*.01275*Math.exp(-2239.1/T)/(o+f*f/o)+(m.n2/.78)*.1068*Math.exp(-3352/T)/(n+f*f/n));}
  if(m.co2>1e-4){const x=960/T,swing=2*x*x*Math.exp(-x)/Math.pow(1-Math.exp(-x),2)*m.co2,cv=2.5+swing,most=8.686*Math.PI/2*swing/(cv*(cv+1)),turn=33e3*p,r=f/turn;a+=most*2*r/(1+r*r)*f/m.speed;}
  return a;
}
// What a wood takes from a metre of way: ISO 9613-2, dense leaves, from 63 Hz to 8 kHz.
const LEAVES=[.02,.03,.04,.05,.06,.08,.09,.12],leaves=f=>{const x=clamp(Math.log2(Math.max(f,1)/63),0,7),i=Math.min(6,x|0);return LEAVES[i]+(LEAVES[i+1]-LEAVES[i])*(x-i);};
// Round an edge: how much longer the way is, against the length of the wave (Maekawa 1968).
const bent=(m,f,more)=>more>0?Math.min(24,10*Math.log10(3+40*more*f/m.speed)):0;
// Wind is slower at the ground than above it, so it bends sound: with the wind down to the ground, against it up and away over our heads. The radius of the bend is c / (du/dz), the wind grows with the logarithm of the height.
// GIVEN(rough): grass and bushes, 3 cm; by what grows there.
const bend=(m,w)=>{const h=Math.max(((w.high??1.7)+(w.stands??1.7))/2,1);return w.blow&&!m.water?w.blow/(h*Math.log(10/.03))/m.speed:0;};
/// Against the wind there is a shadow from some distance on, the nearer the harder it blows and the lower both stand. GIVEN(wind shadow): 24 dB at twice that distance, less for low notes, that creep in; by measurements out of doors (Piercy, Embleton and Sutherland 1977).
function shade(m,f,w){const k=bend(m,w);if(k>-1e-7)return 0;const edge=Math.sqrt(2/-k)*(Math.sqrt(Math.max(w.high??1.7,.3))+Math.sqrt(Math.max(w.stands??1.7,.3)));return 24*clamp(w.away/edge-1,0,1)*Math.min(1,Math.sqrt(f/500));}
/// The way over a hill, bent by the wind: with it sound comes down behind the top, against it the hill counts for higher than it is.
function lifted(m,w){const over=w.over||0,k=bend(m,w);if(!(over>0)||!k)return over;const h=Math.max(Math.sqrt(over*w.away/2)-k*w.away*w.away/8,0);return Math.min(2*h*h/w.away,w.away);}
/// All that is lost on the way at one pitch, beside its getting thinner, dB.
function lost(m,f,w){
  const wood=w.woods>0&&!m.water?leaves(f)*w.woods*Math.min(w.away,200):0;
  // GIVEN(corner): the way round a house goes six metres aside. By the plan of the village.
  const house=w.wall>0&&w.wall<w.away?36/2*(1/Math.max(w.wall,2)+1/Math.max(w.away-w.wall,2)):0;
  // Snow is full of holes and drinks what grazes over it, most between 200 Hz and 1 kHz. GIVEN(snow): up to 12 dB, half of it within thirty metres; by how deep it lies.
  const snow=w.snow>0&&!m.water?12*w.snow*w.away/(w.away+30)/(1+Math.pow(Math.log2(f/450)/2,2)):0;
  return absorb(m,f)*w.away+wood+bent(m,f,lifted(m,w)+house)+snow+shade(m,f,w);
}
/// What comes over: gain, as a share; low: over that pitch six decibels more are lost than at its own; late: seconds. reach: metres at which it is half as loud as at its mouth.
function path(m,w){
  const hz=clamp(w.hz||400,20,8000),q={woods:0,snow:0,...w},own=lost(m,hz,q);let a=hz,b=2e4;if(lost(m,b,q)-own<6)a=b;else for(let i=0;i<14;i++){const c=Math.sqrt(a*b);lost(m,c,q)-own<6?a=c:b=c;}
  return {gain:dB(-Math.min(own,90)-(w.more||0))/(1+w.away/(w.reach||3)),low:clamp(a,120,2e4),late:w.away/(m.speed+clamp(w.blow||0,-.5*m.speed,.5*m.speed))};
}
/// Through the face of the water. It is 3600 times as stiff as air: a share of 4 Z/Z' of the strength gets through, 30 dB less. Sound is over four times as fast in it, so out of the air only what falls within 13 degrees of straight down goes in, and out of the water
/// everything goes up within 13 degrees: a whale is heard from the water under the boat, a gull from the spot of water under the gull. Aslant it loses the more, as the cosine of its angle in the water. Beside the water nothing is heard of what is in it.
function crossed(e,m,at,hz){
  const l=far(e.eye)||1,up=e.eye.map(v=>v/l),z=dot(up,at),side=at.map((v,i)=>v-up[i]*z),x=far(side),under=e.under>0,face=under?e.under:-(e.brink||0);if(!under&&!(e.brink>0&&e.brink<=e.over+.5))return null;
  // GIVEN(thin water): what lies within a sixth of a wave under the face counts as if it were that deep, for low notes creep through (Godin 2006).
  const air=343,swift=SEA/air,least=SEA/(TAU*Math.max(hz||400,20)),wet=Math.max(under?e.under:face-z,.1),high=Math.max(under?z-face:-face,.1),deep=Math.max(wet,least),slant=Math.hypot(deep,x),Z=4*(m.water?1.2*air:m.rho*m.speed)/(1025*SEA);
  return {at:under?side.map((v,i)=>v+up[i]*face):up.map(v=>v*face),away:under?high+swift*slant:slant+high/swift,more:-10*Math.log10(Z)-20*Math.log10(deep/slant)};
}
// ---- the place ------------------------------------------------------------------------------------------------------
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],minus=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]],far=a=>Math.hypot(a[0],a[1],a[2]);
const turned=(e,at)=>[dot(e.right,at),dot(e.up,at),dot(e.back,at)];
/// One of the eight ways of Hearing.h in the axes of the body.
function compass(e,k){const r=far(e.eye)||1,u=e.eye.map(x=>x/r),p=Math.abs(u[1])<.9999?[0,1,0]:[1,0,0],cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];let x=cross(p,u);const l=far(x);x=x.map(v=>v/l);const n=cross(u,x),a=k*TAU/8;return n.map((v,i)=>v*Math.cos(a)+x[i]*Math.sin(a));}
/// We tell left from right by how much later a sound comes to one ear, and that is the shorter the faster it goes: under water, and in hydrogen or helium, everything draws together in front of us or behind.
function sided(m,p){const l=far(p)||1,x=clamp(p[0]/l*Math.min(343/m.speed,1.6),-1,1),k=Math.sqrt(Math.max(1-x*x,0)/Math.max(1-(p[0]/l)**2,1e-6));return [x,p[1]/l*k,p[2]/l*k];}
/// Of the walls and slopes round about: what comes back, how late and from where.
function echoes(m,e){
  if(m.water||!e.ways)return [];const all=[];
  e.ways.forEach((w,k)=>{const wall=w.wall>0,d=wall?w.wall:w.hill;if(!(d>8)||(!wall&&e.over>w.high))return;const two=2*d,soft=1-.6*e.snow-.3*e.woods;      // GIVEN(rock): bare rock and walls give back seven tenths, snow and wood little
    const p=path(m,{away:two,hz:400,reach:wall?18:30+w.high*.3,woods:e.woods,snow:0});all.push({late:p.late,gain:.7*Math.max(soft,.05)*p.gain*(wall?.8:1),low:Math.min(p.low,5000),way:compass(e,k)});});
  return all.filter(x=>x.gain>.02&&x.late<7).sort((a,b)=>b.gain-a.gain).filter((x,i,l)=>l.findIndex(y=>Math.abs(y.late-x.late)<.03)===i).slice(0,4);
}
/// A room, by its walls and roof (Sabine): {seconds until it is 60 dB lower, wet, low}; a wood throws sound about between its trunks, short and soft; in the open null.
function hall(m,e){
  if(m.water)return {seconds:1.6,wet:.18,low:2500};      // GIVEN(sea hall): the surface and the bed send it to and fro
  const near=(e.ways||[]).filter(w=>w.wall>0&&w.wall<30),roof=e.roof>0&&e.roof<30;
  if(roof&&near.length>=5){const r=near.reduce((s,w)=>s+w.wall,0)/near.length,H=e.roof+Math.max(e.over,.5),V=Math.PI*r*r*H,S=2*Math.PI*r*(r+H),a=.12;return {seconds:clamp(55.3*V/(m.speed*S*a),.15,3),wet:.45,low:4500};}      // GIVEN(room): its walls drink an eighth
  if(e.woods>.12)return {seconds:.5+.7*e.woods*(1-.6*e.snow),wet:.16*e.woods*(1-.7*e.snow),low:2600};
  return null;
}
/// The way from a place to the ear as path() wants it: the wind that comes along and how high both ends stand; through the face of the water also where it seems to come from. Null: it does not get here.
function toward(e,m,at,w){
  const over=w.crosses?crossed(e,m,at,w.hz):null;if(w.crosses&&!over)return null;const d=over?over.at:at,l=far(d)||1,r=far(e.eye)||1;
  return {at:d,...w,away:over?over.away:Math.max(far(at),.3),more:over?over.more:0,woods:w.woods??e.woods,snow:e.snow,blow:e.wind&&!over?-dot(e.wind,d)/l:0,high:Math.max(e.over,.3),stands:Math.max(e.over+dot(e.eye,d)/r,.3)};
}
const api={medium,absorb,path,crossed,toward,lost,turned,compass,sided,echoes,hall,stage,SEA};

// ---- what sounds ----------------------------------------------------------------------------------------------------
// Only what is heard has a way reckoned: a source under a hundredth is dropped, and of the rest the loudest few are placed by the shape of a head (HRTF), others by left and right only.
function stage(ctx,out){
  const phone=typeof matchMedia==='function'&&matchMedia('(pointer:coarse)').matches,HEADS=phone?3:8,live=new Set();let ear=null,med=null,heads=0,back=null,key='',askedAt=-9;
  const drop=ctx.createGain();drop.gain.value=1;      // all placed sounds go through it into the echoes
  const L=ctx.listener,now=()=>ctx.currentTime;if(L.positionX){L.positionX.value=L.positionY.value=L.positionZ.value=0;}
  const put=(p,x,t)=>{if(p.positionX){p.positionX.setTargetAtTime(x[0],now(),t);p.positionY.setTargetAtTime(x[1],now(),t);p.positionZ.setTargetAtTime(x[2],now(),t);}else p.setPosition(x[0],x[1],x[2]);};
  function panner(){const p=ctx.createPanner(),head=heads<HEADS;p.panningModel=head?'HRTF':'equalpower';p.distanceModel='linear';p.rolloffFactor=0;p.head=head;if(head)heads++;return p;}
  // The echoes stand on the land and not on the head: turned with it four times a second, built anew only when the place has changed.
  function around(){
    if(!ear||!med)return;const all=echoes(med,ear),room=hall(med,ear),k=[...all.map(x=>Math.round(Math.log2(x.late)*4)+':'+Math.round(x.gain*20)),room?Math.round(Math.log2(room.seconds)*2)+'/'+Math.round(room.wet*12):''].join();
    if(k===key){if(back)back.taps.forEach((t,i)=>all[i]&&put(t.pan,sided(med,turned(ear,all[i].way)),.1));return;}key=k;
    const was=back,g=ctx.createGain();g.gain.value=0;g.gain.setTargetAtTime(1,now(),.3);g.connect(out);back={g,taps:[],room:null};
    for(const x of all){const d=ctx.createDelay(8),v=ctx.createGain(),l=ctx.createBiquadFilter(),p=ctx.createPanner();p.panningModel='equalpower';p.distanceModel='linear';p.rolloffFactor=0;put(p,sided(med,turned(ear,x.way)),.001);d.delayTime.value=Math.min(x.late,7.9);v.gain.value=x.gain;l.type='lowpass';l.frequency.value=x.low;drop.connect(d);d.connect(l);l.connect(v);v.connect(p);p.connect(g);back.taps.push({d,pan:p});}
    if(room&&room.wet>.01){const n=Math.ceil(Math.min(room.seconds,1.6)*ctx.sampleRate),b=ctx.createBuffer(2,n,ctx.sampleRate),dull=1-Math.exp(-TAU*room.low/ctx.sampleRate);let s=7;for(let c=0;c<2;c++){const y=b.getChannelData(c);let q=0;for(let i=0;i<n;i++){s=(s*16807)%2147483647;q+=dull*((s/1073741823.5-1)*Math.pow(10,-3*i/(room.seconds*ctx.sampleRate))-q);y[i]=q;}}
      const c=ctx.createConvolver(),v=ctx.createGain();c.buffer=b;v.gain.value=room.wet;drop.connect(c);c.connect(v);v.connect(g);back.room=c;}
    if(was){was.g.gain.setTargetAtTime(0,now(),.25);setTimeout(()=>{for(const t of was.taps)drop.disconnect(t.d);if(was.room)drop.disconnect(was.room);was.g.disconnect();},1500);}
  }
  /// Where a source is from the ear now, in the axes of the body.
  const from=s=>ear&&s.body===ear.body?minus(s.at,ear.eye):s.last;
  function place(s,t){
    const d=from(s),a=Math.max(far(d),.3);s.last=d;const w_=toward(ear,med,d,s.way);if(!w_){s.gain.gain.setTargetAtTime(0,now(),t);return null;}put(s.pan,s.about?[0,0,-1]:sided(med,turned(ear,w_.at)),t);const p=path(med,w_);s.gain.gain.setTargetAtTime(Math.min(s.most,s.loud*p.gain),now(),t);s.low.frequency.setTargetAtTime(Math.min(p.low,s.dull),now(),t);
    // Doppler: how fast it comes or goes, the camera and the source together. A leap of the camera is no speed.
    const w=now(),dt=w-s.seen;if(dt>.03){const v=(a-s.away)/dt;if(s.away>0&&Math.abs(v)<.8*med.speed&&Math.abs(v)<400)s.v+=(v-s.v)*Math.min(1,dt*6);else s.v=0;s.away=a;s.seen=w;s.src.playbackRate.setTargetAtTime(s.rate*clamp(med.speed/(med.speed+s.v),.5,2),w,.05);}
    return p;
  }
  const S={
    get ear(){return ear;},get medium(){return med;},live,
    hear(e,m){ear=e;med=m;if(now()-askedAt>.2){askedAt=now();around();}},
    /// at: metres from the eye when it was asked for, in the axes of the body; go: m/s of the source itself; loud: at its mouth; most: never louder; hz: its own pitch; reach: metres to half as loud; over, wall: view.muffled(at); crosses: between water and air.
    /// loop: goes on until stop(); about: all round (the wind, the rain). Null: not to be heard, nothing was made.
    play(buffer,{at,go=null,rate=1,loud=1,most=1.5,hz=400,reach=3,over=0,wall=-1,crosses=false,loop=false,dull=2e4,late=true,least=.004,done=null}){
      if(!ear||!med)return null;const way={hz,reach,over,wall,crosses},w_=toward(ear,med,at,way);if(!w_)return null;const away=Math.max(far(at),.3),p=path(med,w_);if(!loop&&Math.min(most,loud*p.gain)<least)return null;
      const src=ctx.createBufferSource(),gain=ctx.createGain(),low=ctx.createBiquadFilter(),pan=panner();src.buffer=buffer;src.loop=loop;low.type='lowpass';low.frequency.value=Math.min(p.low,dull);gain.gain.value=loop?0:Math.min(most,loud*p.gain);src.connect(low);low.connect(gain);gain.connect(pan);pan.connect(out);pan.connect(drop);
      const s={src,gain,low,pan,way,loud,most,dull,rate,v:0,away,seen:now(),body:ear.body,at:at.map((x,i)=>x+ear.eye[i]),go,last:at,born:now()};put(pan,sided(med,turned(ear,w_.at)),.001);src.playbackRate.value=rate;live.add(s);
      const end=()=>{if(!live.delete(s))return;if(pan.head)heads--;pan.disconnect();if(done)done();};src.onended=end;src.start(now()+(late?p.late:0),loop?buffer.duration*Math.random():0);
      s.stop=(t=.5)=>{gain.gain.cancelScheduledValues(now());gain.gain.setTargetAtTime(0,now(),t/3);s.ending=true;src.stop(now()+t*2);};s.move=(where,k)=>{s.at=where.map((x,i)=>x+ear.eye[i]);s.body=ear.body;if(k!=null)s.loud=k;};return s;},
    /// Everything that sounds is put where it is by now: some sixteen times a second.
    tick(){if(!ear||!med)return;const w=now();for(const s of live)if(!s.ending){if(s.go){const dt=w-(s.went||s.born);s.went=w;s.at=s.at.map((x,i)=>x+s.go[i]*dt);}place(s,.06);}},
    quiet(){for(const s of live)if(!s.ending)s.stop(.4);}
  };
  return S;
}
root.GenesisSpace=api;if(typeof module!=='undefined')module.exports=api;
})(typeof self!=='undefined'?self:globalThis);
