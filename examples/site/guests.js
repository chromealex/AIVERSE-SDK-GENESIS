// Guests from other stars in the panel of numbers: the way past the Sun, where the body is now and how fast it goes.
// The way is that of solar/orbits.json, a hyperbola measured by JPL; nothing here is drawn from fancy.
//
//   const g=GenesisGuests({T,fmt,near2,span,flash});
//   g.at(row,days)     {km: [x,y,z], r: km from the Sun, speed: km/s, plane: [x,y] in the plane of the way, au};  row: a line of orbits.json
//   g.cells(w,cell)    w.path={row,days,jd: of the row} is set by the page;  g.draw  its drawings: (g,w,W,H,t)
((root)=>{
'use strict';
const SUN=695700,AU=149597870.7,GM=132712440018,DAY=86400,J2000=2451545;
// Kepler's equation of an open orbit: e sinh H - H = M.
const solve=(M,e)=>{let H=Math.asinh(M/e);for(let i=0;i<60;i++){const d=(e*Math.sinh(H)-H-M)/(e*Math.cosh(H)-1);H-=d;if(Math.abs(d)<1e-12)break;}return H;};
function at(r,days){
  const a=r[2]*SUN,e=r[3],H=solve((r[4]+r[5]*days)*Math.PI/180,e),x=a*(e-Math.cosh(H)),y=a*Math.sqrt(e*e-1)*Math.sinh(H),d=a*(e*Math.cosh(H)-1);
  return {km:[0,1,2].map(i=>r[6+i]*x+r[9+i]*y),r:d,speed:Math.sqrt(GM*(2/d+1/a)),plane:[x/AU,y/AU],free:Math.sqrt(GM/a),q:a*(e-1)};
}
const make=({T,fmt,near2,span,flash})=>{
  const when=(r,jd)=>new Date((jd-r[4]/r[5]-2440587.5)*DAY*1000).toLocaleDateString(T.locale,{day:'numeric',month:'long',year:'numeric',timeZone:'UTC'});
  function cells(w,cell){
    const {row,days}=w.path,p=at(row,days);
    cell('pass',T('Путь мимо Солнца'),T('больше не вернётся'),T('Точка показывает, где он сейчас. Круги: орбиты Земли и Юпитера'),true);
    cell('gone',T('От Солнца сейчас'),span(p.r),T('Свет оттуда идёт {t}',{t:flash(p.r)}));
    cell('fast',T('Скорость'),fmt(p.speed,1)+' '+T('км/с'),T('Меньше {v} км/с она уже не станет: Солнце его не удержит',{v:fmt(p.free,1)}));
    cell('near',T('Ближе всего к Солнцу'),span(p.q),when(row,w.path.jd));
  }
  const draw={
    // Seen from over the plane of its way, true to scale; what is beyond the edge is shown by an arrow.
    pass(g,w,W,H,t){
      const {row,days}=w.path,e=row[3],a=row[2]*SUN/AU,p=at(row,days).plane,k=(H-10)/2/6.4,open=Math.acos(-1/e),X=W*.5,Y=H/2,to=(x,y)=>[X-(x-1.2)*k,Y+y*k];
      g.save();g.beginPath();g.rect(0,0,W,H);g.clip();g.lineWidth=1;for(const [r,c] of [[1,'#7fb2ffb0'],[5.2,'#ffd9a070']]){const [x,y]=to(0,0);g.strokeStyle=c;g.beginPath();g.arc(x,y,r*k,0,7);g.stroke();}
      const [sx,sy]=to(0,0),s=g.createRadialGradient(sx,sy,0,sx,sy,9);s.addColorStop(0,'#fff');s.addColorStop(.35,'#ffe9b0');s.addColorStop(1,'#ffcf6a00');g.fillStyle=s;g.beginPath();g.arc(sx,sy,9,0,7);g.fill();
      const far=Math.acosh((2*W/k/a+1)/e),spot=h=>to(a*(e-Math.cosh(h)),a*Math.sqrt(e*e-1)*Math.sinh(h));for(const [from,till,c] of [[-far,0,'#ffffff60'],[0,far,'#ffffffd0']]){g.strokeStyle=c;g.lineWidth=1.5;g.beginPath();for(let i=0;i<=80;i++)g.lineTo(...spot(from+(till-from)*i/80));g.stroke();}
      let [x,y]=to(...p),out=x<8||x>W-8||y<8||y>H-8,dx=x-sx,dy=y-sy,l=Math.hypot(dx,dy);if(out){let h=0;for(let i=0;i<400;i++){const q=spot(h+far/400);if(q[0]<14||q[0]>W-14||q[1]<14||q[1]>H-14)break;h+=far/400;}const q=spot(h),r=spot(h+.01);dx=r[0]-q[0];dy=r[1]-q[1];l=Math.hypot(dx,dy);[x,y]=q;}
      g.fillStyle='#fff';if(out){g.save();g.translate(x,y);g.rotate(Math.atan2(dy,dx));g.beginPath();g.moveTo(9,0);g.lineTo(-4,-5);g.lineTo(-4,5);g.fill();g.restore();}else{g.beginPath();g.arc(x,y,4.5,0,7);g.fill();}
      g.restore();}
  };
  return {at,cells,draw};
};
make.at=at;
if(typeof module!=='undefined')module.exports=make;else root.GenesisGuests=make;
})(this);
