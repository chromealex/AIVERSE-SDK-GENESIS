// GPU-TWIN: exempt: the processor's side of CloudAir.h and the host of the engine's CPU indirect light.
#include "Light.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <exception>

namespace genesis::world {
using namespace aiverse;

// ---- CloudAir.h, kTrans, kMulti and kSky, word for word but for the grid
namespace {
struct Way2 { double near, far; };
Way2 hit(Vec o, Vec d, double r) {
    const double b=planet::dot(o,d), l=planet::length(o), q=b*b-(l-r)*(l+r);
    if (q<0) return {1e30,-1e30};
    return {-b-std::sqrt(q),-b+std::sqrt(q)};
}
}

Daylight::Three Daylight::column(double r, double mu) const {
    const double R=air_.size.x, top=air_.size.y;
    const Vec p{0,r,0}, d{std::sqrt(std::max(0.,1-mu*mu)),mu,0};
    const double e=hit(p,d,top).far;
    double a=0, b=0, c=0;
    for (int i=0;i<48;++i) {
        const double h=std::max(planet::length(p+d*(e*(i+.5)/48))-R,0.);
        a+=std::exp(-h/air_.size.z); b+=std::exp(-h/air_.size.w); c+=std::max(0.,1-std::fabs(h-3.1*air_.size.z)/(1.9*air_.size.z));
    }
    return {a*e/48,b*e/48,c*e/48};
}

/// Heights stand closer near the ground, directions near the horizon, where the way through the air changes fastest.
void Daylight::columns() {
    const double R=air_.size.x, deep=air_.size.y-R; columns_.resize(std::size_t(kUp)*kTilt);
    for (int j=0;j<kUp;++j) for (int i=0;i<kTilt;++i) {
        const double v=double(j)/(kUp-1), u=double(i)/(kTilt-1), r=R+deep*.999*v*v, low=-std::sqrt(std::max(0.,1-(R/r)*(R/r))); const auto q=column(r,low+(1-low)*u*u);
        columns_[std::size_t(j*kTilt+i)]={std::log(q.r+1e-3),std::log(q.g+1e-3),std::log(q.b+1e-3)};
    }
}

Daylight::Three Daylight::through(double r, double mu) const {
    const double R=air_.size.x, deep=air_.size.y-R, low=r>R ? -std::sqrt(std::max(0.,1-(R/r)*(R/r))) : 0.; if (mu<low) return {};
    const double x=std::sqrt((mu-low)/(1-low))*(kTilt-1), y=std::sqrt(std::clamp((r-R)/(deep*.999),0.,1.))*(kUp-1); const int i=std::min(int(x),kTilt-2), j=std::min(int(y),kUp-2); const double u=x-i, v=y-j;
    const Three* q=&columns_[std::size_t(j*kTilt+i)]; const auto of=[&](double Three::* m) { return std::exp((q[0].*m*(1-u)+q[1].*m*u)*(1-v)+(q[kTilt].*m*(1-u)+q[kTilt+1].*m*u)*v); };
    const double a=of(&Three::r), b=of(&Three::g), c=of(&Three::b);
    return {std::exp(-(air_.ray.x*a+air_.lost.x*b+air_.ozone.x*c)),std::exp(-(air_.ray.y*a+air_.lost.y*b+air_.ozone.y*c)),std::exp(-(air_.ray.z*a+air_.lost.z*b+air_.ozone.z*c))};
}

Daylight::Three Daylight::many(double r, double mu) {
    const double R=air_.size.x, deep=air_.size.y-R;
    const auto fill=[&](int i, int j) {
        const double m=(i+.5)/kSide*2-1, from=R+std::max((j+.5)/kSide,.002)*deep;
        const Vec s{std::sqrt(std::max(0.,1-m*m)),m,0};
        double L[3]{}, F[3]{};
        const double ray[3]{air_.ray.x,air_.ray.y,air_.ray.z}, haze[3]{air_.haze.x,air_.haze.y,air_.haze.z}, lost[3]{air_.lost.x,air_.lost.y,air_.lost.z}, oz[3]{air_.ozone.x,air_.ozone.y,air_.ozone.z};
        for (int k=0;k<24;++k) {
            const double z=1-(2.*k+1)/24, a=k*2.39996, w=std::sqrt(1-z*z);
            const Vec d{w*std::cos(a),z,w*std::sin(a)}, p{0,from,0};
            const auto g=hit(p,d,R); const bool ground=g.near>0 && g.near<1e29; const double e=ground ? g.near : hit(p,d,air_.size.y).far;
            double T[3]{1,1,1};
            for (int n=0;n<8;++n) {
                const Vec x=p+d*(e*(n+.5)/8); const double rr=planet::length(x), h=std::max(rr-R,0.), dm=std::exp(-h/air_.size.z), dh=std::exp(-h/air_.size.w), od=std::max(0.,1-std::fabs(h-3.1*air_.size.z)/(1.9*air_.size.z));
                const Three t=through(rr,planet::dot(x,s)/rr); const double lit[3]{t.r,t.g,t.b};
                for (int c=0;c<3;++c) {
                    const double sc=ray[c]*dm+haze[c]*dh, ex=ray[c]*dm+lost[c]*dh+oz[c]*od, st=std::exp(-ex*e/8), in=(1-st)/std::max(ex,1e-12);
                    L[c]+=T[c]*sc*in*lit[c]*.0795775; F[c]+=T[c]*sc*in; T[c]*=st;
                }
            }
            if (ground) {
                const double c=std::max(planet::dot(planet::normalize(p+d*e),s),0.); const Three t=through(R,c); const double lit[3]{t.r,t.g,t.b};
                for (int q=0;q<3;++q) L[q]+=T[q]*lit[q]*c*.0795775;
            }
        }
        const double over=ray[0]*air_.size.z*std::exp(-(from-R)/air_.size.z)+lost[0]*air_.size.w*std::exp(-(from-R)/air_.size.w), u=std::clamp((m+.12)/.47,0.,1.), day=u*u*(3-2*u), deep2=1-std::exp(-over);
        const double thick[3]{air_.ray.w,air_.haze.w,air_.lost.w}, hot[3]{air_.hot.x,air_.hot.y,air_.hot.z};
        for (int c=0;c<3;++c) L[c]=L[c]/24/(1-std::min(F[c]/24,.97))+std::lerp(hot[c],thick[c],day)*deep2;
        return Three{L[0],L[1],L[2]};
    };
    if (sheet_.empty()) { sheet_.resize(kSide*kSide); for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) sheet_[std::size_t(j*kSide+i)]=fill(i,j); }
    const double x=std::clamp((mu*.5+.5)*kSide-.5,0.,kSide-1.), y=std::clamp((r-R)/deep*kSide-.5,0.,kSide-1.);
    const int i=std::min(int(x),kSide-2), j=std::min(int(y),kSide-2); const double u=x-i, v=y-j;
    const auto& a=sheet_[std::size_t(j*kSide+i)]; const auto& b=sheet_[std::size_t(j*kSide+i+1)]; const auto& c=sheet_[std::size_t((j+1)*kSide+i)]; const auto& d=sheet_[std::size_t((j+1)*kSide+i+1)];
    const auto mix=[&](double Three::* m) { return (a.*m*(1-u)+b.*m*u)*(1-v)+(c.*m*(1-u)+d.*m*u)*v; };
    return {mix(&Three::r),mix(&Three::g),mix(&Three::b)};
}

Daylight::Three Daylight::sky(double mu) {
    const double R=air_.size.x, ray[3]{air_.ray.x,air_.ray.y,air_.ray.z}, haze[3]{air_.haze.x,air_.haze.y,air_.haze.z}, lost[3]{air_.lost.x,air_.lost.y,air_.lost.z}, oz[3]{air_.ozone.x,air_.ozone.y,air_.ozone.z};
    const Vec s{std::sqrt(std::max(0.,1-mu*mu)),mu,0}, p{0,R+2,0};
    double E[3]{};
    for (int i=0;i<64;++i) {
        const double z=std::sqrt((i+.5)/64), a=i*2.39996, w=std::sqrt(1-z*z); const Vec d{w*std::cos(a),z,w*std::sin(a)};
        const double e=hit(p,d,air_.size.y).far, c=planet::dot(d,s), g=.78, k=1+g*g-2*g*c, pr=.0596831*(1+c*c), pm=.0795775*((1-g*g)/(k*std::sqrt(k))*.9+.1);
        double T[3]{1,1,1};
        for (int n=0;n<20;++n) {
            const double u0=n*n/400., u1=(n+1)*(n+1)/400.; const Vec x=p+d*(e*(u0+u1)*.5); const double dt=e*(u1-u0), r=planet::length(x), m=planet::dot(x,s)/r, h=std::max(r-R,0.);
            const double dm=std::exp(-h/air_.size.z), dh=std::exp(-h/air_.size.w), od=std::max(0.,1-std::fabs(h-3.1*air_.size.z)/(1.9*air_.size.z));
            const Three t=through(r,m), q=many(r,m); const double lit[3]{t.r,t.g,t.b}, all[3]{q.r,q.g,q.b};
            for (int j=0;j<3;++j) {
                const double ex=ray[j]*dm+lost[j]*dh+oz[j]*od, st=std::exp(-ex*dt), S=(ray[j]*dm*pr+haze[j]*dh*pm)*lit[j]+(ray[j]*dm+haze[j]*dh)*all[j];
                E[j]+=T[j]*S*(1-st)/std::max(ex,1e-12); T[j]*=st;
            }
        }
    }
    const double eye=(air_.ray.w>0 ? 4.6 : 1)/64; return {E[0]*eye,E[1]*eye,E[2]*eye};      // the mean over the sky: the light on level ground over pi
}

Daylight::Light Daylight::at(const CloudAir::Block& air, bool airy, float3 white, double mu) {
    const float dusk=float(std::clamp((mu+.02)/.07,0.,1.)), low=dusk*dusk*(3-2*dusk);
    if (!airy) return {white*low,float3{}};
    if (std::memcmp(&air.size,&air_.size,sizeof(float4)*4) || air.ozone.x!=air_.ozone.x || air.ozone.y!=air_.ozone.y) { air_=air; sheet_.clear(); columns(); mu_=9; }
    if (std::fabs(mu-mu_)>.002) { mu_=mu; sun_=through(air_.size.x+1,mu); dome_=sky(mu); }
    const double pi=planet::kPi;
    const double night=1-std::clamp((mu+.14)/.16,0.,1.), stars=night*night*(3-2*night)/pi;
    return {{white.x*float(sun_.r)*low,white.y*float(sun_.g)*low,white.z*float(sun_.b)*low},
            {float(white.x*pi*dome_.r+.0022*stars),float(white.y*pi*dome_.g+.0028*stars),float(white.z*pi*dome_.b+.004*stars)}};
}

// ---- LUMA. The lattice never changes, the thing is fitted into it: another one needs no new texture.
namespace {
constexpr int kWide=12, kTall=8;
constexpr float kReach=14;          // cells a ray goes
}

bool Bounce::take(gfx::Device& device, std::uint64_t key, Thing thing) {
    if (!bridge_.ready()) {
        render::GiMainCpuConfig c;
        c.origin={}; c.spacing=1; c.nx=c.nz=kWide; c.ny=kTall; c.samples=32; c.traceDistance=kReach; c.cpuBudgetMs=1.5; c.maxProbesPerFrame=24;
        if (!bridge_.initialize(device,c)) return false;
        probes_=std::size_t(kWide*kWide*kTall);
    }
    key_=key; ready_=0;
    const auto size=thing.high-thing.low;
    // A cell of air on every side; the lowest probes lie half in the ground, where nobody asks them.
    spacing_=std::max({size.x/(kWide-2.5f),size.z/(kWide-2.5f),size.y/(kTall-2.f),.01f});
    origin_={(thing.low.x+thing.high.x-kWide*spacing_)*.5f,thing.low.y-.4f*spacing_,(thing.low.z+thing.high.z-kWide*spacing_)*.5f};
    const float k=1/spacing_;
    for (auto& t:thing.triangles) for (auto* p:{&t.a,&t.b,&t.c}) *p=(*p-origin_)*k;
    try {
        render::GiChunkedGeometryBuilder all;
        all.replace(1,std::move(thing.triangles),std::move(thing.albedos));
        return bridge_.publishGeometry(std::make_shared<const render::GiChunkedGeometrySnapshot>(all.publish()),++revision_);
    } catch (const std::exception&) { return false; }
}

void Bounce::shine(float3 toSun, float3 sun, float3 sky) {
    if (!bridge_.ready()) return;
    render::GiEnvironmentLight e;
    e.sunDirection=render::normalize(toSun); e.sunColor=sun; e.sunIntensity=toSun.y>-.02f ? 1.f : 0.f; e.skyColor=sky; e.skyIntensity=1;
    const auto differs=[](float3 a, float3 b) { const auto d=a-b; return render::dot(d,d)>4e-4f*std::max(render::dot(a,a),1e-6f); };
    if (render::dot(e.sunDirection,shone_.sunDirection)>.9998f && e.sunIntensity==shone_.sunIntensity && !differs(sun,shone_.sunColor) && !differs(sky,shone_.skyColor)) return;
    if (bridge_.publishEnvironment(e)) { shone_=e; ready_=0; }
}

bool Bounce::lamps(std::vector<render::GiMovingLight> lights) {
    if (!bridge_.ready()) return false;
    const float k=1/spacing_;      // the rays are traced in cells
    for (auto& l:lights) { l.position=(l.position-origin_)*k; l.radius*=k; l.intensity*=k*k; }
    if (!bridge_.publishLights(std::move(lights))) return false;
    ready_=0; return true;
}

void Bounce::trace(double milliseconds) {
    if (!bridge_.ready() || !bridge_.reference().scheduler().pending()) return;
    const auto until=std::chrono::steady_clock::now()+std::chrono::duration<double,std::milli>(milliseconds);
    std::size_t left=0;
    do {
        const auto s=bridge_.updateFrame({kWide*.5f,kTall*.3f,kWide*.5f});
        if (!s.canPresent) return;
        left=s.pending;
    } while (left && std::chrono::steady_clock::now()<until);
    ready_=1-float(left)/float(probes_);
}

void Bounce::attach(render::Renderer3D& renderer, float3 foot, double unit) {
    if (!bridge_.ready()) return;
    // The renderer reads where the lattice lies in the scene from the bridge, which has no other way to be told that the scene
    // moves with the eye. The rays were traced in cells, so nothing but this reading changes.
    auto& at=const_cast<render::GiMainCpuConfig&>(bridge_.config());
    const auto own=at;
    at.origin=foot+origin_*float(1/unit); at.spacing=float(spacing_/unit);
    renderer.setDynamicGiOverlay(bridge_);
    at=own;
}

void Bounce::drop() { bridge_.shutdownAfterGpuIdle(); key_=0; ready_=0; }

} // namespace genesis::world
