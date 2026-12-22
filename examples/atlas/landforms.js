/* GENESIS landforms: a layer of orbit.js (see LAYERS there). The shapes that tell one country from another between
 * kilometres and a few metres:
 *
 *   sand seas   dunes of three sizes at once, 1.3 km to 80 m apart: a long back to the wind, a sharp crest, a slip face at the angle of repose.
 *               The giant ones stand
 *               about a tenth of their spacing high (Lancaster 1988). On Earth they stand where the real sand seas are, elsewhere where the planet's map has loose sand.
 *   table land  dry country of flat beds: steps, buttes and canyon walls, a cliff above a slope of its own rubble
 */
(function () {
"use strict";
// The sand seas of the Earth: latitude, longitude, half sizes north and east in kilometres.
const ERGS = [
  [31, 7, 200, 250], [31, 1, 120, 220], [25, -3, 250, 350], [27, -6.5, 90, 220], [27.5, 7.5, 80, 150], [24.8, 13, 170, 180], [27, 12.5, 70, 230], [24.5, 21.5, 150, 180],
  [27, 25.7, 320, 130], [28.5, 21.8, 200, 170], [18, 13, 200, 350], [22, 28, 150, 200], [19.5, -7, 250, 350], [18.5, -14, 120, 200], [20, 50.5, 230, 600], [28.3, 41, 110, 200],
  [25, 47, 280, 50], [21.9, 58.7, 90, 45], [30, 59.5, 120, 50], [39.5, 59.5, 180, 350], [42.5, 64, 200, 250], [38.9, 83, 210, 480], [40.3, 102.3, 110, 130], [38.3, 104.5, 90, 100],
  [45.2, 87.5, 120, 230], [27, 70.8, 230, 180], [-24.5, 15.2, 190, 60], [-25.5, 20.5, 250, 200], [-25, 137.3, 230, 180], [-21, 125, 200, 350], [-28.5, 128.5, 200, 380], [-24.5, 125.5, 130, 200],
  [32, -114.3, 45, 60], [32.9, -106.3, 20, 12], [37.75, -105.55, 9, 9], [-5.9, -80.7, 60, 40]].map(([a, b, n, e]) => { const r = Math.PI / 180, c = Math.cos(a * r); return { c: [c * Math.cos(b * r), Math.sin(a * r), -c * Math.sin(b * r)], n: n / 6371, e: e / 6371 }; });
const NEAR = 4;
let earth = false, dry = 0;

const HEAD = `
uniform vec4 uFormErg[${NEAR}]; uniform float uFormErgN[${NEAR}]; uniform float uFormBeds;   // sand seas round the tile: middle, half size east, half size north
float formErg(vec3 n,float rough){ float best=0.; for(int i=0;i<${NEAR};i++){ vec3 c=uFormErg[i].xyz; if(uFormErg[i].w<=0.) break; vec3 e=normalize(vec3(c.z,0,-c.x)), o=n-c;
    float d=length(vec2(dot(o,e)/uFormErg[i].w,dot(o,cross(c,e))/uFormErgN[i])); best=max(best,smoothstep(1.12,.80,d+rough)); } return best; }
// A dune from trough (0) to crest (1): p is the place in the wave, down the wind; slip: the share the slip face takes.
// The back rises slowly out of the trough and steepest below the crest; the slip face is straight down to a short foot.
float formDune(float p,float slip){ float up=1.-slip; if(p<up){ float a=p/up; return a*a*(2.2-1.2*a)*.55+a*a*a*.45; } float b=(1.-p)/slip; return b<.25?b*b*2.2857:b*1.142857-.142857; }
// One size of dunes. Waves run along whole numbers of lattice cells, so their crests stay unbroken from tile to tile; slow
// noise bends them, lets them fork and die out. Three winds: the first wherever it
// blows along the ground, the others where it would blow into it.
float formWaves(int k,vec3 P,vec3 n,float tall,float slip0,out float seen,out float lee){ float lam=L0/exp2(float(k)); mat3 r=rot(k); vec3 x=uFrac[k]+r*P/lam, m=r*n; int a=max(k-2,0), b=max(k-1,0);
  vec4 wide=noised(uCell[a],uFrac[a]+rot(a)*P/(lam*4.),931u+uint(k)); vec4 near=noised(uCell[b],uFrac[b]+rot(b)*P/(lam*2.),941u+uint(k));
  vec3 q=pow(max(1.-m*m,0.),vec3(40.))*vec3(1.,.02,.0004)+1e-7; q/=q.x+q.y+q.z; float bend=wide.x*1.15+near.x*.42, sum=0.; seen=0.; lee=0.;
  for(int i=0;i<3;i++){ if(q[i]<.02) continue; float f=sqrt(max(1.-m[i]*m[i],.05)), p=fract(x[i]+bend*(i==1?-1.:1.)); float lift=clamp(.68+near.x*.75+wide.x*.45,.06,1.35), slip=clamp(max(slip0*lift,uTexel*3./lam)*f,.02,.45); sum+=q[i]*formDune(p,slip)*lift; lee+=q[i]*max(smoothstep(1.-slip*1.4,1.-slip,p),1.-smoothstep(0.,.10,p))*min(lift*2.,1.); }
  seen=sum; return sum*tall; }`;

const START = `
  float formSand=0., formDraa=.5, formLee=0.;
  { float rough=noised(uCell[0],uFrac[0]+rot(0)*P/L0,901u).x*.22+noised(uCell[2],uFrac[2]+rot(2)*P/(L0/4.),902u).x*.07;
    if(uFormErg[0].w>0.) sand=max(sand,formErg(n,rough)*(1.-ice)*smoothstep(.45,.1,mt)*mix(1.,arid,.5));
    formSand=smoothstep(.25,.62,sand)*(1.-mt)*smoothstep(8.,40.,uSeaOn>0.?h-level:99.); }`;

const OCTAVE = `
      if(formSand>0.&&(k==5||k==7||k==9)){ // giant dunes, dunes on their backs and low ones on those; nothing stands on a slip face
        float tall=lam*(k==5?.100:k==7?.072:.034), slip=tall*1.14/(.60*lam), d, lee, high=formWaves(k,P,n,tall,slip,d,lee);
        float supply=k==5?formSand:formSand*mix(.25,1.,formDraa)*(1.-formLee);
        add=add*(1.-.85*formSand)+high*supply*w; if(k==5) formDraa=clamp(d,0.,1.); formLee=max(formLee,lee*formSand); cav+=(d-.4)*.25*w*supply; }`;

const LAND = `
  // Beds of rock lie flat; the land between them is their tops, the way down a wall and the rubble under it.
  { float beds=uFormBeds*(1.-uLandOn)*(1.-formSand)*arid*(1.-ice)*(1.-mt)*smoothstep(-.12,.22,noised(uCell[0],uFrac[0]+rot(0)*P/L0,911u).x+.15*mt)*(uSeaOn>0.?smoothstep(20.,90.,h):1.);
    if(beds>0.&&deep<1.){ float T=mix(38.,95.,smoothstep(-.3,.3,noised(uCell[1],uFrac[1]+rot(1)*P/(L0/2.),912u).x))/max(uG,.4);
      float y=(coarse-dug+18.*noised(uCell[7],uFrac[7]+rot(7)*P/(L0/128.),913u).x)/T, f=fract(y), wide=max(steep,.004)*max(22.,uTexel*2.5)/T, e=clamp(wide,.012,.34), t0=clamp(1.-e*3.6,.0,1.);
      float low=.10*min(t0*5.,1.), up=f<t0?low*f/max(t0,1e-3):f<1.-e?mix(low,.46,(f-t0)/max(1.-e-t0,1e-3)):mix(.46,1.,(f-1.+e)/e);
      float hard=smoothstep(.42,.62,h1(hsh(ivec3(int(floor(y)),17,3),915u))); up=mix(f,up,hard);      // some beds are hard, most are not
      coarse+=(up-f)*T*beds; e*=max(hard,.02); float wall=smoothstep(1.-e*1.3,1.-e*.8,f)*beds; rockM=max(rockM,wall*.9); cav-=.35*beds*smoothstep(t0,1.-e,f)*(1.-wall); } }`;

(window.GenesisLayers = window.GenesisLayers || {}).landforms = {
  order: 1, glsl: { "height.head": HEAD, "height.start": START, "height.octave": OCTAVE, "height.land": LAND },
  // Beds are laid down by water, wind and air: without them craters have ground all to rubble
  show(view, g) { earth = g.name === "Earth"; dry = g.rocky && !g.overcast && g.pressurePa > 100 ? 1 : 0; },
  bind(view, stage, tile) {
    if (stage !== "height") return; const gl = view.gl, u = view.cur.u, c = new Float32Array(NEAR * 4), n = new Float32Array(NEAR); view.f("uFormBeds", dry);
    if (earth) { let k = 0; const m = tile.c || tile.n0, r = (tile.rad || 0) / view.R; for (const e of ERGS) { const d = Math.acos(Math.min(1, m[0] * e.c[0] + m[1] * e.c[1] + m[2] * e.c[2])); if (d < r * 1.1 + Math.max(e.n, e.e) * 1.5 && k < NEAR) { c.set([...e.c, e.e], k * 4); n[k++] = e.n; } } }
    if (u.uFormErg) gl.uniform4fv(u.uFormErg, c); if (u.uFormErgN) gl.uniform1fv(u.uFormErgN, n);
  },
};
})();
