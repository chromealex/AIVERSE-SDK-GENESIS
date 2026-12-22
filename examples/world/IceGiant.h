#pragma once
// Uranus and Neptune, whose highest clouds are of methane ice: white threads 50 km and more over the deck, few and far between.
// Where they are is painted into the planet's map (tools/solar/ice.py), mixed with white. The air below is never as red as it is
// blue, so the cover is read back from the red of the map, on the ball and near the eye alike: one cloud at every distance.
//
//   ball     the cover drawn out into threads finer than the map; its shadow on the deck, away from the Sun
//   volume   the same cover as lenses of ice in the deck of kind "cirrus" of dive.json; the deck below gets its own colour back
#include "Layer.h"
#include "engine/data/Json.h"

namespace genesis::world {

struct IceLook {
    double base=0;                          // red over blue of the air in the map, linear; 0: no such clouds
    double white=.85;                       // of a closed cloud in the map, linear: CLOUD of ice.py
    double threads=1;                       // how much is drawn finer than the map
    double height=5e4;                      // of the clouds over the deck, m
    bool shadow=true;                       // false: the rings are drawn denser than they are and throw no shadow

    /// "ice" of a body's view: {"base": .42, "threads": 1, "heightKm": 50, "ringShadow": false}
    void read(const aiverse::Json& v) { base=v["base"].toDouble(); white=v["white"].toDouble(white); threads=v["threads"].toDouble(threads); height=v["heightKm"].toDouble(height/1e3)*1e3; if (v.has("ringShadow")) shadow=v["ringShadow"].boolean(); }
    aiverse::render::float4 pack(double radius) const { return {float(base),float(white),float(threads),float(height/radius)}; }

    // For the ball and the sheets, before eddies(): needs lin(), noised(), uMap and uFlat.
    static constexpr const char* kGlsl=R"(
vec3 iceAt=vec3(0.);                                       // where the map was read, for the shadow
float iceCover(vec3 c){ return clamp((c.r-uIce.x*c.b)/(uIce.y*(1.-uIce.x)),0.,1.); }
vec3 iceMap(vec3 q,float w){ q=normalize(q); float lat=asin(clamp(q.y,-1.,1.)); lat=atan(tan(lat)/(uFlat*uFlat)); return pow(textureLod(uMap,vec2(atan(-q.z,q.x)/6.2831853+.5,.5-lat/3.14159265),max(log2(w*.16*float(textureSize(uMap,0).x)),0.)).rgb,vec3(2.2)); }
float iceThreads(float c,vec3 q,float w){                  // drawn out along the wind, down to a kilometre
  if(c<.015) return 0.; float l=.011,a=.55,h=0.,sum=0.; vec3 s=vec3(1.,8.,1.);
  for(int k=0;k<8;k++){ float f=smoothstep(1.2*w,3.*w,l/4.5); if(f<=0.) break; vec4 e=noised(q*s/l,uint(601+k)); h+=(e.x*1.5+(.22-abs(e.x))*.45)*a*f; sum+=a; q+=cross(q,e.yzw)*l*.03*f; l*=.50; a*=.78; s.y=max(s.y*.80,1.8); }
  float t=c+h*uIce.z*(1.1-.5*c)*smoothstep(.0,.25,c); return mix(c,smoothstep(.06,.92,t),clamp(sum*1.4,0.,1.)); }
// q: where the eddies took the place u. The clouds go only part of the way with them, or near by they would curdle like oil on water.
vec3 iceClouds(vec3 c,vec3 q,vec3 u,float w){
  float whole=iceCover(c); vec3 air=max((c-whole*uIce.y)/max(1.-whole,.2),vec3(0.)); q=normalize(mix(u,q,.22)); iceAt=q; c=iceMap(q,w); float k=iceCover(c); if(k<=.015) return air; vec3 deck=max((c-k*uIce.y)/max(1.-k,.2),vec3(0.)); return mix(deck,uIce.y*vec3(.965,1.,1.015),iceThreads(k,q,w)); }
float iceShade(vec3 n,vec3 sun,float mu,float w){          // light left on the deck
  if(mu<=.02) return 1.; vec3 to=(sun-n*mu)*(uIce.w/max(mu,.12)); vec3 q=normalize(iceAt+to); float k=iceCover(iceMap(q,w)), here=iceCover(iceMap(iceAt,w));
  return 1.-.42*iceThreads(k,q,w)*(1.-here)*smoothstep(.02,.15,mu); }
)";
    // For the volume, before the matter: aShare.w is the base, aWell.w the white as it comes out of the sheets.
    static constexpr const char* kVolume=R"(
float iceHere=0.;
vec3 iceLean(vec3 p,float h){ return aShare.w>0.&&h>aDeck[0].x?p+(uEast*1.7+uNorth*.6)*(h-.5*(aDeck[0].x+aDeck[0].y)):p; }      // ice falls and the wind carries it off: threads lean, no curtains
vec4 icePatch(vec4 P){ iceHere=0.; if(aShare.w<=0.) return P; float k=clamp((P.r-aShare.w*P.b)/(aWell.w*(1.-aShare.w)),0.,1.); iceHere=smoothstep(.05,.85,k); vec3 usual=aWell.w*vec3(aShare.w*.70,.56,.70); P.rgb=mix(max((P.rgb-k*aWell.w)/max(1.-k,.3),usual*.4),usual,smoothstep(.35,.75,k)); return P; }      // under a closed cloud the map says nothing of the deck
float iceDeck(float g){ return aShare.w>0.?clamp(g/(aWell.w*.56),.3,1.3):1.; }          // the dark spots and the hood stay in the deck
float iceLens(float u,float big,float mid,float fine){     // threads and lenses of ice with ragged lower edges
  float v=(u-.30-.30*big-.55*(mid-.5))/(.12+.26*iceHere); return smoothstep(.12,1.5,iceHere*1.35+(mid-.5)*1.5-v*v*.8-fine*1.2)*smoothstep(0.,.12,u)*smoothstep(1.,.86,u)*1.25*smoothstep(.02,.12,iceHere); }
)";
};

} // namespace genesis::world
