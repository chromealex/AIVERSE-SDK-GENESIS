/* Written by tools/macro/Export.cpp from the MACRO shaders of the AIVERSE engine (MIT). Do not edit. */
globalThis.GenesisMacroEngine={block:8,glsl:`ivec2 macroStart=ivec2(0);
uint macroPlanes=5u;
bool macroFinite2(vec2 v){return !any(isnan(v))&&!any(isinf(v));}
bool macroFinite3(vec3 v){return !any(isnan(v))&&!any(isinf(v));}
uint macroMix32(uint x) {
x ^= x >> 16u; x *= 0x7feb352du; x ^= x >> 15u;
x *= 0x846ca68bu; x ^= x >> 16u; return x;
}
float macroHash(uint seed, ivec2 cell, uint channel) {
uint h = macroMix32(seed ^ macroMix32(uint(cell.x)) ^
macroMix32(uint(cell.y) ^ 0xa942d51bu) ^ macroMix32(channel));
return float(h >> 8u) * (2.0 / 16777215.0) - 1.0;
}
float macroNoise(uint seed, ivec2 cell, vec2 f, uint ch) {
return mix(mix(macroHash(seed,cell,ch),macroHash(seed,cell+ivec2(1,0),ch),f.x),
mix(macroHash(seed,cell+ivec2(0,1),ch),macroHash(seed,cell+ivec2(1,1),ch),f.x),f.y);
}
float macroSedimentBand(ivec2 cell,vec2 f,uint seed,uint band,float ratio,float field,float pocket,bool dark){
if(band<2u)return 0.18*field;
vec2 d=f-0.5-0.29*vec2(macroHash(seed,cell,6u),macroHash(seed,cell,7u));
float radius=0.035+0.076*(1.0+macroHash(seed,cell,8u));
float slope=0.55*macroHash(seed,cell,9u);
vec2 axis=abs(vec2(d.x+slope*d.y,(d.y-0.38*slope*d.x)*1.45));
float distance=max(axis.x,axis.y)+0.28*min(axis.x,axis.y);
float edge=max(0.022,ratio*0.75);
float fleck=1.0-smoothstep(radius-edge,radius+edge,distance);
float filtered=1.0-smoothstep(0.08,0.33,ratio);
float occupied=macroHash(seed,cell,10u)<pocket?1.0:0.0;
float pigment=(dark?-0.90:0.33)*(fleck-0.045)*occupied*filtered*(1.3+0.7*field);
return 0.23*field+pigment*2.8;
}
vec3 macroRefineAlbedo(vec3 base, vec2 uv, vec2 du, vec2 dv,
vec4 metric, vec4 detail, uvec4 keys) {
if (!macroFinite3(base) || !macroFinite2(uv) ||
!macroFinite2(du) || !macroFinite2(dv) ||
min(base.x,min(base.y,base.z)) < 0.0 ||
max(base.x,max(base.y,base.z)) > 1.0 ||
detail.x <= 0.0 || detail.w <= 0.0 || keys.y == 0u || (keys.z&255u) == 0u) return base;
vec2 p = uv * metric.xy;
float footprint = max(length(du * metric.xy),length(dv * metric.xy));
footprint = max(footprint,max(abs(p.x),abs(p.y)) * 0.0000002384185791015625);
uint bands=keys.y&255u,pattern=(keys.y>>8u)&255u;
if(pattern==1u)p.x*=0.125;
else if(pattern==2u)p.y*=0.125;
else if(pattern==3u)p.x*=0.03125;
else if(pattern==4u)p.y*=0.03125;
bool sediment=pattern==5u||pattern==6u;
float meso=sediment?smoothstep(0.00055,0.0025,footprint/metric.z):1.0;
float fine=0.0;
if(meso<1.0){
float lastBand=metric.z*exp2(1.0-float(bands));
float fineScale=min(metric.z,max(lastBand,metric.w*32.0));
vec2 q=p/fineScale;
if(fineScale<metric.z*0.125&&footprint<0.5*fineScale&&max(abs(q.x),abs(q.y))<1048576.0){
vec2 t=q-floor(q);t=t*t*(3.0-2.0*t);
fine=0.16*detail.x*(1.0-smoothstep(0.125,0.5,footprint/fineScale))*
macroNoise(keys.x^0x23ccb491u,ivec2(floor(q)),t,0u);
}
if(meso==0.0)return base+min(base,vec3(1.0)-base)*fine;
}
float pocket=0.0;
if(sediment){
vec2 q=p/metric.z;
if(max(abs(q.x),abs(q.y))<1048576.0){
vec2 f=q-floor(q);f=f*f*(3.0-2.0*f);
pocket=clamp(0.05+1.5*macroNoise(keys.x^0xe828a99bu,ivec2(floor(q)),f,0u),-0.9,0.95);
}
}
float scale = metric.z, amplitude = 1.0;
vec3 sum = vec3(0.0);
for (uint i = 0u; i < 24u; ++i) {
if (i >= bands || scale < metric.w || amplitude <= 0.0) break;
float ratio = footprint / scale;
if (ratio >= 0.5) break;
vec2 lattice = p / scale;
if(sediment){
vec2 axis=(i&1u)!=0u?vec2(0.28,-0.96):vec2(0.8,0.6);
lattice=vec2(dot(axis,lattice),dot(vec2(-axis.y,axis.x),lattice));
}
if (!macroFinite2(lattice) || max(abs(lattice.x),abs(lattice.y)) >= 1048576.0) break;
vec2 floorCell = floor(lattice);
ivec2 cell = ivec2(floorCell);
vec2 t = lattice - floorCell;
t = t*t*(3.0-2.0*t);
float weight = amplitude * (1.0-smoothstep(0.125,0.5,ratio));
uint bandSeed = macroMix32(keys.x ^ macroMix32(i));
float mono = macroNoise(bandSeed,cell,t,0u);
if(pattern==5u||pattern==6u)mono=macroSedimentBand(cell,lattice-floorCell,bandSeed,i,ratio,mono,pocket,pattern==6u);
vec3 n = vec3(mono);
if (detail.y > 0.0)
n = mix(n,vec3(macroNoise(bandSeed,cell,t,1u),
macroNoise(bandSeed,cell,t,2u),
macroNoise(bandSeed,cell,t,3u)),detail.y);
sum += weight * n;
amplitude *= detail.z; scale *= 0.5;
}
vec3 delta = clamp(sum * (detail.x / detail.w),vec3(-1.0),vec3(1.0));
if(meso<1.0)delta=mix(vec3(fine),delta,meso);
return base + min(base,vec3(1.0)-base)*delta;
}
float macroCoatingWeight(vec2 uv,vec2 du,vec2 dv,vec4 metric,uvec4 keys){
uint kind=keys.z>>24u,cov=(keys.w>>8u)&255u,thickness=(keys.w>>16u)&255u;
if((keys.z&255u)==0u||kind==0u||kind>4u||cov==0u||thickness==0u)return 0.0;
float mean=float(cov)/255.0,t=float(thickness)/255.0;
float scale=exp2(-16.0+16.0*float(keys.w>>24u)/255.0);
float coverage=mean;
if(mean<1.0&&macroFinite2(uv)&&macroFinite2(du)&&macroFinite2(dv)){
vec2 p=uv*metric.xy;
float fp=max(max(length(du*metric.xy),length(dv*metric.xy)),
max(abs(p.x),abs(p.y))*0.0000002384185791015625);
float fade=1.0-smoothstep(0.125,0.5,fp/scale);
vec2 lattice=p/scale;
if(fade>0.0&&macroFinite2(lattice)&&max(abs(lattice.x),abs(lattice.y))<1048576.0){
vec2 cell=floor(lattice),frac=lattice-cell;
frac=frac*frac*(3.0-2.0*frac);
float n=macroNoise(macroMix32(keys.x^0x636f6174u),ivec2(cell),frac,0u);
coverage=clamp(mean+min(mean,1.0-mean)*n*fade,0.0,1.0);
}
}
float extinction=kind==1u?20000.0:kind==2u?3000.0:kind==3u?1800.0:900.0;
return coverage*(1.0-exp(-0.05*t*t*extinction));
}
void macroApplyCoating(inout vec3 base,inout float rough,inout float metallic,uint kind,float w){
if(!(w>0.0))return;
if(kind==1u){
base*=(1.0-0.35*w*(1.0-clamp(metallic,0.0,1.0)));
rough=mix(rough,0.12,w);
return;
}
vec3 tint;
float target;
if(kind==2u){tint=vec3(0.48,0.40,0.30);target=0.88;}
else if(kind==3u){tint=vec3(0.32,0.11,0.045);target=0.83;}
else if(kind==4u){tint=vec3(0.86,0.90,0.94);target=0.75;}
else return;
base=mix(base,tint,w);rough=mix(rough,target,w);metallic=mix(metallic,0.0,w);
}
vec3 macroOpticsField(vec2 uv,vec2 du,vec2 dv,vec4 metric,uvec4 keys){
uint iorCode=(keys.z>>8u)&255u,coupling=(keys.z>>16u)&255u;
vec3 field=vec3(1.5,0.0,0.0);
if((iorCode|coupling)==0u||(keys.z&255u)==0u||!macroFinite2(uv)||
!macroFinite2(du)||!macroFinite2(dv)||!(metric.z>0.0))return field;
vec2 p=uv*metric.xy;
float fp=max(max(length(du*metric.xy),length(dv*metric.xy)),
max(abs(p.x),abs(p.y))*0.0000002384185791015625);
float ratio=fp/metric.z;
if(!(!isnan(ratio)&&!isinf(ratio))||ratio>=0.5)return field;
float fade=1.0-smoothstep(0.125,0.5,ratio);
if(iorCode!=0u){field.x=1.0+float(iorCode-1u)*(1.5/254.0);field.y=fade;}
field.z=float(coupling)*(1.0/255.0)*fade;
return field;
}
float macroDielectricF0(float ior){
float r=(ior-1.0)/(ior+1.0);
return r*r;
}
float macroDielectricFresnel(float ior,float cosine){
if(ior==1.0)return 0.0;
float ci=clamp(cosine,0.0,1.0);
if(ci<=0.0)return 1.0;
float ct=sqrt(max(0.0,1.0-(1.0-ci*ci)/(ior*ior)));
float rs=(ci-ior*ct)/(ci+ior*ct),rp=(ior*ci-ct)/(ior*ci+ct);
return clamp(0.5*(rs*rs+rp*rp),0.0,1.0);
}
float macroOpticsF0(vec3 optics){
if(!(optics.y>0.0))return 0.04;
return mix(0.04,macroDielectricF0(optics.x),optics.y);
}
vec3 macroOpticsFresnel(vec3 original,vec3 optics,float cosine,float metallic){
float weight=optics.y*(1.0-metallic);
if(!(weight>0.0))return original;
float c=clamp(cosine,0.0,1.0),f0=macroDielectricF0(optics.x);
float schlick=f0+(1.0-f0)*pow(1.0-c,5.0);
return clamp(original+vec3(weight*(macroDielectricFresnel(optics.x,c)-schlick)),vec3(0.0),vec3(1.0));
}
float macroOpticsDiffuse(vec3 optics,float ndl,float ndv){
if(!(optics.z>0.0))return 1.0;
float ior=mix(1.5,optics.x,optics.y);
float transmission=(1.0-macroDielectricFresnel(ior,ndl))*(1.0-macroDielectricFresnel(ior,ndv));
return mix(1.0,transmission,optics.z);
}
vec2 macroMicrofacetField(vec2 uv,vec2 du,vec2 dv,vec4 metric,uvec4 keys){
uint strength=(keys.y>>16u)&255u,aniso=(keys.y>>24u)&255u;
if((strength|aniso)==0u||(keys.z&255u)==0u||!macroFinite2(uv)||!macroFinite2(du)||
!macroFinite2(dv)||!(metric.z>0.0))return vec2(0.0);
vec2 p=uv*metric.xy;
float fp=max(max(length(du*metric.xy),length(dv*metric.xy)),
max(abs(p.x),abs(p.y))*0.0000002384185791015625);
float ratio=fp/metric.z;
if(!(!isnan(ratio)&&!isinf(ratio))||ratio>=0.5)return vec2(0.0);
uint pattern=(keys.y>>8u)&255u;
if(pattern==1u)p.x*=0.125;
else if(pattern==2u)p.y*=0.125;
else if(pattern==3u)p.x*=0.03125;
else if(pattern==4u)p.y*=0.03125;
vec2 lattice=p/metric.z;
if(!macroFinite2(lattice)||max(abs(lattice.x),abs(lattice.y))>=1048576.0)return vec2(0.0);
float fade=1.0-smoothstep(0.125,0.5,ratio);
float anisoWeight=float(aniso)*(1.0/255.0)*fade;
if(strength==0u)return vec2(0.0,anisoWeight);
vec2 floorCell=floor(lattice),t=lattice-floorCell;
t=t*t*(3.0-2.0*t);
float n=macroNoise(macroMix32(keys.x^0x6d666163u),ivec2(floorCell),t,0u);
return vec2(float(strength)*(1.0/255.0)*fade*n,anisoWeight);
}
float macroRefineRoughness(float rough,float delta){
if(delta==0.0)return rough;
float headroom=min(rough-0.045,1.0-rough);
return clamp(rough+headroom*clamp(delta,-1.0,1.0),0.045,1.0);
}
float macroMicrofacetDirect(float legacyD,float legacyVis,float rough,float strength,
vec3 n,vec3 H,vec3 L,vec3 V,vec3 dpdx,vec3 dpdy,
vec2 dudx,vec2 dudy,uvec4 keys){
float legacy=legacyD*legacyVis;
if(!(strength>0.0)||!macroFinite3(n)||!macroFinite3(H)||!macroFinite3(L)||
!macroFinite3(V)||!macroFinite3(dpdx)||!macroFinite3(dpdy)||
!macroFinite2(dudx)||!macroFinite2(dudy))return legacy;
float jac=dudx.x*dudy.y-dudx.y*dudy.x;
float scale=max(length(dudx)*length(dudy),1e-30);
if(!(!isnan(jac)&&!isinf(jac))||abs(jac)<=scale*1e-4)return legacy;
uint pattern=(keys.y>>8u)&255u;
vec3 tangent=(pattern==2u||pattern==4u)?
(dpdy*dudx.x-dpdx*dudy.x)/jac:(dpdx*dudy.y-dpdy*dudx.y)/jac;
if(!macroFinite3(tangent))return legacy;
tangent-=n*dot(n,tangent);
float len2=dot(tangent,tangent);
if(!(!isnan(len2)&&!isinf(len2))||len2<=1e-12)return legacy;
vec3 T=tangent/sqrt(len2),B=cross(n,T);
vec3 h=vec3(dot(H,T),dot(H,B),dot(H,n));
vec3 l=vec3(dot(L,T),dot(L,B),dot(L,n));
vec3 v=vec3(dot(V,T),dot(V,B),dot(V,n));
if(!(h.z>0.0&&l.z>0.0&&v.z>0.0))return legacy;
float a=rough*rough,aspect=sqrt(max(0.1,1.0-0.9*strength));
float au=max(0.045*0.045,a*aspect),av=min(1.0,a/aspect);
vec3 scaledH=vec3(h.x/au,h.y/av,h.z);
float d=dot(scaledH,scaledH);
float D=1.0/(3.14159265*au*av*d*d);
float vis=0.5/max(l.z*length(vec3(v.xy*vec2(au,av),v.z))+
v.z*length(vec3(l.xy*vec2(au,av),l.z)),1e-7);
float result=D*mix(legacyVis,vis,strength);
return (!isnan(result)&&!isinf(result))&&result>=0.0?result:legacy;
}
struct MacroRayHit {
vec3 position;
vec3 normal, supportTangent;
vec2 uv;
float depth;
bool hit;
bool grainHit,traceComplete;
float rayMetres;
ivec2 grainCell;
vec2 localMetric;
float localFootprint, visibility, sunVisibility;
};
float macroRandom(uint seed,ivec2 cell,uint channel) {
uint h=macroMix32(seed^macroMix32(uint(cell.x))^
macroMix32(uint(cell.y)^0xa942d51bu)^macroMix32(channel));
return float(h>>8u)*(1.0/16777215.0);
}
float macroChartTolerance(vec3 position,vec2 chart,vec2 mx,vec2 my,float jac){
float magnitude=max(max(abs(chart.x),abs(chart.y)),max(max(abs(position.x),abs(position.y)),abs(position.z)));
float uncertainty=4.0*0.00000011920928955078125*magnitude*
(length(mx)+length(my))/max(abs(jac),1e-30);
return clamp(0.02+uncertainty,0.02,0.25);
}
float macroViewAngleFade(float cosine){
return smoothstep(0.2,0.6,cosine);
}
float macroBoundedHeightFade(float footprintFade,vec3 dir,float bound,vec2 pitchInv,float grainCell,bool denseAuthored){
if(!(dir.z>(denseAuthored?0.015:0.2)))return 0.0;
float fade=footprintFade*(denseAuthored?smoothstep(0.015,0.12,dir.z):macroViewAngleFade(dir.z));
if(!(fade>0.0))return 0.0;
vec2 travel=abs(dir.xy)*(bound*fade/dir.z);
float scale=60.0/max(60.0,dot(travel,pitchInv));
if(grainCell>0.0){
float limit=8.0*grainCell;
scale=min(scale,limit/max(limit,travel.x+travel.y));
}
return fade*scale;
}
float macroGrainVisibility(float minorRadius,float footprint,float viewCosine,uint grainLayout,bool authoredSubstrate){
float pixels=2.0*minorRadius/max(footprint,1e-8);
if(grainLayout==10u)return smoothstep(0.45,3.0,pixels)*smoothstep(0.015,0.12,viewCosine);
if(authoredSubstrate&&grainLayout==2u)return smoothstep(0.45,3.0,pixels)*smoothstep(0.2,0.28,viewCosine);
return smoothstep(2.0,8.0,pixels)*macroViewAngleFade(viewCosine);
}
float macroDenseHeightScale(uint grainLayout,vec3 dir,float heightCells,float substrateCells){
if(grainLayout!=10u||heightCells<=0.0)return 1.0;
float cap=(substrateCells>0.0?9.0:8.0)*dir.z/max(abs(dir.x)+abs(dir.y),1e-8);
return clamp((cap-substrateCells)/heightCells,0.0,1.0);
}
float macroGrainEdgeWeight(float chord,float minorRadius,float footprint){
float width=sqrt(min(1.0,2.0*max(footprint,1e-8)/max(minorRadius,1e-8)));
return smoothstep(0.0,width,chord);
}
vec2 macroGrainRadii(uint seed,ivec2 cell,uint grainLayout,vec4 grain,vec4 shape){
float t=macroRandom(seed,cell,3u);
if(grainLayout>=4u)t=t*(2.0-t);
float ru=0.5*mix(grain.y,grain.z,t)/grain.x;
float aspectUpper=(grainLayout==5u||grainLayout==6u)?min(0.25,2.0*shape.x):1.0;
return vec2(ru,ru*mix(shape.x,aspectUpper,macroRandom(seed,cell,4u)));
}
vec2 macroPackedJitter(uint seed,ivec2 cell,vec2 radii,vec2 axis){
vec2 major=radii.x*axis,minor=radii.y*vec2(-axis.y,axis.x);
vec2 extent=min(vec2(0.5),sqrt(major*major+minor*minor));
return extent+(vec2(1.0)-2.0*extent)*vec2(macroRandom(seed,cell,1u),macroRandom(seed,cell,2u));
}
vec3 macroFacetNormal(uint plane){
if(plane==0u)return vec3(0.8,0.0,0.6);
if(plane==1u)return vec3(-0.8,0.0,0.6);
if(plane==2u)return vec3(0.0,0.8,0.6);
if(plane==3u)return vec3(0.0,-0.8,0.6);
return vec3(0.0,0.0,1.0);
}
struct MacroCrystalInterval {float lo;float hi;vec3 exitNormal;};
vec2 macroCrystalAxis(uint i){
i=i%6u;
if(i==0u)return vec2(1.0,0.0);
if(i==1u)return vec2(0.5,0.8660254037844386);
if(i==2u)return vec2(-0.5,0.8660254037844386);
if(i==3u)return vec2(-1.0,0.0);
if(i==4u)return vec2(-0.5,-0.8660254037844386);
return vec2(0.5,-0.8660254037844386);
}
bool macroClipCrystalPlane(vec3 q,vec3 d,vec3 n,float offset,inout MacroCrystalInterval hit){
float speed=dot(n,d),distance=offset-dot(n,q);
if(!(!isnan(speed)&&!isinf(speed))||!(!isnan(distance)&&!isinf(distance)))return false;
if(speed==0.0)return distance>=0.0;
float t=distance/speed;
if(!(!isnan(t)&&!isinf(t)))return false;
if(speed>0.0&&t<hit.hi){hit.hi=t;hit.exitNormal=n;}
else if(speed<0.0)hit.lo=max(hit.lo,t);
return hit.hi>hit.lo;
}
bool macroClipCrystalHex(vec3 q,vec3 d,float apothem,inout MacroCrystalInterval hit){
for(uint i=0u;i<6u;++i)
if(!macroClipCrystalPlane(q,d,vec3(macroCrystalAxis(i),0.0),apothem,hit))return false;
return true;
}
bool macroClipCrystalArm(vec3 q,vec3 d,vec2 origin,vec2 axis,float start,float end,float width,inout MacroCrystalInterval hit){
vec3 a=vec3(axis,0.0),b=vec3(-axis.y,axis.x,0.0);
q-=vec3(origin,0.0);
if(!macroClipCrystalPlane(q,d,a,end,hit))return false;
if(!macroClipCrystalPlane(q,d,-a,-start,hit))return false;
if(!macroClipCrystalPlane(q,d,b,width,hit))return false;
return macroClipCrystalPlane(q,d,-b,width,hit);
}
void macroAcceptCrystal(MacroCrystalInterval candidate,bool last,inout bool found,inout MacroCrystalInterval best){
if(!found||(last?candidate.hi>best.hi:candidate.lo<best.lo)){best=candidate;found=true;}
}
bool macroCrystalShapeHit(uint grainLayout,vec3 q,vec3 d,float minRay,float maxRay,float armLength,float branchLength,bool last,out MacroCrystalInterval best){
if((grainLayout!=8u&&grainLayout!=9u)||any(isnan(q))||any(isinf(q))||any(isnan(d))||any(isinf(d))||!(dot(d,d)>0.0)||
!(!isnan(minRay)&&!isinf(minRay))||!(!isnan(maxRay)&&!isinf(maxRay))||!(maxRay>minRay))return false;
MacroCrystalInterval slab;slab.lo=minRay;slab.hi=maxRay;slab.exitNormal=vec3(0.0);
best=slab;
if(!macroClipCrystalPlane(q,d,vec3(0.0,0.0,1.0),1.0,slab)||
!macroClipCrystalPlane(q,d,vec3(0.0,0.0,-1.0),0.0,slab)||
!macroClipCrystalPlane(q,d,vec3(1.0,0.0,0.0),1.0,slab)||
!macroClipCrystalPlane(q,d,vec3(-1.0,0.0,0.0),1.0,slab)||
!macroClipCrystalPlane(q,d,vec3(0.0,1.0,0.0),1.0,slab)||
!macroClipCrystalPlane(q,d,vec3(0.0,-1.0,0.0),1.0,slab))return false;
bool found=false;MacroCrystalInterval candidate=slab;
if(macroClipCrystalHex(q,d,grainLayout==8u?0.8:0.20,candidate))
macroAcceptCrystal(candidate,last,found,best);
if(grainLayout==9u){
for(uint i=0u;i<6u;++i){
vec2 a=macroCrystalAxis(i);
candidate=slab;
if(macroClipCrystalArm(q,d,vec2(0.0),a,0.10,armLength,0.10,candidate))
macroAcceptCrystal(candidate,last,found,best);
vec2 origin=a*0.40;
for(uint b=0u;b<2u;++b){
candidate=slab;
if(macroClipCrystalArm(q,d,origin,macroCrystalAxis(i+(b==0u?1u:5u)),0.0,branchLength,0.075,candidate))
macroAcceptCrystal(candidate,last,found,best);
}
}
}
return found;
}
bool macroCrystalHit(uint grainLayout,vec3 q,vec3 d,float minRay,float maxRay,uint seed,ivec2 cell,bool last,out MacroCrystalInterval best){
return macroCrystalShapeHit(grainLayout,q,d,minRay,maxRay,
0.82+0.10*macroRandom(seed,cell,12u),0.24+0.12*macroRandom(seed,cell,13u),last,best);
}
bool macroPoreSolidInterval(vec3 q,vec3 d,inout float lo,inout float hi,bool last,out bool inner){
inner=false;
if(!(!isnan(lo)&&!isinf(lo))||!(!isnan(hi)&&!isinf(hi))||!(hi>lo))return false;
float a=dot(d.xy,d.xy),b=dot(q.xy,d.xy),c=dot(q.xy,q.xy)-0.45*0.45;
if(!(!isnan(a)&&!isinf(a))||!(!isnan(b)&&!isinf(b))||!(!isnan(c)&&!isinf(c)))return false;
if(a==0.0)return c>=0.0;
float disc=b*b-a*c;
if(!(!isnan(disc)&&!isinf(disc)))return false;
if(disc<=0.0)return true;
float root=sqrt(disc),qr=-b-(b<0.0?-root:root);
float h0=qr/a,h1=qr==0.0?(-b+root)/a:c/qr;
if(!(!isnan(h0)&&!isinf(h0))||!(!isnan(h1)&&!isinf(h1)))return false;
float holeLo=min(h0,h1),holeHi=max(h0,h1);
if(holeHi<=lo||holeLo>=hi)return true;
bool left=holeLo>lo,right=holeHi<hi;
if(last&&right){lo=holeHi;return true;}
if(left){hi=holeLo;inner=true;return true;}
if(right){lo=holeHi;return true;}
return false;
}
bool macroPoreExit(vec3 q,vec3 d,out float ray,out vec3 gradient,out float chord){
float a=dot(d,d),b=dot(q,d),c=dot(q,q)-1.0,disc=b*b-a*c;
if(!(!isnan(a)&&!isinf(a))||!(!isnan(b)&&!isinf(b))||!(!isnan(disc)&&!isinf(disc))||a<=0.0||disc<=0.0)return false;
float root=sqrt(disc),lo=max(0.0,(-b-root)/a),hi=(-b+root)/a;
if(d.z>1e-8)lo=max(lo,-q.z/d.z);
else if(d.z < -1e-8)hi=min(hi,-q.z/d.z);
else if(q.z<=0.0)return false;
bool inner=false;
if(!macroPoreSolidInterval(q,d,lo,hi,true,inner))return false;
vec3 l=q+d*hi;
if(!macroFinite3(l)||l.z<0.0)return false;
ray=hi;gradient=inner?vec3(-l.xy,0.0):l;chord=(hi-lo)*sqrt(a);return true;
}
bool macroFacetedExit(vec3 q,vec3 d,uint seed,ivec2 cell,
out float ray,out vec3 gradient,out float chord){
float a=dot(d,d),b=dot(q,d),c=dot(q,q)-1.0,disc=b*b-a*c;
if(!(!isnan(a)&&!isinf(a))||!(!isnan(b)&&!isinf(b))||!(!isnan(disc)&&!isinf(disc))||a<=0.0||disc<0.0)return false;
float root=sqrt(disc),lo=(-b-root)/a,hi=(-b+root)/a;
if(!(!isnan(lo)&&!isinf(lo))||!(!isnan(hi)&&!isinf(hi)))return false;
bool facet=false;
vec3 g=vec3(0.0);
for(uint plane=0u;plane<macroPlanes;++plane){
vec3 normal=macroFacetNormal(plane);
float offset=plane==4u?0.72+0.24*macroRandom(seed,cell,11u):
0.68+0.24*macroRandom(seed,cell,7u+plane);
float distance=offset-dot(normal,q),speed=dot(normal,d);
if(!(!isnan(distance)&&!isinf(distance))||!(!isnan(speed)&&!isinf(speed)))return false;
if(abs(speed)<=1e-8){
if(distance<0.0)return false;
}else{
float t=distance/speed;
if(!(!isnan(t)&&!isinf(t)))return false;
if(speed>0.0&&t<hi){hi=t;g=normal;facet=true;}
else if(speed<0.0)lo=max(lo,t);
}
if(lo>hi)return false;
}
vec3 l=q+d*hi;
if(!macroFinite3(l)||l.z<0.0||hi<0.0)return false;
float upperLo=d.z>0.0?max(lo,-q.z/d.z):lo;
chord=max(0.0,hi-upperLo)*sqrt(a);
ray=hi;gradient=facet?g:l;return true;
}
#if defined(AIVERSE_MACRO_COMPOSITE)
bool macroAnchorHeight(highp sampler2D heightTex,vec2 uv,ivec2 size,float bound,out float height);
#endif
vec3 macroSiteNormal(vec2 uv,float h){return vec3(0,0,1);}
vec3 macroSiteRotate(vec3 p,vec3 axis,float sign) {
vec3 k=vec3(-axis.y,axis.x,0)*sign;
return p+cross(k,p)+cross(k,cross(k,p))/(1.0+axis.z);
}
vec2 macroSiteScale(vec3 axis,float radius,float h,uint layoutId){
float sine=length(axis.xy);
vec2 ellipse=vec2(max(radius,length(vec2(radius*axis.z,h*sine))),
length(vec2(radius*sine,h*axis.z)));
vec2 prism=vec2(radius+h*sine,radius*sine+h*axis.z);
return min(vec2(1),vec2(radius,h)/max(layoutId==8u||layoutId==9u?prism:ellipse,vec2(1e-8)));
}
bool macroMicroShadowEntry(vec3 q,vec3 d,float limit,uint seed,ivec2 cell,uint grainLayout,out float entry,out float chord){
if(!(!isnan(limit)&&!isinf(limit))||limit<=0.002||!(!isnan(d.z)&&!isinf(d.z)))return false;
if(grainLayout==8u||grainLayout==9u){
MacroCrystalInterval hit;
if(!macroCrystalHit(grainLayout,q,d,0.002,limit,seed,cell,false,hit))return false;
entry=hit.lo;chord=(hit.hi-hit.lo)*length(d);return true;
}
float a=dot(d,d),b=dot(q,d),c=dot(q,q)-1.0,disc=b*b-a*c;
if(!(!isnan(a)&&!isinf(a))||!(!isnan(b)&&!isinf(b))||!(!isnan(disc)&&!isinf(disc))||a<=0.0||disc<=0.0)return false;
float root=sqrt(disc);
float lo=max(0.002,(-b-root)/a),hi=min(limit,(-b+root)/a);
if(d.z>1e-8)lo=max(lo,-q.z/d.z);else if(d.z < -1e-8)hi=min(hi,-q.z/d.z);else if(q.z<=0.0)return false;
if(!(!isnan(lo)&&!isinf(lo))||!(!isnan(hi)&&!isinf(hi))||lo>=hi)return false;
if(grainLayout==3u||grainLayout==4u||grainLayout==10u)for(uint plane=0u;plane<macroPlanes;++plane){
vec3 normal=macroFacetNormal(plane);
float offset=plane==4u?0.72+0.24*macroRandom(seed,cell,11u):
0.68+0.24*macroRandom(seed,cell,7u+plane);
float distance=offset-dot(normal,q),speed=dot(normal,d);
if(!(!isnan(distance)&&!isinf(distance))||!(!isnan(speed)&&!isinf(speed)))return false;
if(abs(speed)<=1e-8){
if(distance<0.0)return false;
}else{
float t=distance/speed;
if(!(!isnan(t)&&!isinf(t)))return false;
if(speed>0.0)hi=min(hi,t);else lo=max(lo,t);
}
if(lo>=hi)return false;
}
bool inner=false;
if(grainLayout==7u&&!macroPoreSolidInterval(q,d,lo,hi,false,inner))return false;
entry=lo;chord=(hi-lo)*sqrt(a);return true;
}
float macroMicroSunVisibility(vec2 frac,ivec2 origin,vec3 dir,float rayCells,
bool grainHit,ivec2 ownCell,vec3 light,float strength,float fp,
float ceiling,float hScale,uvec4 keys,vec4 grain,vec4 shape,vec4 metric
#if defined(AIVERSE_MACRO_COMPOSITE)
,highp sampler2D heightTex,ivec2 heightSize,float heightFade,float total
#endif
){
keys.w&=255u;
if(strength<=0.0||!macroFinite3(light))return 1.0;
float lightLen=length(light);
if(!(!isnan(lightLen)&&!isinf(lightLen))||lightLen<=1e-6)return 1.0;
light/=lightLen;
float angle=smoothstep(0.12,0.25,light.z);
if(angle<=0.0)return 1.0;
vec3 start=vec3(frac,0.0)+dir*rayCells;
if(!macroFinite3(start)||max(abs(start.x),abs(start.y))>64.0)return 1.0;
float limit=min(3.0,(ceiling-start.z)/light.z);
if(!(!isnan(limit)&&!isinf(limit))||limit<=0.002)return 1.0;
vec2 shift=floor(start.xy);
origin+=ivec2(shift);start.xy-=shift;
vec2 travel=light.xy*limit;
#if defined(AIVERSE_MACRO_COMPOSITE)
float inverseTravel=1.0/max(dot(travel,travel),1e-20);
#endif
float radius=keys.w==10u?1.0:0.5;
ivec2 lo=ivec2(floor(min(start.xy,start.xy+travel)-radius));
ivec2 hi=ivec2(floor(max(start.xy,start.xy+travel)+radius));
ivec2 span=hi-lo+ivec2(1);
if(span.x*span.y>(keys.w==10u?64:32))return 1.0;
float occlusion=0.0;
for(int y=lo.y;y<=hi.y;++y)for(int x=lo.x;x<=hi.x;++x){
ivec2 c=origin+ivec2(x,y);
if(grainHit&&c.x==ownCell.x&&c.y==ownCell.y)continue;
if(shape.y<1.0&&macroRandom(keys.x,c,0u)>=shape.y)continue;
vec2 jitter=vec2(0.35)+0.3*vec2(macroRandom(keys.x,c,1u),macroRandom(keys.x,c,2u));
float heightScale=1.0;
vec2 axis=vec2(1.0,0.0);
if(keys.w>=2u){
jitter=vec2(0.08)+0.84*vec2(macroRandom(keys.x,c,1u),macroRandom(keys.x,c,2u));
heightScale=0.55+0.45*macroRandom(keys.x,c,5u);
if(keys.w==5u)axis=vec2(1.0,0.0);
else if(keys.w==6u)axis=vec2(0.0,1.0);
else{
float rotation=6.28318530718*macroRandom(keys.x,c,6u);
axis=vec2(cos(rotation),sin(rotation));
}
}
vec2 grainRadii=macroGrainRadii(keys.x,c,keys.w,grain,shape);
float ru=grainRadii.x,rv=grainRadii.y;
if(ru<=1e-6||rv<=1e-6)continue;
float visibleRadius=rv*(keys.w==7u?0.275:keys.w==9u?0.075:1.0);
float grainFade=macroGrainVisibility(visibleRadius,fp,dir.z,keys.w,shape.w<0.0);
if(grainFade<=0.0)continue;
if(keys.w>=4u&&keys.w<10u)jitter=macroPackedJitter(keys.x,c,grainRadii,axis);
#if defined(AIVERSE_MACRO_COMPOSITE)
vec2 lightCentre=vec2(float(x),float(y))+jitter-start.xy;
vec2 lightSeparation=lightCentre-travel*clamp(dot(lightCentre,travel)*inverseTravel,0.0,1.0);
if(dot(lightSeparation,lightSeparation)>ru*ru*1.00001)continue;
#endif
float z=0.0,h=grain.w/grain.x*grainFade*heightScale*hScale;
#if defined(AIVERSE_MACRO_COMPOSITE)
if(heightFade>0.0){
float height=0.0;
vec2 centreUv=(vec2(c)+jitter)*grain.x/metric.xy;
if(!macroAnchorHeight(heightTex,centreUv,heightSize,shape.w,height))return 1.0;
z=clamp(height*heightFade/grain.x,-total,total);
}
h=min(h,total-z);
#endif
if(h<=1e-6||z+h<=start.z)continue;
vec2 offset=start.xy-vec2(float(x),float(y))-jitter,perp=vec2(-axis.y,axis.x);
vec3 support=macroSiteNormal((vec2(c)+jitter)*grain.x/metric.xy,h);
vec2 sizeScale=macroSiteScale(support,max(ru,rv),h,keys.w);
vec3 radii=vec3(ru,rv,h);
vec3 local=macroSiteRotate(vec3(offset/sizeScale.x,(start.z-z)/sizeScale.y),support,-1.0);
vec3 travelDir=macroSiteRotate(vec3(light.xy/sizeScale.x,light.z/sizeScale.y),support,-1.0);
vec3 q=vec3(dot(local.xy,axis),dot(local.xy,perp),local.z)/radii;
vec3 d=vec3(dot(travelDir.xy,axis),dot(travelDir.xy,perp),travelDir.z)/radii;
float entry=0.0,chord=0.0;
if(macroMicroShadowEntry(q,d,limit,keys.x,c,keys.w,entry,chord)){
float weight=grainFade*macroGrainEdgeWeight(chord,visibleRadius,fp)*(1.0-smoothstep(2.5,3.0,entry));
occlusion=max(occlusion,weight);
}
}
return 1.0-strength*angle*occlusion;
}
MacroRayHit macroTraceGrains(vec3 position,vec3 normal,vec2 uv,
vec3 dx,vec3 dy,vec2 ux,vec2 uy,vec3 eye,bool front,
float baseDepth,mat4 viewProj,vec4 metric,uvec4 keys,vec4 grain,
vec4 shape,vec4 view,vec3 sunDirection,float shadowStrength
#if defined(AIVERSE_MACRO_COMPOSITE)
,highp sampler2D heightTex,MacroRayHit substrate,float heightRange
#endif
) {
keys.w&=255u;
MacroRayHit result;
result.position=position;result.normal=normal;result.uv=uv;result.depth=baseDepth;result.hit=false;
result.grainHit=false;result.traceComplete=true;result.rayMetres=0.0;
#if defined(AIVERSE_MACRO_COMPOSITE)
if(!substrate.traceComplete)return substrate;
#endif
result.grainCell=ivec2(0);result.localMetric=vec2(0.0);
result.localFootprint=0.0;result.visibility=0.0;result.sunVisibility=1.0;
#if defined(AIVERSE_MACRO_COMPOSITE)
result=substrate;
#endif
if(!front||!macroFinite3(position)||!macroFinite3(normal)||
!macroFinite3(dx)||!macroFinite3(dy)||!macroFinite2(uv)||
!macroFinite2(ux)||!macroFinite2(uy))return result;
vec2 mx=ux*metric.xy,my=uy*metric.xy;
float jac=mx.x*my.y-mx.y*my.x;
float denom=max(length(mx)*length(my),1e-30);
if(abs(jac)<denom*1e-4)return result;
vec3 U=(dx*my.y-dy*mx.y)/jac,V=(dy*mx.x-dx*my.x)/jac;
float tolerance=macroChartTolerance(position,uv*metric.xy,mx,my,jac);
if(!macroFinite3(U)||!macroFinite3(V)||
abs(dot(U,U)-1.0)>tolerance||abs(dot(V,V)-1.0)>tolerance||abs(dot(U,V))>tolerance)return result;
U=normalize(U);
V=normalize(V-U*dot(U,V));
vec3 N=normalize(cross(U,V));
if(dot(N,normal)<0.0)N=-N;
if(dot(N,normal)<0.995)return result;
vec3 toward=eye-position;
float maxRay=1e6;
#if defined(AIVERSE_MACRO_COMPOSITE)
maxRay=1e6/grain.x;
#endif
if(view.w>0.5)toward=view.xyz;
else {
float distance=length(toward);
if(distance<=0.0||distance>1e20)return result;
toward=toward/distance;
maxRay=distance/grain.x;
}
vec3 dir=vec3(dot(toward,U),dot(toward,V),dot(toward,N));
if(!macroFinite3(dir)||dir.z<=(keys.w==10u?0.015:0.2))return result;
vec2 lattice=(uv*metric.xy)/grain.x;
if(!macroFinite2(lattice)||max(abs(lattice.x),abs(lattice.y))>=1048576.0)return result;
float fp=max(max(length(mx),length(my))/grain.x,
max(abs(lattice.x),abs(lattice.y))*0.0000002384185791015625);
fp=max(fp,1e-8);
float transverse=grain.z*((keys.w==5u||keys.w==6u)?min(0.25,2.0*shape.x):keys.w==7u?0.275:keys.w==9u?0.075:1.0);
float fade=macroGrainVisibility(0.5*transverse/grain.x,fp,dir.z,keys.w,shape.w<0.0);
float baseH=grain.w/grain.x*fade;
if(baseH<=1e-6)return result;
vec2 floored=floor(lattice),frac=lattice-floored;
ivec2 origin=ivec2(floored)+macroStart;
float best=result.rayMetres/grain.x;
bool found=false;
ivec2 lo=ivec2(-1),hi=ivec2(1);
bool varied=keys.w>=2u;
bool swept=varied||dir.z<0.6;
float substrateEnvelope=0.0;
#if defined(AIVERSE_MACRO_COMPOSITE)
float total=abs(shape.w)/grain.x;
ivec2 heightSize=textureSize(heightTex,0);
if(heightSize.x<2||heightSize.y<2||heightSize.x>512||heightSize.y>512)return result;
vec2 heightLattice=uv*vec2(heightSize);
if(!macroFinite2(heightLattice)||max(abs(heightLattice.x),abs(heightLattice.y))>=1048576.0)return result;
vec2 pitchInv=vec2(heightSize)/metric.xy;
float chartFp=max(max(length(mx),length(my)),
max(abs(uv.x*metric.x),abs(uv.y*metric.y))*0.0000002384185791015625);
float heightFade=macroBoundedHeightFade(1.0-smoothstep(0.25,1.0,chartFp*max(pitchInv.x,pitchInv.y)),
dir,abs(shape.w),pitchInv,grain.x,keys.w==10u&&shape.w<0.0);
substrateEnvelope=total*heightFade;swept=true;
#endif
float hScale=macroDenseHeightScale(keys.w,dir,baseH,substrateEnvelope);
baseH*=hScale;
if(baseH<=1e-6)return result;
float reachable=baseH;
#if defined(AIVERSE_MACRO_COMPOSITE)
reachable=min(total,substrateEnvelope*(heightRange<0.0?-1.0-heightRange:1.0)+baseH);
#endif
if(swept){
float limit=min(maxRay,reachable/dir.z);
vec2 travel=dir.xy*limit;
if(!macroFinite2(travel)||max(abs(travel.x),abs(travel.y))>64.0)return result;
float radius=keys.w==10u?1.0:0.5;
lo=ivec2(floor(min(frac,frac+travel)-radius));
hi=ivec2(floor(max(frac,frac+travel)+radius));
ivec2 span=hi-lo+ivec2(1);
if(span.x*span.y>64)return result;
}
#if defined(AIVERSE_MACRO_COMPOSITE)
vec2 projectedRay=dir.xy*min(maxRay,reachable/dir.z);
float inverseLength=1.0/max(dot(projectedRay,projectedRay),1e-20);
#endif
vec3 bestN=vec3(0.0,0.0,1.0);
ivec2 bestCell=ivec2(0);
vec2 bestLocal=vec2(0.0);
float bestFootprint=0.0,bestVisibility=0.0;
for(int y=lo.y;y<=hi.y;++y)for(int x=lo.x;x<=hi.x;++x){
ivec2 c=origin+ivec2(x,y);
if(shape.y<1.0&&macroRandom(keys.x,c,0u)>=shape.y)continue;
vec2 jitter=vec2(0.35)+0.3*
vec2(macroRandom(keys.x,c,1u),macroRandom(keys.x,c,2u));
float heightScale=1.0;
vec2 axis=vec2(1.0,0.0);
if(varied){
jitter=vec2(0.08)+0.84*vec2(macroRandom(keys.x,c,1u),macroRandom(keys.x,c,2u));
heightScale=0.55+0.45*macroRandom(keys.x,c,5u);
if(keys.w==5u)axis=vec2(1.0,0.0);
else if(keys.w==6u)axis=vec2(0.0,1.0);
else{
float angle=6.28318530718*macroRandom(keys.x,c,6u);
axis=vec2(cos(angle),sin(angle));
}
}
vec2 grainRadii=macroGrainRadii(keys.x,c,keys.w,grain,shape);
float ru=grainRadii.x,rv=grainRadii.y;
if(ru<=1e-6||rv<=1e-6)continue;
float visibleRadius=rv*(keys.w==7u?0.275:keys.w==9u?0.075:1.0);
float grainFade=macroGrainVisibility(visibleRadius,fp,dir.z,keys.w,shape.w<0.0);
if(grainFade<=0.0)continue;
if(keys.w>=4u&&keys.w<10u)jitter=macroPackedJitter(keys.x,c,grainRadii,axis);
vec2 centre=vec2(float(x),float(y))+jitter-frac;
#if defined(AIVERSE_MACRO_COMPOSITE)
vec2 nearest=projectedRay*clamp(dot(centre,projectedRay)*inverseLength,0.0,1.0);
vec2 separation=centre-nearest;
if(dot(separation,separation)>ru*ru*1.00001)continue;
#endif
float z=0.0,h=grain.w/grain.x*grainFade*heightScale*hScale;
#if defined(AIVERSE_MACRO_COMPOSITE)
if(heightFade>0.0){
float height=0.0;
vec2 centreUv=(vec2(c)+jitter)*grain.x/metric.xy;
if(!macroAnchorHeight(heightTex,centreUv,heightSize,shape.w,height))return result;
z=clamp(height*heightFade/grain.x,-total,total);
}
h=min(h,total-z);
#endif
if(h<=1e-6||z+h<=0.0)continue;
vec3 support=macroSiteNormal((vec2(c)+jitter)*grain.x/metric.xy,h);
vec2 sizeScale=macroSiteScale(support,max(ru,rv),h,keys.w);
vec3 radii=vec3(ru,rv,h);
float below=max(ru,rv)*length(support.xy)*sizeScale.y;
float originRay=(z-below)/dir.z;
if(originRay>=maxRay)continue;
vec3 local=macroSiteRotate(vec3((dir.xy*originRay-centre)/sizeScale.x,-below/sizeScale.y),support,-1.0);
vec3 travelDir=macroSiteRotate(vec3(dir.xy/sizeScale.x,dir.z/sizeScale.y),support,-1.0);
vec2 perp=vec2(-axis.y,axis.x);
vec3 q=vec3(dot(local.xy,axis),dot(local.xy,perp),local.z)/radii;
vec3 d=vec3(dot(travelDir.xy,axis),dot(travelDir.xy,perp),travelDir.z)/radii;
float localT=0.0,chord=0.0;
vec3 gradient=vec3(0.0);
if(keys.w==3u||keys.w==4u||keys.w==10u){
if(!macroFacetedExit(q,d,keys.x,c,localT,gradient,chord))continue;
}else if(keys.w==7u){
if(!macroPoreExit(q,d,localT,gradient,chord))continue;
}else if(keys.w==8u||keys.w==9u){
MacroCrystalInterval hit;
if(!macroCrystalHit(keys.w,q,d,0.0,1e20,keys.x,c,true,hit))continue;
localT=hit.hi;gradient=hit.exitNormal;chord=(hit.hi-hit.lo)*length(d);
}else{
float a=dot(d,d),b=dot(q,d),c0=dot(q,q)-1.0;
float disc=b*b-a*c0;
if(disc<0.0||a<=0.0)continue;
float root=sqrt(disc);
localT=(-b+root)/a;
chord=max(0.0,localT-max(0.0,(-b-root)/a))*sqrt(a);
}
float t=originRay+localT;
if(!(t>best&&t<maxRay))continue;
#if defined(AIVERSE_MACRO_COMPOSITE)
if(t*dir.z>total*1.000001)continue;
#endif
vec3 l=q+d*localT;
vec3 n=normalize(((keys.w==3u||keys.w==4u||keys.w==10u||keys.w==7u||keys.w==8u||keys.w==9u)?gradient:l)/radii);
if(varied)n=normalize(vec3(axis.x*n.x-axis.y*n.y,axis.y*n.x+axis.x*n.y,n.z));
if(l.z<0.0)continue;
n=macroSiteRotate(n,support,1.0);n.xy/=sizeScale.x;n.z/=sizeScale.y;n=normalize(n);
if(!macroFinite3(n)||n.z<0.0)continue;
float visibility=grainFade*macroGrainEdgeWeight(chord,visibleRadius,fp);
if(visibility<=0.0)continue;
found=true;best=t;bestVisibility=visibility;
bestN=normalize(mix(vec3(0.0,0.0,1.0),n,visibility));
result.supportTangent=support;
bestCell=c;
bestLocal=l.xy*radii.xy*grain.x;
bestFootprint=fp*grain.x/max(0.05,dot(n,dir));
}
if(found){
vec3 offset=toward*(best*grain.x);
vec3 hitPosition=position+offset;
vec4 clip=viewProj*vec4(hitPosition,1.0);
if(!macroFinite3(clip.xyz)||isnan(clip.w)||isinf(clip.w)||!(clip.w>0.0))return result;
float depth=clip.z/clip.w;
if(shape.z<0.5)depth=depth*0.5+0.5;
if(!(depth>=0.0&&depth<=baseDepth))return result;
result.position=hitPosition;
result.normal=normalize(U*bestN.x+V*bestN.y+N*bestN.z);
result.uv=uv+vec2(dot(offset,U),dot(offset,V))/metric.xy;
result.depth=depth;result.hit=true;result.grainHit=true;
result.rayMetres=best*grain.x;
result.grainCell=bestCell;result.localMetric=bestLocal;
result.localFootprint=bestFootprint;result.visibility=bestVisibility;
}
if(shadowStrength>0.0){
vec3 light=vec3(dot(sunDirection,U),dot(sunDirection,V),dot(sunDirection,N));
result.sunVisibility=macroMicroSunVisibility(frac,origin,dir,result.rayMetres/grain.x,
result.grainHit,result.grainCell,light,shadowStrength,fp,reachable,hScale,keys,grain,shape,metric
#if defined(AIVERSE_MACRO_COMPOSITE)
,heightTex,heightSize,heightFade,total
#endif
);
}
return result;
}
vec3 macroSiteShadingNormal(vec3 normal,vec4 tangent,vec3 support){
vec3 t=normalize(tangent.xyz-normal*dot(normal,tangent.xyz));
return normalize(t*support.x+cross(normal,t)*tangent.w*support.y+normal*support.z);
}
vec3 macroRotateNormal(vec3 mapped,vec3 source,vec3 grainNormal) {
vec3 k=cross(source,grainNormal);
return normalize(mapped+cross(k,mapped)+cross(k,cross(k,mapped))/
max(1.0+dot(source,grainNormal),0.01));
}
vec3 macroGrainAlbedo(vec3 base,MacroRayHit hit,vec2 du,vec2 dv,
vec4 metric,vec4 detail,uvec4 keys,vec4 pigment) {
vec3 chart=macroRefineAlbedo(base,hit.uv,du,dv,metric,detail,keys);
if(!hit.grainHit||detail.x<=0.0||pigment.x<=0.0||!macroFinite3(base)||
min(base.x,min(base.y,base.z))<0.0||
max(base.x,max(base.y,base.z))>1.0||
!macroFinite2(hit.localMetric))return chart;
uint seed=macroMix32(keys.x^macroMix32(uint(hit.grainCell.x))^
macroMix32(uint(hit.grainCell.y)^0xa942d51bu)^macroMix32(0x6d696372u));
uvec4 localKeys=keys;localKeys.x=seed;
vec3 grainField=base;
float footprint=hit.localFootprint;
if(pigment.y<1.0)
grainField=macroRefineAlbedo(base,hit.localMetric,vec2(footprint,0.0),
vec2(0.0,footprint),vec4(1.0,1.0,metric.z,metric.w),detail,localKeys);
float mono=macroHash(seed,ivec2(0),0u);
vec3 tint=mix(vec3(mono),vec3(macroHash(seed,ivec2(0),1u),
macroHash(seed,ivec2(0),2u),macroHash(seed,ivec2(0),3u)),detail.y);
vec3 grainTint=base+min(base,vec3(1.0)-base)*tint*detail.x;
return mix(chart,mix(grainField,grainTint,pigment.y),pigment.x*hit.visibility);
}
uint mgMix(uint x){x^=x>>16u;x*=0x7feb352du;x^=x>>15u;x*=0x846ca68bu;x^=x>>16u;return x;}
int mgWrap(int x,int n){return ((x%n)+n)%n;}
float mgRandom(int x,int y,int pu,int pv,uint seed,uint channel){
uint h=mgMix(seed^mgMix(uint(mgWrap(x,pu)))^mgMix(uint(mgWrap(y,pv))^0xa942d51bu)^mgMix(channel));
return float(h>>8u)*(1.0/16777215.0);
}
float mgFract(float x){return x-floor(x);}
float mgMorphField(vec2 uv,int kind,int pu,int pv,float width,float jitter,float density,uint seed,bool alongU,float fade){
float x=mgFract(uv.x)*float(pu),y=mgFract(uv.y)*float(pv);
if(fade<=0.0)return 0.0;
int ix=int(floor(x)),iy=int(floor(y));float fx=x-float(ix),fy=y-float(iy);
float mask=0.0;
if(kind==1||kind==3||kind==7){
float along=alongU?x:y,across=alongU?y:x;int row=int(floor(across));
for(int k=-1;k<=1;++k){
int r=row+k,a=alongU?0:r,b=alongU?r:0;
if(density<1.0&&mgRandom(a,b,pu,pv,seed,0u)>=density)continue;
float centre=float(r)+.5+(mgRandom(a,b,pu,pv,seed,1u)-.5)*jitter*.5;
float wave=abs(mgFract(along)-.5)*2.0;
float displacement=kind==3?.35*wave:kind==1?.12*jitter*wave:0.0;
float ridge=1.0-smoothstep(0.0,width,abs(across-centre-displacement));
if(kind==3)ridge=max(ridge,(1.0-smoothstep(0.0,width*.65,abs(across-centre+displacement)))*.75);
if(kind==7){
int seg=int(floor(along)),sx=alongU?seg:r,sy=alongU?r:seg;
float len=.24+.24*mgRandom(sx,sy,pu,pv,seed,2u);
ridge*=1.0-smoothstep(len*.65,len,abs(mgFract(along)-.5));
}
mask=max(mask,ridge);
}
}else{
float d1=10.0,d2=10.0;
int reach=(kind!=2&&kind!=4&&width+jitter*.25<.5)?0:1;
for(int dy=-reach;dy<=reach;++dy)for(int dx=-reach;dx<=reach;++dx){
int a=ix+dx,b=iy+dy;
float cx=float(dx)+.5+(mgRandom(a,b,pu,pv,seed,1u)-.5)*jitter*.5-fx;
float cy=float(dy)+.5+(mgRandom(a,b,pu,pv,seed,2u)-.5)*jitter*.5-fy;
float d=sqrt(cx*cx+cy*cy);if(d<d1){d2=d1;d1=d;}else d2=min(d2,d);
if(kind==2||kind==4)continue;
if(density<1.0&&mgRandom(a,b,pu,pv,seed,0u)>=density)continue;
float radius=width*(.6+.4*mgRandom(a,b,pu,pv,seed,3u)),q=d/radius;
float shape=kind==6?max(0.0,1.0-(abs(cx)+abs(cy))/radius):kind==5?max(0.0,1.0-q*q):sqrt(max(0.0,1.0-q*q));
mask=max(mask,shape*(.55+.45*mgRandom(a,b,pu,pv,seed,4u)));
}
if(kind==2||kind==4){
float interior=smoothstep(0.0,width,max(0.0,d2-d1));
mask=(kind==2?interior:1.0-interior)*density;
}
}
return clamp(mask*fade,0.0,1.0);
}
float mgMorph(vec2 uv,int kind,int pu,int pv,float width,float jitter,float density,uint seed,bool alongU,int resolution){
float fade=smoothstep(1.0,3.0,float(resolution)/float(max(pu,pv))*width*2.0);
return mgMorphField(uv,kind,pu,pv,width,jitter,density,seed,alongU,fade);
}
`};
