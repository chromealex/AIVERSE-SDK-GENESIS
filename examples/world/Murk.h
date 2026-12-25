#pragma once
// What floats in water that is not clear, near the eye: grains and flocs of silt, threads and torn blades of algae, fibres and bits of leaves of
// peat water. Undersea.h draws it over the picture, in the light of the day and of the lamp; how far one sees and which colour the water
// has is the sea's own affair (Sea.h), here is only what drifts in it.
//
//   undersea.murk({.8,.9,.1,.1});      // a silty river: one sees .8 m, nearly all of what floats is silt
//
// The pieces stand in a box of kMurkBox metres, most in smaller ones, that repeat around the eye, so they stay behind as one swims on. How many there are follows
// from how far one sees: matter in the water is what takes the sight.
#include <algorithm>
#include <cmath>

namespace genesis::world {

/// The water at a place. sight: how far one sees, m; the others 0..1: how much of what clouds it is silt, algae, peat.
struct Murk {
    double sight=40, silt=0, algae=0, peat=0;
    /// The same with the three shares as parts of one whole.
    Murk whole() const { const double all=silt+algae+peat; return all>0 ? Murk{sight,silt/all,algae/all,peat/all} : *this; }
    /// Share of the pieces that are there: all where one sees a metre and less, none past forty.
    double dense() const {
        const double most=std::clamp((silt+algae+peat)*8,0.,1.), t=std::clamp((40-sight)/25,0.,1.);
        return most*t*t*(3-2*t)*std::min(1.,std::pow(1.2/std::max(sight,.2),.75));
    }
};

inline constexpr double kMurkBox=4;      // m

// lMurk: sight, silt, algae, peat; lLitter: where the box stands, share that is there.
inline constexpr const char* kMurkVertex=R"(
out vec2 vQ; flat out vec4 vAt; flat out vec4 vHow; flat out vec4 vKind; flat out vec3 vN;
void main(){ int id=gl_VertexID/6, c=gl_VertexID%6, k=id&15; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.);
  vec3 r=h3(hsh(ivec3(id,13,9),41u)), s=h3(hsh(ivec3(id,4,37),43u)), w=h3(hsh(ivec3(id,29,6),47u)), up=normalize(lUp.xyz); float time=lUnit.z, B=(id>>4&7)==0?4.:(id>>4&7)<4?2.:.8, tiny=B<1.?1.:0.;      // most of them close by; half at arm's length, for water in which one sees no farther
  float silt=lMurk.y, algae=lMurk.z, peat=lMurk.w, kind=k<12?0.:k<14?1.:s.z*(algae+peat)<algae?2.:3., there=kind<.5?silt+.35*algae+.3*peat:kind<1.5?.75*silt+.6*algae+.35*peat:max(max(algae,peat),.45*silt*step(1e-4,algae+peat));
  gl_Position=vec4(0.,0.,-9.,1.); vQ=q; vAt=vHow=vKind=vec4(0.); vN=up; if(w.z>=lLitter.w*min(there,1.)*mix(1.,smoothstep(4.,1.2,lMurk.x),tiny)) return;
  // Where nothing grows, no threads and leaves come with the silt. It sinks slowly, turns, and all of it goes to and fro with the swell.
  float fall=kind<.5?.0006:kind<1.5?.0025:.001; vec3 p=(fract(r-lLitter.xyz*(4./B)-up*(fall*time/B)+vec3(sin(time*.21+s.x*40.),cos(time*.17+s.y*17.),cos(time*.13+s.x*31.))*.006)-.5)*B; p+=lFlow.xyz*lFlow.w*.035*sin(time*.75+s.y*.6);
  float d=length(p), a=s.x, half_=kind<.5?.0003+.0011*a*a*a:kind<1.5?.0012+.0055*a*a*a:kind<2.5?.004+.022*a*a*a:.003+.020*a*a*a, near=smoothstep(.9,.18,d)*(1.-.75*tiny); half_*=1.-.5*tiny;
  float edge=smoothstep(mix(.12,.09,tiny),mix(.30,.17,tiny),d)*smoothstep(B*.5,B*.36,d); if(edge<=0.||dot(p,up)>lUp.w-.02) return;
  vec2 px=vec2(length(vec3(lClip[0][0],lClip[1][0],lClip[2][0])),length(vec3(lClip[0][1],lClip[1][1],lClip[2][1])));
  float soft=near*.0022, least=d*.0011, full=max(half_+soft,least), al=edge*min(1.,(half_*half_)/(full*full)*(1.+near*2.)); vec3 n=normalize(-p);
  if(kind<1.5){ vec4 g=lClip*vec4(p/lUnit.x,1.); float t=time*(.1+.3*w.x)*(w.y>.5?1.:-1.)+w.x*6.28; vQ=q; g.xy+=q*px*full/lUnit.x; gl_Position=g; vN=vec3(sin(t),cos(t),0.); }
  else {
    float t=time*(.12+.35*w.x)*(w.y>.5?1.:-1.)+w.x*6.28; vec3 X=normalize(w*2.-1.+vec3(.01,.02,.03)), Z=normalize(cross(X,s*2.-1.+vec3(.03,.01,.02))), Y=cross(Z,X); vec3 U=X*cos(t)+Z*sin(t); n=cross(U,Y); if(dot(n,p)>0.) n=-n;
    float slim=fract(w.x*9.7)<.55?.30:.75; float grow=full/half_; al=edge*min(1.,1.2/grow); gl_Position=lClip*vec4((p+U*q.x*full+Y*q.y*(half_*slim+full-half_))/lUnit.x,1.); vN=n; vKind.w=slim; }
  vAt=vec4(p,al); vHow=vec4(a,w.x,w.y,s.y); vKind.xyz=vec3(kind,clamp(soft/half_,0.,1.),(half_/max(least,1e-6))); }
)";

inline constexpr const char* kMurk=R"(
in vec2 vQ; flat in vec4 vAt; flat in vec4 vHow; flat in vec4 vKind; flat in vec3 vN;
float bitN(vec2 p){ vec2 i=floor(p), u=p-i; u=u*u*(3.-2.*u); vec4 h=fract(sin(vec4(dot(i,vec2(127.1,311.7)),dot(i+vec2(1.,0.),vec2(127.1,311.7)),dot(i+vec2(0.,1.),vec2(127.1,311.7)),dot(i+1.,vec2(127.1,311.7))))*4375.85); return mix(mix(h.x,h.y,u.x),mix(h.z,h.w,u.x),u.y); }
void main(){ float kind=vKind.x, r=length(vQ), blur=max(vKind.y,.02), al=vAt.w, d=length(vAt.xyz), through=0.; vec3 alb; vec2 q=vQ, seed=vHow.yz*57.;
  if(dot(vAt.xyz,uUp.xyz)>uKd.w) discard;
  vec3 mud=mix(vec3(.36,.29,.19),vec3(.20,.24,.10),clamp(lMurk.z/(lMurk.y+lMurk.z+lMurk.w+.01),0.,1.)); mud=mix(mud,vec3(.20,.12,.06),clamp(lMurk.w/(lMurk.y+lMurk.z+lMurk.w+.01),0.,1.)*.8);
  if(kind<.5){ if(r>1.) discard; al*=smoothstep(1.,max(.55-blur,.0),r); alb=mud*(.7+.8*vHow.z); }
  else if(kind<1.5){ q=mat2(vN.y,vN.x,-vN.x,vN.y)*q; float n=bitN(q*2.3+seed)*.6+bitN(q*5.7+seed*1.7)*.3+bitN(q*13.+seed)*.1, e=r*(.62+.75*n)+.14; al*=smoothstep(1.,.62-.5*blur,e)*(.30+.65*bitN(q*4.+seed*2.3)); alb=mix(mud,vec3(.40,.38,.30),.35)*(.65+.7*n); through=.4; }     // a floc is mostly water
  else { float bend=vHow.w*2.-1., slim=fract(vHow.y*9.7)<.55?1.:0., n=bitN(q*3.+seed), m=bitN(q*9.+seed*1.3), w;
    if(slim>.5){ float y=q.y-bend*.62*(1.-q.x*q.x)+.10*sin(q.x*7.+seed.x)+.31*bend; w=(kind<2.5?.20:.13)*(.55+.9*n)*smoothstep(1.,.75,abs(q.x)); al*=smoothstep(w+.05+blur*.5,max(w-.05-blur*.3,0.),abs(y)); }
    else { float e=length(q*vec2(1.,1.15))*(.70+.62*n+.16*m); al*=smoothstep(.95+.2*blur,.86-.5*blur,e)*(1.-.85*smoothstep(.70,.78,m)*step(.45,vHow.z)); }
    float vein=smoothstep(.07,.0,abs(q.y+.12*bend*q.x)) + .5*smoothstep(.12,.0,abs(fract(q.x*3.5+abs(q.y)*2.2)-.5)*.6);
    alb=kind<2.5?mix(vec3(.045,.10,.018),vec3(.12,.165,.035),vHow.y*.7+.4*m)*(1.+.25*vein):mix(vec3(.055,.034,.020),vec3(.17,.10,.045),vHow.y*.8*m+.1)*(1.+.5*vein*(1.-slim)); through=kind<2.5?.45:.25; }
  if(al<.004) discard; vec3 up=uUp.xyz, V=-vAt.xyz/max(d,1e-4), l, I=lampOn(vAt.xyz,l), eye=eyeAt(), day=dayAt(vAt.xyz)*eye, N=kind<1.5?V:vN, lost=exp(-uLost.rgb*d);
  float face=kind<1.5?.75:.35+.65*abs(dot(N,up)), lampFace=kind<1.5?.7:mix(.25,1.,abs(dot(N,l)));
  alb*=mix(.55,1.5,fract(vHow.w*13.7+vHow.x*5.1));
  vec3 c=(alb*day*.3183*face*(1.+.6*through)+alb*I*lampSees(vAt.xyz)*lampFace*.3183)*lost+waterGlow(-V,d,uKd.w,up,daylight(uA.w,uSun.w))*eye;
  o=vec4(rtsEncodeScene(c)*al,al); }
)";

} // namespace genesis::world
