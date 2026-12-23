// One star for every place that shows it: the instruments of the main screen, the sky of orbit.js, the pages' accents.
//
//   GenesisStar.linear(K)      light of a star, linear sRGB beside the Sun's (1,1,1), luminance 1: the table of src/Sky.h
//   GenesisStar.colour(K)      the same light as a colour of the screen, 0..1, the brightest channel 1
//   GenesisStar.shade(rgb)     the same for a light already known, linear
//   GenesisStar.size(L, K, au) its radius in the sky in radians, from luminosity and temperature
//   GenesisStar.face(K)        its disc as a canvas: limb darkening and granules; orbit.js takes it as a texture
//   GenesisStar.halo(x)        glow at x radii from the centre, 0..1; HALO is the same line for a shader
//   GenesisStar.paint(ctx, x, y, r, K, glow, far)   far: the glow is gone at this distance, before the edge of a small canvas
//   GenesisStar.klass(K, R, spectrum, dead)   {letter, text, guess, name, line}: the published class, else one from the temperature
//                              and the radius (guess: true); name and line say it in plain Russian, keys of the dictionaries
//
// ADAPT is how far the camera gives in to the colour of the light (0: a camera set for the Sun, 1: every star looks
// white). The planet under the star goes through the same number, so the disc and the light on the ground agree.
(function(){
'use strict';
const ADAPT=.3,SUN=5772,clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const TABLE=[[1800,2562,637,0],[2000,2326,705,22],[2400,1965,801,128],[2800,1712,865,244],[3200,1527,908,363],[3600,1387,937,479],[4000,1279,959,590],[4500,1174,977,719],[5000,1093,989,838],
  [5772,1000,1000,1000],[6500,936,1006,1131],[7500,873,1009,1283],[9000,809,1010,1461],[11000,757,1009,1633],[14000,711,1005,1804],[20000,667,999,1994],[30000,638,993,2138]];
function linear(k){k=clamp(k||SUN,1800,30000);let i=0;while(TABLE[i+1][0]<k)i++;const a=TABLE[i],b=TABLE[i+1],t=(k-a[0])/(b[0]-a[0]);return [1,2,3].map(c=>(a[c]+(b[c]-a[c])*t)/1000);}
// What the white of the camera does to each channel under this light.
const balance=c=>c.map(v=>Math.pow(c[1]/Math.max(v,.02),ADAPT));
function shade(c){const w=balance(c),v=c.map((x,i)=>x*w[i]),m=Math.max(...v);return v.map(x=>Math.pow(x/m,1/2.2));}
const colour=k=>shade(linear(k));
const size=(L,K,au)=>.00465*Math.sqrt(Math.max(L||1,1e-9))*Math.pow(SUN/(K||SUN),2)/Math.max(au||1,1e-4);
const halo=x=>x<=1?1:(.5*Math.exp(-(x-1)*2)+.12*Math.exp(-(x-1)*.45))*clamp((9-x)/4,0,1);
const HALO='float halo(float x){x=max(x,1.);return (.5*exp(-(x-1.)*2.)+.12*exp(-(x-1.)*.45))*clamp((9.-x)/4.,0.,1.);}';
const faces=new Map();
function face(k){
  k=Math.round((k||SUN)/50)*50;let c=faces.get(k);if(c)return c;const n=256;c=document.createElement('canvas');c.width=c.height=n;
  const g=c.getContext('2d'),im=g.createImageData(n,n),rgb=colour(k);let s=9;const rnd=()=>(s=(s*16807)%2147483647)/2147483647,m=40,grid=Array.from({length:m*m},rnd);
  const noise=(x,y)=>{const i=Math.floor(x),j=Math.floor(y),u=x-i,v=y-j,q=(a,b)=>grid[((b%m+m)%m)*m+(a%m+m)%m],e=u*u*(3-2*u),f=v*v*(3-2*v);return (q(i,j)*(1-e)+q(i+1,j)*e)*(1-f)+(q(i,j+1)*(1-e)+q(i+1,j+1)*e)*f;};
  for(let y=0;y<n;y++)for(let x=0;x<n;x++){
    // Past the edge the rim's colour goes on, so that a texture of it has no dark seam.
    let a=(x-n/2+.5)/(n/2),b=(y-n/2+.5)/(n/2);const r=Math.hypot(a,b),i=(y*n+x)*4;if(r>.999){a*=.999/r;b*=.999/r;}
    const mu=Math.sqrt(Math.max(0,1-a*a-b*b)),dark=1-.26*(1-mu)-.10*(1-mu)*(1-mu),q=1/(mu+.35),t=1+.10*(noise(a*q*14+20,b*q*14+20)-.5)+.07*(noise(a*q*31+7,b*q*31+3)-.5);
    for(let j=0;j<3;j++)im.data[i+j]=255*Math.min(1,Math.pow(rgb[j],1+(1-mu)*.7)*dark*t);im.data[i+3]=255*clamp((1-r)*n/2,0,1);}
  g.putImageData(im,0,0);if(faces.size>80)faces.clear();faces.set(k,c);return c;}
// The same pixels without transparency, for a texture.
function pixels(k){const c=face(k),d=c.getContext('2d').getImageData(0,0,c.width,c.height);const p=new Uint8Array(d.data.buffer.slice(0));for(let i=3;i<p.length;i+=4)p[i]=255;return {size:c.width,data:p};}
function paint(g,x,y,r,k,glow=1,far=0){
  const rgb=colour(k).map(v=>Math.round(255*v)),R=far?Math.min(r*9,Math.max(far,r*1.1)):r*9,q=g.createRadialGradient(x,y,r*.96,x,y,R);
  if(glow>0){for(let i=0;i<=24;i++){const t=Math.pow(i/24,2),d=.96+t*(R/r-.96),fade=far?1-t*t*(3-2*t):1;q.addColorStop(t,`rgba(${rgb},${(i?halo(d)*glow*fade:.62*glow).toFixed(4)})`);}g.fillStyle=q;g.beginPath();g.arc(x,y,R,0,7);g.fill();}
  g.drawImage(face(k),x-r,y-r,2*r,2*r);}
// Where each class begins, kelvins: Pecaut and Mamajek 2013, the table for dwarfs; inside a class the figure runs evenly.
const CLASS=[['O',31400,52000],['B',9700,31400],['A',7220,9700],['F',5930,7220],['G',5270,5930],['K',3850,5270],['M',2270,3850],['L',1255,2270],['T',500,1255],['Y',150,500]];
const KINDS=[[(k,r)=>r<.03,'белый карлик','Остывающее ядро звезды, которая уже отгорела. Размером оно с Землю.'],[(k,r)=>r>=8&&k<5300,'красный гигант','Старая раздувшаяся звезда. Когда-нибудь такой станет и Солнце.'],[(k,r)=>r>=12&&k>1e4,'голубой сверхгигант','Огромная горячая звезда. Она живёт недолго и взрывается.'],
  [(k,r)=>r>=2.6&&k<7e3,'звезда-гигант','Звезда в конце жизни: она уже начала раздуваться.'],[k=>k<2400,'коричневый карлик','Слишком лёгкая для настоящей звезды: светится слабо и медленно остывает.'],[k=>k<3950,'красный карлик','Меньше и холоднее Солнца. Такие звёзды живут дольше всех.'],
  [k=>k<5300,'оранжевый карлик','Немного меньше и холоднее Солнца.'],[k=>k<6e3,'жёлтый карлик','Звезда, похожая на Солнце.'],[k=>k<7500,'жёлто-белая звезда','Горячее и ярче Солнца.'],[k=>k<1e4,'белая звезда','Намного горячее и ярче Солнца. Такие звёзды живут недолго.'],[()=>true,'голубая звезда','Намного горячее и ярче Солнца. Такие звёзды живут недолго.']];
function klass(k,r,spectrum,dead){
  if(dead)return {letter:'NS',text:'NS',guess:false,name:{magnetar:'магнетар',millisecond:'миллисекундный пульсар',quiet:'нейтронная звезда'}[dead]||'пульсар',line:'Остаток взорвавшейся звезды: он тяжелее Солнца, а размером с город.'};
  k=k||SUN;r=r||1;let kind=KINDS.find(x=>x[0](k,r)),s=(spectrum||'').trim().replace(/^m(?=\d)/,'M').replace(/^([OBAFGKMLTY]) (?=[\d.])/,'$1').replace(/^WD$/,'D'),m=/^D|[OBAFGKMLTY]/.exec(s);if(s&&m&&/^(D|[OBAFGKMLTY]|sd)/.test(s))return {letter:m[0],text:s,guess:false,name:kind[1],line:kind[2]};
  if(r<.03)return {letter:'D',text:'D',guess:true,name:kind[1],line:kind[2]};
  const c=CLASS.find(x=>k>=x[1])||CLASS[9],n=Math.min(9,Math.max(0,Math.floor((c[2]-k)/(c[2]-c[1])*10)));return {letter:c[0],text:c[0]+n+(/[LTY]/.test(c[0])?'':r>=2.6&&k<7e3||r>=8?'III':'V'),guess:true,name:kind[1],line:kind[2]};
}
const TINT={O:32e3,B:16e3,A:8500,F:6600,G:5700,K:4500,M:3200,L:2100,T:1800,Y:1800,D:12e3,NS:3e4};      // the colour of a class where it is only a letter
const tint=l=>`rgb(${colour(TINT[l]).map(v=>Math.round(255*v))})`;
window.GenesisStar={ADAPT,klass,tint,LETTERS:Object.keys(TINT),linear,balance,shade,colour,size,halo,HALO,face,pixels,paint};
})();
