#pragma once
// Close pairs in which one star pours its gas over the other: the stream from the neck between them, the disc it feeds, the hot spot where it
// strikes, and where there is no room for a disc the place on the star it falls upon. SS Cygni, T Coronae Borealis, Beta Lyrae, Algol, HM Cancri.
// The layer belongs to the star that gains; both stars themselves are drawn by StarBody, the giving one as a drop (StarBody::partner).
//
// The way of the stream is calculated: gas let go at the neck of the pair and falling under the pull of both stars in the axes that turn
// with them (Lubow & Shu 1975). Sizes and heats of discs come from suns.json; the threads of the gas are drawn. docs/odd-stars.md.
//
//   layer.add(body, spec);  layer.partner(body, to, up, metres) every frame: the way to the giving star, the axis of the orbit, how far
#include "Volume.h"
#include <map>
#include <numbers>

namespace genesis::world {

struct PairSpec {
    double radius=5.9e6;            // of the star that gains, m
    double q=.63;                   // mass of the giving star over that of the gaining one
    double disc=0;                  // outer radius, m; 0: none, the stream strikes the star
    double inner=0;                 // m; 0: down to the star
    double high=.05;                // half thickness of the rim over the radius
    double hot=20000, cool=5000, spot=11000, gas=5500;      // K: innermost, rim, where the stream strikes, the gas at the neck
    double wide=.030;               // half width of the stream at the neck, distances between the stars
    double rich=1;                  // how thick the stream is
    std::uint32_t seed=1;
};
struct PairQuality { int march=30; static PairQuality phone() { return {16}; } };

/// The fall of the gas in the axes that turn with the pair: the gaining star at zero, the giving one at x=1, y the axis of the orbit.
struct Stream {
    static constexpr int kMost=20;
    std::array<Vec,kMost> at{}; std::array<double,kMost> wide{}; int count=0; double end=0;      // end: azimuth where it strikes, radians
    /// stop: the disc or the star, distances between the two.
    static Stream fall(double q, double stop, double wide) {
        const double a=1/(1+q), b=q/(1+q); double lo=.02, hi=.98;
        for (int i=0;i<60;++i) { const double x=(lo+hi)/2, g=-a/(x*x)+b/((1-x)*(1-x))+(x-b); (g<0 ? lo : hi)=x; }     // the neck: nothing pulls there
        Vec p{lo-.004,0,0}, v{-.02,0,0}; const Vec to{1,0,0}, mid{b,0,0}, up{0,1,0};
        const auto pull=[&](Vec x, Vec u) { const double r=length(x), s=length(x-to); return x*(-a/(r*r*r))+(x-to)*(-b/(s*s*s))+(x-mid)-cross(up,u)*2; };
        std::vector<Vec> way{Vec{lo+.07,0,0},p}; double r=length(p), least=r;
        for (int i=0;i<200000 && r>stop && r<least+.02;++i) {
            const double h=.004*std::min(r,.25)/std::max(length(v),.05)*4; const Vec k1=pull(p,v), pm=p+v*(h/2), vm=v+k1*(h/2), k2=pull(pm,vm); p=p+vm*h; v=v+k2*h; r=length(p); least=std::min(least,r); if (length(p-way.back())>.002) way.push_back(p);
        }
        way.push_back(p); std::vector<double> sum{0}; for (std::size_t i=1;i<way.size();++i) sum.push_back(sum.back()+length(way[i]-way[i-1]));
        Stream s; s.count=kMost; std::size_t j=0;
        for (int i=0;i<kMost;++i) { const double l=sum.back()*std::pow(double(i)/(kMost-1),.9); while (j+2<way.size() && sum[j+1]<l) ++j; const double w=std::clamp((l-sum[j])/std::max(sum[j+1]-sum[j],1e-12),0.,1.); const Vec& x=way[j]; s.at[std::size_t(i)]=x+(way[j+1]-x)*w; s.wide[std::size_t(i)]=wide*std::lerp(1.,.42,std::min(double(i)/(kMost-1)*1.3,1.)); }
        s.end=std::atan2(-p.z,p.x); return s;
    }
};

class Pairs final : public Layer {
public:
    explicit Pairs(PairQuality q={}) : quality_(q) {}
    const char* name() const override { return "pairs"; }
    static constexpr double kTurn=26;           // seconds here in which the rim of a disc goes round once

    bool init(gfx::Device& dev) override {
        const std::string head="#define MARCH "+std::to_string(quality_.march)+"\n"+kPlaceGlsl+kBlocks+kLensGlsl+kShared;
        ok_=disc_.init(dev,"disc of a pair",{head+kDisc,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true,true}) &&
            stream_.init(dev,"stream of a pair",{head+kStream,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true}) && noise_.init(dev,64);
        if (!ok_) error_="pairs: "+disc_.error()+stream_.error()+noise_.error()+std::string(dev.lastError());
        return ok_;
    }
    void add(int body, const PairSpec& s) { Pair q; q.spec=s; pairs_[body]=q; }
    void remove(int body) { pairs_.erase(body); }
    /// to, up: unit vectors in the axes of the gaining star; metres: between the two.
    void partner(int body, Vec to, Vec up, double metres) {
        const auto i=pairs_.find(body); if (i==pairs_.end()) return; Pair& p=i->second; p.y=normalize(up); p.x=normalize(to-p.y*dot(to,p.y)); p.z=cross(p.x,p.y);
        if (std::fabs(metres/std::max(p.apart,1.)-1)>.01) { p.apart=metres; p.way=Stream::fall(p.spec.q,(p.spec.disc>0 ? p.spec.disc*.93 : p.spec.radius)/metres,p.spec.wide); }
    }
    const Stream* stream(int body) const { const auto i=pairs_.find(body); return i==pairs_.end() ? nullptr : &i->second.way; }
    /// How many times faster than in nature the gas runs: the rim of the disc, or a stone at the star where there is none.
    double pace(int body) const { const auto i=pairs_.find(body); if (i==pairs_.end() || i->second.apart<=0) return 1; const Pair& p=i->second; return rimTurn(p)*p.period/kTurn; }
    /// Seconds of one turn of the pair, for pace().
    void period(int body, double seconds) { const auto i=pairs_.find(body); if (i!=pairs_.end()) i->second.period=seconds; }
    void exposure(float e) { exposure_=e; }
    void instant(bool on) { instant_=on; }
    void run(double seconds) { ahead_=seconds; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        const auto i=pairs_.find(f.body); if (!ok_ || i==pairs_.end() || !seen(i->second,f)) return;
        asked_=true; ready_=noise_.step(dev,instant_ ? 1<<30 : 6); Pair& s=i->second; s.age+=std::min(double(f.dt),.1)+std::exchange(ahead_,0); block(s,f);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const auto i=pairs_.find(f.body); if (!ok_ || !ready_ || i==pairs_.end() || !seen(i->second,f)) return;
        const Lens l=Lens::of(f); View v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z); v.more={2*l.wide[1]/float(f.height),float(std::fmod(double(++tick_)*.61803399,1.)),0,0};
        const auto one=[&](const Program& p) { p.use(dev); dev.setTexture(0,noise_.body()); dev.setTexture(1,noise_.soft()); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(3,&i->second.block,sizeof(Block)); dev.draw(3); };
        if (i->second.spec.disc>0) one(disc_);
        one(stream_);
    }
    double ready() const override { return std::exchange(asked_,false) ? noise_.share() : 1; }
    const std::string& error() const { return error_; }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); disc_.shutdown(dev); stream_.shutdown(dev); pairs_.clear(); ok_=ready_=false; }

private:
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };
    struct Block { float4 x, y, z, eye, disc, heat, time, more, way[Stream::kMost]; };      // as kBlocks
    struct Pair { PairSpec spec; Block block{}; Stream way; Vec x{1,0,0}, y{0,1,0}, z{0,0,1}; double apart=0, period=0, age=0; };
    static double rimTurn(const Pair& p) { const double r=(p.spec.disc>0 ? p.spec.disc : p.spec.radius)/p.apart; return std::sqrt(r*r*r*(1+p.spec.q)); }     // turns of the pair
    static bool seen(const Pair& p, const Frame& f) { return p.apart>0 && p.apart/std::max(length(f.eye),1.)*f.height/(2*std::tan(f.camera.fovY*.5))>2; }
    void block(Pair& s, const Frame& f) const {
        const auto& q=s.spec; Block& b=s.block; const double a=s.apart; const auto turn=[](double v) { return float(v-std::floor(v)); };
        b.x=pack(s.x); b.y=pack(s.y); b.z=pack(s.z); b.eye={float(dot(f.eye,s.x)/a),float(dot(f.eye,s.y)/a),float(dot(f.eye,s.z)/a),float(a)};
        b.disc={float(std::max(q.inner,q.radius)/a),float(q.disc/a),float(q.high*q.disc/a),float(s.way.end)};
        b.heat={float(q.hot),float(q.cool),float(q.spot),exposure_*.13f}; b.time={turn(s.age/9),turn(s.age/7),turn(s.age/60),float(q.seed%31)*.217f};
        b.more={float(s.way.count),float(q.gas),float(q.rich),float(q.radius/a)};
        for (int i=0;i<Stream::kMost;++i) b.way[i]=pack(s.way.at[std::size_t(i)],s.way.wide[std::size_t(i)]);
    }
    PairQuality quality_; bool ok_=false, ready_=false, instant_=false; mutable bool asked_=false; float exposure_=1; double ahead_=0; std::uint32_t tick_=0;
    std::string error_; std::map<int,Pair> pairs_; Noise noise_; Program disc_, stream_;

    static constexpr const char* kBlocks=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
layout(std140) uniform U3 {     // lengths in distances between the two stars
  vec4 pX,pY,pZ;   // axes of the pair: to the giving star, of the orbit, across
  vec4 pEye;       // from the gaining star; metres in that distance
  vec4 pDisc;      // inner and outer radius, half thickness of the rim, azimuth where the stream strikes
  vec4 pHeat;      // K: innermost, rim, spot; light in the picture
  vec4 pTime;      // circling phases: disc, stream, slow; seed
  vec4 pMore;      // points of the stream, K of its gas, how thick it is, radius of the star
  vec4 pWay[20];   // the stream: place, half width
};
in vec2 vUv; layout(location=0) out vec4 o; uniform highp sampler3D tex0,tex1;
#define uGas tex0
#define uWide tex1
)";
    static constexpr const char* kShared=R"(
vec3 axes(vec3 d){ return vec3(dot(d,pX.xyz),dot(d,pY.xyz),dot(d,pZ.xyz)); }
// Light of a black body beside that of the Sun's heat, its strength pressed together: a picture cannot hold the true range.
vec3 glow(float T){ vec3 x=vec3(2.3587,2.6160,3.0942)*1e4, c=(exp(x/5772.)-1.)/(exp(min(x/max(T,900.),60.))-1.); float y=dot(c,vec3(.2126,.7152,.0722)); return pow(c/max(y,1e-9),vec3(1.7))*pow(y,.52); }
float grainOf(vec3 p){ vec4 g=textureLod(uGas,p,0.); return g.a*.6+g.g*.4-.5; }
)";
    static constexpr const char* kDisc=R"(
// Height of the disc over its middle plane; it stands higher where the stream strikes and a little behind.
float around(float az){ return mod(az-pDisc.w+3.14159265,6.2831853)-3.14159265; }
float heightAt(float r,float az){ float x=clamp(r/pDisc.y,0.,1.2), k=around(az); return pDisc.z*(.10+.90*pow(x,1.3))*(1.+.55*exp(-(k>0.?k*k*.7:k*k*9.))*smoothstep(.55,1.,x)); }
void main(){
  vec3 dir=lensRay(vUv), d=axes(dir), e=pEye.xyz; float far=pDisc.y*1.02, top=pDisc.z*1.6;
  float a=dot(d.xz,d.xz), b=dot(e.xz,d.xz), c=dot(e.xz,e.xz)-far*far, q=b*b-a*c; if(q<=0.) discard; q=sqrt(q); a=max(a,1e-9); float t0=(-b-q)/a, t1=(-b+q)/a;
  float iy=1./(abs(d.y)<1e-6?1e-6:d.y), y0=(-top-e.y)*iy, y1=(top-e.y)*iy; float s0=max(max(t0,min(y0,y1)),0.), s1=min(t1,max(y0,y1)); if(s1<=s0) discard;
  float step_=(s1-s0)/float(MARCH), t=-1., was=s0; vec3 p=e+d*s0; bool wall=false;
  if(abs(p.y)<heightAt(length(p.xz),atan(-p.z,p.x))){ t=s0; wall=true; }
  else for(int i=1;i<=MARCH;i++){ float x=s0+step_*float(i); p=e+d*x; if(abs(p.y)<heightAt(length(p.xz),atan(-p.z,p.x))||p.y*(e+d*was).y<0.){ float lo=was, hi=x; for(int k=0;k<6;k++){ float m=(lo+hi)*.5; vec3 u=e+d*m; if(abs(u.y)<heightAt(length(u.xz),atan(-u.z,u.x))||u.y*(e+d*was).y<0.) hi=m; else lo=m; } t=hi; break; } was=x; }
  if(t<0.) discard; p=e+d*t; float r=length(p.xz), az=atan(-p.z,p.x), x=r/pDisc.y; if(r<pDisc.x) discard;
  // Gas near the star runs round faster; two copies of the pattern take turns, so that it is never wound up.
  float fast=min(pow(1./max(x,.02),1.5),14.)*2.2, ph=pTime.x, f2=fract(ph+.5), w=abs(2.*ph-1.); vec2 g=vec2(0.);
  for(int k=0;k<2;k++){ float A=az-fast*((k==0?ph:f2)-.5)+float(k)*1.7, l=log(max(x,.004)); vec3 s=vec3(cos(A)*.42,sin(A)*.42,l*1.5+(wall?p.y/pDisc.z*.25:0.))+pTime.w+float(k)*.37; float big=grainOf(s*vec3(1.1,1.1,1.4)+cos(A*2.+l*4.)*.04), fine=grainOf(s*vec3(2.3,2.3,4.6)); g+=(k==0?1.-w:w)*vec2(big,fine); }
  g/=sqrt((1.-w)*(1.-w)+w*w);
  // Two arms raised by the pull of the giving star stand still in the axes of the pair.
  float arms=cos(2.*(az+2.6*log(max(x,.02))-.6)), T=min(pHeat.y*pow(max(x,1e-4),-.75),pHeat.x);
  T*=1.+(g.x*.42+g.y*.30)*(wall?.7:1.)+.06*arms*smoothstep(.1,.5,x);
  float k=around(az), hit=smoothstep(.62,.97,x)*exp(-(k>0.?k*k*2.6:k*k*60.)); T=mix(T,pHeat.z,clamp(hit*(.8+g.x),0.,1.));
  vec3 n=wall?vec3(p.x/r,0.,p.z/r):normalize(vec3(-p.x/r*pDisc.z/pDisc.y*1.2,sign(p.y+1e-9),-p.z/r*pDisc.z/pDisc.y*1.2)); float mu=clamp(abs(dot(n,d)),0.,1.);
  vec3 I=glow(T)*(.45+.55*mu)*(1.+.8*g.y+.9*g.x);
  if(wall) I*=mix(.55,1.,1.-abs(p.y)/max(heightAt(r,az),1e-6)*.6);
  float H=max(heightAt(r,az),1e-6), A=1.; if(wall){ float y=p.y*sign(e.y+1e-9)/H; A=smoothstep(1.,.5,-y-g.x*.35)*mix(smoothstep(1.,.5,y-g.x*.35),1.,smoothstep(.3,1.5,abs(e.y)/H)); }   // soft where it stands against the sky if(A<.01) discard;
  gl_FragDepth=min(lensDepth(max(t*pEye.w,.01),lensAlong(dir)),.99999); o=vec4(rtsEncodeScene(I*pHeat.w*A),A);
}
)";
    static constexpr const char* kStream=R"(
void main(){
  vec3 dir=lensRay(vUv), d=axes(dir), e=pEye.xyz; int n=int(pMore.x); float best=0., at=0., tb=0., side=0., cut=0., sum=1e-30;
  { vec3 m=(pWay[0].xyz+pWay[n-1].xyz)*.5-e; float R=length(pWay[0].xyz-pWay[n-1].xyz)*.75+pWay[0].w*4.; float b=dot(m,d); if(dot(m,m)-b*b>R*R) discard; }
  for(int i=0;i<n-1;i++){ vec3 A=pWay[i].xyz, v=pWay[i+1].xyz-A, w=e-A; float vv=dot(v,v), dv=dot(d,v), D=max(vv-dv*dv,1e-9), u=clamp((dot(w,v)-dot(w,d)*dv)/D,0.,1.), t=max(dot(A+v*u-e,d),0.); vec3 g=e+d*t-(A+v*u); float W=mix(pWay[i].w,pWay[i+1].w,u), x=length(g)/W;
    // All pieces have a say, the near ones by far the most: taking the nearest alone showed their borders as steps.
    vec3 T=v/sqrt(vv); float w_=exp(-7.*min(x,9.)); sum+=w_; best+=w_*x; at+=w_*(float(i)+u); tb+=w_*t; side+=w_*dot(g,normalize(cross(T,vec3(0.,1.,0.))+vec3(0.,.35,0.)))/W; cut+=w_*max(length(cross(d,T)),.28); }
  best/=sum; at/=sum; tb/=sum; side/=sum; cut/=sum;
  vec3 c=vec3(0.); float a=0., s=at/float(n-1);
  if(best<2.6){ // Threads run along the stream; the gas quickens as it falls.
    float run=s*2.; vec3 q=vec3(run-pTime.y,side*.30,pTime.w); float th=grainOf(q)+.6*grainOf(q*vec3(2.,2.3,1.)+vec3(0.,.4,.3)), lump=textureLod(uWide,vec3(s*1.-pTime.y,side*.12,pTime.w+.3),0.).g-.5;
    float x=best*(1.+lump*.5), den=exp(-x*x*1.5)*(1.+2.2*th)*pMore.z*1.6/cut; den=max(den,0.); a=1.-exp(-den);
    c=glow(mix(pMore.y,pHeat.z,s*s))*(.50+.75*exp(-x*x*2.)+1.2*th)*a; c=max(c,0.); }
  // Where it strikes the gas is heated and thrown up.
  { vec3 h=pWay[n-1].xyz, g=h-e; float t=max(dot(g,d),0.), W=pWay[n-1].w*(pDisc.y>0.?1.6:1.3), x=length(e+d*t-h)/W, far=max(1.-x*x/9.,0.), k=far*far/pow(1.+2.2*x*x,1.6)*(pDisc.y>0.?.55:.9); if(k>.004){ vec3 hot=glow(pHeat.z)*k*1.8; c+=hot; a=max(a,k*.5); if(best>2.6) tb=t; if(k>.3) tb=max(t-W,0.); } }
  if(a<.004) discard;
  gl_FragDepth=min(lensDepth(max(tb*pEye.w,.01),lensAlong(dir)),.99999); o=vec4(rtsEncodeScene(c*pHeat.w),clamp(a,0.,.97));
}
)";
};

} // namespace genesis::world
