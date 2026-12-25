// Where in the Galaxy a world is: the small map beside a planet, and places for the flights (flight.js).
//
//   GenesisGalaxy.where(world)            {ra, dec, ly}, {made: true} for a hypothetical planet
//   GenesisGalaxy.map(element, onclick).show(world)
//
// The picture galaxy.webp (tools/site/galaxy.py) looks from the north pole of the Galaxy: its middle is the centre,
// the Sun is SUN kiloparsecs below it, the frame reaches HALF kiloparsecs.
(()=>{
'use strict';
const SUN=8.15,HALF=18,KPC=3261.56,HERE=(document.currentScript.src||'').replace(/[^/]*$/,'');
// Right ascension, declination (degrees) and distance (light years) of the stars, NASA Exoplanet Archive.
const STARS={'proxima-b':[217.429,-62.679,4.25],'trappist-1e':[346.622,-5.041,40.7],'toi-700d':[97.097,-65.579,101.5],'kepler-452b':[296.004,44.278,1799]};
const where=w=>{if(w.set==='solar')return {ra:0,dec:0,ly:0};const s=STARS[w.like||w.id]||w.star;return s?{ra:s[0],dec:s[1],ly:s[2]}:{made:true};};
const unit=(ra,dec)=>[Math.cos(dec)*Math.cos(ra),Math.cos(dec)*Math.sin(ra),Math.sin(dec)],dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],R=Math.PI/180;
const N=unit(192.8595*R,27.1284*R),C=unit(266.405*R,-28.9362*R),L=[N[1]*C[2]-N[2]*C[1],N[2]*C[0]-N[0]*C[2],N[0]*C[1]-N[1]*C[0]];
// Kiloparsecs to the right of the centre and up in the picture.
function spot(p){const d=p.ly/KPC,v=p.ly?unit(p.ra*R,p.dec*R):[0,0,0];return [-dot(v,L)*d,dot(v,C)*d-SUN];}
function map(el,go){
  const T=window.T;el.innerHTML='<button type="button"><img alt="" draggable="false"><i></i></button><span></span>';const [b,s]=el.children,[im,dot]=b.children;im.src=HERE+'galaxy.webp'+(window.GENESIS_V||'');b.addEventListener('click',go);
  return {show(w){const p=where(w),far=w.set!=='solar',out=p.ly>2e5||!!w.galaxy,n=x=>x.toLocaleString(T.locale,{maximumFractionDigits:x<10?1:0});b.setAttribute('aria-label',T('Показать место в Галактике'));b.title=T('Показать место в Галактике');
    dot.hidden=!!p.made||out;if(!dot.hidden){const [x,y]=spot(p);dot.style.left=50+50*x/HALF+'%';dot.style.top=50-50*y/HALF+'%';}
    s.textContent=p.made?T('Гипотетическая планета, места в Галактике у неё нет'):out?T('За пределами Млечного Пути, {d} млн св. лет от нас',{d:n(p.ly/1e6)}):far?T('Млечный Путь, {d} св. лет от Солнца',{d:n(p.ly)}):T('Млечный Путь, Солнечная система');}};
}
window.GenesisGalaxy={where,map,SUN,HALF,KPC,picture:HERE+'galaxy.webp'};
})();
