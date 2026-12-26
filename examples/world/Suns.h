#pragma once
// Several suns over one ground: a planet that goes round two or three stars (`companions` of a system, docs/film-planets.md).
// Nobody pays for it until such a system is opened: only then Suns::many rises, the shaders of the air get the words below, and those
// that were made before are made anew (Layer::suns). At a world with one sun the light of the others is zero and the picture the same.
//   vec3 airUp                        upright of the place that is lit, set by a shader that knows it; without it that of the eye
//   airSky(mu), airWalk(), airMist()  as in CloudAir.h, with the light of all suns
//   airClose(r,mu), airApart(i)       the first with those that stand beside it, and whether another one stands far from it
//   airSun(r,mu)                      without SUNS_APART: the light of all of them as if it came from the first
//   #define SUNS_APART before the air: airSun() is the first sun alone, and the others are asked for one by one:
//   vec3 moreLight(vec3 p,vec3 n,vec3 up,float back,float r)   what they give to a white wall at p of the scene, with their own shadows (SUNS_SHADE)
#include "Layer.h"

namespace genesis::world {

struct Suns {
    using float4=aiverse::render::float4;
    static constexpr int kMost=2;               // beside the first
    static inline int many=0;                   // how many the shaders know, 0..kMost
    static constexpr int kSheets=14;            // their shadows: texture slots 14 and 15, those of the virtual maps, which rest meanwhile
    // The end of block U2. way: axes of the block, w angular radius; light: as aSun, w over zero: it is there. fold, map, how: its nested shadows, see SunShade::sheet().
    float4 way[kMost]{}, bright[kMost]{}, fold[kMost*3]{}, map[kMost*4]{}, how[kMost]{};
    /// The light of a frame into the block; axis: from the scene to the axes of the block. The shadows come later, from Shade.h.
    template<class Axis> void light(const Frame& f, const Axis& axis) {
        for (int i=0;i<kMost;++i) {
            if (i>=f.moreCount) { way[i]=bright[i]=how[i]={}; continue; }
            const auto& m=f.more[i]; const auto a=axis(m.way); const float k=float(3.14159265*m.power);
            way[i]={float(a.x),float(a.y),float(a.z),float(m.wide)}; bright[i]={m.colour.x*k,m.colour.y*k,m.colour.z*k,m.planet ? .5f : 1.f};
        }
    }
};

/// Block U2 with the suns at its end.
inline std::string sunsBlock() {
    std::string s=kAirBlock; const auto at=s.find("aFoot[2]; };"); s.replace(at,12,"aFoot[2],aMore[2],aMoreSun[2],aMoreFold[6],aMoreMap[8],aMoreHow[2]; };");
    return "#define SUNS "+std::to_string(Suns::many)+"\n"+s;
}

inline constexpr const char* kSunsGlsl=R"(
vec3 airUp=vec3(0.);
// How high another sun stands where the first stands at mu. From orbit the upright of the eye says nothing of a far place: there both are taken as one.
float moreMu(int i,float mu){ if(dot(airUp,airUp)>0.) return dot(airUp,aMore[i].xyz); float r=length(aEye.xyz); return clamp(mu+dot(aEye.xyz/r,aMore[i].xyz-aTo.xyz)*exp(-max(r-aSize.x,0.)/1e5),-1.,1.); }
// Below the horizon airTrans() still tells the red of a sunset: a sun that has set gives none.
vec3 moreSun(int i,float r,float mu){ float dip=sqrt(max(1.-aSize.x*aSize.x/(r*r),0.)); return aMoreSun[i].rgb*(aRay.x+aLost.x>0.?airTrans(r,mu):vec3(1.))*smoothstep(-.012,.004,mu+dip); }
// A sun that stands far from the first in the sky lights other places than it: what is lit along one way only (clouds, the sea from orbit) asks for it by itself.
// airClose(): the first with those beside it. Both want airUp.
bool airApart(int i){ return aMoreSun[i].w>0.&&dot(aMore[i].xyz,aTo.xyz)<.9; }
vec3 airClose(float r,float mu){ vec3 l=aSun.rgb*airTrans(r,mu); for(int i=0;i<SUNS;i++) if(aMoreSun[i].w>0.&&!airApart(i)) l+=moreSun(i,r,moreMu(i,mu)); return l; }
vec3 airWarm(vec3 l){ return mix(vec3(dot(l,vec3(.3,.5,.2))),l,.62); }
)";

/// The functions of the air for several suns: made from the text for one, so that both stay the same air.
inline std::string sunsAir(std::string s) {
    const auto put=[&](std::string_view from, std::string_view to) { const auto at=s.find(from); if (at==std::string::npos) { s+="\n#error Suns.h does not know the air any more\n"; return; } s.replace(at,from.size(),to); };
    put("vec3 airSun(float r,float mu){ return aSun.rgb*airTrans(r,mu); }",std::string(kSunsGlsl)+R"(
vec3 airSun(float r,float mu){ vec3 l=aSun.rgb*airTrans(r,mu);
#ifndef SUNS_APART
  for(int i=0;i<SUNS;i++) if(aMoreSun[i].w>0.) l+=moreSun(i,r,moreMu(i,mu));
#endif
  return l; })");
    // The sheet of the sky was drawn in the colour of the first sun; at night it holds the light of the stars, which is there once.
    put("vec3 airSky(float mu){ return textureLod(AIR_SKY,vec2(mu*.5+.5,0.),0.).rgb",R"(vec3 airSky(float mu){ vec3 more=vec3(0.);
  for(int i=0;i<SUNS;i++) if(aMoreSun[i].w>0.) more+=max(textureLod(AIR_SKY,vec2(moreMu(i,mu)*.5+.5,0.),0.).rgb-vec3(.0022,.0028,.004),0.)*aMoreSun[i].rgb/max(aSun.rgb,vec3(1e-6));
  return more+textureLod(AIR_SKY,vec2(mu*.5+.5,0.),0.).rgb)");
    put("float pr=airPhR(c);",R"(float pr=airPhR(c);
  vec3 pmk[SUNS]; float prk[SUNS]; for(int k=0;k<SUNS;k++){ float ck=dot(d,aMore[k].xyz); pmk[k]=aSun.w>0.?airPhD(ck):vec3(airPhM(ck)); prk[k]=airPhR(ck); })");
    put("*airMulti(r,mu); L+=",R"(*airMulti(r,mu); S*=aSun.rgb;
    for(int k=0;k<SUNS;k++) if(aMoreSun[k].w>0.){ float m=dot(x,aMore[k].xyz)/r; S+=aMoreSun[k].rgb*((aRay.rgb*q.x*prk[k]+aHaze.rgb*q.y*pmk[k])*airTrans(r,m)+(aRay.rgb*q.x+aHaze.rgb*q.y)*airMulti(r,m)); }
    L+=)");
    put("  L*=aSun.rgb; }","  }");
    put("vec3 sun=airSun(max(r,aSize.x),mu)*max(mu+.02,0.)*aMist.w;","vec3 sun=aSun.rgb*airTrans(max(r,aSize.x),mu)*max(mu+.02,0.)*aMist.w, ahead=vec3(0.); for(int i=0;i<SUNS;i++) if(aMoreSun[i].w>0.){ float m=dot(aEye.xyz,aMore[i].xyz)/r; vec3 l=moreSun(i,max(r,aSize.x),m); sun+=l*max(m+.02,0.)*aMist.w; ahead+=l*airPhM(dot(d,aMore[i].xyz)); }");
    put("airSun(max(r,aSize.x),mu)*aMist.w*aMist.w*airPhM(dot(d,aTo.xyz))*.35","(aSun.rgb*airTrans(max(r,aSize.x),mu)*airPhM(dot(d,aTo.xyz))+ahead)*aMist.w*aMist.w*.35");
    return s;
}

/// Shadows of the others, for a shader with SUNS_APART, kShadowGlsl and slots 14 and 15; empty while there is one sun. The maps are nested as those of
/// the first (Shade.h), the half shadow as wide as the disc of each. unit: metres in a unit of the scene, words of that shader.
inline std::string sunsShade(const std::string& unit) {
    if (!Suns::many) return {};
    std::string all="uniform highp sampler2D tex14; uniform highp sampler2D tex15;\n";
    for (int i=0;i<Suns::many;++i) {
        std::string s=R"(
float moreCompare@(vec2 p,float d,ivec2 lo,ivec2 hi){ vec2 f=fract(p); ivec2 a=ivec2(floor(p));
  vec4 s=vec4(texelFetch(SHEET,clamp(a,lo,hi),0).r,texelFetch(SHEET,clamp(a+ivec2(1,0),lo,hi),0).r,texelFetch(SHEET,clamp(a+ivec2(0,1),lo,hi),0).r,texelFetch(SHEET,clamp(a+ivec2(1),lo,hi),0).r); s=step(vec4(d),s); return mix(mix(s.x,s.y,f.x),mix(s.z,s.w,f.x),f.y); }
#ifdef SHADE_WIDE
float moreSoft@(vec2 m,float d,float texel,float deep,ivec2 lo,ivec2 hi,float hard){
  float turn=6.2831853*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(0.06711056,0.00583715)))+.37),way=0.,met=0.,lean=texel/(aMore[@].w*deep);
  for(int j=0;j<8;++j){ float r=(float(j)+.6)*(SHADE_WIDE/8.),a=turn+float(j)*2.3999632,s=texelFetch(SHEET,clamp(ivec2(floor(m+.5+r*vec2(cos(a),sin(a)))),lo,hi),0).r,h=d-s; if(h>r*lean*.7){ way+=h; met+=1.; } }
  if(met<.5||(met>7.5&&hard<.01)) return hard; float wide=min(way/met/lean,SHADE_WIDE); if(wide<1.5) return hard; float lit=0.;
  for(int j=0;j<12;++j){ float r=sqrt((float(j)+.5)/12.)*wide,a=turn+float(j)*2.3999632; lit+=moreCompare@(m+r*vec2(cos(a),sin(a)),d-r*lean*.35,lo,hi); }
  return mix(hard,lit/12.,smoothstep(1.5,3.,wide)); }
#endif
float moreShade@(vec3 p,vec3 n,float off){
  vec4 how=aMoreHow[@]; if(how.x<.5) return 1.; float k=.5+2.*(1.-clamp(dot(n,aMore[@].xyz),0.,1.)),sum=0.,left=1.; ivec2 side=textureSize(SHEET,0)/2; int c=int(how.x+.5);
  for(int i=0;i<c;++i){ vec4 l=aMoreMap[@*4+i]; vec3 s=p+n*off*k*how.y/l.z; vec2 at=(vec2(dot(aMoreFold[@*3].xyz,s),dot(aMoreFold[@*3+1].xyz,s))-l.xy)*l.z; float e=max(abs(at.x),abs(at.y)),d=dot(aMoreFold[@*3+2].xyz,s)+aMoreFold[@*3+2].w; if(e>=.97) continue;
    float w=left*(1.-smoothstep(.84,.96,e)),lit=1.;
    if(d<1.){ if(aMoreMap[@*4].w>.5) at.y=-at.y; ivec2 lo=ivec2(i&1,i>>1)*side; vec2 m=vec2(lo)+(at*.5+.5)*vec2(side)-.5; lit=0.; for(int j=0;j<SHADE_TAPS;++j) lit+=moreCompare@(m+SHADE_AT(j),d,lo,lo+side-1)/float(SHADE_TAPS);
#ifdef SHADE_WIDE
      float texel=2./(l.z*float(side.x)); if(texel<how.z*aMore[@].w*how.w) lit=moreSoft@(m,d,texel,how.z,lo,lo+side-1,lit);
#endif
    }
    sum+=w*lit; left-=w; if(left<.01) break; }
  return sum+left; }
)";
        const auto swap=[&](std::string_view from, const std::string& to) { for (auto at=s.find(from);at!=std::string::npos;at=s.find(from,at+to.size())) s.replace(at,from.size(),to); };
        swap("@",std::to_string(i)); swap("SHEET","tex"+std::to_string(Suns::kSheets+i)); all+=s;
    }
    all+=R"(
// What lit ground of the same colour throws into a slope: the plain before it, and the slopes across that look at a low sun.
vec3 thrown(vec3 base,vec3 n,vec3 up,vec3 to,vec3 light){ float mu=dot(up,to),low=max(mu,0.); vec3 side=to-up*mu; side/=max(length(side),.05);
  return base*light*smoothstep(-.02,.05,mu)*(low*(.5-.5*dot(n,up))+.16*(1.-low)*max(-dot(n,side),0.)); }
// up: the side of the surface, for the step off it; whether a sun has risen the place itself tells, a stone's own side does not.
// back: 1 where dust without air throws the light back the way it came. v: towards the eye.
vec3 moreLight(vec3 p,vec3 n,vec3 up,vec3 v,float back,float off,float grain){ vec3 sum=vec3(0.),here=p*UNIT+aEye.xyz; float r=max(length(here),aSize.x),nv=max(dot(n,v),0.);
  for(int i=0;i<SUNS;i++){ if(aMoreSun[i].w<=0.) continue; float mu=dot(normalize(here),aMore[i].xyz),nl=max(dot(n,aMore[i].xyz),0.),k=mix(nl,2.*nl/(nl+nv+.05),back)*smoothstep(-.02,.05,mu)*grain; if(k<=0.) continue;
    sum+=moreSun(i,r,mu)*.31830989*k*mix(SHADES,1.,.72*aCave.z); }
#ifdef AIR_ROOF
  if(aRoofMap.x>0.){ vec2 o=cloudOpen(p*aRoof.w); sum*=o.x+o.y; }
#endif
  return sum; }
// Their glitter on water, as glint() of Ground.h.
vec3 moreShine(vec3 p,vec3 n,vec3 v,float rough){ vec3 sum=vec3(0.),here=p*UNIT+aEye.xyz; float r=max(length(here),aSize.x),nv=max(dot(n,v),.03),a2=rough*rough*rough*rough;
  for(int i=0;i<SUNS;i++){ if(aMoreSun[i].w<=0.) continue; vec3 h=normalize(v+aMore[i].xyz); float nl=max(dot(n,aMore[i].xyz),0.),nh=max(dot(n,h),0.),d=nh*nh*(a2-1.)+1.; if(nl<=0.) continue;
    sum+=moreSun(i,r,dot(normalize(here),aMore[i].xyz))*.31830989*(.02+.98*pow(1.-max(dot(h,v),0.),5.))*a2/(d*d*4.*max(nv,nl)+1e-5)*nl; }
  return sum; }
)";
    const auto swap=[&](std::string_view from, const std::string& to) { for (auto at=all.find(from);at!=std::string::npos;at=all.find(from,at+to.size())) all.replace(at,from.size(),to); };
    swap("UNIT",unit); swap("SHADES",Suns::many>1 ? "(i==0?moreShade0(p,up,off):moreShade1(p,up,off))" : "moreShade0(p,up,off)");
    return all;
}

} // namespace genesis::world
