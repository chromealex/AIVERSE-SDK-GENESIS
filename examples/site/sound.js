// What a world sounds like, with an honest label: a recording, data turned into sound, or a calculation. docs/sound.md
//
// The button puts itself into nav.bar and is off until it is pressed; nothing is downloaded before that. The file knows
// nothing of who draws the world: it listens to genesis:land / genesis:leave and reads view.state() of GENESIS_EXPLORE.
//
//   GenesisSound.pick(world, state, choice)   // what sounds here: {key, kind, title, text, layers, choices, credit, link}
//   GenesisSound.site.on = true               // the same as a press of the button
//
// The first half (up to "the page") is sums without a browser, tests/sound.py checks it.
(function(){
'use strict';
const T=(typeof window!=='undefined'&&window.T)||Object.assign((t,v)=>t.replace(/\{(\w+)\}/g,(m,k)=>v&&k in v?v[k]:m),{num:(x,d=0)=>String(+x.toFixed(d))});
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),TAU=Math.PI*2,dB=x=>Math.pow(10,x/20);

// ---- the air -------------------------------------------------------------------------------------------------------
// Molar mass in g/mol and the ratio of heat capacities. Below THIN the air carries no sound a person could hear.
const GAS={'H₂':[2.016,1.41],'He':[4.003,1.66],'N₂':[28.01,1.4],'O₂':[32,1.4],'Ar':[39.95,1.67],'CO₂':[44.01,1.29],'CH₄':[16.04,1.31],'H₂O':[18.02,1.33],'SO₂':[64.07,1.27]};
const THIN=100,EARTH={gravity:1,pressurePa:101325,meanC:15,gases:[['N₂',.78],['O₂',.21],['Ar',.01]]};
// Mean wind near the ground, m/s. Venus: at most 1 (Venera 9, 10), Titan: under 1 (Huygens). Nobody measured the rest.
const WIND={venus:.7,titan:.4,mars:7},USUAL=5,FALL=50;            // FALL: mass over drag area of a probe under a small parachute, kg/m2
function air(w,dive){
  const mix=(w.gases||[]).filter(g=>GAS[g[0]]&&g[1]>0),sum=mix.reduce((s,g)=>s+g[1],0)||1,M=(mix.length?mix.reduce((s,g)=>s+g[1]*GAS[g[0]][0],0)/sum:28.97)/1000,gamma=mix.length?mix.reduce((s,g)=>s+g[1]*GAS[g[0]][1],0)/sum:1.4;
  const K=273.15+(dive&&dive.temperatureC!=null?dive.temperatureC:w.meanC??15),P=dive&&dive.pressurePa||w.pressurePa||0,g=9.80665*(w.gravity||1);
  const mu=(M<.005?6.5e-6:1.75e-5)*Math.pow(K/273,.7),rho=P*M/(8.314*K);
  return {P,K,M,rho,speed:Math.sqrt(gamma*8.314*K/M),scale:8.314*K/(M*g),nu:rho?mu/rho:Infinity};
}
// Wind sings on edges: vortices leave an edge of size d at 0.2 u/d (Strouhal), if d u/nu is over 50. The finest edge that
// still sings gives the upper end of the sound: grains of .4 mm in thick air, only pebbles in the air of Mars.
// The sound pressure of such vortices grows as rho u^3/c (dipoles); it is told against 5 m/s on the Earth.
function wind(a,u){const d=Math.max(4e-4,50*a.nu/u),p=x=>x.rho*Math.pow(x.u,3)/x.speed;return {u,cut:.2*u/d,db:20*Math.log10(p({...a,u})/p({...air(EARTH),u:USUAL}))};}
// Waves on a beach: they come as often as the surf in the picture does (kPeriod in examples/world/Surf.h); bubbles of the foam ring higher under pressure (Minnaert).
const waves=(w,a)=>({period:8.98246,foam:900*Math.sqrt(a.P/101325)});

// ---- the stars -----------------------------------------------------------------------------------------------------
// The Sun's own tones, microhertz: l=0..3 for n=14..26, 23 years of BiSON (Broomhall et al. 2009, table 1).
const SUN=[[2093.535,2228.774,2362.823,2496.226,2629.724,2764.211,2899.101,3033.845,3168.726,3303.652,3439.152,3575.083,3710.938],
  [2156.812,2292.032,2425.65,2559.235,2693.437,2828.258,2963.447,3098.287,3233.321,3368.689,3504.397,3640.791,3777.436],
  [2217.698,2352.28,2485.948,2619.761,2754.551,2889.708,3024.839,3159.997,3295.275,3431.006,3567.248,3703.388,3840.118],
  [2273.563,2407.707,2541.754,2676.252,2811.44,2947.075,3082.439,3217.881,3353.58,3489.699,3626.408,3762.917,3900.029]];
const FASTER=1e5,SEEN=[1,1.24,.73,.26],PEAK=3090,GAP=135.1;      // how much the stars are speeded up (giants more, star()); how well each l is seen on a whole disc
// Another star: the scaling relations nu_max ~ M/(R^2 sqrt(T)), gap ~ sqrt(M/R^3) (Kjeldsen & Bedding 1995, solar values of Huber et al. 2011).
function star(w){
  if(w.set!=='far')return {peak:PEAK,gap:GAP,faster:FASTER,tones:SUN.flatMap((r,l)=>r.map(f=>[f,l]))};
  const k=w.starK||5772,R=Math.sqrt(w.starL||1)*Math.pow(5772/k,2),M=w.starM||1,peak=PEAK*M/(R*R)/Math.sqrt(k/5777),gap=GAP*Math.sqrt(M/(R*R*R)),tones=[];
  for(let l=0;l<4;l++)for(let n=Math.round(peak/gap)-8;n<peak/gap+6;n++)if(n>0)tones.push([gap*(n+l/2+1.45-l*(l+1)*.0111),l]);
  return {peak,gap,tones,R,faster:FASTER*Math.pow(10,Math.max(0,Math.ceil(Math.log10(800/peak))))};                    // a giant trembles so slowly that the usual speeding up leaves it below hearing
}

// ---- neutron stars -------------------------------------------------------------------------------------------------
// One knock a turn, in true time, as the beam sweeps by. The cap at the magnetic pole (its half-width, degrees, stands in world/neutrons.json) opens the beam
// half as wide again; the slope of the axis makes the share of the turn it is seen. Heat without a beam swells and fades instead: a quarter of the turn.
function pulsar(q){const cap=(q.spots&&q.spots[0]||[])[2]||3,lean=Math.abs(Math.sin((q.lean||45)*Math.PI/180))||1;return {turn:q.ms/1e3,wide:q.dim?.25:+clamp(3*cap/360/Math.max(lean,.2),.012,.2).toPrecision(3)};}

// ---- black holes ---------------------------------------------------------------------------------------------------
// A struck hole rings with gravitational waves. A hole that does not turn, l=2 and l=3, the slowest to die (Leaver 1985; Berti et al. 2009):
// M w = .37367-.08896i and .59944-.09270i, so 12074 Hz over the mass in suns, gone in two thirds of a period: a knock more than a note.
const RING=[[12074.27,55.366e-6,1],[19369.51,53.132e-6,.35]];
// Holes of stars ring where people hear. The great ones are speeded up a million times, the heaviest ten million or a billion times: one step cannot hold them all.
const hole=w=>{const m=w.massSun,faster=m<1e4?1:m<2e8?1e6:m<1e9?1e7:1e9;return {faster,seconds:m/RING[0][0],hz:RING[0][0]/m*faster,with:{m:m/faster,busy:!!w.gas&&w.gas!=='none'}};};
// How a traveller hears waves that come in from outside, as the light of the sky: r in GM/c2, v against free fall from far away (examples/world/Fall.h).
const caught=f=>Math.sqrt((1+f.v)/(1-f.v))/(1+Math.sqrt(2/f.r));

// ---- sounds, sample by sample --------------------------------------------------------------------------------------
const RATE=22050;
function dice(seed){let s=seed>>>0||1;return ()=>{s^=s<<13;s>>>=0;s^=s>>>17;s^=s<<5;s>>>=0;return s/4294967296;};}
// The end flows into the beginning, so a piece can go round without a click. Unlike sounds: their powers add.
function loop(x,fade){const n=x.length-fade,out=x.slice(0,n);for(let i=0;i<fade;i++){const t=i/fade*Math.PI/2;out[i]=x[i]*Math.sin(t)+x[n+i]*Math.cos(t);}return out;}
function level(x,rms=.1){let s=0;for(const v of x)s+=v*v;const k=rms/Math.sqrt(s/x.length||1);for(let i=0;i<x.length;i++)x[i]=clamp(x[i]*k,-.95,.95);return x;}
// A slow random curve between -1 and 1, a new aim every `step` seconds.
function sway(rnd,step){const n=step*RATE;let a=0,b=rnd()*2-1,t=0;return ()=>{if(++t>=n){t=0;a=b;b=rnd()*2-1;}const k=t/n;return a+(b-a)*k*k*(3-2*k);};}
// Pink noise (Kellet's filter): turbulence has less strength in its small eddies.
function pink(rnd){let a=0,b=0,c=0;return ()=>{const w=rnd()*2-1;a=.99765*a+w*.099046;b=.963*b+w*.2965164;c=.57*c+w*1.0526913;return .28*(a+b+c+w*.1848);};}
const pole=f=>1-Math.exp(-TAU*Math.min(f,RATE*.45)/RATE);
function makeWind({cut,u},sec=26){
  const rnd=dice(7),hiss=pink(rnd),n=(sec+3)*RATE,x=new Float32Array(n),slow=sway(rnd,clamp(12/u,1.6,7)),quick=sway(rnd,clamp(3/u,.4,2.5)),bend=sway(rnd,1.7);const deep=pole(35);let p=0,q=0,h=0,b=0,c=0,k=0,f=0,r=0,g=1;
  for(let i=0;i<n;i++){
    if(!(i&31)){g=Math.exp(.4*slow()+.2*quick());k=pole(cut*g);f=2*Math.sin(Math.PI*Math.min(.45*cut*g*(1+.12*bend()),RATE*.15)/RATE);r=g*g;}else{slow();quick();bend();}
    const w=hiss();p+=k*(w-p);q+=k*(p-q);h+=deep*(q-h);               // the roar: noise under the cut
    c+=f*b;b+=f*(w-c-.06*b);                                                // the whistle of the edges, sharper in a gust
    x[i]=r*((q-h)+.09*b*Math.sqrt(f)*g);
  }
  return level(loop(x,3*RATE));
}
function makeWaves({period,foam},sec=27){
  const rnd=dice(11),hiss=pink(rnd),n=(sec+3)*RATE,x=new Float32Array(n),k=pole(foam*2.2),m=pole(foam*.3),deep=pole(70);
  for(let at=-period*.7;at<sec+3;at+=period*(.75+.5*rnd())){                // each wave: a swell, the break, the long hiss of the foam
    const big=.5+.5*rnd(),rise=.16*period,fall=.3*period;let p=0,q=0,h=0;
    for(let i=Math.max(0,Math.floor(at*RATE)),e=Math.min(n,Math.floor((at+period*1.6)*RATE));i<e;i++){
      const t=i/RATE-at,e1=t<rise?Math.pow(t/rise,2):Math.exp((rise-t)/fall),w=hiss();p+=k*(w-p);q+=m*(p-q);h+=deep*(q-h);x[i]+=big*e1*(1.5*(q-h)+(p-q)*(t<rise?.35:.8));}
  }
  return level(loop(x,3*RATE));
}
// Rain: thousands of drops far off are a hiss, those near by are ticks. `heavy` is mm an hour, `low` tells how much lower the drops sound than water on the Earth.
function makeRain({heavy,low},sec=17){
  const rnd=dice(29),n=(sec+3)*RATE,x=new Float32Array(n),top=pole(7500/low),floor=pole(900/low),slow=sway(rnd,2.6),rich=clamp(.35+.3*Math.log10(heavy+1),.35,1);let p=0,q=0,h=0;
  for(let i=0;i<n;i++){const w=rnd()*2-1;p+=top*(w-p);q+=top*(p-q);h+=floor*(q-h);x[i]=rich*(q-.75*h)*(1+.18*slow());}
  for(let at=0;at<sec+3;at-=Math.log(1-rnd()*.999)/clamp(9*Math.sqrt(heavy),6,90)){          // a drop on a leaf or in a puddle: a short ring, higher for a small one
    const size=rnd(),hz=(1300+3800*(1-size)*rnd())/low,keep=Math.exp(-1/(RATE*(.0012+.004*size)*low)),a=.9*size*size*size+.08,from=Math.floor(at*RATE);let e=a;
    for(let i=0;i<900&&from+i<n&&e>1e-3;i++){x[from+i]+=e*Math.sin(TAU*hz*i/RATE);e*=keep;}
  }
  return level(loop(x,3*RATE));
}
// A bog: gas of the peat comes up in bubbles that burst, one by one and in strings. A bubble of 3 to 12 mm rings at 3.26/r Hz under one bar (Minnaert), higher under more, and rises a little as it opens.
function makeBog({bar},sec=23){
  const rnd=dice(37),n=(sec+3)*RATE,x=new Float32Array(n),up=Math.sqrt(bar);
  for(let at=.2;at<sec+3;at-=Math.log(1-rnd()*.999)*.95){
    const many=rnd()<.35?2+Math.floor(rnd()*7):1,size=.003+.009*Math.pow(rnd(),1.6),far=.12+.88*rnd()*rnd();let t=at;
    for(let k=0;k<many;k++,t+=.05+.13*rnd()){const hz=3.26/(size*(.8+.4*rnd()))*up,long=.010+3.2*size,from=Math.floor(t*RATE);let turn=0;
      for(let i=0;i<long*7*RATE&&from+i<n;i++){const s=i/RATE;turn+=TAU*hz*(1+.55*s/long)/RATE;x[from+i]+=far*Math.sin(turn)*Math.min(1,s/.0015)*Math.exp(-s/long);}}
  }
  return level(loop(x,3*RATE));
}
// Thunder: every piece of a crooked channel cracks at once and is heard when its own sound arrives; the air eats the high tones on the way. Heard once, from the first arrival.
function makeThunder({km,speed}){
  const rnd=dice(31+Math.round(km*10)),pieces=170,at=[];let u=0,v=0;
  for(let i=0;i<pieces;i++){u+=(rnd()*2-1)*.16;v+=(rnd()*2-1)*.16;const z=i<110?i*.05:5.5,far=i<110?0:(i-110)*.09;at.push([Math.hypot(km+u+far*.6,v+far,z),.4+.6*rnd()]);}
  const first=Math.min(...at.map(a=>a[0])),last=Math.max(...at.map(a=>a[0])),tail=2.5,n=Math.ceil(((last-first)*1000/speed+tail)*RATE),x=new Float32Array(n);
  for(const [d,size] of at){const from=Math.floor((d-first)*1000/speed*RATE),long=(.012+.006*d)*RATE,a=size*first/d;for(let i=0;i<long*6&&from+i<n;i++)x[from+i]+=a*(rnd()*2-1)*Math.exp(-i/long);}
  const k=pole(clamp(1300/Math.max(first,.2),90,2600)),deep=pole(22);let p=0,q=0,h=0,top=0;
  for(let i=0;i<n;i++){p+=k*(x[i]-p);q+=k*(p-q);h+=deep*(q-h);x[i]=(q-h)*Math.min(1,(n-i)/(RATE*tail));top=Math.max(top,Math.abs(x[i]));}
  for(let i=0;i<n;i++)x[i]=.85*Math.tanh(4*x[i]/(top||1));return x;
}
// A steady tone with its overtones: a cord in the wind, or iron that runs past one coil after another. It swells and sinks slowly.
function makeHum({hz,rough=.2},sec=24){
  const rnd=dice(37),n=(sec+3)*RATE,x=new Float32Array(n),s=sway(rnd,2.4),k=pole(hz*3);let p=0;const tones=[[1,1],[1.004,.6],[2,.42],[3,.24],[4.01,.12]].map(([m,a])=>[TAU*hz*m/RATE,a,TAU*rnd()]);
  for(let i=0;i<n;i++){p+=k*(rnd()*2-1-p);let y=rough*p*4;for(const [w,a,f] of tones)y+=a*Math.sin(w*i+f);x[i]=y*(1+.3*s());}
  return level(loop(x,3*RATE));
}
function makeDeep(_,sec=24){                                                // under water: the surface far above, five decibels an octave
  const rnd=dice(13),n=(sec+3)*RATE,x=new Float32Array(n),s=sway(rnd,3.5),k=pole(260);let p=0,q=0;
  for(let i=0;i<n;i++){const w=rnd()*2-1;p+=k*(w-p);q+=k*(p-q);x[i]=(q+.12*p)*(1+.45*s());}
  return level(loop(x,3*RATE));
}
// A giant of the deep of a world of ours (examples/planet/Leviathan.h), heard through a kilometre of water: a tone that bends, made in a body of `long` metres, so the longer the lower;
// the deep throws it back again and again. plan 0: a slow moan in two parts; 1: a rattle that climbs and falls; 2: three bells far away. Invented, no animal was recorded.
function makeGiant({plan,long}){
  const rnd=dice(41+plan*7+Math.round(long)),sec=plan===1?6:9,tail=5,n=(sec+tail)*RATE,dry=new Float32Array(n),low=clamp(6200/long,26,75)*(plan===2?2.4:plan===1?1.25:1),hiss=pink(rnd),bend=sway(rnd,.8);let a=0,b=0,p=0;
  if(plan===2)for(let j=0;j<3;j++){const from=Math.floor(j*2.3*RATE),hz=low*[1,1.335,.89][j];for(const [m,g,t] of [[1,1,2.6],[2.02,.5,1.9],[2.98,.28,1.2],[4.21,.14,.7]])for(let i=0;from+i<n;i++){const s=i/RATE,e=g*(1-Math.exp(-s/.18))*Math.exp(-s/t);if(s>9*t)break;dry[from+i]+=e*Math.sin(TAU*hz*m*s+.6*Math.sin(TAU*.7*s));}}
  else for(let i=0;i<sec*RATE;i++){
    const t=i/RATE,u=t/sec,two=plan===0?(u<.46?u/.46:(u-.5)/.5):u,first=u<.46;if(plan===0&&two<0){continue;}
    const f=low*(plan===0?(first?1+.55*Math.sin(Math.PI*two*.8):1.5-.75*two):1+1.3*Math.sin(Math.PI*u))*(1+.02*bend()),e=Math.pow(Math.sin(Math.PI*clamp(two,0,1)),1.4);a+=TAU*f/RATE;b+=TAU*f*1.503/RATE;
    const rough=plan===1?.35+.65*Math.pow(.5+.5*Math.sin(TAU*(7+9*u)*t),3):.85+.15*Math.sin(TAU*3.1*t);p+=.05*(hiss()-p);
    dry[i]=e*rough*(Math.sin(a)+.55*Math.sin(2*a+.4*Math.sin(b))+.32*Math.sin(3*a)+.20*Math.sin(b*2)+.12*Math.sin(5*a)+1.5*p);
  }
  const x=dry.slice(),k=pole(420);for(const [ms,g] of [[137,.5],[311,.42],[593,.36],[947,.30],[1409,.25],[2027,.19]]){const d=Math.round(ms*RATE/1000);let q=0;for(let i=d;i<n;i++){q+=k*(x[i-d]-q);x[i]+=g*q;}}
  let top=0;for(const v of x)top=Math.max(top,Math.abs(v));for(let i=0;i<n;i++)x[i]*=.85/(top||1)*Math.min(1,(n-i)/(RATE*2));return x;
}
function makeStar({peak,tones,faster=FASTER},sec=24){                                     // every tone is kicked at random and dies away in 3 s (3.7 days on the Sun)
  const rnd=dice(17),n=(sec+3)*RATE,x=new Float32Array(n),wide=.28*peak*Math.pow(peak/PEAK,-.12),step=256,keep=Math.exp(-step/RATE/3.2),kick=Math.sqrt(1-keep*keep),bell=()=>Math.sqrt(-2*Math.log(rnd()+1e-9))*Math.cos(TAU*rnd());
  for(const [f,l] of tones){
    const hz=f*1e-6*faster,amp=SEEN[l]*Math.exp(-.25*Math.pow((f-peak)/(wide*.42),2)*.5);if(hz>RATE*.45||amp<.004)continue;
    const cr=Math.cos(TAU*hz/RATE),ci=Math.sin(TAU*hz/RATE);let r=1,q=0,a=bell(),b=bell(),a1=a,b1=b;
    for(let i=0;i<n;i++){const j=i%step;if(!j){a=a1;b=b1;a1=a*keep+bell()*kick;b1=b*keep+bell()*kick;const m=1/Math.hypot(r,q);r*=m;q*=m;}const t=j/step;x[i]+=amp*(r*(a+(a1-a)*t)+q*(b+(b1-b)*t));const z=r*cr-q*ci;q=r*ci+q*cr;r=z;}
  }
  return level(loop(x,3*RATE),.1*Math.pow(clamp(300/(peak*1e-6*faster),.05,1),.45));
}
// Knocks at random, each a ring that dies: rare for a hole that eats nothing, thick as rain where gas falls in. How often and how hard is made up.
function makeHole({m,busy},sec=busy?16:31){
  const rnd=dice(19),n=(sec+3)*RATE,x=new Float32Array(n);
  for(let at=.4;at<sec+3;at-=Math.log(1-rnd()*.999)/(busy?26:.55)){
    const size=.35+.65*rnd()*rnd(),from=Math.floor(at*RATE);
    for(const [hz,tau,share] of RING){const w=TAU*hz/m/RATE,k=1/(tau*m*RATE),turn=rnd()*TAU,rise=1.5*k;for(let i=0,e=Math.min(n-from,Math.ceil(9/k));i<e;i++)x[from+i]+=size*share*Math.sin(w*i+turn)*Math.exp(-k*i)*(1-Math.exp(-rise*i));}
  }
  const y=loop(x,3*RATE);if(busy)return level(y);let top=0;for(const v of y)top=Math.max(top,Math.abs(v));for(let i=0;i<y.length;i++)y[i]*=.8/top;return y;
}
// A whole number of turns, so it closes by itself. Each knock is the power of a radio pulse: a hump, rough with noise, for the noise is what a pulsar sends.
function makePulsar({turn,wide}){
  const rnd=dice(23),turns=Math.max(3,Math.round(20/turn)),n=Math.round(turns*turn*RATE),x=new Float32Array(n),k=pole(1800),slow=turn>.05,half=wide/2.355,deep=pole(40);let p=0,q=0,h=0,size=1,was=-1;
  for(let i=0;i<n;i++){
    const at=i/n*turns,t=Math.floor(at);if(t!==was){was=t;size=slow?.55+.45*rnd():.85+.15*rnd();}
    const d=(at-t-.5)/half,e=size*Math.exp(-.5*d*d),w=rnd()*2-1;p+=k*(w-p);q+=k*(p-q);const v=e*(slow?2.2*q+.5:.9*q+.8);h+=deep*(v-h);x[i]=v-h;
  }
  if(!slow)return level(x,.1*Math.pow(clamp(200*turn,.05,1),.45));
  let top=0;for(const v of x)top=Math.max(top,Math.abs(v));for(let i=0;i<n;i++)x[i]*=.8/top;return x;
}
// A clock on a planet beside a black hole: one knock a day of the Earth. A knock is a small block of wood struck: two tones that die in hundredths of a second, a click, a dull body; every second one is lower.
function makeTick({period}){
  const rnd=dice(37),knocks=2*Math.max(2,Math.round(11/period)),n=Math.round(knocks*period*RATE),x=new Float32Array(n);
  for(let j=0;j<knocks;j++){const from=Math.round(j*period*RATE),low=j%2?.84:1,size=.92+.08*rnd();
    for(let i=0;i<RATE*.35&&from+i<n;i++){const t=i/RATE,on=Math.min(1,i/9);x[from+i]+=size*on*(.62*Math.sin(TAU*1630*low*t)*Math.exp(-t/.016)+.3*Math.sin(TAU*2740*low*t)*Math.exp(-t/.008)+.42*Math.sin(TAU*212*low*t)*Math.exp(-t/.045)+.3*(rnd()*2-1)*Math.exp(-t/.0022));}}
  let top=0;for(const v of x)top=Math.max(top,Math.abs(v));for(let i=0;i<n;i++)x[i]*=.8/top;return x;
}
// The voice of an animal by its body and its air, as in docs/voice.md: the folds beat at 600 M^-0.4 Hz, a dense gas loads them; the throat rings at (2n-1)c/4L.
// A roar is pressed: every second beat is weaker, the pitch rises and falls, breath roars along. Without a mouth it is a hum of the whole body.
function voice({mass,length,force},a){
  const M=Math.max(.02,mass),f0=600*Math.pow(M,-.4)*Math.pow(Math.max(a.rho,1e-3)/1.225,-1/8),tract=Math.max(.02,length*.17);
  return {hz:clamp(f0*(force>.6?1.25:.8),22,2600),rings:[1,3,5,7].map(n=>n*a.speed/4/tract),db:clamp(6*Math.log10(M/100),-18,12)+10*Math.log10(a.rho*a.speed/416.5)-(1-force)*14};
}
function makeCry({hz,rings,seconds,rough,mouth}){
  const n=Math.ceil((seconds+.35)*RATE),x=new Float32Array(n),rnd=dice(97+Math.round(hz*7+seconds*100)),slow=sway(rnd,.11),fast=sway(rnd,.013),breath=pink(rnd);let phase=0,beat=0,weak=1,air=0,was=0;
  const wide=mouth?Math.exp(-TAU*400/RATE):0;let out=0;      // a mouth is small beside a long wave and lets out high tones better, 6 dB an octave: without it the roar of a giant is only a rumble no small speaker plays
  const tones=[...rings];while(mouth&&tones.length<14&&tones[tones.length-1]<2400)tones.push(tones[tones.length-1]+2*rings[0]);      // a long throat rings many times below the reach of the ear
  const bank=(mouth?tones:[hz*2]).filter(f=>f<RATE*.42).map((f,i)=>{const w=TAU*f/RATE,r=Math.exp(-Math.PI*(f*(mouth?.16:.5)+45)/RATE);return {a:2*r*Math.cos(w),b:-r*r,g:(1-r)*Math.sqrt(1-2*r*Math.cos(2*w)+r*r),p:0,q:0};});
  for(let i=0;i<n;i++){
    const t=i/RATE,u=t/seconds,open=u<1?Math.min(1,u*7,(1-u)*3.5):0,f=hz*(.82+.5*Math.sin(Math.PI*Math.min(1,u*1.15)))*(1+.05*slow()+.05*rough*fast());
    phase+=f/RATE;if(phase>=1){phase-=1;beat++;weak=1-rough*(beat%2?.45:0)*(.6+.4*rnd());}
    const s=mouth?(Math.exp(-phase*7)-.14)*weak:Math.sin(TAU*phase)+.3*Math.sin(2*TAU*phase);air+=.8*(breath()-air);let v=(s+rough*1.1*air*(phase<.5?1:.3))*open*open*(3-2*open),y=v*(mouth?.12:.3);
    for(const k of bank){const z=v*k.g+k.a*k.p+k.b*k.q;k.q=k.p;k.p=z;y+=z*2.2;}out=mouth?wide*(out+y-was):y;was=y;x[i]=out;}
  let top=0;for(const v of x)top=Math.max(top,Math.abs(v));for(let i=0;i<n;i++)x[i]=.8*Math.tanh(2.2*x[i]/(top||1))/Math.tanh(2.2)*Math.min(1,(n-i)/(RATE*.05));return x;
}
// How it comes over to somebody so far off: weaker with the way, duller as the air eats the high tones (thin air eats more), later by the speed of sound.
const carried=(c,a)=>({gain:dB(voice(c,a).db-3)/(1+c.distance/(3+1.5*c.length)),low:clamp(1000*Math.pow(6/(.005*Math.max(c.distance,1)*101325/Math.max(a.P,1)),1/1.6),150,20000),late:c.distance/a.speed});
// ---- a settlement (world/Settlers.h) -------------------------------------------------------------------------------
// One blow of work or one word. A body so tall has a throat a seventh of its height, open at one end: its rings go by the speed of sound of this air, the voice itself by the size of the one who speaks.
function makeBlow({sort,hz,rings=[]}){
  const len={hammer:.32,tool:.16,spade:.42,word:.36,knock:.5,hum:1.9}[sort],n=Math.ceil(len*RATE),x=new Float32Array(n),rnd=dice(53+Math.round(hz)),rust=pink(rnd);
  if(sort==='word'||sort==='hum'){
    const w=rings.map(f=>{const a=TAU*Math.min(f,RATE*.42)/RATE,q=Math.exp(-Math.PI*(f*.09+50)/RATE);return {a:2*q*Math.cos(a),b:-q*q,g:1-q,p:0,q:0};});let ph=0;const bend=rnd()*.5-.25;
    for(let i=0;i<n;i++){const t=i/n,env=sort==='hum'?Math.pow(Math.sin(Math.PI*t),.7):Math.min(1,t/.09)*Math.pow(1-t,.8)*(.75+.25*Math.sin(TAU*t*2.2+hz));ph+=hz*(1+bend*(t-.4)*(sort==='hum'?.15:1))/RATE;ph-=Math.floor(ph);
      const src=(ph<.35?Math.sin(Math.PI*ph/.35):0)-.22+rust()*(sort==='hum'?.05:.35)*(t<.12?2.5:.6);let y=src*.08;for(const k of w){const v=k.a*k.p+k.b*k.q+src*k.g;k.q=k.p;k.p=v;y+=v;}x[i]=y*env;}
  }else{
    // Wood, stone and earth: a click that dies at once, a few tones of the thing that was struck, the dull push of the ground.
    const set={hammer:[[1,.055,.8],[2.71,.028,.45],[5.1,.012,.25]],tool:[[1,.022,.7],[2.32,.014,.5],[4.2,.007,.35]],knock:[[1,.11,1],[1.62,.06,.45]],spade:[[1,.05,.5]]}[sort];
    for(let i=0;i<n;i++){const t=i/RATE,on=Math.min(1,i/6);let y=0;for(const [k,d,g] of set)y+=g*Math.sin(TAU*hz*k*t)*Math.exp(-t/d);y+=.5*(rnd()*2-1)*Math.exp(-t/.003);if(sort==='spade')y+=2.2*rust()*Math.min(1,t/.03)*Math.exp(-Math.max(0,t-.04)/.09);x[i]=y*on;}
  }
  let top=1e-6;for(const v of x)top=Math.max(top,Math.abs(v));const fade=Math.min(n,Math.round(.02*RATE));for(let i=0;i<n;i++)x[i]*=.8/top*(i>n-fade?(n-i)/fade:1);return x;
}
// What goes on beside the ear: a fire that crackles, wheels and feet on earth, the even hum of what a force drives.
function makeHearth(_,sec=14){const n=(sec+1)*RATE,x=new Float32Array(n),rnd=dice(61),air_=pink(rnd),slow=sway(rnd,.5),low=pole(500);let q=0;for(let i=0;i<n;i++){q+=low*(air_()-q);x[i]=q*(.7+.3*slow());}
  for(let k=0;k<sec*9;k++){const from=Math.floor(rnd()*(n-900)),a=.25+1.6*Math.pow(rnd(),6),f=900+3800*rnd(),d=.0012+.005*rnd();for(let i=0;i<900;i++){const t=i/RATE;x[from+i]+=a*(rnd()*2-1)*Math.exp(-t/d)*(.5+.5*Math.sin(TAU*f*t));}}return level(loop(x,RATE),.07);}
function makeRoll(_,sec=12){const n=(sec+1)*RATE,x=new Float32Array(n),rnd=dice(67),dust=pink(rnd),slow=sway(rnd,.22),low=pole(260),high=pole(1500);let a=0,b=0;for(let i=0;i<n;i++){const v=dust(),turn=.6+.4*Math.pow(.5+.5*Math.sin(TAU*i/RATE*1.25),3);a+=low*(v-a);b+=high*(v-b);x[i]=(a*1.7+.25*(b-a))*turn*(.8+.2*slow());}
  for(let k=0;k<sec*3;k++){const from=Math.floor(rnd()*(n-4000)),f=300+260*rnd();for(let i=0;i<4000;i++){const t=i/RATE;x[from+i]+=.09*Math.sin(TAU*(f+90*Math.sin(TAU*7*t))*t)*Math.sin(Math.PI*i/4000);}}return level(loop(x,RATE),.08);}
// A car: its tyres hiss on the road, most round 900 Hz, a heavy one round 500, and an engine hums under it.
function makeTyres({heavy=false}={},sec=9){const n=(sec+1)*RATE,x=new Float32Array(n),rnd=dice(heavy?83:79),dust=pink(rnd),slow=sway(rnd,.5),low=pole(heavy?260:480),high=pole(heavy?900:1600);let a=0,b=0,p=0;for(let i=0;i<n;i++){const v=dust(),s=slow();a+=low*(v-a);b+=high*(v-b);p+=((heavy?48:74)+1.2*s)/RATE;x[i]=(b-a)*(1+.15*s)+.35*a+.05*Math.sin(TAU*p)+.03*Math.sin(TAU*2*p+1);}return level(loop(x,RATE),.08);}
function makeDrive(_,sec=8){const n=(sec+1)*RATE,x=new Float32Array(n),rnd=dice(71),dust=pink(rnd),slow=sway(rnd,.8);let p=0;for(let i=0;i<n;i++){p+=(62+1.5*slow())/RATE;x[i]=.5*Math.sin(TAU*p)+.3*Math.sin(TAU*2*p+.6)+.14*Math.sin(TAU*5*p)+.25*dust();}return level(loop(x,RATE),.08);}
// How a blow comes to the ear: {hz, rings, gain, low, late}. A thicker air rings lower throats no lower, but carries more.
const HZ={hammer:420,tool:1150,spade:150,knock:92,word:210,hum:96};
function heard(b,a){const tall=clamp(b.tall||1.7,.3,4),throat=.1*tall,talks=b.sort==='word'||b.sort==='hum',hz=HZ[b.sort]*Math.pow(1.7/tall,talks?1:.4)*(.8+.45*b.pitch);
  return {hz,rings:talks?[1,2.6,4.6].map((k,i)=>k*(1+(i?1:-1)*.22*(b.pitch-.5))*a.speed/4/throat):[],gain:b.force*{hammer:1.1,tool:.6,spade:.45,knock:.9,word:.4,hum:.5}[b.sort]*dB(10*Math.log10(Math.max(a.rho*a.speed,1e-6)/416.5))/(1+b.distance/3),low:clamp(1000*Math.pow(6/(.005*Math.max(b.distance,1)*101325/Math.max(a.P,1)),1/1.6),150,20000),late:b.distance/a.speed};}
// Loops of what goes on, for play(): n is noises() of the scene.
const homely=n=>[['hearth',n.fire,.9],['roll',n.wheels,.8],['drive',n.engines,.6]].map(([make,k,g],i)=>({make,with:{},gain:g*(1-Math.exp(-Math.max(k||0,0)*1.4)),...(n.where?{at:n.where[i],given:true,hz:300}:{})})).filter(l=>l.gain>.012);
const MAKE={blow:makeBlow,hearth:makeHearth,roll:makeRoll,drive:makeDrive,tyres:makeTyres,cry:makeCry,tick:makeTick,wind:makeWind,waves:makeWaves,deep:makeDeep,star:makeStar,pulsar:makePulsar,hole:makeHole,rain:makeRain,bog:makeBog,thunder:makeThunder,giant:makeGiant,hum:makeHum};

// ---- the files: sound/*.mp3, cut by tools/site/sounds.py ------------------------------------------------------------
const NASA='NASA/JPL-Caltech/LANL/CNES/CNRS/ISAE-Supaéro',IOWA='NASA, The University of Iowa, CC BY 4.0';
const FILES={
  'mars-wind':{cut:true,credit:NASA,link:'https://science.nasa.gov/resource/perseverance-rovers-supercam-records-wind-on-mars'},
  'mars-helicopter':{credit:NASA,link:'https://science.nasa.gov/resource/listen-to-nasas-ingenuity-mars-helicopter-in-flight-2/'},
  'mars-rover':{cut:true,credit:'NASA/JPL-Caltech',link:'https://science.nasa.gov/resource/sounds-of-perseverance-mars-rover-driving-sol-16-90-second-highlights/'},
  earth:{credit:IOWA,link:'https://space-audio.org/sounds/EarthChorus/'},
  jupiter:{credit:IOWA,link:'https://space.physics.uiowa.edu/plasma-wave/juno/audio/201608/jno-bKOM-16-240.html'},
  saturn:{credit:IOWA,link:'https://space.physics.uiowa.edu/space-audio/cassini/SKR1/'},
  perseus:{credit:'NASA/CXC/SAO/K. Arcand, SYSTEM Sounds (M. Russo, A. Santaguida)',link:'https://chandra.si.edu/sound/perseus.html'},
  gw150914:{credit:'LIGO, GWOSC, CC BY 4.0',link:'https://gwosc.org/audio/'}};
const KINDS={record:'Запись',data:'Данные, переведённые в звук',model:'Расчёт',none:'Тишина'};
const MARS=[['mars-wind','Ветер','Ветер на Марсе','Микрофон марсохода Perseverance, 22 февраля 2021 года. Шум самого марсохода убран, громкость поднята.'],
  ['mars-helicopter','Вертолёт','Вертолёт Ingenuity','Четвёртый полёт, 30 апреля 2021 года, микрофон марсохода в 80 метрах. Гул винтов, 84 колебания в секунду, выделен из шума ветра.'],
  ['mars-rover','Марсоход','Марсоход едет','Колёса Perseverance на камнях, 7 марта 2021 года. Часть помех убрана.']];
const RADIO={
  earth:['Хор Земли','Радиоволны из магнитного поля Земли. Их частота и так лежит в пределах слуха, спутнику осталось превратить их в звук. Ухом в космосе этого не услышать.'],
  jupiter:['Радиоголос Юпитера','Радиоволны полярных сияний, аппарат Juno, 27 августа 2016 года. Частота понижена до слышимой, 13 часов сжаты в 25 секунд.'],
  saturn:['Радиоголос Сатурна','Радиоволны полярных сияний, аппарат Cassini, 2003 год. Частота понижена в 44 раза, 27 минут сжаты в 73 секунды.']};

// Two holes of the list have been heard: hole -> the file, the name of the choice, the title, the words.
const HEARD={
  'perseus-a':['perseus','Волны в газе','Волны вокруг дыры в Персее','Здесь звук настоящий: скопление Персея полно горячего газа, и дыра гонит по нему волны давления. Обсерватория Chandra сняла их в рентгене, а NASA подняла их тон на 57 и 58 октав, в 144 и 288 квадриллионов раз.'],
  gw150914:['gw150914','Слияние','Первое пойманное слияние дыр','Гравитационные волны от слияния двух дыр, из которых родилась эта. Детектор LIGO в Хэнфорде поймал их 14 сентября 2015 года. Скорость настоящая, тон поднят на 400 Гц, чтобы его было слышно. Короткий взлёт тона повторяется, шум вокруг него принадлежит детектору.']};

// The Earth's radio is heard where something receives it: beside a satellite, whole up to HEAR metres, gone at LOST.
const HEAR=1e3,LOST=1e5,AFAR=dB(-8),beside=m=>{const k=clamp(Math.log(LOST/Math.max(m,1))/Math.log(LOST/HEAR),0,1);return k*k*(3-2*k);};
// Seconds far away in one on the last steady orbit of a hole that turns so fast (Bardeen, Press, Teukolsky 1972): the same sum as for the clocks on the page, orbit() in world/fall.js.
function slowed(a){const z=1+Math.cbrt((1-a)*(1+a))*(Math.cbrt(1+a)+Math.cbrt(1-a)),w=Math.sqrt(3*a*a+z*z),r=3+w-Math.sqrt((3-z)*(3+z+2*w)),q=Math.pow(r,-1.5);return (1+a*q)/Math.sqrt(1-3/r+2*a*q);}
// ---- what sounds here ----------------------------------------------------------------------------------------------
const times=x=>T.num(x,x<10?1:0),few=x=>{const n=Math.round(x);return x<10||n%10>1&&n%10<5&&(n%100<11||n%100>14);};      // «в 2,4 раза», «в 88 раз»
// A star of world/neutrons.json: its turn is measured, the knock is worked out. `slower`: how many times slower the picture turns than the star.
function spin(id,q,whose,slower){
  if(!q.ms)return {key:'none',kind:'none',title:T('Здесь тихо'),text:T('Как вращается эта звезда, никто пока не увидел, поэтому переводить в звук нечего.'),layers:[]};
  const t=q.ms/1e3,v=pulsar(q),hz=1/t,pace=t>.5?T('Темп настоящий: один оборот за {t} с.',{t:T.num(t,t<2?2:1)}):T(t>.05?'Темп настоящий, оборотов в секунду: {n}. Каждый удар слышен отдельно.':'Темп настоящий, оборотов в секунду: {n}. Удары сливаются в сплошной звук.',{n:T.num(hz,hz<20?1:0)});
  return {key:'pulsar:'+id,kind:'model',title:T(q.dim?'Вращение нейтронной звезды':'Удары пульсара'),text:[T('В пустоте звука нет. Это вращение звезды, переведённое в звук:')+' '+T(q.dim?'он нарастает, когда к нам поворачивается её горячая сторона.':'удар на каждом обороте, когда её луч проходит мимо нас.'),whose,pace,(slower||7/t)>1.05?T('На экране вращение замедлено, звук не замедлен.'):'',T('Период измерен, сила и форма ударов рассчитаны примерно.')].filter(Boolean).join(' '),
    layers:[{make:'pulsar',with:v,gain:AFAR}]};
}
const START={wings:['Слышна крылатая машина','Шумят её вентиляторы, а после пуска двигатель ракеты. Громкость падает с расстоянием и с высотой, где воздух реже.'],tube:['Пар гонит сани','Шипит пар, который поршни выталкивают из труб, потом включается двигатель ракеты. Звук приходит с опозданием на расстояние.'],thread:['Нить поёт на ветру','Ветер срывается с нити то с одной, то с другой стороны, и она гудит. Высота рассчитана по её толщине и ветру. Кабина поднимается почти бесшумно.'],river:['Гудит железная река','Железо пробегает мимо катушек около 125 раз в секунду, это и слышно. Когда корабль уходит, шумит воздух, который он раздвигает.'],
  beam:['Пузырь уходит вверх','Слышен только воздух вокруг пузыря. Пар вырывается на высоте в десятки километров, и до земли его звук не доходит.'],rocket:['Старт ракеты','Рёв струи приходит позже огня: звуку нужно время. С высотой он слабеет вместе с воздухом.']};
function pick(w,s,choice){
  if(!w||!s)return null;const none=(title,text)=>({key:'none',kind:'none',title,text,layers:[]}),file=(id,o)=>({key:id,kind:'data',...o,layers:[{file:id,gain:1}],...FILES[id]});
  if(w.kind==='hole'){
    const q=hole(w),f=s.fall,k=f?caught(f):1,t=q.seconds,span=t<5400?T('{x} мин',{x:T.num(t/60,t<600?1:0)}):t<172800?T('{x} ч',{x:T.num(t/3600,t<36e3?1:0)}):T('{x} сут',{x:T.num(t/86400,t<864e3?1:0)});
    const pitch=f?T(f.inside?'Горизонт позади. Волны снаружи ещё догоняют вас, обратно не выйдет ни одна. В центре расчёт кончается, и наступает тишина.':f.mode==='hang'?'Вы висите над дырой: время снаружи идёт быстрее, и тон выше. У самого горизонта он уходит за предел слуха.':'Вы падаете вместе с волнами, поэтому тон ниже: у горизонта вдвое.')
      :q.faster===1?T('Высота настоящая, {hz} Гц: чем тяжелее дыра, тем ниже.',{hz:T.num(q.hz)}):T(q.faster===1e6?'Одно колебание длится {t}, мы ускорили его в миллион раз. Чем тяжелее дыра, тем оно дольше.':q.faster===1e7?'Одно колебание длится {t}, мы ускорили его в десять миллионов раз. Чем тяжелее дыра, тем оно дольше.':'Одно колебание длится {t}, мы ускорили его в миллиард раз. Чем тяжелее дыра, тем оно дольше.',{t:span});
    const ring='hole:'+w.id,rec=HEARD[w.id],choices=rec&&!f?[[rec[0],T(rec[1])],[ring,T('Звон дыры')]]:[];
    if(choices.length&&choice!==ring)return {...file(rec[0],{title:T(rec[2]),text:T(rec[3])}),layers:[{file:rec[0],gain:AFAR}],choices};
    return {key:ring,choices,kind:'model',title:T('Звон чёрной дыры'),text:T('В пустоте звука нет. Это гравитационные волны, переведённые в звук: так дрожит пространство у дыры, когда в неё что-то падает.')+' '+pitch+' '+T('Как часто и как сильно дыру толкают, взято на глаз. Её вращение не учтено.'),
      layers:[{make:'hole',with:q.with,gain:AFAR*(q.hz*k>9e3?0:1)*(f?1-clamp(f.dark||0,0,1):1),rate:clamp(k,.05,30)}]};}
  if(w.nebula)return none(T('Здесь тихо'),T('Газ здесь реже, чем в лучшем вакууме на Земле. Человек ничего бы не услышал.'));
  if(w.deep)return none(T('Здесь тихо'),T('Между звёздами пустота, звуку не в чем идти.'));
  if(w.kind==='companion')return none(T('Здесь тихо'),T('Звенит сама чёрная дыра рядом: перейдите к ней.'));
  const dead=w.neutron||w.beside||w.pulsar;
  if(w.dead&&!dead)return none(T('Здесь тихо'),T('Как вращается эта звезда, никто пока не увидел, поэтому переводить в звук нечего.'));
  if(dead&&w.kind==='star'){
    if(w.beside&&w.mate.ms)return spin(w.id,w.mate,'');
    return spin(dead.id,dead,w.beside?T('Сама она молчит, это слышна нейтронная звезда рядом с ней.'):'',s.slower);}
  const a=air(w,s.dive&&s.dive.windMs!=null?s.dive:null),h=s.orbit||!isFinite(s.altitude)?Infinity:s.altitude,R=(w.radiusKm||6371)*1000,body=!/^(star|belt|craft)$/.test(w.kind||''),wet=s.dive&&s.dive.depthM!=null,giant=w.radiusKm>20000&&!w.atlas;
  if(body&&wet){const z=s.dive.depthM;return {key:'deep',kind:'model',title:T('Под водой'),text:T('Так слышен издалека шум волн и ветра наверху: чем глубже, тем он тише и глуше. Живых голосов в расчёте нет.'),layers:[{make:'deep',with:{},gain:dB(-3-clamp(z/250,0,14)),low:clamp(4000/(1+z/60),260,4000)}]};}
  if(body&&s.dive&&s.dive.windMs!=null&&a.P>THIN){                          // down in a giant: the wind the descent itself reports
    const u=clamp(Math.sqrt(2*FALL*9.80665*(w.gravity||1)/a.rho),2,150),v=wind(a,u);
    return {key:'dive',kind:'model',title:T('Падение сквозь облака'),text:T('Шум встречного газа вокруг зонда, который падает здесь со скоростью {u} м/с. Скорость звука {c} м/с. Настоящих записей оттуда нет.',{u:T.num(u),c:T.num(a.speed)}),layers:[{make:'wind',with:near(v),gain:dB(clamp(v.db*.3,-14,3))}]};}
  if(body&&!giant&&a.P>THIN&&h<5*a.scale){
    const fall=20*Math.log10(Math.exp(-Math.max(0,h)/a.scale))*.5;
    if(w.id==='mars'){const m=MARS.find(x=>x[0]===choice)||MARS[0];return {...file(m[0],{kind:'record',title:T(m[2]),text:T(m[3])}),layers:[{file:m[0],gain:dB(fall)}],choices:MARS.map(x=>[x[0],T(x[1])])};}
    const sky=s.weather,pours=sky&&sky.kind!=='acid'&&sky.fall>.05&&sky.snow<.7,storm=pours&&sky.storm>.25,methane=!!sky&&sky.kind==='methane';
    const u=Math.max(WIND[w.id]||USUAL,sky?Math.round(sky.wind):0),v=wind(a,u),ocean=w.id==='earth'||w.atlas&&w.atlas.environment&&w.atlas.environment.oceanPermille>0,sea=ocean&&!!s.sea&&h<3000,beach=ocean&&!sea&&s.shore&&h<300?s.shore:null,q=v.db;
    const loud=w.id==='earth'?'':Math.abs(q)<3?T('Громкость такая же, как у ветра на Земле.'):T(q>0?'На самом деле он громче земного ветра на {x} дБ, мы его приглушили.':'На самом деле он тише земного ветра на {x} дБ, мы его усилили.',{x:T.num(Math.abs(q))});
    const known=WIND[w.id]===u?T('Скорость ветра у поверхности измеряли посадочные аппараты.'):w.set==='far'?T('Скорость ветра никто не измерял, взято {u} м/с.',{u:T.num(u)}):T('Взят ветер {u} м/с.',{u:T.num(u)});
    const rain=pours?[{make:'rain',with:{heavy:Math.pow(4,clamp(Math.round(Math.log(Math.max(sky.mmH,.3))/Math.log(4)),0,3)),low:methane?2.2:1},gain:dB(clamp(-13+7*Math.log10(Math.max(sky.mmH,.3)),-16,1)-clamp(h/90,0,22))*(1-sky.snow)}]:[];
    if(sky&&sky.tornado)rain.push({make:'wind',with:{cut:150,u:90},gain:dB(clamp(4-14*Math.log10(1+sky.tornado.km*1.5),-26,4)),from:'tornado',given:true});      // the roar of a tornado: low and everywhere
    const go=s.start,late=go?go.seconds-go.away/a.speed:0;              // a launch place near by (docs/spaceflight.md): what is heard now left it when the sound set out
    if(go&&START[go.way]&&go.away<3e4){
      const off=-clamp(20*Math.log10(Math.max(go.away,150)/150),0,46),up=late>0&&late<900,thin=20*Math.log10(Math.exp(-Math.max(0,go.high||0)/a.scale))*.5,[title,text]=START[go.way];
      const own=go.way==='thread'?[{make:'hum',with:{hz:68,rough:.5},gain:dB(-6+off+fall)}]:go.way==='river'?[{make:'hum',with:{hz:125,rough:.15},gain:dB(-4+off+fall)},...(up&&late<60?[{make:'wind',with:{cut:1400,u:60},gain:dB(off+thin)}]:[])]:go.way==='beam'?(up&&late<240?[{make:'wind',with:{cut:350,u:11},gain:dB(-2+off+thin)}]:[]):up?[{make:'wind',with:{cut:300,u:90},gain:dB(10+off*.7+thin)}]:go.way==='wings'&&late>-go.lead?[{make:'wind',with:{cut:700,u:55},gain:dB(1+off+thin)},{make:'hum',with:{hz:210,rough:.3},gain:dB(-14+off+thin)}]:go.way==='tube'&&late>-go.lead?[{make:'wind',with:{cut:2600,u:60},gain:dB(2+off)}]:[];
      if(own.length)return {key:'start:'+go.way,kind:'model',title:T(title),text:T(text),layers:[{make:'wind',with:near(v),gain:dB(clamp(q*.35,-7,4)+fall-6)},...own.map(l=>({...l,from:'rocket',given:true})),...rain]};}
    if(s.wave&&s.wave.spin!=null){                      // Miller's planet: the clock over the sea, louder as the great wave comes, and the roar of the wave itself
      const m=s.wave.metres,k=clamp(1-Math.log(Math.max(Math.abs(m)*(m<0?2.5:1),1200)/1200)/Math.log(25),0,1),period=86400/slowed(s.wave.spin),up=dB(-clamp(h/400,0,18));
      return {key:'tick',kind:'model',title:T('Часы над водой'),text:T('Каждый удар это сутки на Земле, между ударами {t} с. Счёт тот же, что у часов на странице. Когда подходит волна, тиканье и гул громче. Мысль о таких часах из фильма, звук наш.',{t:T.num(period,1)}),
        layers:[{make:'wind',with:near(v),gain:dB(clamp(q*.35,-7,4)+fall-7)},{make:'waves',with:waves(w,a),gain:dB(-4+fall)*up},{make:'wind',with:{cut:120,u:45},gain:dB(-34+34*k)*up},{make:'tick',with:{period:+period.toFixed(5)},gain:dB(-17+14*k)*up}]};}
    const bog=!sea&&s.mire>.4&&h<120&&s.mire;                // the state of the viewer says how much of a bog the place is
    return {key:(sea?'sea':bog?'bog':'wind')+(sky&&sky.tornado?':tornado':storm?':storm':pours?':rain':''),kind:'model',title:T(sky&&sky.tornado?'Смерч рядом':storm?'Гроза рядом':pours?'Дождь и ветер':sea?'Ветер и волны':bog?'Болото':'Ветер у поверхности'),text:T('Рассчитано по плотности и составу атмосферы, скорость звука здесь {c} м/с.',{c:T.num(a.speed)})+' '+known+(loud&&' '+loud)+(bog?' '+T('Булькает газ, который выходит из торфа и лопается у поверхности. Голосов животных в расчёте нет.'):'')+(storm?' '+T('Гром приходит позже молнии: звук идёт сюда столько секунд, сколько нужно по скорости звука в этой атмосфере.'):''),speed:a.speed,
      layers:[{make:'wind',with:near(v),gain:dB(clamp(q*.35,-7,4)+fall-(sea?5:0))},...(sea?[{make:'waves',with:waves(w,a),gain:dB(-clamp(h/100,0,24)+fall)}]:[]),...(beach?[{make:'waves',with:waves(w,a),gain:dB(-2),at:beach,reach:90,hz:300}]:[]),...(bog?[{make:'bog',with:{bar:+clamp(a.P/101325,.1,20).toPrecision(2)},gain:dB(-9-clamp(h/5,0,24)+fall)*bog}]:[]),...rain]};
  }
  if(body&&!giant&&a.P<=THIN&&h<R*.05)return none(T('Здесь тихо'),T(a.P>.01?'Атмосфера слишком разрежена, звук в ней не слышен.':'Здесь нет атмосферы, поэтому нет и звука.'));
  if(w.pulsar)return spin(w.pulsar.id,w.pulsar,T('Это слышна звезда, вокруг которой ходит планета.'));
  if(w.kind==='star'&&w.set!=='far')return {key:'star',kind:'data',title:T('Колебания Солнца'),text:T('Солнце дрожит с периодом около пяти минут. Это 52 его собственных тона: частоты измерила сеть обсерваторий BiSON, мы ускорили их в 100 000 раз. Сила и затухание тонов рассчитаны.'),layers:[{make:'star',with:star(w),gain:AFAR}],credit:'Broomhall et al. 2009, BiSON',link:'https://arxiv.org/abs/0903.5219'};
  const id=RADIO[w.id]?w.id:RADIO[w.parent]&&w.id!=='moon'?w.parent:null;
  if(id==='earth'){                          // s.craft: metres to the satellite the camera is at
    const k=beside(w.kind==='craft'?s.distance??s.altitude:s.craft??Infinity);
    if(k<.01)return none(T('На орбите тихо'),T('Радиоволны Земли слышны рядом с искусственным спутником: подлетите к любому.'));
    return {...file(id,{title:T(RADIO[id][0]),text:T(RADIO[id][1])}),layers:[{file:id,gain:AFAR*k}]};}
  if(id)return {...file(id,{title:T(RADIO[id][0]),text:T(RADIO[id][1])}),layers:[{file:id,gain:AFAR}]};
  if(w.sun&&w.kind==='star'&&(w.starR<.05||w.starM<.075))return none(T('Здесь тихо'),T('Такие маленькие звёзды дрожат не так, как Солнце. Рассчитать их звук пока не по чему.'));   // white and brown dwarfs: the rule of star() is for boiling stars
  if(w.rogue)return none(T('Здесь тихо'),T('Звезды у этой планеты нет, поэтому звучать нечему.')+(w.rogue.gas?' '+T('Погрузитесь в облака: там звучит рассчитанный шум падения.'):''));
  if(w.set==='far'&&w.starK){const v=star(w),x=v.peak/PEAK;
    return {key:'star:'+w.id,kind:'model',title:T('Колебания звезды'),text:T(w.kind==='star'?'Так дрожала бы эта звезда, если ускорить её в {n} раз. Высота рассчитана по её массе, размеру и температуре.':'Так дрожала бы звезда этой планеты, если ускорить её в {n} раз. Высота рассчитана по массе, размеру и температуре звезды.',{n:T.num(v.faster)})+' '+(x>1.15?T(few(x)?'Она выше солнечной в {x} раза.':'Она выше солнечной в {x} раз.',{x:times(x)}):x<.87?T(few(1/x)?'Она ниже солнечной в {x} раза.':'Она ниже солнечной в {x} раз.',{x:times(1/x)}):T('Она почти как у Солнца.'))+(w.starK<4000&&v.R<3?' '+T('У красных карликов такие колебания пока никто уверенно не наблюдал.'):w.starK>6700?' '+T('Такие горячие звёзды на деле дрожат иначе, это условность.'):''),layers:[{make:'star',with:v,gain:AFAR}]};}
  if(w.id==='mars')return none(T('На орбите тихо'),T('Спуститесь к поверхности: там звучат настоящие записи с Марса.'));
  if(body&&(giant||a.P>THIN))return none(T('На орбите тихо'),T(giant?'Погрузитесь в облака: там звучит рассчитанный шум падения.':'Спуститесь к поверхности: там звучит рассчитанный ветер.'));
  return none(T('Здесь тихо'),T('Здесь нет атмосферы, поэтому нет и звука.'));
}
// The same sound for nearly the same wind: a dive changes the numbers all the time.
const near=v=>{const q=x=>+Math.pow(2,Math.round(Math.log2(x)*2)/2).toPrecision(3);return {cut:clamp(q(v.cut),60,6000),u:q(v.u)};};
// What pick() has to know, from either viewer: the common scene (site/scene.js) or the older one, whose spacecraft are guests of a planet.
// Beside a spacecraft the scene gives the distance to it for the altitude: the height over the ground comes from the viewer under it.
function place(v){
  const s={...v.state()},parts=[v,v.live,v.stage].filter(Boolean),ground=parts.find(x=>x.bedAt!=null),raw=v.engine&&v.view&&v.view.state?v.view.state():null;if(raw){s.fall=v.view.falling||null;s.wave=v.view.wave||null;if(s.wave&&s.wave.under>.3&&!s.dive)s.dive={depthM:s.wave.under};s.slower=v.view.slower||0;const go=v.view.rocket;s.start=go&&go.away!=null&&go.body===raw.body?go:null;}if(s.weather===undefined)s.weather=(raw?v.view.weather:v.weather)||null;
  if(s.sea===undefined)s.sea=!!ground&&ground.bedAt<0;s.shore=shore();
  if(raw){const id=s.craft;s.craft=undefined;if(id){s.altitude=raw.altitude;if(!/^flight-/.test(id))s.craft=raw.distance;}return s;}
  const at=parts.find(x=>x.guest&&x.guest.held),g=at&&at.guest,c=g&&g.held;s.craft=c&&(c.group==='orbit'||c.live)&&at.cam?at.cam.dist*(g.unit||1):undefined;return s;
}
// The sea from the land: which way its water is, by the eight ways of Hearing.h, the nearer the more it counts, and as far down as its face lies; null: none is near.
let shore=()=>null;
function towards(e,compass){let near=1e9;const sum=[0,0,0];(e&&e.ways||[]).forEach((w,k)=>{if(!(w.water>0&&w.water<1500))return;near=Math.min(near,w.water);const c=compass(e,k);for(let i=0;i<3;i++)sum[i]+=c[i]/w.water;});const l=Math.hypot(...sum);if(!(near<1e9&&l>0))return null;const r=Math.hypot(...e.eye)||1,down=e.brink||0;return sum.map((x,i)=>x/l*near-e.eye[i]/r*down);}
const api={towards,heard,homely,voice,carried,pick,place,beside,hole,caught,air,wind,waves,slowed,star,pulsar,make:MAKE,loop,RATE,FILES,KINDS,FASTER};
if(typeof module!=='undefined'){module.exports=api;return;}
window.GenesisSound=api;shore=()=>ear&&window.GenesisSpace?towards(ear,window.GenesisSpace.compass):null;

// ---- the page ------------------------------------------------------------------------------------------------------
const bar=document.querySelector('.explore#top nav.bar');if(!bar)return;
const CSS=`.sound{position:relative;z-index:31;display:flex;align-items:center;gap:6px;pointer-events:auto;font-size:15px;line-height:1.2}.explore .bar:has(.sound-card:not([hidden])){z-index:9}
.sound button{font:inherit;color:inherit;background:none;border:0;cursor:pointer;min-height:44px;padding:0}.sound .turn{width:44px;display:grid;place-items:center}.sound .turn svg{width:22px;height:22px;fill:none;stroke:currentColor;stroke-width:1.6;stroke-linecap:round;stroke-linejoin:round}
.sound .turn[aria-pressed=false] .waves,.sound .turn[aria-pressed=true] .cross{display:none}.sound .tell{display:flex;align-items:center;gap:8px;max-width:min(30vw,380px);white-space:nowrap;color:#c5cfe4}.sound .tell[hidden]{display:none}.sound .tell:hover{color:#fff}
.sound .tell b{flex:none;font-weight:500;color:#fff}.sound .tell span{min-width:0;overflow:hidden;text-overflow:ellipsis}.sound .tell::after{content:"";flex:none;width:7px;height:7px;margin:-4px 4px 0 2px;border:solid currentColor;border-width:0 1.5px 1.5px 0;transform:rotate(45deg)}.sound .tell[aria-expanded=true]::after{transform:rotate(225deg);margin-top:4px}
.sound-card{position:absolute;right:0;top:calc(100% + 6px);width:360px;max-width:calc(100vw - 32px);padding:18px 20px 16px;border-radius:20px;color:#dfe6f4;background:var(--window);box-shadow:var(--rim),0 14px 44px #0006;-webkit-backdrop-filter:blur(22px) saturate(1.6);backdrop-filter:blur(22px) saturate(1.6);text-shadow:none;text-align:left}.sound-card[hidden]{display:none}
.sound-card .kind{margin:0;color:var(--star,#ffd98a);font-size:14px}.sound-card h2{margin:4px 0 8px;font-size:21px;font-weight:500;line-height:1.15;letter-spacing:-.01em;color:#fff}.sound-card p{margin:0;line-height:1.42;text-wrap:pretty}
.sound-card .which{display:flex;flex-wrap:wrap;gap:0 18px;margin-top:6px}.sound-card .which:empty{display:none}.sound-card .which button{border-bottom:1.5px solid #ffffff45;min-height:40px}.sound-card .which button[aria-pressed=true]{color:#fff;border-color:var(--star,#ffd98a)}
.sound-card label{display:flex;align-items:center;gap:14px;margin-top:10px;min-height:44px}.sound-card input{flex:1;min-width:0;accent-color:var(--star,#ffd98a);height:44px;margin:0}.sound-card .credit{font-size:13px;color:#a9b4cf}.sound-card .credit:empty{display:none}.explore .bar .sound-card a{display:inline;min-height:0;color:inherit;text-decoration:underline;text-underline-offset:3px;background:none;font-size:13px}
@media(max-width:1699px){.sound .tell span{display:none}}
@media(max-width:1359px){.sound .tell b{display:none}.sound .tell{min-width:32px;justify-content:center}}
@media(max-width:1000px){.sound .tell{display:none}}
@media(max-width:900px){.explore .bar .code{display:none}}
@media(max-width:820px){.sound{position:static}.sound .tell{display:none}.sound-card{left:16px;right:16px;width:auto;top:auto;margin-top:6px}.sound-card{top:96px}}`;
const css=document.createElement('style');css.textContent=CSS;document.head.append(css);
const box=document.createElement('div');box.className='sound';
box.innerHTML='<button type="button" class="tell" aria-expanded="false" hidden><b></b><span></span></button><button type="button" class="turn" aria-pressed="false"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 9.5v5h3.5L12 18.500V5.500L7.5 9.500z"/><path class="waves" d="M15 9.200a4 4 0 0 1 0 5.600M17.6 6.600a7.6 7.6 0 0 1 0 10.8"/><path class="cross" d="M16 9.700l4.6 4.600M20.6 9.700L16 14.3"/></svg></button><section class="sound-card" hidden><p class="kind"></p><h2></h2><p class="text" aria-live="polite"></p><div class="which"></div><label><span></span><input type="range" min="0" max="1" step=".01"></label><p class="credit"></p></section>';
const dock=()=>{const l=bar.querySelector('.langs');l?bar.insertBefore(box,l):bar.append(box);};dock();
const q=s=>box.querySelector(s),tell=q('.tell'),turn=q('.turn'),card=q('.sound-card'),knob=q('input'),which=q('.which');
const E=()=>window.GENESIS_EXPLORE;const LOUD=.8;let on=false,world=null,ctx=null,out=null,playing=new Map(),shown='',choice='mars-wind',lost='',volume=.7;
try{volume=clamp(+(localStorage.getItem('genesis-volume')??.7),0,1);}catch(e){}knob.value=volume;
const cache=new Map();
function sample(l){                          // a file or a sum, once; a failed file may be asked for again
  const id=l.file||l.make+JSON.stringify(l.with)+(l.wide?'~':'');if(cache.has(id))return cache.get(id);
  // What is all round comes to the two ears as two stretches of the same air: the loop and the loop half a turn on.
  const put=x=>{const b=ctx.createBuffer(l.wide?2:1,x.length,RATE);b.copyToChannel(x,0);if(l.wide){const h=x.length>>1,y=new Float32Array(x.length);y.set(x.subarray(h));y.set(x.subarray(0,h),x.length-h);b.copyToChannel(y,1);}return b;};
  const p=l.file?fetch(`sound/${l.file}.mp3${window.GENESIS_V||''}`).then(r=>{if(!r.ok)throw new Error(l.file+' '+r.status);return r.arrayBuffer();}).then(d=>ctx.decodeAudioData(d)).then(b=>{
      const x=loop(b.getChannelData(0),Math.round(Math.min(1.5,b.duration*.1)*b.sampleRate)),y=ctx.createBuffer(1,x.length,b.sampleRate);y.copyToChannel(x,0);return y;}):new Promise(ok=>setTimeout(()=>ok(put(MAKE[l.make](l.with))),30));
  cache.set(id,p);p.catch(()=>cache.delete(id));if(cache.size>12)cache.delete(cache.keys().next().value);return p;
}
const ROUND=new Set(['wind','rain','deep','waves','bog']);
// ---- places (space.js): the ear, what is round it and what sounds where. Read sixteen times a second while the sound is on.
let space=null,ear=null,stuff=null,great=[],asked=0;const spots_=new Map();
const NOWHERE={body:-1,right:[1,0,0],up:[0,1,0],back:[0,0,1],eye:[0,0,0],over:2,under:0,woods:0,snow:0,roof:-1,ways:[]};
const sideways=c=>{const x=clamp(c.side||0,-1,1);return [x*c.distance,0,-Math.sqrt(1-x*x)*c.distance];};      // from a viewer that tells the side only
function listen(){
  const S=window.GenesisSpace;if(!ctx||!S||!world)return;const e=E(),v=e&&e.view,f=v&&[v,v.live,v.stage].map(x=>x&&x.fauna).find(x=>x&&x.cries);let at=null;try{at=f&&f.ear&&f.ear();}catch(x){console.warn(x);}
  if(ear&&at&&at.body!==ear.body&&space)space.quiet();ear=at||NOWHERE;const a=air(world,null);stuff=ear.under>0?S.medium({water:true,depth:ear.under}):S.medium({...a,gases:world.gases});
  if(!space)space=S.stage(ctx,out);space.hear(ear,stuff);space.tick();
  if(performance.now()-asked>240){asked=performance.now();try{great=f&&f.sources?f.sources():[];}catch(x){great=[];}space.scene=f;}
}
const carries=()=>!!stuff&&(stuff.water||stuff.bar*101325>THIN);
const muffled=at=>{const f=space&&space.scene;if(!f||!f.muffled||!ear||ear.body<0)return {over:0,wall:-1};try{return f.muffled(at);}catch(e){return {over:0,wall:-1};}};
function stand(want){
  for(const [id,s] of spots_)if(!want.has(id)){spots_.delete(id);if(s.stop)s.stop(1.6);else s.gone=true;}
  for(const [id,l] of want){const s=spots_.get(id);if(s){if(s.move){s.move(l.at,l.gain);if(!l.given)Object.assign(s.way,muffled(l.at));}continue;}
    const wait={};spots_.set(id,wait);sample(l).then(b=>{if(wait.gone||!on||!space)return;const live=space.play(b,{at:l.at,loud:l.gain,reach:l.given?1e9:l.reach||3,hz:l.hz||120,loop:true,late:false,...muffled(l.at)});if(live)spots_.set(id,live);else spots_.delete(id);}).catch(e=>{console.warn(e);spots_.delete(id);});}
}
// Machines of the Earth of today: the three that are heard best. Each is a layer with a place of its own. GIVEN(machines): an aircraft is half as loud at 150 m as beside it, a train at 25; by what their engines burn.
const machines=()=>great.filter(g=>g.what==='plane'&&g.speed>20||g.what==='train'&&g.speed>1).map(g=>{const d=Math.hypot(...g.at),jet=g.what==='plane';return {id:g.what+g.id,make:jet?'wind':'roll',with:jet?{cut:900,u:60}:{},gain:jet?.7*clamp(g.size/40,.3,1.5):.8*clamp(g.speed/20,.2,1.4),at:g.at,reach:jet?150:25,hz:jet?200:150,d};})
  .map(l=>({...l,heard:l.gain/(1+l.d/l.reach)})).filter(l=>l.heard>.012).sort((a,b)=>b.heard-a.heard).slice(0,3).concat(streets());
// The cars the scene drives, and no others: the nearest one by one as they pass, the rest as one hum from where most of them are. A town where nobody drives is silent. GIVEN(quiet town): kept some ten decibels under what it is, below the wind.
const streets=()=>great.filter(g=>g.what==='car'||g.what==='streets').map(g=>g.what==='car'?{id:'car'+g.id,make:'tyres',with:{heavy:g.size>7},gain:clamp(.05+.4*Math.pow(g.speed/13.9,1.6),.05,.8)*(g.size>7?1.6:1),at:g.at,reach:7.5,hz:g.size>7?500:800}
  :{id:'streets',make:'tyres',with:{heavy:true},gain:dB(clamp(g.size-66,-34,-10)),at:g.at,given:true,hz:300});
function play(layers){                       // the wanted layers rise, the others fall; the same one only changes its loudness
  // A layer with a place (at, or from: one of the great things of the scene) goes to the stage, one without is all round.
  const want=new Map(),spots=new Map(),now=ctx.currentTime;for(let l of layers){const one=l.from&&great.find(g=>g.what===l.from);if(one)l={...l,at:one.at};if(l.at&&ear)spots.set((l.id||'')+l.make+JSON.stringify(l.with),l);else want.set(l.file||l.make+JSON.stringify(l.with),{...l,wide:ROUND.has(l.make)});}
  stand(spots);
  for(const [id,v] of playing)if(!want.has(id)){playing.delete(id);v.gone=true;if(v.gain){v.gain.gain.cancelScheduledValues(now);v.gain.gain.setTargetAtTime(0,now,1.1);v.src.stop(now+7);}}
  for(const [id,l] of want){
    let v=playing.get(id);
    if(!v){playing.set(id,v={gone:false});const me=v;sample(l).then(b=>{lost='';if(me.gone)return;const src=ctx.createBufferSource(),gain=ctx.createGain(),low=ctx.createBiquadFilter();src.buffer=b;src.loop=true;low.type='lowpass';low.frequency.value=me.low;src.playbackRate.value=me.rate;gain.gain.value=0;src.connect(low).connect(gain).connect(out);src.start(0,b.duration*Math.random()*(l.make?1:0));gain.gain.setTargetAtTime(me.level,ctx.currentTime,1.2);Object.assign(me,{src,gain,lowpass:low});}).catch(e=>{console.warn(e);if(!me.gone){playing.delete(id);lost=id;shown='';}});}
    v.low=l.low||20000;if(v.rate!==(l.rate||1)){v.rate=l.rate||1;if(v.src)v.src.playbackRate.setTargetAtTime(v.rate,now,.25);}if(v.level!==l.gain){v.level=l.gain;if(v.gain)v.gain.gain.setTargetAtTime(l.gain,now,.8);}if(v.lowpass)v.lowpass.frequency.setTargetAtTime(v.low,now,.3);
  }
}
// Thunder comes from where the lightning stood, and from all of its kilometres: only its side is given, not a point.
function side(at){const p=ctx.createPanner(),q=window.GenesisSpace.sided(stuff,window.GenesisSpace.turned(ear,at));p.panningModel='equalpower';p.distanceModel='linear';p.rolloffFactor=0;p.setPosition(q[0]*.7,q[1],q[2]-.3);p.connect(out);setTimeout(()=>p.disconnect(),9e4);return p;}
// The last lightning the viewer tells of: its thunder sets out with it and comes when it has flown the way. Nothing is told twice; what is over 18 km away is not heard.
let bolt=0;
function thunder(p,sky){
  const s=sky&&sky.strike,now=ctx.currentTime,flash=great.find(g=>g.what==='strike'),way=flash&&ear&&ear.body>=0?flash.at:null;if(!p||!s||!p.speed||!(s.km<18))return;const born=now-s.ago;if(born<bolt+.4)return;bolt=born;
  const km=[.3,.8,2,4,8,14].reduce((a,b)=>Math.abs(Math.log(b/s.km))<Math.abs(Math.log(a/s.km))?b:a),due=born+s.km*1000/p.speed;
  sample({make:'thunder',with:{km,speed:Math.round(p.speed/20)*20}}).then(b=>{if(!on||!ctx||due<ctx.currentTime-1)return;const src=ctx.createBufferSource(),gain=ctx.createGain();src.buffer=b;src.playbackRate.value=.9+.2*Math.random();gain.gain.value=clamp(1.5/(1+s.km*.45),.12,1.3);src.connect(gain).connect(way?side(way):out);src.start(Math.max(due,ctx.currentTime));}).catch(e=>console.warn(e));
}
// The giants call by themselves; the scene counts the calls. Far off only the lowest of the voice comes through.
let called=0,caller='';
function giant(g){
  if(!g){caller='';called=0;return;}const id=g.plan+'-'+Math.round(g.length);if(id!==caller){caller=id;called=0;}if(g.calls<=called)return;called=g.calls;const far=Math.max(g.metres,5);
  sample({make:'giant',with:{plan:g.plan,long:Math.round(g.length)}}).then(b=>{if(!on||!ctx)return;if(!space||!stuff)return;space.play(b,{at:g.at||[0,0,-far],rate:.94+.12*Math.random(),loud:34/20,most:.8,reach:20,hz:80,dull:1400});}).catch(e=>console.warn(e));
}
// Animals near the camera that call: their mouths open in the picture, the sound comes when it has flown the way.
const throats=new Map();const QUIET=.3;let calling=0,still=0,fetched=null,drawn=null;
// The kinds of an own planet have a voice each (src/Call.h), sung by cries.js off the main thread; those that have none, the beasts of the Earth and of old, are told apart by weight and length only.
// Which call: what the animal calls for (Habits.h). The sound lasts about as long as the mouth stands open.
const whyOf=(c,kind)=>c.why>=0&&c.why<4?c.why:c.mass<.35*kind.massKg?3:c.force>.6?2:0;
// The clicks of toothed whales come thirty to a second, one by one: silent until somebody has heard them and found them good.
const UNHEARD=6;
function sung(c,kind){
  if(!fetched){fetched=(window.GenesisCries?Promise.resolve():window.GENESIS_LOAD('cries.js','GenesisCries')).catch(e=>{fetched=null;throw e;});}
  const why=whyOf(c,kind),own=kind.voice[7][why],whole=(own[12]-1)*own[4]+own[3],k=+Math.pow(2,Math.round(Math.log2(clamp((c.seconds||whole)*1.15/whole,.5,1.6))*3)/3).toPrecision(3),id=kind.body+why+':'+k+JSON.stringify(own);
  if(throats.has(id))return throats.get(id);
  const v=kind.voice.slice();v[7]=v[7].map((q,i)=>i===why?q.map((x,j)=>j===3||j===4?x*k:x):q);
  const p=fetched.then(()=>window.GenesisCries.make(v,why)).then(({x,rate})=>{const b=ctx.createBuffer(1,x.length,rate);b.copyToChannel(x,0);return b;});throats.set(id,p);p.catch(()=>throats.delete(id));if(throats.size>40)throats.delete(throats.keys().next().value);return p;
}
function cry(c,a,kind){
  // Never a choir: two at once at the most, then a while of nothing, shorter before an alarm. And never louder than the wind of the place: animals belong to the background.
  const clock=ctx.currentTime;if(calling>1||clock<still||!space||!carries())return;const speaks=()=>{calling++;still=clock+(c.why===1?4:9)+8*Math.random();};
  // Models drawn by hand have theirs in voices.json (tools/world/voices.cpp): null is dumb.
  const file=c.sea?c.file:kind&&kind.file;if(c.voice)kind={body:file,voice:c.voice};else if(!(kind&&kind.voice)&&file){if(!drawn){drawn={};fetch('voices.json'+(window.GENESIS_V||'')).then(r=>r.ok?r.json():{}).then(x=>drawn=x).catch(()=>{});return;}if(drawn[file]===null)return;if(drawn[file])kind={...kind,body:file,voice:drawn[file]};}
  if(c.sea&&!(kind&&kind.voice))return;
  if(kind&&kind.voice&&kind.voice[0]===UNHEARD)return;
  const at=c.at||sideways(c),how={at,most:QUIET,reach:3+1.5*c.length,crosses:!!c.sea!==!!stuff.water,rate:.97+.06*Math.random(),done:()=>{calling--;}},sing=(b,o)=>{if(!on||!space||!space.play(b,{...how,...muffled(at),...o}))calling--;};
  if(kind&&kind.voice){const loud=dB(clamp(kind.voice[7][0][10]-(c.sea?124:86),-26,8)-10-(1-c.force)*8),hz=kind.voice[7][whyOf(c,kind)][1];if(loud/(1+c.distance/how.reach)<.004)return;const asked=ctx.currentTime;speaks();
    sung(c,kind).then(b=>{if(ctx.currentTime-asked>1.5)throw 0;sing(b,{loud,hz});}).catch(e=>{calling--;if(e)console.warn(e);});return;}
  const v=voice(c,a),far=carried(c,a);if(far.gain<.01)return;const step=x=>+Math.pow(2,Math.round(Math.log2(x)*3)/3).toPrecision(3),with_={hz:step(v.hz),rings:v.rings.map(step),seconds:+c.seconds.toFixed(1),rough:c.force>.6?1:.6,mouth:c.mouth},id=JSON.stringify(with_);
  let b=throats.get(id);if(!b){const x=makeCry(with_);b=ctx.createBuffer(1,x.length,RATE);b.copyToChannel(x,0);throats.set(id,b);if(throats.size>24)throats.delete(throats.keys().next().value);}
  speaks();sing(b,{rate:how.rate*clamp(v.hz/with_.hz,.8,1.25),loud:dB(v.db-3)*.4,hz:v.hz});
}
function herd(){
  if(on&&ctx)listen();
  const e=E(),v=e&&e.view,f=v&&[v,v.live,v.stage].map(x=>x&&x.fauna).find(x=>x&&x.cries);if(!f)return;let all;try{all=f.cries();}catch(x){return;}      // asked for without sound too, or old calls would come at once when it is turned on
  if(on&&ctx&&world&&!document.hidden&&!(e.flight&&e.flight.flying)){const kinds=all.length?f.kinds||[]:[];for(const c of all)try{cry(c,air(world,null),kinds[(c.kind??-1)%1000]);}catch(x){console.warn(x);}}
}
// A settlement near the camera: every blow when its arm comes down, a word when it is said, and what goes on without an end.
const anvils=new Map();let ringing=0,town_=null;
function blow(b,a){
  if(ringing>14||!space||!carries())return;const h=heard(b,a);if(h.gain<.008)return;const step=(x,k)=>+Math.pow(2,Math.round(Math.log2(x)*k)/k).toPrecision(3),with_={sort:b.sort,hz:step(h.hz,4),rings:h.rings.map(x=>step(x,3))},id=JSON.stringify(with_);
  let s=anvils.get(id);if(!s){const x=makeBlow(with_);s=ctx.createBuffer(1,x.length,RATE);s.copyToChannel(x,0);anvils.set(id,s);if(anvils.size>48)anvils.delete(anvils.keys().next().value);}
  const at=b.at||sideways(b);ringing++;if(!space.play(s,{at,rate:clamp(h.hz/with_.hz,.85,1.18)*(.97+.06*Math.random()),loud:h.gain*(1+b.distance/3),most:1.2,reach:3,hz:h.hz,crosses:!!stuff.water,least:.008,...(b.force>.5?muffled(at):{}),done:()=>{ringing--;}}))ringing--;
}
function village(){
  const e=E(),v=e&&e.view,f=v&&[v,v.live,v.stage].map(x=>x&&x.fauna).find(x=>x&&x.noises);if(!f){town_=null;return;}try{town_=f.noises();}catch(x){town_=null;}
  if(town_&&on&&ctx&&world&&!document.hidden&&!(e.flight&&e.flight.flying))for(const b of town_.blows)try{blow(b,air(world,null));}catch(x){console.warn(x);}
}
let retry=0;
function look(){
  if(!on)return;const e=E(),v=e&&e.view,busy=!world||!v||!v.state||e.flight&&e.flight.flying;let p=null,at=null;if(!busy)try{at=place(v);p=pick(world,at,choice);}catch(x){console.warn(x);}
  api.now=p;if(ctx){const ls=p?p.layers.filter(l=>!lost||(l.file||'')!==lost||performance.now()>retry):[];play(p&&p.key!=='none'?[...ls,...(town_?homely(town_):[]),...(carries()&&!stuff.water?machines():[])]:ls);if(at)thunder(p,at.weather);giant(!busy&&p?(v.view||v).giant:null);}
  const key=p?[p.key,p.kind,p.title,p.text,lost].join('|'):'-';if(key===shown)return;shown=key;if(lost)retry=performance.now()+8000;
  if(!p){tell.hidden=true;card.hidden=true;tell.setAttribute('aria-expanded',false);return;}
  const bad=lost&&p.layers.some(l=>l.file===lost);tell.hidden=false;tell.children[0].textContent=T(KINDS[p.kind]);tell.children[1].textContent=p.title;tell.setAttribute('aria-label',tell.title=T(KINDS[p.kind])+': '+p.title);
  q('.kind').textContent=T(KINDS[p.kind]);q('h2').textContent=p.title;q('.text').textContent=bad?T('Запись не загрузилась, пробуем ещё раз.'):p.text;
  which.replaceChildren(...(p.choices||[]).map(([id,t])=>{const b=document.createElement('button');b.type='button';b.textContent=t;b.setAttribute('aria-pressed',id===p.key);b.onclick=()=>{choice=id;look();[...which.children].find(x=>x.getAttribute('aria-pressed')==='true')?.focus();};return b;}));
  const c=q('.credit');c.replaceChildren();if(p.credit){c.append(T('Источник:')+' ');const x=document.createElement('a');x.href=p.link;x.target='_blank';x.rel='noopener';x.textContent=p.credit;c.append(x);if(FILES[p.key])c.append('. '+T(FILES[p.key].cut?'Мы выровняли громкость и срезали самый низкий гул.':'Мы выровняли громкость.'));}
}
const slim=matchMedia('(max-width:1000px)'),open=x=>{card.hidden=!x;tell.setAttribute('aria-expanded',!!x);};
// An iPhone switched to silent mutes sums of sound (Web Audio) along with the ringer, unless the page says that it plays like a film does (audioSession, iOS 16.4).
// Only the film about the Universe says so, while it stands with its sound on; the quiet sounds of the worlds obey the switch.
window.GENESIS_LOUD=yes=>{const s=navigator.audioSession,type=yes?'playback':'auto';try{if(s&&s.type!==type)s.type=type;}catch(e){}};
let rest=0;
function set(x){
  on=x;turn.setAttribute('aria-pressed',on);words();clearTimeout(rest);
  if(on){
    if(!ctx){ctx=new (window.AudioContext||window.webkitAudioContext)();out=ctx.createGain();const guard=ctx.createDynamicsCompressor();guard.threshold.value=-10;out.gain.value=0;out.connect(guard).connect(ctx.destination);api.context=ctx;api.out=out;}
    if(!window.GenesisSpace)window.GENESIS_LOAD('space.js','GenesisSpace').catch(e=>console.warn(e));
    ctx.resume();out.gain.setTargetAtTime(volume*volume*LOUD,ctx.currentTime,.25);shown='';look();if(slim.matches&&api.now)open(true);
  }else{open(false);tell.hidden=true;api.now=null;out.gain.setTargetAtTime(0,ctx.currentTime,.12);rest=setTimeout(()=>{play([]);ctx.suspend();},900);}
}
function words(){const t=T(on?'Выключить звук':'Включить звук');turn.setAttribute('aria-label',t);turn.title=t;q('label span').textContent=T('Громкость');shown='';look();}
turn.onclick=()=>set(!on);tell.onclick=()=>open(card.hidden);
knob.oninput=()=>{volume=+knob.value;if(on)out.gain.setTargetAtTime(volume*volume*LOUD,ctx.currentTime,.05);try{localStorage.setItem('genesis-volume',volume);}catch(e){}};
addEventListener('pointerdown',e=>{if(!card.hidden&&!box.contains(e.target))open(false);},true);
addEventListener('keydown',e=>{if(e.key==='Escape'&&!card.hidden){e.stopPropagation();open(false);(slim.matches?turn:tell).focus();}},true);
addEventListener('genesis:land',e=>{world=e.detail.world;look();});addEventListener('genesis:leave',()=>{world=null;look();});
// After a call or another app an iPhone gives the sound back only to a finger that is lifted.
const wake=()=>{if(ctx&&on&&!document.hidden&&ctx.state!=='running')ctx.resume().catch(()=>{});};for(const n of ['pointerup','touchend','click'])addEventListener(n,wake,{capture:true,passive:true});
document.addEventListener('visibilitychange',()=>{if(ctx&&on)document.hidden?ctx.suspend():wake();});
setInterval(look,250);setInterval(herd,60);setInterval(village,60);words();if(T.onchange)T.onchange(words);if(T.words){T.words('sound/lang/');addEventListener('DOMContentLoaded',words);}
api.site={box,look,get on(){return on;},set on(x){if(x!==on)set(!!x);}};
})();
