#pragma once
// Whirlpools in the sea of a body (planet/Vortices.h): how the engine's water is bent into them. The sea stays one water with one light, so there is no seam:
// Sea.h wraps the engine's functions by name, as it does for the surf, and this is what it wraps them with.
//   the mesh     sinks by whirlSink(), below the height of the eye's own water: Sea.h lifts the eye by the same, so that the engine sees an eye over a flat sea
//   the slopes   those of the pit and of the ridges that wind round it; the small waves are taken where the water was some seconds ago, twice, one drawing
//                fading in while the other fades out: one alone would be wound up into threads
//   the light    the far wall hides the sky and the low sun, the mirror shows it
// The numbers stand in the block of the air (Layer.h, aWhirl).
#include "../planet/Vortices.h"
#include "CloudAir.h"

namespace genesis::world {

/// The whirlpools of this moment for a body, in its axes.
struct Whirl {
    using Pool=planet::Vortex2D;
    int body=-1; Pool pool; Vec up{0,1,0}, east{0,0,1}, north{1,0,0}; double radius=1, seconds=0; std::array<planet::Eddy,Pool::kMost> all{};

    void set(int b, double r, const planet::VortexPlace& p, double gravity, double depth) {
        body=b; radius=r; pool=Pool(p,gravity,depth); up=planet::direction(p.lat,p.lon); east=planet::normalize(planet::cross(Vec{0,1,0},up)); north=planet::cross(up,east); all=pool.at(seconds);
    }
    void clear() { body=-1; }
    bool on() const { return body>=0; }
    void run(double dt) { seconds+=dt; if (on()) all=pool.at(seconds); }
    double reach() const { return pool.place().core*Pool::kReach*1.6; }
    /// Metres from the middle of the great one to a direction, along the water.
    double away(Vec dir) const { return planet::length(dir-up)*radius; }
    /// Metres the surface stands lower than the sea around, below zero.
    double heightAt(Vec dir) const { if (!on() || away(dir)>reach()) return 0; return Pool::height(all,planet::dot(dir,east)*radius,planet::dot(dir,north)*radius); }
    /// Metres a second of the water, body axes; under: metres below its surface.
    Vec flowAt(Vec dir, double under) const { if (!on() || away(dir)>reach()) return {}; const auto f=Pool::flow(all,planet::dot(dir,east)*radius,planet::dot(dir,north)*radius,under); return east*f.east+north*f.north+dir*f.up; }

    /// The numbers for the shaders. eye: metres from the middle of the body, where the sea takes it to be.
    void pack(CloudAir::Block& b, Vec eye, double drop) const {
        for (auto& v:b.whirl) v={};
        if (!on() || pool.pit()<=0 || planet::length(eye)-radius>pool.place().core*4000 || planet::length(eye-up*radius)>pool.place().core*6000+3e4) return;
        const double cycle=pool.cycle(), t=seconds/cycle;
        for (int i=0;i<Pool::kMost;++i) { const auto& e=all[std::size_t(i)]; if (e.core<=0) continue;
            b.whirl[i]=world::pack(up*radius+east*e.east+north*e.north-eye,e.core); b.whirl[4+i]={float(e.head),float(e.spin*cycle),float(std::fmod(e.spin*.23*seconds,2*planet::kPi)),float(e.white)}; }
        b.whirl[8]={float(drop),float(t-std::floor(t)),float(std::floor(t)-std::floor(t/64)*64),0};
    }

    // aWhirl[0..3]: middle of one from the eye, m, and its core; [4..7]: head, radians its middle turns in a cycle, turn of its ridges, foam; [8]: metres the eye was lifted by, part of the cycle that is gone, its number.
    /// For the vertices of the sea, after place(): each goes down with the water it stands on.
    static constexpr const char* kSink=R"(
float whirlSink_(vec3 p){ float h=aWhirl[8].x; if(aWhirl[0].w<=0.) return 0.; for(int i=0;i<4;i++){ float a=aWhirl[i].w; if(a>0.){ float q=length(p-aWhirl[i].xyz)/a; if(q<16.) h-=aWhirl[4+i].x*(1.5707963-atan(q*q))*(1.-smoothstep(10.,16.,q)); } } return h; }
#define place(x) (vPos+=up*whirlSink_(vStill),place(x))
)";
    /// For its pixels, after the engine's seaSlope(), skyAt() and the texture of its foam.
    static constexpr const char* kSurface=R"(
vec2 whirlA_=vec2(0.), whirlB_=vec2(0.), whirlAt_=vec2(0.); vec4 whirlT_=vec4(0.); float whirlMix_=0., whirlLow_=0., whirlWide_=1.;
vec2 whirlTurn_(vec2 v,float a){ float c=cos(a), s=sin(a); return vec2(c*v.x-s*v.y,s*v.x+c*v.y); }
// How much of what a ray upwards along d (east, north, up) meets is the far wall of the pit.
float whirlWall_(vec3 d){ if(whirlLow_<=.01) return 0.; float l=max(length(d.xy),1e-4), b=dot(whirlAt_,d.xy)/l, far=-b+sqrt(max(b*b+max(whirlWide_*whirlWide_-dot(whirlAt_,whirlAt_),0.),0.)); float e=whirlLow_/max(far,.05), z=d.z/l; return smoothstep(e*.65+.02,-e*.1-.02,z-e*.6)*smoothstep(0.,.25,e); }
vec4 whirlSlope_(vec2 q,float d,float pix,float open,out float foam){
  whirlMix_=0.; whirlLow_=0.; bool on=aWhirl[0].w>0.&&pix<=aWhirl[0].w*3.; int none=int(min(aWhirl[0].w,0.));      // none: zero, so that Direct3D keeps the loops as loops
  vec2 pit=vec2(0.), QA=q, QB=q; float white=0., near=0., turnA=0., turnB=0., p=aWhirl[8].y, wound=0., ridge=0.;
  for(int i=0;i<4+none&&on;i++){ vec4 W=aWhirl[i], H=aWhirl[4+i]; if(W.w<=0.) continue; vec2 v=q-seaQ(W.xyz); float r=length(v), s=r/W.w; if(s>=16.) continue;
    float s2=s*s, rim=1.-smoothstep(10.,16.,s), w=inversesqrt(1.+s2*s2)*rim; vec2 e=v/max(r,1e-4), t=vec2(-e.y,e.x);
    pit+=e*(2.*H.x*s/(W.w*(1.+s2*s2))*rim); if(i==0){ whirlLow_=H.x*max(1.5707963-atan(s2)-.27*s,0.); whirlAt_=v; whirlWide_=W.w*1.9; }
    // Where the water of this pixel was: it came round and from farther out.
    float a=-H.y*w*p, b=-H.y*w*(p<.5?p+.5:p-.5); QA+=(whirlTurn_(v,a)*(1.+.05*abs(a))-v); QB+=(whirlTurn_(v,b)*(1.+.05*abs(b))-v); turnA+=a; turnB+=b;
    // Ridges that wind round it, sharper on one side, and the foam they carry in.
    float ln=log(max(s,.04)), th=atan(v.y,v.x), sg=sign(H.y), n=noisy(ivec3(i*7,3,0),vec3(v/W.w*.9,float(i)),611u), ph=3.*th+sg*(5.2*ln+2.6*n)-H.z*3., ph2=5.*th+sg*(9.5*ln-3.8*n)-H.z*5.;
    float env=smoothstep(.10,.5,s)*exp(-s*.42)*rim, fine=smoothstep(.45,.12,pix/W.w); float c1=cos(ph), c2=cos(ph2); vec2 g1=e*(sg*5.2)+t*3., g2=e*(sg*9.5)+t*5.; float bow=min(H.x/W.w,.8);
    pit+=(g1*c1*.060+g2*c2*.022)/max(s,.3)*env*bow*fine; ridge+=(sin(ph)*.6+sin(ph2)*.4)*env*fine;
    float lane=smoothstep(.15,.95,sin(ph+1.2)+.35*sin(ph2)+.5*n), froth=smoothstep(.66,.16,s+.25*n)*.95, collar=.30*exp(-pow((s-1.15)/.6,2.)), drift=.50*lane*exp(-s*.32)*smoothstep(.2,.8,s);
    white+=(froth+collar*(.55+.75*lane)+drift+.13*exp(-s*.22))*H.w*rim*smoothstep(.0,.16,H.x/W.w+.06); near=max(near,exp(-s*.16)*rim); wound=max(wound,w); }
  if(on) whirlMix_=clamp(abs(2.*p-1.),1e-3,1.);
  // The engine's slope is called in one place, with or without a whirlpool: Direct3D builds each call of it anew, two seconds a piece.
  vec4 all=vec4(0.); foam=0.; float loud=max(open,.55*near)*(1.+.7*wound);
  for(int k=0;k<2;k++){ if(k==1&&!on) break; float f; vec4 s=seaSlope(k==0?QA:QB,d,pix*(1.+1.5*wound),loud,f); float m=k==0?1.-whirlMix_:whirlMix_; s.xy=whirlTurn_(s.xy,k==0?-turnA:-turnB); all+=s*m; foam+=f*m; }
  if(!on) return all;
  // Streaks of foam: noise in the water that is carried round, drawn out by it.
  float a0=aWhirl[0].w, st=0.; for(int k=0;k<2+none;k++){ vec2 Q=k==0?QA:QB; Q-=seaQ(aWhirl[0].xyz); int c=int(aWhirl[8].z)+(k==1&&p>=.5?1:0); float n=noisy(ivec3(3,c,0),vec3(Q/a0*1.6,.5),612u)+.6*noisy(ivec3(5,c,9),vec3(Q/a0*4.3,.5),613u)*smoothstep(.3,.1,pix/a0)+.55*noisy(ivec3(9,c,4),vec3(Q/a0*11.,.5),614u)*smoothstep(.12,.04,pix/a0);
    if(a0>60.) n+=.5*noisy(ivec3(11,c,2),vec3(Q*.045,.5),615u)*smoothstep(9.,3.,pix)+.42*noisy(ivec3(13,c,6),vec3(Q*.16,.5),616u)*smoothstep(3.,.9,pix); st+=n*(k==0?1.-whirlMix_:whirlMix_); }
  white*=clamp(.82+2.6*st+.35*ridge,.04,2.2); foam+=.92*(1.-exp(-1.35*max(white,0.)))*smoothstep(40.,8.,pix/a0);
  all.xy+=pit; vec2 off=wAt[6].xy*12.; whirlA_=QA+off; whirlB_=QB+off; if(uLost.w>.5) whirlLow_=0.; return all; }
vec3 whirlSky_(vec3 R,vec3 up,float lod){ vec3 L=skyAt(R,up,lod); if(whirlLow_<=.01) return L; float m=whirlWall_(vec3(seaQ(R),dot(R,up))); return mix(L,skyAt(up,up,4.)*vec3(.05,.13,.14)+L*.06,m); }
float whirlSun_(){ return whirlLow_<=.01?1.:1.-.92*whirlWall_(vec3(seaQ(uSun.xyz),uSun.w)); }
float whirlOpen_(){ return whirlLow_<=.01?1.:mix(1.,1./(1.+1.2*whirlLow_/whirlWide_),smoothstep(0.,.2,whirlLow_/whirlWide_)); }
vec3 whirlSkies_(float mu){ return airSky(mu)*whirlOpen_(); }
#undef airSky
#define airSky whirlSkies_
#define seaSlope(q,d,x,o,f) whirlSlope_(q,d,x,o,f)
#define skyAt(R,u,l) whirlSky_(R,u,l)
#define texture(s,u) (whirlMix_>0.?(p=whirlA_,whirlT_=texture(s,u),p=whirlB_,mix(whirlT_,texture(s,u),whirlMix_)):texture(s,u))
)";
    /// Before what others draw in this water with the engine's words.
    static constexpr const char* kPlain="\n#undef seaSlope\n#undef skyAt\n#undef texture\n";
};

} // namespace genesis::world
