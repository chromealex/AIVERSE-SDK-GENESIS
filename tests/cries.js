// The calls of animals as the page sings them (examples/site/cries.js), of voices as src/Call.h gives them: no holes, loud enough, as long as told, at the pitch told, the same every time.
'use strict';
const C = require('../examples/site/cries.js'); let faults = 0; const fail = s => { faults++; console.log('FAULT ' + s); };
const VOICES = require('./cries.json');
/// The pitch of a stretch of sound: where it is most like itself, moved by one turn.
const pitch = (x, rate, near) => { const from = x.length * .4 | 0, n = Math.min(x.length - from, Math.ceil(rate / near * 8)); let best = -1, at = 0;
  for (let lag = Math.floor(rate / near / 1.5); lag <= rate / near * 1.5; lag++) { let a = 0, b = 0, c = 0; for (let i = from; i + lag < from + n; i++) { a += x[i] * x[i + lag]; b += x[i] * x[i]; c += x[i + lag] * x[i + lag]; } const r = a / Math.sqrt(b * c + 1e-12); if (r > best) { best = r; at = lag; } }
  return rate / at; };
for (const [name, v] of Object.entries(VOICES)) for (let why = 0; why < 4; why++) {
  const q = v[7][why], { x, rate } = C.render(v, why), again = C.render(v, why).x, id = name + ' ' + why; let most = 0; for (const z of x) { if (!isFinite(z)) { fail(id + ': a hole in the sound'); break; } most = Math.max(most, Math.abs(z)); }
  if (most < .3 || most > 1) fail(id + ': as loud as ' + most); if (x.some((z, i) => z !== again[i])) fail(id + ': not the same twice');
  const told = (q[12] - 1) * q[4] + q[3], s = x.length / rate; if (s < told * .9 || s > told * 1.3 + .6) fail(`${id}: ${s.toFixed(2)} s, told ${told.toFixed(2)}`);
  if (name === 'grazer' && why === 0) { const hz = pitch(x, rate, q[1]); if (Math.abs(Math.log2(hz / q[1])) > .25) fail(`${id}: sings at ${hz.toFixed(0)} Hz, told ${q[1]}`); }
}
// Those of the models drawn by hand (tools/world/voices.cpp, its program is the argument): as the model gives them now, and every one can be sung.
const DRAWN = require('../examples/site/voices.json'); for (const [name, v] of Object.entries(DRAWN)) if (v) { const { x } = C.render(v, 0); if (x.some(z => !isFinite(z)) || !x.some(z => Math.abs(z) > .2)) fail(name + ': cannot be sung'); }
if (process.argv[2]) { const now = JSON.parse(require('child_process').execFileSync(process.argv[2], { encoding: 'utf8' })), flat = v => v ? v.flat(3) : []; for (const k of new Set([...Object.keys(now), ...Object.keys(DRAWN)])) { const a = flat(now[k]), b = flat(DRAWN[k]); if (a.length !== b.length || a.some((z, i) => Math.abs(z - b[i]) > .02 * Math.max(Math.abs(z), .01))) fail(k + ': voices.json is old, see tools/world/voices.cpp'); } }
// A low voice must not beat like the blades of a helicopter (Alex heard it in the elephant, the lion, the horse, two dinosaurs and two giants of the sea): how deep and even the swell of what an ear hears (A) is between
// 4 and 70 times a second. Those seven had .37 to .88 while the folds shut at one stroke.
const A=f=>{const q=f*f;return 148693636*q*q/((q+424.36)*(q+148693636)*Math.sqrt((q+11599.29)*(q+544496.41)))*1.259;};
function fft(re,im){const n=re.length;for(let i=1,j=0;i<n;i++){let b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){[re[i],re[j]]=[re[j],re[i]];[im[i],im[j]]=[im[j],im[i]];}}for(let l=2;l<=n;l<<=1){const a=-2*Math.PI/l;for(let k=0;k<l/2;k++){const c=Math.cos(a*k),s=Math.sin(a*k);for(let i=0;i<n;i+=l){const p=i+k,q=p+l/2,x=re[q]*c-im[q]*s,y=re[q]*s+im[q]*c;re[q]=re[p]-x;im[q]=im[p]-y;re[p]+=x;im[p]+=y;}}}}
const flap = function(x,rate){let N=1;while(N<x.length)N*=2;const re=new Float64Array(N),im=new Float64Array(N);re.set(x);fft(re,im);for(let k=0;k<N;k++){const g=k&&k<N/2?2*A(k*rate/N):0;re[k]*=g;im[k]*=-g;}fft(re,im);
 const W=rate*.002|0,n=x.length/W|0,e=new Float64Array(n);for(let i=0;i<n;i++){let s=0;for(let j=0;j<W;j++)s+=Math.hypot(re[i*W+j],im[i*W+j]);e[i]=s/W/N;}
 const hop=rate/W,H=Math.round(hop*.125),M=Math.min(Math.round(hop*.5),n-2*H),d=new Float64Array(n),lv=new Float64Array(n);let run=0;for(let i=0;i<n;i++){let s=0,c=0;for(let j=Math.max(0,i-H);j<Math.min(n,i+H);j++){s+=e[j];c++;}lv[i]=s/c;d[i]=e[i]/(lv[i]+1e-12)-1;}
 let top=0;for(const z of lv)top=Math.max(top,z);const out=[];for(let a=H;a+M<n-H;a+=M>>1){let v=0,l0=0;for(let i=0;i<M;i++){v+=d[a+i]**2;l0+=lv[a+i];}if(l0/M<.4*top)continue;let best=0,lag=1;const R=[];for(let l=Math.ceil(hop/70);l<=hop/4&&l<M*.6;l++){let c=0,p=0,q=0;for(let i=0;i+l<M;i++){c+=d[a+i]*d[a+i+l];p+=d[a+i]**2;q+=d[a+i+l]**2;}const r=c/Math.sqrt(p*q+1e-30);R.push([l,r]);}for(let i=1;i+1<R.length;i++)if(R[i][1]>best&&R[i][1]>=R[i-1][1]&&R[i][1]>=R[i+1][1]){best=R[i][1];lag=R[i][0];}out.push([Math.sqrt(v/M)*best,hop/lag]);}
 out.sort((a,b)=>b[0]-a[0]);const m=out[out.length>>1]||[0,0];return {flap:m[0],rate:m[1],dba:20*Math.log10(top+1e-9)};};
for (const name of ['elephant', 'lion', 'horse', 'tyrannosaurus', 'brachiosaurus', 'zebra', 'bison', 'triceratops']) { const { x, rate } = C.render(DRAWN[name], 0), beats = flap(x, rate); if (beats.flap > .36) fail(`${name}: beats like a helicopter, ${beats.flap.toFixed(2)} at ${beats.rate.toFixed(0)} a second`); }
console.log('cries: ' + faults + ' faults'); process.exit(faults ? 1 : 0);
