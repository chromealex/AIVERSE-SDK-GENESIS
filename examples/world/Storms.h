#pragma once
// The great hurricanes of the giant planets: which they are, and how they bend the clouds of Giant.h. docs/hurricanes.md.
//
//   Eye      a hole with walls: the poles of Saturn, the cyclones round the poles of Jupiter
//   Oval     clouds that stand a little higher than the rest and turn as one: the Great Red Spot
//   Dark     a shallow clearing in the haze over darker particles of a deep layer, high white clouds over it (Neptune, Uranus)
//   Bright   high white clouds of a storm
//   Dry      gas comes down there and the clouds are gone: the hot spot the Galileo probe fell into
//   Jet      not in the list: the edge of Saturn's hexagon, for the volume alone
//   Hidden   only radio waves showed it: nothing of it is seen from above, it opens below the upper clouds
//
// Places and sizes come from "hurricanes" of examples/solar/bodies.json, each with what was measured and what is assumed.
// On the ball and its sheets stormTurn() says where the gas of a place came from and stormPaint() what it brings along; in the
// volume storm() lifts the walls, sinks the floor and clears the eye. Both turn by the same angle, at the true speed of the wind.
#include "Volume.h"

namespace genesis::world {

struct Hurricane {
    enum Kind { Eye, Oval, Dark, Bright, Hidden, Jet, Dry };
    std::string id; Kind kind=Eye;
    double lat=0, lon=0, wide=0, high=0;    // degrees, planetographic; the whole storm from west to east and from south to north, m
    double eye=0, inner=0;                  // the eye across and the second wall in it, m; 0: none
    double wall=0, depth=0;                 // how far the clouds round the eye stand over the others, how far those in it lie below, m
    double spin=0, wind=0;                  // radians the clouds are wound up by, seen from above anticlockwise; m/s at the wall
    double core=0;                          // Dark: how bright its middle is
    double shown=1;                         // how much larger the map draws it than it is
    double tint[4]{0,0,0,0};                // its colour and how much of it there is

    static bool read(const aiverse::Json& q, Hurricane& h) {
        const auto k=q["kind"].str(); h.kind=k=="oval" ? Oval : k=="dark" ? Dark : k=="bright" ? Bright : k=="hidden" ? Hidden : k=="dry" ? Dry : Eye; h.id=q["id"].str();
        const auto km=[&](const char* n) { return q.has(n) ? q[n].toDouble()*1e3 : 0; };
        h.lat=q["lat"].toDouble(); h.lon=q["lon"].toDouble(); h.wide=q["km"][0].toDouble()*1e3; h.high=q["km"][1].toDouble()*1e3; h.eye=km("eyeKm"); h.inner=km("innerKm"); h.wall=km("wallKm"); h.depth=km("depthKm");
        if (q.has("spin")) h.spin=q["spin"].toDouble();
        if (q.has("windMs")) h.wind=q["windMs"].toDouble();
        if (q.has("core")) h.core=q["core"].toDouble();
        if (q.has("shown")) h.shown=q["shown"].toDouble();
        if (q.has("tint")) for (std::size_t j=0;j<4;++j) h.tint[j]=q["tint"][j].toDouble();
        return h.wide>0 && h.high>0;
    }
    /// Radius of its walls, or of what is as good as one, m.
    double rim() const { return (eye>0 ? eye : high)/2; }
    /// Metres from the usual tops of the clouds down to the floor of the eye.
    double drop() const { return wall+depth; }
    /// How far it has turned, radians, seen from above anticlockwise.
    double turned(double seconds) const { return wind>0 ? std::copysign(std::remainder(wind/rim()*seconds,2*planet::kPi),spin) : 0; }
};

struct Storms {
    static constexpr std::size_t kMost=20;
    /// As WEATHER of kDeclare: middle and half height in radii; width over height, winding, eye over height, kind;
    /// colour; angle, second wall over eye, map over truth, core; metres: wall, depth, radius of the wall.
    struct Sky { float4 at[kMost], shape[kMost], tint[kMost], more[kMost], wall[kMost]; };
    static constexpr const char* kDeclare="vec4 uStormAt[20],uStormShape[20],uStormTint[20],uStormMore[20],uStormWall[20];";
    /// U2 of the volume: the one hurricane near by, as kNear.
    struct Near { float4 at, east, north, wall, more, tint, sun; bool within() const { return at.w>0 && wall.w<.5f && std::sqrt(at.x*at.x+at.y*at.y+at.z*at.z)*at.w<1.2f; } };      // within: the eye is walled in by it

    static Vec place(double flat, double lat, double lon) { const double k=1-flat, c=std::atan(std::tan(lat*planet::kPi/180)*k*k), a=lon*planet::kPi/180; return {std::cos(c)*std::cos(a),std::sin(c),-std::cos(c)*std::sin(a)}; }
    static Sky sky(const std::vector<Hurricane>& all, double radius, double flat) {
        Sky s{}; const std::size_t n=std::min(all.size(),kMost);
        for (std::size_t i=0;i<n;++i) {
            // The poles are nearer to the middle.
            const auto& h=all[i]; const Vec a=place(flat,h.lat,h.lon); const double y=a.y/(1-flat), here=radius/std::sqrt(a.x*a.x+y*y+a.z*a.z); s.at[i]=pack(a,h.high/2/here); s.shape[i]={float(h.wide/h.high),float(h.spin),float(h.eye/h.high),float(h.kind)};
            s.tint[i]={float(h.tint[0]),float(h.tint[1]),float(h.tint[2]),float(h.tint[3])}; s.more[i]={0,float(h.eye>0 ? h.inner/h.eye : 0),float(h.shown),float(h.core)}; s.wall[i]={float(h.wall),float(h.depth),float(h.rim()),0};
        }
        return s;
    }
    static void turn(Sky& s, const std::vector<Hurricane>& all, double seconds) { for (std::size_t i=0;i<std::min(all.size(),kMost);++i) s.more[i].x=float(all[i].turned(seconds)); }

    /// The hurricane the eye is in or next to. ground(dir): its point on the level of 1 bar, radii; e: the eye, radii; sun: unit.
    template<class Ground> static Near near(const std::vector<Hurricane>& all, const Vec& e, const Vec& sun, double radius, double flat, double seconds, Ground&& ground, double jet=0) {
        Near b{}; double best=1e30;
        for (const auto& h:all) {
            const Vec a=place(flat,h.lat,h.lon), v=(ground(a)-e)*radius; const double far=planet::length(v)/(h.high/2); if (far>best || far>8 || planet::dot(planet::normalize(e),a)<.5) continue;
            best=far; const double r=h.rim(), k=1-flat; const Vec up=planet::normalize({a.x,a.y/k/k,a.z}), east=std::fabs(up.y)>.99999 ? Vec{0,0,1} : planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east);
            b.at=pack(v,1/r); b.east=pack(east,h.wide/h.high); b.north=pack(north,h.turned(seconds)); b.wall={float(h.wall),float(h.depth),float(h.spin<0 ? -1 : 1),float(h.kind)};
            b.more={float(h.eye>0 ? h.inner/h.eye : 0),float(h.high/2/r),float(std::max(.42*h.drop(),1.2e4)/r),float(h.core)}; b.tint={float(h.tint[0]),float(h.tint[1]),float(h.tint[2]),float(h.tint[3])};
            const double c=planet::dot(sun,east), s=planet::dot(sun,north), l=std::max(std::hypot(c,s),1e-9); b.sun={float(c/l),float(s/l),float(planet::dot(sun,up)/l),float(r/radius)};
        }
        // The hexagon, when the eye is nearer to its edge than to the middle of a storm. jet: sine of its latitude.
        if (jet>0 && e.y>0) {
            const Vec a{std::sqrt(1-jet*jet),jet,0}, d=planet::normalize(e); const double ring=planet::length(ground(a))*a.x*radius, off=std::fabs(std::hypot(d.x,d.z)*planet::length(ground(d))*radius/ring-1);
            if (off<.3 && .35+off*4<best) {
                b=Near{}; b.at=pack((ground({0,1,0})-e)*radius,1/ring); b.east=pack({1,0,0},1); b.north=pack({0,0,1},0); b.wall={0,kStep,1,float(Hurricane::Jet)}; b.more={0,1,float(1.2e4/ring),0};
                const double l=std::max(std::hypot(sun.x,sun.z),1e-9); b.sun={float(sun.x/l),float(sun.z/l),float(sun.y/l),float(ring/radius)};
            }
        }
        return b;
    }
    static constexpr double kStep=1.8e4;        // how far the haze lies lower inside the hexagon, m: assumed

    /// How much higher than usual the clouds stand where the eye is, m.
    static double lift(const Near& b) {
        if (b.at.w<=0 || (b.wall.w>.5f && b.wall.w!=float(Hurricane::Dark))) return 0; const auto along=[&](const float4& a) { return -double(b.at.x*a.x+b.at.y*a.y+b.at.z*a.z)*b.at.w; };
        const double r=std::hypot(along(b.east)/b.east.w,along(b.north)), soft=b.more.z; const auto step=[](double lo, double hi, double x) { const double t=std::clamp((x-lo)/(hi-lo),0.,1.); return t*t*(3-2*t); };
        double o=1-step(1-soft,1+soft,r); if (b.more.x>0) o=o*.5+.5*(1-step(b.more.x-soft,b.more.x+soft,r));
        return b.wall.x*(1-o)*std::exp(-std::max(r-1,0.)*1.7)-b.wall.y*o;
    }

    // Shared by both: r from the middle in radii of the eye, soft: half the width of a cliff.
    static constexpr const char* kCliff=R"(
// 0 outside, 1 on the floor; with a second wall there is a terrace between the two.
float stormHole(float r,float soft,float inner){ float a=1.-smoothstep(1.-soft,1.+soft,r); return inner>0.?a*.5+.5*(1.-smoothstep(inner-soft,inner+soft,r)):a; }
// The height of the tops of the clouds over the usual one, m. W: wall x, depth y.
float stormTop(float r,float soft,float inner,vec2 W){ float o=stormHole(r,soft,inner); return W.x*(1.-o)*exp(-max(r-1.,0.)*1.7)-W.y*o; }
// Sunlight that gets over the walls. x: place in radii of the eye, h: its height, m; s: towards the sun, t: tangent of its height there; bend: eye over planet.
float stormSun(vec2 x,float h,vec2 s,float t,float R,float bend,float inner,vec2 W,float blur){ float lit=1.,r2=dot(x,x),b=dot(x,s); if(r2>=1.02||t<=-.2) return 1.;
  for(int k=0;k<2;k++){ float R1=k==0?1.:inner; if(R1<=0.||r2>=R1*R1) continue; float l=-b+sqrt(max(b*b-r2+R1*R1,0.)), top=k==0?W.x:W.x-.5*(W.x+W.y), ray=h+(l*t+.5*l*l*bend)*R; lit*=smoothstep(-blur,blur,ray-top); }
  return lit; }
)";
    // For the ball and its sheets. Wants noised(), uStorm (w: how many) and WEATHER. u: unit, from the middle of the planet; q: where the gas is looked up.
    static constexpr const char* kPaint=R"(
void stormAxes(int i,out vec3 E,out vec3 N){ vec3 A=uStormAt[i].xyz; E=abs(A.y)>.99999?vec3(0.,0.,1.):normalize(cross(vec3(0.,1.,0.),A)); N=cross(A,E); }
float stormOwn=0.;      // 1 where a spot draws its white clouds itself and the map's must stay away
// calm: 1 where nothing else may stir. dye: what the storm brings along and its share; curl: how high its clouds stand, about -1..1.
vec3 stormTurn(vec3 u,vec3 q,inout vec4 dye,inout float curl,out float calm){
  calm=stormOwn=0.; for(int i=0;i<int(uStorm.w+.5);i++){ vec4 A=uStormAt[i],B=uStormShape[i],M=uStormMore[i]; vec3 v=u-A.xyz; if(dot(v,v)>A.w*A.w*6.*max(B.x*B.x,1.)) continue; vec3 E,N; stormAxes(i,E,N);
    vec2 a=vec2(dot(v,E)/B.x,dot(v,N))/A.w; float r=length(a); if(r>2.2) continue; float in_=1.-smoothstep(.85,1.5,r),kind=B.w,side=B.y<0.?-1.:1.; if(kind>3.5&&kind<5.5) continue;
    float spin=M.x*in_,C=cos(spin),S=sin(spin); vec2 s=vec2(a.x*C+a.y*S,-a.x*S+a.y*C);                                   // turned with the wind, rigidly: s belongs to the clouds
    float t=-B.y*pow(max(1.-r/1.5,0.),1.6)*smoothstep(0.,.05,r); C=cos(t); S=sin(t); vec2 m=vec2(s.x*C-s.y*S,s.x*S+s.y*C)*mix(M.z,1.,smoothstep(.9,2.2,r))-a; q+=(E*m.x*B.x+N*m.y)*A.w; calm=max(calm,in_);
    float ang=atan(s.y,s.x),wound=side*log(max(r,.02)); vec4 n1=noised(vec3(s*9.,float(i)*7.3),uint(901)),n2=noised(vec3(cos(ang+wound*2.6)*2.6,sin(ang+wound*2.6)*2.6,r*13.),uint(902+i)); float streak=n2.x,rag=n1.x;
    if(kind<.5){ float e=B.z,x=r/max(e,1e-3)+rag*.09+streak*.16,soft=.2,hole=stormHole(x,soft,M.y),ring=smoothstep(.97,1.06,x)*(1.-smoothstep(1.06,2.1,x));
      float arm=sin(ang*2.+wound*7.)*.6+sin(ang*3.+wound*11.+rag*2.)*.4; arm*=in_*smoothstep(1.1,1.8,x);
      vec2 f=s*mix(9.,31.,.6)+vec2(n2.x,n2.y*.1)*1.1; float puffs=smoothstep(.02,.75,n1.x*.8+.55*noised(vec3(f,2.),903u).x+.35*noised(vec3(f*3.1,5.),907u).x)*(1.-smoothstep(.85,.97,x))*.75; // small clouds afloat over the dark floor
      curl+=ring*(.55+.5*streak)+arm*.40+streak*.5*in_*smoothstep(1.,1.3,x)-hole*(.75-.9*puffs-.25*streak);
      dye=mix(dye,vec4(uStormTint[i].rgb*(1.+.5*streak+1.6*puffs),1.),uStormTint[i].a*hole*(1.-.35*puffs)); dye=mix(dye,vec4(uStormTint[i].rgb,1.),uStormTint[i].a*.22*(1.-smoothstep(1.,1.6,r))*step(1.,x)); }
    else if(kind<1.5){ curl+=streak*.35*in_; dye=mix(dye,vec4(uStormTint[i].rgb*(1.+.35*streak),1.),uStormTint[i].a*(1.-smoothstep(.55,1.05,r+rag*.1))); }
    else if(kind<2.5){ float o=1.-smoothstep(.62,1.08,r+rag*.025),lump=0.; vec2 w=s*vec2(B.x,1.)+vec2(rag,n1.y*.1)*.02; for(int k=0;k<4;k++){ float f=11.*pow(2.3,float(k)); lump+=(.42-abs(noised(vec3(w*f,3.+float(k)*2.),906u+uint(k)).x)*1.5)*pow(.62,float(k)); } lump*=.55; float c=M.w*(1.-smoothstep(.14,.46,r+rag*.12)),own=min(M.w*4.,1.)*(1.-smoothstep(.55,.85,r)); stormOwn=max(stormOwn,own); c*=smoothstep(.02,.40,c-.80+lump*1.7); dye=mix(dye,vec4(mix(mix(uStormTint[i].rgb,vec3(.17,.40,.56),own*.45)*(1.+.16*streak*smoothstep(1.,.6,r)),vec3(.70,.92,.99),c),1.),max(uStormTint[i].a*o,max(c,own*1.17))); curl+=c*(.5+lump*1.6); }
    else if(kind>5.5){ float o=1.-smoothstep(.45,1.1,r+rag*.35+streak*.2); dye=mix(dye,vec4(uStormTint[i].rgb*(1.+.45*streak),1.),uStormTint[i].a*o); curl-=o*(.6+.4*streak); }
    else { float o=smoothstep(.10,.95,1.-r+n1.x*.35+noised(vec3(s*vec2(3.,5.),4.),904u).x*.6+noised(vec3(s*vec2(9.,19.),6.),905u).x*.35); dye=mix(dye,vec4(uStormTint[i].rgb,1.),uStormTint[i].a*o); curl+=o*.8; } }
  return q; }
// Where the clouds over u came from with the wind of a storm, as storm() has it. shut: 1 inside an oval, whose clouds are closed.
vec3 stormCarry(vec3 u,out float shut){ shut=0.; for(int i=0;i<int(uStorm.w+.5);i++){ vec4 A=uStormAt[i],B=uStormShape[i]; if(B.w>3.5) continue; vec3 v=u-A.xyz,E,N; if(dot(v,v)>A.w*A.w*6.*max(B.x*B.x,1.)) continue; stormAxes(i,E,N);
    vec2 a=vec2(dot(v,E)/B.x,dot(v,N)); float r=length(a)/A.w; if(r>1.5) continue; if(B.w>.5&&B.w<1.5) shut=1.-smoothstep(.85,1.1,r); float t=uStormMore[i].x*(1.-smoothstep(.85,1.5,r)),C=cos(t)-1.,S=sin(t); return u+E*(a.x*C+a.y*S)*B.x+N*(a.y*C-a.x*S); } return u; }
// The jet with six corners round Saturn's north pole, about 2900 km wide. jet: sine of its latitude.
void stormHex(vec3 u,inout vec3 q,inout vec4 dye,inout float curl,float jet){ if(jet<=0.||u.y<.85) return;
  float ro=length(u.xz),R=sqrt(1.-jet*jet),f=atan(u.z,u.x),k=abs(fract(f*.9549297)-.5)*1.0471976,g,on=smoothstep(.35,.85,ro/R)*(1.-smoothstep(1.25,1.9,ro/R)); g=mix(1.,mix(cos(k)/.9549,1.,.12),on);   // corners a little round
  float x=ro*g/R; q.xz*=g; float n=noised(vec3(u.xz/max(ro,1e-4)*7.,x*46.),911u).x,fine=noised(vec3(u.xz/max(ro,1e-4)*11.,x*150.),912u).x;      // clouds drawn out along the jet
  float jetline=exp(-pow((x-1.+n*.02)/.075,2.)),edge=exp(-pow((x-.90+n*.02)/.045,2.)),out_=exp(-pow((x-1.13)/.05,2.)),in_=1.-smoothstep(.88,1.02,x); float near_=smoothstep(.45,.9,x)*(1.-smoothstep(1.2,1.7,x));
  curl+=(n*.55+fine*.35)*near_-jetline*(.38+.5*fine)+edge*.25+out_*.22; dye=mix(dye,vec4(.30,.27,.20,1.),in_*.42*(1.-dye.a)); dye=mix(dye,vec4(.17,.125,.07,1.),jetline*.40); }
// How the walls light and shade a place of the ball. n: up there, s: towards the sun.
float stormLight(vec3 u,vec3 n,vec3 s){ float day=1.; for(int i=0;i<int(uStorm.w+.5);i++){ vec4 A=uStormAt[i],B=uStormShape[i],W=uStormWall[i]; if(B.w>.5||B.z<=0.) continue; vec3 v=u-A.xyz; float e=B.z*A.w; if(dot(v,v)>e*e*1.6) continue; vec3 E,N; stormAxes(i,E,N);
    vec2 x=vec2(dot(v,E),dot(v,N))/e,to=vec2(dot(s,E),dot(s,N)); float l=max(length(to),1e-4),r=length(x),soft=max(.42*(W.x+W.y),1.2e4)/W.z; to/=l;
    day*=mix(.42,1.,stormSun(x,stormTop(r,soft,uStormMore[i].y,W.xy),to,dot(s,A.xyz)/l,W.z,e,uStormMore[i].y,W.xy,6e3)); float cliff=smoothstep(1.-soft*1.6,1.,r)*(1.-smoothstep(1.,1.+soft*1.6,r)); day*=1.-cliff*dot(x,to)/max(r,.01)*.55; }
  return day; }
)";
    // For the volume: before what the clouds are made of. Wants uUp, uSharp, tex0 and high().
    static constexpr const char* kNear=R"(
layout(std140) uniform U2 { vec4 wAt,wEast,wNorth,wWall,wMore,wTint,wSun; };   // middle from the eye, 1/radius of the wall; axes, width over height, angle; wall, depth, sense, kind; second wall, storm over eye, softness, core
vec2 stormXY(vec3 p){ vec3 v=p-wAt.xyz; return vec2(dot(v,wEast.xyz)/wEast.w,dot(v,wNorth.xyz))*wAt.w; }
// Clouds drawn out along a wall in leaning sheets, with billows on them; what is finer than a pixel (foot, metres) is left out. x: 0..1, how far they stand out; y: the sheets alone.
vec2 stormStreak(vec2 x,float r,float h,float foot){ float fine=max(log2(foot/180.),0.),wide=max(log2(foot/480.),0.); float a=atan(x.y,x.x)*.15915494,R=1./wAt.w,lean=wWall.z*(r*1.3+h/7e5); float long_=textureLod(tex0,vec3(a*11.+lean,r*R/2.4e5,h/6.2e4),wide).a,fold=textureLod(tex0,vec3(a*47.+lean*3.,r*R/8.5e4,h/2.3e4+.37),fine).a,puff=textureLod(tex0,vec3(a*floor(2.*3.14159*R/7e4+.5),r*R/7e4,h/6e4),wide).r; return vec2(long_*.42+fold*.23+puff*.35,long_*.55+fold*.45); }
// What storm() found out besides, for the calls after it: how much the clouds are drawn out along the wind, the lane they lie in (turns, m, m), how dry it is, high clouds over the middle, how little the clouds heave by themselves, how closed they are.
float stormBand=0.,stormDry=0.,stormCore=0.,stormCalm=0.,stormFull=0.; vec3 stormLane=vec3(0.);
// p goes in as a place and comes out as where its gas is looked up. x: how much higher the clouds stand there, y: how much of the
// eye's clear air there is, z: how much of a wall, w: the sheets in it.
vec4 storm(inout vec3 p,float h){ stormBand=stormDry=stormCore=stormCalm=stormFull=0.; if(wAt.w<=0.) return vec4(0.); vec2 x=stormXY(p); float r=length(x),big=r/wMore.y; if(big>1.5&&r>3.) return vec4(0.); float in_=1.-smoothstep(.85,1.5,big),kind=wWall.w,soft=wMore.z; vec4 o=vec4(0.,0.,0.,.5); bool jet=kind>4.5&&kind<5.5,dry=kind>5.5;
  if(jet){ float f=atan(x.y,x.x),k=abs(fract(f*.9549297)-.5)*1.0471976; r*=mix(cos(k)/.9549,1.,.12); }      // as stormHex
  if(dry) soft=.22;
  if((kind<2.5||kind>3.5)&&wWall.x+wWall.y>0.){
    float w=soft*4.5+.02,cliff=dry?0.:1.-smoothstep(w*.4,w,abs(r-1.)); if(wMore.x>0.) cliff=max(cliff,1.-smoothstep(w*.4,w,abs(r-wMore.x))); vec2 n=vec2(.5); if(cliff>0.) n=stormStreak(x,r,h,length(p)*uSharp);
    float rr=r-(n.x-.5)*soft*7.*cliff,floor_=1.-smoothstep(1.-soft*2.,1.+soft,rr);
    if(kind>.5&&kind<1.5) o=vec4(wWall.x*stormHole(rr,soft,0.)-wWall.y*exp(-pow((rr-1.-soft*3.)/(soft*2.+.03),2.)),0.,cliff*.8,n.y);      // stands over a moat
    else o=vec4(stormTop(rr,soft,wMore.x,wWall.xy),floor_,cliff,n.y);
    if(kind<.5) o.x+=sin(atan(x.y,x.x)*2.-wNorth.w*2.+wWall.z*7.*log(max(r,.05)))*.16*wWall.x*in_*smoothstep(1.05,1.5,r);
    else if(kind>1.5&&kind<2.5) o.yz=vec2(o.y*.72,0.);
    else if(jet){ o*=vec4(smoothstep(.70,.95,r),.45*smoothstep(.70,.95,r),0.,1.); }
    else if(dry){ stormDry=floor_; o.y*=.8; }
    else if(kind>3.5) o*=1.-smoothstep(aDeck[2].x,aDeck[2].y+3e4,h); }
  if(kind<3.5||jet){ stormBand=jet?exp(-pow((r-1.)/.09,2.)):kind<.5?smoothstep(1.02,1.3,r)*(1.-smoothstep(.8,1.4,big)):smoothstep(.05,.30,r)*(1.-smoothstep(1.05,1.5,big));
    if(jet){ stormCalm=.85*stormBand; stormDry=max(stormDry,.42*exp(-pow((r-1.)/.022,2.))); }      // the jet keeps its lane clear
    stormLane=vec3((atan(x.y,x.x)-wNorth.w*in_)*.15915494+(jet?0.:wWall.z*.05*log(max(r,.02))),r/wAt.w,h); }
  if(kind>.5&&kind<1.5) stormFull=1.-smoothstep(.85,1.1,big);      // an oval is a closed cover of clouds
  if(kind>1.5&&kind<3.5) stormCore=kind<2.5?wMore.w*(1.-smoothstep(.12,.50,r)):.9*(1.-smoothstep(.15,1.,r));
  if(in_>0.){ float t=wNorth.w*in_,C=cos(t)-1.,S=sin(t); vec2 a=x/wAt.w; p+=wEast.xyz*(a.x*C+a.y*S)*wEast.w+wNorth.xyz*(a.y*C-a.x*S); }
  return o; }
// The wind draws the clouds of a storm out into rolls that go round its middle: big and mid are the noises the decks are made of. foot: metres of a pixel.
void stormGrain(inout float big,inout float mid,float foot){ if(stormBand<=.01) return; float R=1./wAt.w; vec3 l=stormLane;
  float a=textureLod(tex0,vec3(l.x*max(floor(6.2832*R/9e5),1.),l.y/1.5e5,l.z/1.9e5+.21),max(log2(foot/1100.),0.)).r,b=textureLod(tex0,vec3(l.x*max(floor(6.2832*R/2.4e5),2.),l.y/4.2e4,l.z/7.4e4+.53),max(log2(foot/320.),0.)).r;
  big=mix(big,a,.85*stormBand); mid=mix(mid,b,.75*stormBand); }
// High white clouds with a body: over the middle of a spot, and where the map has them in and round a storm. cover: that of the map, 0..1. Extinction per metre.
float stormIce(float h,float cover,float big,float mid,float fine){ if(wAt.w<=0.||wWall.w<1.5||wWall.w>3.5) return 0.; float env=max(stormCore,cover*.8); if(env<=.03) return 0.;
  float low=mix(aDeck[1].y,aDeck[0].x,.45)+(mid-.5)*9e3,top=mix(8e3,aDeck[0].y-low+6e3,smoothstep(.15,.85,env*.75+(big-.5)*1.3+.1)),u=(h-low)/top; if(u<=0.||u>=1.) return 0.;
  return clamp((env*.95-.66+(big-.5)*1.5+(mid-.5)*1.7+.22-u*u*.45)*3.4-fine*1.9,0.,1.)*smoothstep(0.,.10,u)*smoothstep(1.,.86,u)*1.6e-4; }
// The wall itself: solid from the haze down to the floor, torn along its sheets. h: over the usual tops there, h0: true height.
float stormWall(vec4 S,float h,float fine){ if(S.z<=0.) return 0.; float u=(h-aDeck[1].x)/(aDeck[0].x+.45*(aDeck[0].y-aDeck[0].x)-aDeck[1].x); return S.z*smoothstep(0.,.12,u)*(1.-smoothstep(.80,1.05,u+(S.w-.5)*.5))*clamp((S.w-.36)*4.5-fine*1.5+.35,.12,1.)*1.5e-4; }
vec3 stormTone(vec4 S,float h0){ vec3 t=aTint[1].rgb; float low=.5*(aDeck[2].x+aDeck[2].y)-wWall.y, up=smoothstep(0.,1.,(h0-low)/(aDeck[0].x+wWall.x-low)+(S.w-.5)*.9); return mix(aTint[2].rgb*aTint[2].rgb*.8,t*t*t*1.25,up)*(.45+.85*smoothstep(.36,.60,S.w)); }
// Sunlight in the eye: the wall's shadow falls far across its floor.
float stormShade(vec3 p,float h){ if(wAt.w<=0.||(wWall.w>.5&&(wWall.w<1.5||wWall.w>2.5))) return 1.; vec2 x=stormXY(p); if(dot(x,x)>1.1) return 1.; return stormSun(x,h-(aDeck[1].x+.6*(aDeck[1].y-aDeck[1].x)),wSun.xy,wSun.z,1./wAt.w,wSun.w,wMore.x,wWall.xy,9e3); }
// Dark spots: the particles of the deeper layers are darker. In a dry clearing one looks through a deep column of clear gas, and it is blue.
vec3 stormDark(vec3 own,vec3 p,int deck){ if(stormDry>0.) return own*mix(vec3(1.),vec3(.86,1.12,1.55),stormDry); if(wAt.w<=0.||wWall.w<1.5||wWall.w>2.5||deck<1) return own; float r=length(stormXY(p)); return own*mix(vec3(1.),wTint.rgb*1.5,(1.-smoothstep(.62,1.08,r))*min(wTint.a*1.25,1.)); }
)";
};

} // namespace genesis::world
